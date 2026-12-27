// Motor: ritmo > motivo > frase > cadencia, por familia de género. Todo depende solo de Settings:
// la misma semilla da siempre la misma idea.
struct Dice // mezcla la semilla: dos semillas vecinas no se parecen
{
    uint64_t state;
    explicit Dice (int64_t seed) : state ((uint64_t) seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
    uint32_t next()
    {
        uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return (uint32_t) ((z ^ (z >> 31)) >> 32);
    }
    int below (int n) { return (int) (next() % (uint32_t) juce::jmax (1, n)); }
    bool chance (int percent) { return below (100) < percent; }
};

enum Family { famUrban, famTrap, famClub, famSoul, famSong };
inline Family familyOf (int genre)
{
    static const Family F[] = { famUrban, famUrban, famUrban, famTrap, famTrap, famSong, famClub, famUrban, famSoul, famSoul, famSong,
                                famSoul, famSoul, famSong, famClub, famSong, famClub, famClub, famUrban, famClub, famClub };
    return F[genre];
}
struct Voice // carácter melódico de la familia, en porcentajes
{
    std::vector<const char*> cells;  // medio compás; se combinan de dos en dos
    int repeat, leap, tension, ostinato, pickup;
    std::vector<const char*> comps, basses; // acordes: x ataca y suena hasta el siguiente ataque; a = arpegio
};
static const Voice VOICES[] = {
 { {"x..x..x.","x.xx..x.","..x.x.x.","x.x..xx.",".xx.x.x.","x..xx.x.","....x.xx","x.......","..xx.x..","x.x.x...","...x..x.","..x.xx.."}, 34, 14, 26, 45, 45,
   {"x...............","x.....x.........","x..x..x.........","....x..x....x..x","a"}, {"x..x..x.x..x..x.","x.....x.x.....x.","x..x....x..x....","x.....x...x.x...","x..x..x.....x..."} },
 { {"x.....x.","x..x....","....x...","x.x.x...","..x..x..","x.......","x...x.x.","...x...x","xxx.....","..x...x."}, 22, 24, 22, 45, 30,
   {"x...............","x.......x.......","a"}, {"x.....x...x.....","x........x..x...","x..x......x.....","x.....x.o......."} },
 { {"x..x..x.","x.xx.x..","..x..x.x","x..x.x..","x.x..x.x",".x..x.x.","x..xx.x.","x.xx.xx.","..x...x.","x.x...x."}, 28, 26, 16, 70, 35,
   {"x...............","..x...x...x...x.","x..x..x...x..x..","x..x..x..x..x.x.","x.....x..x......"}, {"..x...x...x...x.","..x..xx...x..xx.","x.x.x.x.x.x.x.x.","..xx..xx..xx..xx","x..x..x...x..x.."} },
 { {"x...x.x.","..x.x...","x..x....","x.....xx","..xxx...","....x.xx","x.x..x..","......x.","..x..x..","x.x....."}, 18, 26, 45, 25, 40,
   {"x...............","x.....x.........","x.........x.....","..x.......x....."}, {"x.....x.x.......","x......x..x.....","x...x.....x..x..","x.......x..5...."} },
 { {"x...x.x.","x..x.x..","x.x.x...","x.....x.","..x.x.x.","x...x...","x..xx...","....x.x.","x.x...x."}, 26, 26, 22, 35, 40,
   {"x...............","x.......x.......","a","x...x...x...x...","x.....x.....x..."}, {"x.......x.......","x.....x.x.....x.","x.x.x.x.x.x.x.x.","x.......x...5..."} } };

// Motivo: qué hace la melodía. Cambia células, saltos, silencios y forma. Añadir solo al final: los proyectos guardan el índice.
enum { okSquare = 1, okCrowded = 2, okEmpty = 4, okSamey = 8, okStuck = 16, okBreath = 32, okRuns = 64, okWide = 128, okLoose = 256, okSync = 512 }; // rasgos buscados, no defectos
struct Motif { const char *name, *hint; std::vector<const char*> cells; int repeat, leap, ostinato, form; float gate; int allow; }; // -1 = lo del género
static const std::vector<Motif> MOTIFS = {
 { "Automático", "El que mejor le va al género", {}, -1,-1,-1,-1, 0, 0 },
 { "Pregunta y respuesta", "Una frase pregunta y la otra contesta", {}, 22,20,0,6, 0, okLoose },
 { "Hipnótico", "Pocas notas en bucle, para que se pegue", {"x..x..x.","x.x...x.","..x..x..","x..x....","x.....x."}, 40,18,100,2, 0.8f, okSamey|okEmpty|okStuck },
 { "Rápido", "Muchas notas cortas, energía alta", {"x.xxx.xx","xx.xx.x.","x.xx.xxx","xxx.x.x.",".xx.xxx.","xxx..xx."}, 26,14,-1,-1, 0.25f, okCrowded|okBreath },
 { "Lento", "Notas largas con mucho aire", {"x.......","x.....x.","....x...","x...x...","..x....."}, 12,30,-1,-1, 4.0f, okEmpty|okSquare|okLoose },
 { "Caminante", "Paso constante, nota a nota, siempre avanza", {"x.x.x.x.","x.x.x...","x.x.xx..","x...x.x."}, 6,14,-1,-1, 0.45f, okSquare|okSamey|okBreath|okRuns },
 { "Flotante", "Entra fuera del pulso y se queda colgada", {"...x....","..x...x.",".x....x.","...x..x.","......x."}, 14,30,-1,-1, 3.0f, okEmpty|okBreath|okLoose|okSync },
 { "Entrecortado", "Golpes secos y silencios", {"x.x.....","x..x....","..xx....","xx......","....x.x.","x.xx...."}, 34,22,-1,-1, 0.2f, okEmpty|okLoose },
 { "Hablado", "Casi rapeada: ritmo por delante de la nota", {"x.xx.xx.","xx.x.xx.",".xx.xxx.","x.xxx.x.","xx.xx..."}, 62,6,-1,-1, 0.25f, okCrowded|okStuck|okBreath|okSync },
 { "Himno", "Notas grandes para cantar a coro", {"x..x....","x...x...","x.....x.","x..x..x."}, 14,46,0,1, 1.5f, okSquare|okEmpty|okWide },
 { "Eco", "Suelta una figura corta y la repite más bajo", {"xx.x....","x.xx....","x..xx...","xxx....."}, 18,26,-1,1, 0.25f, okSamey },
 { "Tresillo", "El 3-3-2 que mueve lo urbano y el afro", {"x..x..x.","x..x..x.","x..x....","..x..x.x"}, 28,20,40,-1, 0.7f, okSamey },
 { "Saltarín", "Rebota entre notas lejanas", {"x.x..x..","x..x.x..",".x.x..x.","x.xx..x."}, 6,62,-1,-1, 0.25f, okWide },
 { "Melisma", "Ráfagas que caen en una nota larga", {"xxxx....","..xxx...","xxx.....",".xxxx..."}, 8,14,-1,-1, 1.5f, okRuns|okCrowded } };
inline int allowed (const Settings& s) { return MOTIFS[(size_t) s.motif].allow | (s.weird > 0 ? okWide | okLoose | okRuns : 0); }

// Rareza: rompe una, dos o tres reglas elegidas por la semilla. La célula principal se conserva para que siga habiendo gancho.
enum { trLoan, trOdd, trChromatic, trOctave, trShift, trHole, trRatchet, trCount };
static const char* const TRICKS[trCount] = { "un acorde prestado de otra escala", "un ritmo impar que cruza los compases", "notas fuera de la escala que resuelven",
    "saltos de octava inesperados", "el motivo entra corrido", "un silencio donde tocaba nota", "redobles sobre una misma nota" };
inline int tricksOf (const Settings& s)
{
    if (s.weird <= 0) return 0;
    Dice d (s.melSeed * 71LL + 13);
    int mask = 0;
    for (int left = s.weird == 1 ? 1 + d.below (2) : 3; left > 0;) { const int k = 1 << d.below (trCount); if ((mask & k) == 0) { mask |= k; --left; } }
    return mask;
}
struct Loan { int degree, from, to, from2, to2; }; // el acorde y la nota de la escala que cambia ese compás
static const Loan LOANS[2][3] = { { {3,9,8,-1,0}, {6,11,10,-1,0}, {5,9,8,4,3} }, { {3,8,9,-1,0}, {1,2,1,-1,0}, {4,10,11,-1,0} } };
inline const Loan* loanAt (const Settings& s, const Block& b, int bar)
{
    if (s.planCount > 0 || b.type == secOutro || (tricksOf (s) & (1 << trLoan)) == 0) return nullptr;
    Dice d (s.melSeed * 19LL + 3);
    const int which = d.below (3), where = d.chance (65) ? 3 : 1;
    return bar % 4 == where ? &LOANS[SCALES[(size_t) s.scale].minor ? 1 : 0][which] : nullptr;
}

inline int scalePitch (const std::vector<int>& st, int d) // admite grados negativos
{
    const int n = (int) st.size(), oct = d >= 0 ? d / n : -((n - 1 - d) / n);
    return 12 * oct + st[(size_t) (d - oct * n)];
}
inline int degreeIn (const Settings& s, const Block& b, int bar) // acorde (grado) de un compás de la sección
{
    static const int PRE[4][4] = { {3,4,3,4}, {5,5,6,6}, {3,3,4,4}, {5,6,3,4} }, BRIDGE[4][4] = { {5,3,5,4}, {3,3,5,5}, {2,6,5,4}, {5,4,3,4} };
    if (const auto* loan = loanAt (s, b, bar)) return loan->degree;
    const int alt = Dice (s.prog * 131 + s.genre * 7 + b.take).below (4);
    int d;
    if (b.type == secPre) d = PRE[alt][bar % 4];
    else if (b.type == secBridge) d = BRIDGE[alt][bar % 4];
    else if (b.type == secOutro && bar >= b.bars - 1) return 0;
    else if (s.planCount > 0) return s.plan[(size_t) (bar % s.planCount)];
    else
    {
        const int i = (bar % 4) % (s.chords == 0 ? 4 : s.chords);
        if (s.prog == 0) return s.style > 0 ? STYLES[s.style - 1].prog[i] : GENRES[(size_t) s.genre].prog[i];
        d = progression (s)[i];
    }
    return diminished (s, d) ? (d + 5) % 7 : d; // el disminuido suelto suena a error
}
inline int plannedDegree (const Settings& s, int bar)
{
    Block b;
    return blockAt (s, bar, b) ? degreeIn (s, b, bar - b.start) : 0;
}

class SectionWriter
{
public:
    SectionWriter (const Settings& settings, const Block& block, Idea& idea)
        : s (settings), b (block), out (idea), st (s.style > 0 ? &STYLES[s.style - 1] : nullptr), g (GENRES[(size_t) s.genre]), m (MOODS[(size_t) s.mood]),
          mel (SCALES[(size_t) s.scale].steps), har (chordScale (s)), voice (VOICES[familyOf (s.genre)]), motive (MOTIFS[(size_t) s.motif]), tricks (tricksOf (s)),
          size ((int) mel.size()), steps (SIGS[s.sig].num * 16 / SIGS[s.sig].den), barLen (steps * 0.25),
          hook (b.type == secLoop || b.type == secChorus || b.type == secDrop || b.type == secIntro || b.type == secOutro),
          human (s.melSeed * 17LL + b.type), change (s.melSeed * 1009LL + b.type * 97 + b.occurrence * 13 + b.take * 7 + 5) {}

