#pragma once
// Crítico: mide una melodía, puntúa lo que la hace sonar floja, deduce por qué se rechaza y sabe repararla.
#include <bitset>
#include <optional>

enum { fDensity, fLength, fInterval, fSync, fRange, fAir, fRegister, fRepeat, fLeaps, fBars, fRuns, fCount };
using Features = std::array<double, fCount>;
static const double SPREAD[fCount] = { 1.5, 0.3, 0.9, 0.15, 4.0, 0.15, 4.0, 0.15, 0.12, 0.2, 0.15 }; // diferencia que se nota

inline std::vector<Note> leadOf (const std::vector<Note>& notes)
{
    std::vector<Note> m;
    for (auto& n : notes) if (n.channel == 1) m.push_back (n);
    std::sort (m.begin(), m.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    return m;
}
inline int stepOf (double t) { return (int) std::floor (t * 4 + 0.05); } // semicorchea, tolera el swing

inline Features features (const std::vector<Note>& notes, double beats, double bar = 4.0)
{
    const auto m = leadOf (notes);
    Features f {};
    if (m.size() < 2) return f;
    int low = 127, high = 0, run = 0, dir = 0;
    const int perBar = juce::jmax (1, juce::roundToInt (bar * 4)), bars = juce::jmax (1, juce::roundToInt (beats / bar));
    std::vector<std::vector<bool>> grid ((size_t) bars, std::vector<bool> ((size_t) perBar, false));
    for (size_t i = 0; i < m.size(); ++i)
    {
        f[fLength] += m[i].length; f[fRegister] += m[i].pitch;
        const int at = stepOf (m[i].start);
        if (at % 4 != 0) f[fSync] += 1;
        if (at / perBar < bars) grid[(size_t) (at / perBar)][(size_t) (at % perBar)] = true;
        low = juce::jmin (low, m[i].pitch); high = juce::jmax (high, m[i].pitch);
        if (i == 0) continue;
        const int d = m[i].pitch - m[i - 1].pitch, side = d > 0 ? 1 : d < 0 ? -1 : 0;
        f[fInterval] += std::abs (d);
        if (d == 0) f[fRepeat] += 1;
        if (std::abs (d) >= 5) f[fLeaps] += 1;
        run = side != 0 && std::abs (d) <= 2 && side == dir ? run + 1 : side != 0 && std::abs (d) <= 2 ? 1 : 0;
        dir = side;
        if (run >= 3) f[fRuns] += 1;
    }
    double alike = 0; int pairs = 0;
    for (int a = 0; a < bars; ++a)
        for (int b = a + 1; b < juce::jmin (bars, a + 4); ++b, ++pairs)
        {
            int both = 0, any = 0;
            for (int i = 0; i < perBar; ++i) { const bool x = grid[(size_t) a][(size_t) i], y = grid[(size_t) b][(size_t) i]; both += x && y; any += x || y; }
            alike += any == 0 ? 1.0 : (double) both / any;
        }
    const double n = (double) m.size();
    f[fBars] = pairs > 0 ? alike / pairs : 0.5;
    f[fAir] = juce::jmax (0.0, 1.0 - f[fLength] / beats);
    f[fDensity] = n * 4.0 / beats; f[fLength] /= n; f[fRegister] /= n; f[fSync] /= n; f[fRange] = high - low;
    for (int k : { fInterval, fRepeat, fLeaps, fRuns }) f[(size_t) k] /= n - 1;
    return f;
}

struct Limits { double sync, maxDensity, minDensity; };
inline Limits limitsOf (const Settings& s)
{
    static const Limits L[] = { {0.52,7.5,3.2}, {0.4,6.5,2.2}, {0.48,9.0,3.5}, {0.42,6.5,2.2}, {0.4,7.0,2.8} };
    return L[familyOf (s.genre)];
}
// notas fuertes o largas a medio tono por encima del acorde que suena
inline std::vector<size_t> clashes (const std::vector<Note>& notes)
{
    std::vector<size_t> bad;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& n = notes[i];
        if (n.channel != 1 || (n.length < 0.45 && stepOf (n.start) % 4 != 0)) continue;
        bool same = false, half = false;
        for (auto& c : notes)
            if (c.channel == 2 && c.start < n.start + n.length * 0.5 && c.start + c.length > n.start + 0.02)
            {
                same = same || c.pitch % 12 == n.pitch % 12;
                half = half || (c.pitch + 1) % 12 == n.pitch % 12;
            }
        if (half && ! same) bad.push_back (i);
    }
    return bad;
}
struct Flaws { double square, runs, samey, loose, crowded, empty, clash, narrow, wide, stuck, breath, stiff; };
inline Flaws flawsOf (const std::vector<Note>& notes, const Settings& s)
{
    const auto f = features (notes, loopLength (s), SIGS[s.sig].num * 4.0 / SIGS[s.sig].den);
    const auto l = limitsOf (s);
    const auto m = leadOf (notes);
    const bool free = s.pattern == 0 && s.melType < 5; // lo que eligió el usuario no es un defecto
    const int ok = allowed (s); // lo que el motivo busca tampoco
    std::array<int, 24> lengths {};
    for (auto& n : m) ++lengths[(size_t) juce::jlimit (0, 23, juce::roundToInt (n.length * 4))];
    const double same = m.empty() ? 1.0 : *std::max_element (lengths.begin(), lengths.end()) / (double) m.size();
    auto over = [] (double v, double top, double unit) { return juce::jmax (0.0, (v - top) / unit); };
    Flaws w {};
    w.square = free && (ok & okSquare) == 0 ? over (l.sync, f[fSync], 0.2) : 0;
    w.runs = s.melType == 0 && (ok & okRuns) == 0 ? over (f[fRuns], 0.08, 0.12) : 0;
    w.samey = free && (ok & okSamey) == 0 ? over (f[fBars], 0.82, 0.12) : 0;
    w.loose = free && (ok & okLoose) == 0 ? over (0.3, f[fBars], 0.12) : 0;
    w.crowded = free && (ok & okCrowded) == 0 && s.energy <= 0 ? over (f[fDensity], l.maxDensity, 1.2) : 0;
    w.empty = free && (ok & okEmpty) == 0 && s.energy >= 0 ? over (l.minDensity, f[fDensity], 0.8) : 0;
    w.clash = (double) clashes (notes).size() / juce::jmax (1.0, m.size() * 0.12);
    w.narrow = over (5, f[fRange], 2); w.wide = s.melType == 7 || (ok & okWide) != 0 ? 0 : over (f[fRange], 16, 3);
    w.stuck = (ok & okStuck) != 0 ? 0 : over (f[fRepeat], 0.5, 0.15);
    w.breath = free && (ok & okBreath) == 0 ? over (0.16, f[fAir], 0.08) : 0;
    w.stiff = free && s.motif == 0 ? over (same, 0.72, 0.15) : 0;
    return w;
}
inline double quality (const std::vector<Note>& notes, const Settings& s) // 0 = sin defectos
{
    const auto w = flawsOf (notes, s);
    return -(1.4 * w.square + 1.6 * w.runs + 1.2 * w.samey + 1.3 * w.loose + w.crowded + w.empty + 2.0 * w.clash
             + w.narrow + 0.8 * w.wide + 0.8 * w.stuck + 1.1 * w.breath + 0.6 * w.stiff);
}