    void write()
    {
        if (! motive.cells.empty()) voice.cells = motive.cells;
        if (motive.repeat >= 0) voice.repeat = motive.repeat;
        if (motive.ostinato >= 0) voice.ostinato = motive.ostinato;
        // En los éxitos el verso va más hablado y el coro da saltos algo mayores
        if (b.type == secVerse) voice.repeat = juce::jmin (65, voice.repeat + 12);
        writeChords();
        if (SECTIONS[b.type].bass) writeBass();
        const size_t from = out.notes.size();
        if (SECTIONS[b.type].lead) { writeLead(); if (tricks != 0) bend (from); }
        for (size_t i = from; i + 1 < out.notes.size(); ++i) // una sola voz: nada se pisa
            out.notes[i].length = juce::jlimit (0.05, juce::jmax (0.05, out.notes[i + 1].start - out.notes[i].start), out.notes[i].length);
        const bool wants = b.type == secLoop ? (st == nullptr || st->counter) : b.type == secChorus ? b.occurrence > 0 || b.total == 1 : b.type == secIntro || b.type == secBridge;
        if (wants) writeAnswer (from);
    }

private:
    int chordOf (int bar) // prepara las escalas del compás: un acorde prestado cambia una nota
    {
        mel = SCALES[(size_t) s.scale].steps; har = chordScale (s);
        if (const auto* l = loanAt (s, b, bar))
            for (auto* v : { &mel, &har })
                for (auto& x : *v) x = x == l->from ? l->to : x == l->from2 ? l->to2 : x;
        return degreeIn (s, b, bar);
    }
    int rootOf (int bar) { const int d = chordOf (bar); return (s.key + scalePitch (har, d)) % 12; }
    void bend (size_t from) // rarezas que se aplican sobre la melodía ya escrita
    {
        Dice d (s.melSeed * 43LL + (hook ? 0 : b.type) + 7);
        std::vector<Note> m (out.notes.begin() + (std::ptrdiff_t) from, out.notes.end()), extra;
        for (size_t i = 0; i < m.size(); ++i)
        {
            auto& n = m[i];
            const bool weak = std::fmod (n.start + 0.02, 1.0) > 0.1;
            if ((tricks & (1 << trChromatic)) != 0 && weak && n.length < 0.45 && i + 1 < m.size() && std::abs (m[i + 1].pitch - n.pitch) <= 4 && d.chance (45))
                n.pitch = m[i + 1].pitch + (n.pitch > m[i + 1].pitch ? 1 : -1); // medio tono que resuelve en la siguiente
            else if ((tricks & (1 << trOctave)) != 0 && weak && d.chance (30)) n.pitch += n.pitch > 72 ? -12 : 12;
            if ((tricks & (1 << trRatchet)) != 0 && n.length > 0.4 && d.chance (s.weird == 1 ? 14 : 24))
            {
                const int parts = d.chance (50) ? 3 : 4; const double each = 0.5 / parts;
                n.length = each * 0.9;
                for (int k = 1; k < parts; ++k) { auto e = n; e.start += k * each; e.velocity = juce::jlimit (1, 127, n.velocity - 24 + k * 8); extra.push_back (e); }
            }
        }
        out.notes.resize (from);
        m.insert (m.end(), extra.begin(), extra.end());
        std::stable_sort (m.begin(), m.end(), [] (const Note& a, const Note& c) { return a.start < c.start; });
        out.notes.insert (out.notes.end(), m.begin(), m.end());
    }
    void add (int ch, int pitch, int vel, double at, double len)
    {
        out.notes.push_back ({ ch, juce::jlimit (24, 108, pitch), juce::jlimit (1, 127, vel + human.below (9) - 4), b.start * barLen + at, len });
    }
    juce::String fitBar (const char* p) const // adapta un patrón de 16 a otros compases
    {
        juce::String t (p);
        while (t.length() < steps) t += p;
        return t.substring (0, steps);
    }

    //============================== acordes
    int colour() const // 0 tríada, 1 7ma, 2 abierto, 3 9na
    {
        if (s.voicing == 4) return 0;
        if (s.voicing > 0) return s.voicing;
        if (st != nullptr && st->voicing > 0) return st->voicing;
        Dice d (s.prog * 31 + s.genre * 3 + s.mood);
        static const int ODDS[5][4] = { {35,25,10,30}, {60,20,10,10}, {45,10,20,25}, {5,45,5,45}, {50,10,20,20} };
        int r = d.below (100);
        for (int k = 0; k < 4; ++k) { r -= ODDS[familyOf (s.genre)][k]; if (r < 0) return k; }
        return 0;
    }
    void writeChords()
    {
        const int col = colour();
        Dice d (s.prog * 271 + s.genre * 11 + (b.type == secVerse ? 1 : b.type == secPre ? 2 : 0));
        juce::String comp = voice.comps[(size_t) d.below ((int) voice.comps.size())];
        if (st != nullptr && d.chance (60)) comp = st->comp == 1 ? "..x...x...x...x." : st->comp == 2 ? "a" : st->comp == 3 ? "x..x..x...x....." : "x...............";
        if (b.type == secIntro || b.type == secBridge || b.type == secOutro) comp = "x...............";
        if (comp != "a") comp = fitBar (comp.toRawUTF8());
        std::vector<int> prev;
        for (int bar = 0; bar < b.bars; ++bar)
        {
            const int deg = chordOf (bar);
            std::vector<int> pcs;
            const int root = scalePitch (har, deg);
            for (int k = 0; k < (col == 1 || (col == 3 && familyOf (s.genre) == famSoul) ? 4 : 3); ++k) pcs.push_back (((s.key + scalePitch (har, deg + 2 * k)) % 12 + 12) % 12);
            std::vector<int> best; // la inversión que menos se mueve respecto al acorde anterior
            double cost = 1e9;
            for (size_t inv = 0; inv < pcs.size(); ++inv)
                for (int base : { 36, 48 })
                {
                    std::vector<int> v; int last = base + 5;
                    for (size_t k = 0; k < pcs.size(); ++k)
                    {
                        int p = pcs[(inv + k) % pcs.size()];
                        while (p <= last) p += 12;
                        v.push_back (p); last = p;
                    }
                    double c = 0, mean = 0;
                    for (size_t k = 0; k < v.size(); ++k) { mean += v[k] / (double) v.size(); if (k < prev.size()) c += std::abs (v[k] - prev[k]); }
                    c += std::abs (mean - 58.0) * 1.2;
                    if (c < cost) { cost = c; best = v; }
                }
            prev = best;
            if (col == 2) { best[1] += 12; std::sort (best.begin(), best.end()); }
            const int ninth = scalePitch (har, deg + 8) - root;
            if (col == 3 && ninth == 14) { int p = (s.key + root + 14) % 12; while (p <= best.back() - 1) p += 12; if (p - best.back() < 2) p += 12; best.push_back (p); }
            tops.push_back (best);

            const double at = bar * barLen;
            if (comp == "a")
            {
                const int order = d.below (3), n = (int) best.size();
                for (int i = 0; i * 2 < steps; ++i)
                {
                    const int k = order == 0 ? i % n : order == 1 ? (i % (2 * n - 2) < n ? i % (2 * n - 2) : 2 * n - 2 - i % (2 * n - 2)) : (i * 2) % (n + (n % 2 == 0 ? 1 : 0)) % n;
                    add (2, best[(size_t) k], i % 4 == 0 ? 72 : 60, at + i * 0.5, 0.48);
                }
                continue;
            }
            for (int i = 0; i < steps; ++i)
            {
                if (comp[i] != 'x') continue;
                int n = 1;
                while (i + n < steps && comp[i + n] != 'x') ++n;
                const bool shortHit = comp[0] != 'x'; // golpes a contratiempo: cortos
                for (int p : best) add (2, p, i == 0 ? 68 : 62, at + i * 0.25, shortHit ? 0.4 : n * 0.25 * 0.97);
            }
        }
    }