//==============================================================================
// Reparar: cambia solo lo flojo y conserva el resto. Devuelve lo que hizo.
inline juce::StringArray repair (std::vector<Note>& notes, const Settings& s)
{
    juce::StringArray done;
    const double bar = SIGS[s.sig].num * 4.0 / SIGS[s.sig].den;
    auto inScale = [&] (int p) { for (int st : SCALES[(size_t) s.scale].steps) if ((s.key + st) % 12 == p % 12) return true; return false; };
    auto chordAtTime = [&] (double t) { std::bitset<12> c; for (auto& n : notes) if (n.channel == 2 && std::floor (n.start / bar + 0.01) == std::floor (t / bar + 0.01)) c.set ((size_t) (n.pitch % 12)); return c; };
    auto toChord = [&] (int p, double t, int avoid = -1) {
        const auto c = chordAtTime (t);
        for (int off : { 0, -1, 1, -2, 2, -3, 3, -4, 4 }) if (c[(size_t) ((p + off) % 12)] && p + off != avoid) return p + off;
        return p;
    };
    auto order = [&] { std::vector<size_t> ix; for (size_t i = 0; i < notes.size(); ++i) if (notes[i].channel == 1) ix.push_back (i);
                       std::sort (ix.begin(), ix.end(), [&] (size_t a, size_t b) { return notes[a].start < notes[b].start; }); return ix; };
    // cada arreglo se queda solo si no empeora el conjunto
    auto attempt = [&] (double flaw, const char* text, auto&& change) {
        if (flaw < 0.25) return;
        const auto before = notes; const double was = quality (notes, s);
        change();
        if (quality (notes, s) > was + 0.02) done.add (U (text)); else notes = before;
    };

    attempt (flawsOf (notes, s).clash, "notas que chocaban con el acorde", [&] { for (size_t i : clashes (notes)) notes[i].pitch = toChord (notes[i].pitch, notes[i].start); });
    attempt (flawsOf (notes, s).wide, "saltos muy grandes", [&] {
        const auto ix = order();
        for (size_t k = 1; k < ix.size(); ++k) { auto& n = notes[ix[k]]; const int d = n.pitch - notes[ix[k - 1]].pitch; if (d > 9) n.pitch -= 12; else if (d < -9) n.pitch += 12; }
    });
    attempt (flawsOf (notes, s).runs, "tramos que sonaban a escala", [&] {
        const auto ix = order();
        for (size_t k = 3; k < ix.size(); ++k)
        {
            const int a = notes[ix[k - 3]].pitch, b = notes[ix[k - 2]].pitch, c = notes[ix[k - 1]].pitch, d = notes[ix[k]].pitch;
            if ((a < b && b < c && c < d && d - a <= 6) || (a > b && b > c && c > d && a - d <= 6)) { notes[ix[k - 1]].pitch = a; k += 2; }
        }
    });
    attempt (flawsOf (notes, s).square, "ritmo demasiado cuadrado", [&] {
        const auto ix = order(); bool turn = true;
        for (size_t k = 1; k < ix.size(); ++k)
        {
            auto& n = notes[ix[k]]; auto& p = notes[ix[k - 1]];
            if (stepOf (n.start) % 4 != 0 || std::fmod (n.start + 0.01, bar) < 0.1 || n.start - p.start < 0.45) continue;
            if (turn) { n.start -= 0.25; n.length += 0.25; p.length = juce::jmin (p.length, n.start - p.start); } // se anticipa
            turn = ! turn;
        }
    });
    const auto now = flawsOf (notes, s);
    attempt (juce::jmax (now.crowded, now.breath), "exceso de notas: ahora respira", [&] {
        auto ix = order();
        std::vector<size_t> drop;
        for (size_t k = 1; k < ix.size(); ++k)
        {
            const auto& n = notes[ix[k]]; const double t = std::fmod (n.start, bar * 2);
            if (stepOf (n.start) % 4 != 0 && n.length < 0.6 && (t > bar * 2 - 1.3 || k % 5 == 3)) drop.push_back (ix[k]);
        }
        std::sort (drop.rbegin(), drop.rend());
        for (size_t i : drop) notes.erase (notes.begin() + (std::ptrdiff_t) i);
    });
    attempt (flawsOf (notes, s).samey, "compases iguales", [&] {
        auto ix = order(); const int bars = juce::roundToInt (loopLength (s) / bar);
        std::vector<size_t> drop;
        for (int b = 1; b < bars; b += 2) // el compás de respuesta cambia de final
        {
            std::vector<size_t> in; for (size_t i : ix) if ((int) ((notes[i].start + 0.01) / bar) == b) in.push_back (i);
            if (in.size() < 3) continue;
            auto& n = notes[in[in.size() - 2]]; auto& last = notes[in.back()];
            n.length = juce::jmax (n.length, last.start + last.length - n.start); n.pitch = toChord (n.pitch + (b % 4 == 1 ? 3 : -3), n.start, n.pitch);
            drop.push_back (in.back());
            if (in.size() > 4) { auto& early = notes[in[1]]; early.start += early.length > 0.4 ? 0.25 : 0; early.length = juce::jmax (0.12, early.length - 0.25); }
        }
        std::sort (drop.rbegin(), drop.rend());
        for (size_t i : drop) notes.erase (notes.begin() + (std::ptrdiff_t) i);
    });
    attempt (flawsOf (notes, s).stiff, "duraciones todas iguales", [&] {
        const auto ix = order();
        for (size_t k = 0; k < ix.size(); ++k)
        {
            auto& n = notes[ix[k]]; const double gap = (k + 1 < ix.size() ? notes[ix[k + 1]].start : loopLength (s)) - n.start;
            if (gap >= 0.7) n.length = juce::jmin (gap * 0.95, 1.5); else if (k % 3 == 1) n.length = juce::jmin (n.length, 0.2);
        }
    });
    attempt (flawsOf (notes, s).stuck, "nota muy repetida", [&] {
        const auto ix = order();
        for (size_t k = 2; k < ix.size(); ++k)
            if (notes[ix[k]].pitch == notes[ix[k - 1]].pitch && notes[ix[k - 1]].pitch == notes[ix[k - 2]].pitch) notes[ix[k]].pitch = toChord (notes[ix[k]].pitch + (k % 2 == 0 ? 3 : -3), notes[ix[k]].start, notes[ix[k]].pitch);
    });
    attempt (flawsOf (notes, s).empty, "huecos demasiado largos", [&] {
        const auto ix = order(); std::vector<Note> extra;
        for (size_t k = 0; k + 1 < ix.size(); ++k)
        {
            const auto& n = notes[ix[k]]; const double gap = notes[ix[k + 1]].start - n.start;
            if (gap < 1.4 || std::fmod (n.start, bar * 2) > bar * 1.5) continue;
            auto e = n; e.start = n.start + 0.75; e.length = 0.4; e.velocity = juce::jmax (1, n.velocity - 14);
            for (int off : { 2, 1, 3, -2 }) if (inScale (n.pitch + off)) { e.pitch = n.pitch + off; break; }
            extra.push_back (e);
        }
        for (auto& e : extra) { for (auto& n : notes) if (n.channel == 1 && n.start < e.start && n.start + n.length > e.start) n.length = e.start - n.start; notes.push_back (e); }
    });
    if (done.isEmpty()) // nada flojo: se ofrece otro final para la frase
    {
        const auto ix = order();
        if (ix.size() > 3)
        {
            auto& a = notes[ix[ix.size() - 2]]; auto& z = notes[ix.back()];
            a.pitch = toChord (a.pitch + 2, a.start, a.pitch); z.pitch = toChord (z.pitch - 3, z.start, z.pitch);
        }
    }
    return done;
}