    //============================== bajo
    void writeBass()
    {
        static const char* const FIXED[] = { "", "x-------x---x---", "x.o.x.o.x.o.x.o.", "x..x..x.x..x..x.", "..x...x...x...x.", "x...5...o...5..." };
        Dice d (s.bassSeed * 7919LL + s.genre * 3 + b.type);
        const char* chosen = s.bassType > 0 ? FIXED[s.bassType] : st != nullptr ? st->bass : g.bass;
        if (s.bassType == 0 && s.bassSeed != 0) { const int k = d.below ((int) voice.basses.size() + 1); if (k > 0) chosen = voice.basses[(size_t) k - 1]; }
        const juce::String bp = fitBar (chosen);
        const bool octaves = s.bassSeed != 0 && d.chance (45), approach = d.chance (60);
        for (int bar = 0; bar < b.bars; ++bar)
        {
            const int root = rootOf (bar), next = rootOf ((bar + 1) % b.bars);
            const bool drop = (b.type == secPre && bar == b.bars - 1) || (b.type == secOutro && bar >= b.bars / 2); // hueco antes del coro
            for (int i = 0; i < steps; ++i)
            {
                const auto c = bp[i];
                if (c != 'x' && c != 'o' && c != '5') continue;
                if (drop && i > 0) break;
                int n = 1;
                while (i + n < steps && bp[i + n] != 'x' && bp[i + n] != 'o' && bp[i + n] != '5' && n < 8) ++n;
                int p = 36 + root + (c == 'o' ? 12 : c == '5' ? 7 : 0);
                if (octaves && bar % 2 == 1 && i >= steps * 5 / 8 && c == 'x' && d.chance (45)) p += 12;
                else if (approach && bar % 4 == 3 && i + n >= steps && i > steps / 2 && next != root) p = 36 + next + (d.chance (50) ? -1 : -2);
                add (3, p, i == 0 ? 108 : i % 4 == 0 ? 100 : 92, bar * barLen + i * 0.25, n * 0.25 * 0.92);
            }
        }
    }