//==============================================================================
// Memoria de la sesión: lo mostrado, lo rechazado y la causa probable. No se guarda en el proyecto.
struct Session
{
    struct Shown { Features f; std::bitset<96> hits; std::array<int8_t, 96> pitch; int prog, genre; int verdict; }; // -1 rechazada, 1 gusta
    std::vector<Shown> shown;
    std::array<double, fCount> avoid {};  // signo = lo que se evita (+ demasiado, - poco); tamaño = seguridad
    std::array<int, fCount> tried {};
    int lastCause = -1, streak = 0;

    static Shown describe (const std::vector<Note>& notes, const Settings& s)
    {
        Shown x { features (notes, loopLength (s), SIGS[s.sig].num * 4.0 / SIGS[s.sig].den), {}, {}, s.planCount > 0 ? -1 : s.prog, s.genre, 0 };
        const auto m = leadOf (notes);
        for (auto& n : m) { const int i = stepOf (n.start); if (i < 96) { x.hits.set ((size_t) i); x.pitch[(size_t) i] = (int8_t) (n.pitch - m.front().pitch); } }
        return x;
    }
    static double alike (const Shown& a, const Shown& b) // 0 distinto, 1 igual
    {
        const auto both = a.hits & b.hits; const double any = (double) (a.hits | b.hits).count();
        if (any == 0) return 1;
        int same = 0; for (size_t i = 0; i < 96; ++i) if (both[i] && a.pitch[i] == b.pitch[i]) ++same;
        const double rhythm = both.count() / any;
        return 0.6 * rhythm + 0.4 * rhythm * same / juce::jmax (1.0, (double) both.count());
    }
    void show (const std::vector<Note>& notes, const Settings& s)
    {
        shown.push_back (describe (notes, s));
        if (shown.size() > 60) shown.erase (shown.begin());
    }
    int rejected() const { return (int) std::count_if (shown.begin(), shown.end(), [] (const Shown& x) { return x.verdict < 0; }); }
    void like (const std::vector<Note>& notes, const Settings& s) { auto x = describe (notes, s); x.verdict = 1; shown.push_back (x); streak = 0; lastCause = -1; }