    //============================== melodía
    using Rhythm = std::vector<bool>;
    static int hits (const Rhythm& r) { return (int) std::count (r.begin(), r.end(), true); }
    Rhythm parse (const char* p) const { const auto t = fitBar (p); Rhythm r; for (int i = 0; i < steps; ++i) r.push_back (t[i] == 'x'); return r; }
    Rhythm freshBar (Dice& d) const
    {
        for (;;)
        {
            Rhythm r;
            while ((int) r.size() < steps) for (const char* c = voice.cells[(size_t) d.below ((int) voice.cells.size())]; *c != 0 && (int) r.size() < steps; ++c) r.push_back (*c == 'x');
            const int n = hits (r);
            if (n < (motive.allow & okEmpty ? 2 : 3) || n > steps * (motive.allow & okCrowded ? 13 : 10) / 16) continue;
            int off = 0; for (int i = 0; i < steps; ++i) if (r[(size_t) i] && i % 4 != 0) ++off;
            if (off > 0 || (motive.allow & okSquare) != 0) return r;
        }
    }
    void mutate (Rhythm& r, Dice& d, int times) const // mueve, quita o añade ataques sin perder la forma
    {
        for (int t = 0; t < times; ++t)
        {
            const int i = 1 + d.below (steps - 1);
            if (r[(size_t) i])
            {
                const int to = juce::jlimit (0, steps - 1, i + (d.chance (60) ? -1 : 1));
                if (d.chance (55) && ! r[(size_t) to]) { r[(size_t) i] = false; r[(size_t) to] = true; }
                else if (hits (r) > 3) r[(size_t) i] = false;
            }
            else if (! r[(size_t) i - 1] || d.chance (25)) r[(size_t) i] = true;
        }
    }
    void thin (Rhythm& r, Dice& d, int density) const
    {
        for (int i = 1; i < steps; ++i)
        {
            if (density < 0 && r[(size_t) i] && hits (r) > 3 && d.chance (22 * -density)) r[(size_t) i] = false;
            if (density > 0 && ! r[(size_t) i] && i % 2 == 0 && d.chance (22 * density)) r[(size_t) i] = true;
        }
    }
    std::vector<int> motif (Dice& d) const // movimientos por grados, relativos a la nota anterior
    {
        std::vector<int> mv { 0 };
        const int leap = juce::jlimit (0, 80, (motive.leap >= 0 ? motive.leap : (voice.leap + (st ? st->leap : m.leap)) / 2) + (b.type == secVerse ? -8 : b.type == secChorus ? 5 : 0));
        int run = 0, last = 0;
        for (int i = 1; i < 20; ++i)
        {
            int x;
            if (std::abs (last) >= 3) x = (last > 0 ? -1 : 1) * (d.chance (75) ? 1 : 2); // un salto se compensa
            else if (d.chance (voice.repeat)) x = 0;
            else if (d.chance (leap)) x = (d.chance (50) ? 1 : -1) * (2 + d.below (3));
            else x = d.chance (60) && last != 0 ? (last > 0 ? 1 : -1) : d.chance (50) ? 1 : -1;
            run = x != 0 && std::abs (x) == 1 && x == last ? run + 1 : 0;
            if (run >= ((motive.allow & okRuns) != 0 ? 5 : 2)) { x = d.chance (50) ? -2 * x : 0; run = 0; } // sin escaleras de ejercicio
            mv.push_back (x); last = x;
        }
        return mv;
    }
    bool chordTone (int deg, int pc) const
    {
        for (int k = 0; k < 3; ++k) if ((scalePitch (har, deg + 2 * k) % 12 + 12) % 12 == pc) return true;
        return false;
    }
    bool clash (int deg, int pc) const // medio tono por encima de una nota del acorde
    {
        for (int k = 0; k < 3; ++k) if (((scalePitch (har, deg + 2 * k) + 1) % 12 + 12) % 12 == pc) return true;
        return false;
    }
    int pcOf (int d) const { return (scalePitch (mel, d) % 12 + 12) % 12; }
    int snap (int d, int deg, int lean = 1) const
    {
        for (int off : { 0, lean, -lean, 2 * lean, -2 * lean, 3 * lean, -3 * lean }) if (chordTone (deg, pcOf (d + off))) return d + off;
        return d;
    }

    void writeLead()
    {
        // El material del gancho sale solo de la semilla: el coro repite la idea del loop
        Dice d (s.melSeed * 31LL + (hook ? 0 : b.type) + (hook ? 0 : b.take * 101));
        const int density = s.pattern > 0 ? 0 : s.energy + (b.type == secVerse && s.motif == 0 ? 1 : b.type == secPre ? 1 : b.type == secBridge ? -1 : 0);

        Rhythm cell[3]; // A, B y C
        std::vector<int> moves[3];
        for (int k = 0; k < 3; ++k)
        {
            if (st != nullptr && s.motif == 0 && k < 2 && d.chance (45)) { cell[k] = parse (k == 0 ? st->q : st->a); mutate (cell[k], d, 1 + d.below (3)); }
            else cell[k] = freshBar (d);
            moves[k] = motif (d);
        }
        if (s.melType >= 5)
        {
            static const std::vector<const char*> SHAPES[3] = {
                { "..x..x..x..x..x.","x..x..x..x..x...",".x..x.x..x..x...","..x.x..x..x.x.x.","...x..x...x..x.." },
                { "x.......x.......","x.....x...x.....","x...........x...","x.........x.....","..x.......x....." },
                { "x.x.x.x.x.x.x.x.","x.xxx.x.x.xxx.x.","xxxxxxxxxxxxxxxx","x..x..x..x..x.x.","xx.xxx.xxx.xxx.x" } };
            const auto& l = SHAPES[s.melType - 5];
            for (auto& c : cell) c = parse (l[(size_t) d.below ((int) l.size())]);
        }
        if (s.pattern > 0) { cell[0] = parse (PATTERNS[s.pattern - 1].q); cell[1] = parse (PATTERNS[s.pattern - 1].a); cell[2] = cell[0]; }
        else for (auto& c : cell) thin (c, d, density);

        if (s.motif == 10) for (auto& c : cell) for (int i = steps / 2; i < steps; ++i) c[(size_t) i] = c[(size_t) (i - steps / 2)]; // el eco repite la figura
        const bool freeRhythm = s.pattern == 0 && s.melType < 5;
        if (freeRhythm && (tricks & (1 << trOdd)) != 0) // grupos de 3, 5 o 7 semicorcheas
        {
            const int group = 3 + 2 * d.below (3);
            for (int i = 0; i < steps; ++i) cell[0][(size_t) i] = i % group == 0 || (group > 3 && i % group == 3);
        }
        static const int FORM[7][4] = { {0,1,0,2}, {0,0,1,2}, {0,0,0,2}, {0,1,0,1}, {0,1,2,1}, {0,0,1,0}, {0,1,0,1} };
        static const int LINE[6][4] = { {0,1,2,0}, {2,1,0,0}, {0,2,1,-1}, {0,0,3,1}, {1,0,2,0}, {0,-1,1,2} };
        const int drawn = d.below (6);
        const int* form = FORM[motive.form >= 0 ? motive.form : drawn];
        const int* line = LINE[d.below (6)];
        const bool ostinato = s.melType == 0 && d.chance (voice.ostinato), pick = d.chance (voice.pickup), open = b.type != secOutro && d.chance (65);
        const int articulation = d.below (3), arp = d.below (4), end = d.below (3), lead = 1 + (end + arp) % 2; // lead: notas de anacrusa
        const float gate = motive.gate > 0 ? motive.gate : st ? st->gate : 1.0f;
        const int base = 60 + s.key - (s.key > 6 ? 12 : 0) + (st ? st->octave : m.octave) + 12 * s.lift;
        const int centre = size / 2 + (b.type == secVerse ? -2 : b.type == secPre ? 0 : b.type == secBridge ? 1 : 0);
        const int low = centre - size / 2 - 1, high = centre + size / 2 + 3;

        std::vector<int> first[3]; // alturas del primer uso de cada célula, para los motivos fijos
        int pos = centre, opening = centre;
        for (int bar = 0; bar < b.bars; ++bar)
        {
            const int phrase = bar % 4, deg = chordOf (bar);
            if (b.type == secIntro && phrase % 2 == 1) continue;     // adelanta el gancho a trozos
            if (b.type == secOutro && (bar == 1 || bar > 2)) continue; // lo va soltando
            const int k = form[phrase];
            const bool cadence = phrase == 3 || bar == b.bars - 1 || (b.type == secOutro && bar == 2), later = bar >= 4 || b.occurrence > 0 || b.take > 0;
            Rhythm r = cell[k];
            if (s.pattern == 0 && s.melType < 5)
            {
                if (phrase == 2 && k == form[0] && ! ostinato) mutate (r, d, 1);
                if (later && phrase != 0 && change.chance (60)) mutate (r, change, 1);
            }
            if (freeRhythm && phrase == 2 && (tricks & (1 << trShift)) != 0) std::rotate (r.begin(), r.end() - 3, r.end());
            const bool hole = freeRhythm && phrase == 1 && (tricks & (1 << trHole)) != 0;
            std::vector<int> on;
            for (int i = 0; i < steps; ++i) if (r[(size_t) i]) on.push_back (i);
            if (hole && on.size() > 2) on.resize (2);
            bool pickup = false;
            if (cadence && s.melType != 7)
            {
                const int stop = steps * (5 + (bar % 8 == 7 ? 0 : end)) / 8; // aire al cerrar la frase
                pickup = pick && s.pattern == 0 && bar != b.bars - 1 + (b.type == secLoop || b.type == secChorus || b.type == secDrop ? 1 : 0);
                const int room = pickup ? steps - 2 * lead - 1 : steps; // sitio para la anacrusa
                while (on.size() > 2 && on.back() >= juce::jmin (stop, room)) on.pop_back();
                pickup = pickup && on.back() < room;
            }

            const bool reuse = ostinato && ! first[k].empty() && phrase != 3;
            std::vector<int> used;
            pos = snap (juce::jlimit (low, high, centre + line[phrase] + (b.type == secPre ? bar : 0)), deg, d.chance (50) ? 1 : -1);
            for (size_t h = 0; h < on.size(); ++h)
            {
                const int i = on[h];
                const bool last = h + 1 == on.size();
                if (reuse && h < first[k].size()) pos = first[k][h];
                else if (h > 0)
                {
                    int mv = moves[k][h % moves[k].size()];
                    if (phrase >= 2 && h + 2 >= on.size() && ! reuse) mv = mv == 0 ? 1 : -mv;
                    if ((b.occurrence > 0 || b.take > 0) && phrase % 2 == 1 && h + 3 >= on.size()) mv += change.chance (50) ? 2 : -2; // al volver, la sección cierra de otra forma
                    const int up = s.melType == 1 || (s.melType == 3 && phrase < 2) || (s.melType == 4 && bar % 2 == 0) ? 1
                                 : s.melType == 2 || (s.melType == 3) || (s.melType == 4) ? -1 : 0;
                    if (up != 0 && mv * up < 0 && h % 4 != 3) mv = -mv;
                    pos += mv;
                }
                while (pos > high) pos -= 3;
                while (pos < low) pos += 3;

                double next = (last ? steps : on[h + 1]) * 0.25 - i * 0.25;
                double len = last && cadence ? juce::jmin (next, 1.25 + 0.5 * end) : juce::jmin (next, (double) gate);
                if (! last && articulation == 1 && h % 2 == 1) len = juce::jmin (len, 0.25);
                if (! last && articulation == 2 && next <= 0.5) len = juce::jmin (len, 0.2);
                if (s.melType == 6 || (s.motif == 4 && next <= 6)) len = next;
                if (hole && last) len = juce::jmin (next, 1.0);

                const int pc = pcOf (pos);
                const bool strong = i % 4 == 0 || len >= 0.7 || last;
                if (! chordTone (deg, pc) && (clash (deg, pc) ? (strong || len > 0.3) : strong && ! (d.chance (voice.tension) && ! last))) pos = snap (pos, deg, moves[k][h % 20] < 0 ? -1 : 1);
                if (last && bar == b.bars - 1 && ! open) // cierre en tónica si el acorde lo permite
                    for (int off : { 0, 1, -1, 2, -2, 3, -3 }) if (((pos + off) % size + size) % size == 0 && ! clash (deg, 0)) { pos += off; break; }
                if (bar == 0 && h == 0) opening = pos;
                used.push_back (pos);

                int pitch = scalePitch (mel, pos);
                if (s.melType == 7)
                {
                    const int n = (int) h, turn = arp == 0 ? n % 6 : arp == 1 ? 5 - n % 6 : arp == 2 ? (n % 8 < 5 ? n % 8 : 8 - n % 8) : (n * 2) % 5;
                    pitch = scalePitch (har, deg + 2 * (turn % 3)) + 12 * (turn / 3); if (pitch > 19) pitch -= 12;
                    len = juce::jmin (next, 0.5);
                }
                const int accent = (s.motif == 10 && i >= steps / 2 ? -22 : 0) + (i % 4 == 0 ? 100 : i % 2 == 0 ? 88 : 82);
                add (1, base + pitch, accent + (b.type == secIntro || b.type == secOutro ? -18 : b.type == secVerse ? -6 : 0) + (h == 0 ? 6 : 0),
                     bar * barLen + i * 0.25 + (g.swing && i % 4 == 2 ? 0.08 : 0.0), juce::jmax (0.12, len * 0.94));
            }
            if (first[k].empty()) first[k] = used;
            if (pickup) // anacrusa hacia el principio de la frase
            {
                const int n = lead, side = arp % 2 == 0 ? -1 : 1;
                for (int q = n; q >= 1; --q) add (1, base + scalePitch (mel, opening + side * q), 78, bar * barLen + (steps - q * 2) * 0.25, 0.42);
            }
        }
    }