    // ¿Qué tiene lo rechazado que no tenga lo demás? 'usual' es lo normal para este género y ajustes.
    juce::String reject (const std::vector<Note>& notes, const Settings& s, const Features& usual)
    {
        auto x = describe (notes, s); x.verdict = -1;
        shown.push_back (x); ++streak;
        if (lastCause >= 0) { ++tried[(size_t) lastCause]; avoid[(size_t) lastCause] *= 0.4; } // no era eso: se prueba otra causa

        const auto w = flawsOf (notes, s);
        Features e {}; double weight = 1;
        for (size_t i = shown.size(); i-- > 0 && weight > 0.2;)
        {
            if (shown[i].verdict == 0 || shown[i].genre != s.genre) continue;
            for (size_t k = 0; k < fCount; ++k) e[k] += weight * (shown[i].verdict < 0 ? 1.0 : -0.8) * (shown[i].f[k] - usual[k]) / SPREAD[k];
            weight *= 0.75;
        }
        e[fSync] -= w.square; e[fRuns] += w.runs; e[fBars] += w.samey - w.loose; e[fAir] -= w.breath; e[fRepeat] += w.stuck;
        e[fLeaps] = juce::jmax (0.0, e[fLeaps]); e[fRuns] = juce::jmax (0.0, e[fRuns]); e[fRepeat] = juce::jmax (0.0, e[fRepeat]);
        const bool fixedRhythm = s.pattern > 0 || s.melType >= 5;
        int cause = -1; double best = 0.6;
        for (int k = 0; k < fCount; ++k)
        {
            if (fixedRhythm && (k == fDensity || k == fLength || k == fSync || k == fAir || k == fBars)) continue;
            const double v = std::abs (e[(size_t) k]) / (1 + 2 * tried[(size_t) k]);
            if (v > best) { best = v; cause = k; }
        }
        lastCause = cause;
        if (cause < 0) return U ("Cambio el ritmo, la melodía y los acordes");
        const bool much = e[(size_t) cause] > 0;
        avoid[(size_t) cause] = (much ? 1 : -1) * juce::jmin (2.5, 0.8 + best * 0.5);
        static const char* const WHY[fCount][2] = {
            { "había muy pocas notas", "había demasiadas notas" }, { "las notas eran muy cortas", "las notas eran muy largas" },
            { "la melodía se movía poco", "la melodía daba muchos saltos" }, { "el ritmo era muy cuadrado", "el ritmo era muy sincopado" },
            { "el rango era muy estrecho", "el rango era muy amplio" }, { "la frase no respiraba", "había demasiado silencio" },
            { "sonaba muy grave", "sonaba muy aguda" }, { "", "repetía mucho la misma nota" }, { "", "daba saltos bruscos" },
            { "no tenía un gancho claro", "los compases eran muy iguales" }, { "", "sonaba a escala de ejercicio" } };
        return juce::String (U ("Creo que ")) + U (WHY[cause][much ? 1 : 0]) + U (". Lo evito en esta sesión");
    }
    // cuánto conviene una candidata según lo aprendido hoy
    double fit (const Shown& c, const Features& usual) const
    {
        double v = 0;
        for (size_t k = 0; k < fCount; ++k) v -= avoid[k] * juce::jlimit (-2.0, 2.0, (c.f[k] - usual[k]) / SPREAD[k]);
        int recent = 0;
        for (size_t i = shown.size(); i-- > 0 && recent < 40; ++recent)
        {
            const double same = alike (c, shown[i]);
            if (shown[i].verdict < 0) v -= same > 0.55 ? 40 : 3 * same;
            else if (shown[i].verdict == 0 && recent < 8) v -= same > 0.6 ? 15 : 2 * same;
        }
        return v;
    }
};