    // Contramelodía: contesta en los silencios de la melodía con notas del acorde
    void writeAnswer (size_t from)
    {
        Dice d (s.melSeed * 53LL + b.type + b.occurrence);
        const int shape = d.below (4);
        for (int bar = 0; bar < b.bars; ++bar)
        {
            const double start = (b.start + bar) * barLen;
            std::vector<bool> busy ((size_t) steps, false);
            for (size_t i = from; i < out.notes.size(); ++i)
            {
                const auto& n = out.notes[i];
                if (n.channel != 1) continue;
                for (int k = 0; k < steps; ++k) { const double t = start + k * 0.25; if (n.start < t + 0.24 && n.start + n.length > t + 0.01) busy[(size_t) k] = true; }
            }
            int bestAt = 0, best = 0; // el hueco más largo
            for (int k = 0, run = 0; k < steps; ++k) { run = busy[(size_t) k] ? 0 : run + 1; if (run > best) { best = run; bestAt = k - run + 1; } }
            if (best < 5) continue;
            const auto& v = tops[(size_t) bar];
            const int count = juce::jmin (3, (best - 1) / 2);
            for (int k = 0; k < count; ++k)
            {
                const int n = (int) v.size(), pickNote = shape == 0 ? n - 1 - k : shape == 1 ? k : shape == 2 ? (k == 1 ? n - 1 : n - 2) : (k * 2) % n;
                add (4, v[(size_t) juce::jlimit (0, n - 1, pickNote)] + 12, 58, bar * barLen + (bestAt + 1 + k * 2) * 0.25, k + 1 == count ? 0.8 : 0.45);
            }
        }
    }

    const Settings& s;
    const Block b;
    Idea& out;
    const Style* st;
    const Genre& g;
    const Mood& m;
    std::vector<int> mel, har; // las del compás que se escribe
    Voice voice;
    const Motif& motive;
    const int tricks;
    const int size, steps;
    const double barLen;
    const bool hook;
    Dice human, change;
    std::vector<std::vector<int>> tops;
};

inline int bpmOf (const Settings& s) { return s.style > 0 ? STYLES[(size_t) s.style - 1].bpm : GENRES[(size_t) s.genre].bpm; }
inline Idea arrange (const Settings& s)
{
    Idea idea { {}, 1, s.melType >= 1 && s.melType <= 4 ? s.melType % 4 : 0 };
    Block b;
    for (int i = 0; blockNumber (s, i, b); ++i) SectionWriter (s, b, idea).write();
    const double end = loopLength (s);
    for (auto& n : idea.notes) n.length = juce::jmin (n.length, end - n.start); // nada pasa del final del loop
    std::vector<Note*> lead; // la melodía es de una voz: cada nota acaba donde empieza la siguiente
    for (auto& n : idea.notes) if (n.channel == 1) lead.push_back (&n);
    std::sort (lead.begin(), lead.end(), [] (const Note* x, const Note* y) { return x->start < y->start; });
    for (size_t i = 1; i < lead.size(); ++i)
        if (const double gap = lead[i]->start - lead[i - 1]->start; gap > 0.02) lead[i - 1]->length = juce::jmin (lead[i - 1]->length, gap);
    return idea;
}
