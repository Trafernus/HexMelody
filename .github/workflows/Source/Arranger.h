#pragma once
#include "Theory.h"

struct Idea { std::vector<Note> notes; int form, contour; };

// q/a = ritmo de pregunta y respuesta (semicorcheas). Bajo: x raíz, o octava, 5 quinta.
// gate = duración máxima de una nota en negras (evita huecos). comp: 0 sostenido, 1 stabs, 2 arpegio, 3 rítmico
struct Style { const char* name; int genre, bpm, scale, prog[4]; const char *q, *a, *bass;
               float gate; int leap, octave, voicing, comp; bool counter; const char* artists; };
static const Style STYLES[] = {
 {"Reggaetón clásico",0,95,5,{0,0,4,4},"x..x..x.x.x...x.","x..x..x...x.x...","x..x..x.x..x..x.",0.75f,15,0,0,1,false,
  "Daddy Yankee|Don Omar|Ivy Queen|Tego Calderón|Vico C|Wisin & Yandel|Wisin|Yandel|Nicky Jam|Alexis & Fido|J Alvarez|Gotay|De La Ghetto|Jowell & Randy|Darell"},
 {"Reggaetón atmosférico",0,92,5,{5,6,0,0},"x..x..x...x..x..","..x.x..x..x.....","x..x..x.x.....5.",1.5f,20,0,1,0,true,
  "Feid|Mora|Jhayco|J Balvin|Ozuna|Sech|Lenny Tavárez|Alejo|Rauw Alejandro|Lyanno|Dei V"},
 {"Trap latino",3,140,7,{0,5,3,4},"x.....x.x..x....","x...x..x....x.x.","x.....x...o.....",2.0f,30,0,0,0,true,
  "Bad Bunny|Anuel AA|Arcángel|Eladio Carrión|Bryant Myers|Myke Towers|Pablo Chill-E|Yovngchimi|Darkiel|Brytiago|Amenazzy|Lit Killah|Ovi"},
 {"Urban pop",18,100,5,{5,2,6,0},"x.x..x.xx.x...x.","x..x.x..x.x.x...","x..x..x.x..5..x.",1.0f,20,0,1,3,true,
  "Karol G|Maluma|Blessd|Bizarrap|Tiago PZK|Natti Natasha|Kevin Roldán|Boza|Juan Duque|Pailita|Joyce Santana|Farruko|Fariana|Keityn|Shakira|Manuel Turizo|Sebastián Yatra|Camilo|Becky G|María Becerra|CNCO|Piso 21|Chyno Miranda|Gente de Zona|Aitana|Rels B"},
 {"Pop latino / balada",5,92,0,{0,4,5,3},"x...x.x.x..x....","x.x.x...x...x...","x.......x...5...",2.0f,30,0,0,2,true,
  "Prince Royce|Carlos Vives|Luis Fonsi|Alejandro Sanz|Reik|Gusttavo Lima"},
 {"Festival melódico",16,126,0,{5,3,0,4},"x..x..x.x.x.x...","x..x..x.x..x.x..","..x...x...x...x.",1.0f,35,12,0,3,false,
  "Avicii|Martin Garrix"},
 {"Big room",16,128,5,{0,5,2,6},"x..x..x...x.x.x.","x..x..x..x..x.x.","..x...x...o...o.",0.75f,35,12,0,1,false,
  "Tiësto|Dimitri Vegas & Like Mike"},
 {"Dance pop",16,124,5,{0,5,2,6},"x.x.x..x.x..x...","x.x.x..x..x.x...","..x...o...x...o.",1.0f,20,0,0,1,true,
  "David Guetta|Calvin Harris|The Chainsmokers"},
 {"French / filter house",6,120,1,{0,3,0,3},"..x.x..x..x.x...","x..x..x...x.....","x..o..x.x..o..5.",0.5f,30,0,1,1,false,
  "Daft Punk"},
 {"Tech house",19,127,2,{0,0,1,0},"..x..x....x..x..","..x..x..x.......","..x.xx...xx...x.",0.4f,10,0,0,1,true,
  "John Summit|Mochakk|Odd Mob"},
 {"Bass music",20,145,9,{0,1,0,6},"x..x..x.x.......","x.x...x..x..x...","x.....x.o...x...",0.75f,45,0,0,0,true,
  "Skrillex|Knock2|Crankdat|Ninajirachi"} };

struct Pattern { const char *name, *q, *a; };
static const Pattern PATTERNS[] = {
    {"Tresillo",     "x..x..x.x..x..x.", "x..x..x...x.x..."}, {"Dembow",       "x..x..x..x.x..x.", "...x..x....x..x."},
    {"Contratiempo", "..x...x...x...x.", "..x..x....x..x.."}, {"Corcheas",     "x.x.x.x.x.x.x...", "x.x.x.x.x...x..."},
    {"Llamada corta","x.xx.x..........", "........x.xx.x.."}, {"Trap rebote",  "x.....xx..x.....", "x..x....x.....x."},
    {"Progresivo",   "x..x..x..x..x.x.", "x..x..x.x..x...."}, {"Arpegio 16",   "xxxxxxxxxxxxxxxx", "xxx.xxx.xxx.xx.."} };

struct Section { const char* name; int bars, lift, density; bool lead, bass, counter; };
static const Section SECTIONS[] = { // 0 = loop
 {"Loop",4,0,0,true,true,true}, {"Intro",4,-1,-1,false,false,true}, {"Verso",8,0,-1,true,true,false},
 {"Pre-coro",4,2,1,true,true,false}, {"Coro",8,4,0,true,true,true}, {"Puente",4,1,-1,true,false,true} };
static const int SONG[] = { 1, 2, 3, 4, 5, 4 };

inline void arrangeSection (const Settings& s, int type, int bars, double origin, Idea& out)
{
    const auto& sec = SECTIONS[type];
    const Style* st = s.style > 0 ? &STYLES[s.style - 1] : nullptr;
    const auto& g = GENRES[(size_t) s.genre];
    const auto& m = MOODS[(size_t) s.mood];
    const auto& mel = SCALES[(size_t) s.scale].steps;
    const auto& har = chordScale (s);
    const int size = (int) mel.size(), steps = SIGS[s.sig].num * 16 / SIGS[s.sig].den;
    const double barLen = steps * 0.25;
    juce::Random rng (s.melSeed * 31 + type), low (s.bassSeed * 7919 + type), human (s.melSeed + 5);

    auto chordDeg = [&] (int bar) {
        static const int PRE[] = { 3,4,3,4 }, BRIDGE[] = { 5,3,5,4 };
        if (type == 3) return PRE[bar % 4];
        if (type == 5) return BRIDGE[bar % 4];
        if (st != nullptr && s.prog == 0) return st->prog[(bar % 4) % (s.chords == 0 ? 4 : s.chords)];
        return chordAt (s, bar);
    };
    auto add = [&] (int ch, int pitch, int vel, double at, double len) {
        out.notes.push_back ({ ch, juce::jlimit (24, 108, pitch), juce::jlimit (1, 127, vel + human.nextInt (9) - 4), origin + at, len });
    };

    // ritmo de pregunta y respuesta
    juce::String cell[2] = { st ? st->q : g.melody, st ? st->a : g.melody };
    if (st == nullptr) cell[1] = cell[1].substring (0, 8) + "..x.x...";
    if (s.melType >= 5)
    {
        static const char* const SHAPE[3][2] = { {"x..x..x...x.x...","x..x..x..x..x..."}, {"x.......x.......","x.....x...x....."}, {"x.x.x.x.x.x.x.x.","x.x.x.x.x.x.x..."} };
        cell[0] = SHAPE[s.melType - 5][0]; cell[1] = SHAPE[s.melType - 5][1];
    }
    if (s.pattern > 0) { cell[0] = PATTERNS[s.pattern - 1].q; cell[1] = PATTERNS[s.pattern - 1].a; }
    const int density = s.pattern > 0 ? 0 : sec.density + s.energy; // el patrón elegido se respeta
    for (auto& c : cell)
    {
        juce::String n;
        for (int i = 0; i < c.length(); ++i)
        {
            auto ch = c[i];
            if (density < 0 && i % 4 != 0 && ch == 'x' && rng.nextInt (100) < 30) ch = '.';
            if (density > 0 && i % 2 == 0 && ch == '.' && rng.nextInt (100) < 30) ch = 'x';
            n += juce::String::charToString (ch);
        }
        c = n;
    }

    // motivos: movimientos por grados, un solo salto por compás y regreso por paso
    std::vector<int> motif[2];
    const int leap = st ? st->leap : m.leap;
    for (auto& mv : motif)
    {
        int last = 0; bool leaped = false;
        for (int i = 0; i < 16; ++i)
        {
            int d = rng.nextBool() ? 1 : -1;
            if (std::abs (last) > 1) d = last > 0 ? -1 : 1;
            else if (! leaped && i > 0 && rng.nextInt (100) < leap) { d *= 2 + rng.nextInt (2); leaped = true; }
            else if (last != 0 && rng.nextInt (100) < 20) d = 0;
            mv.push_back (d); last = d;
        }
    }

    const float gate = (st ? st->gate : 1.0f) * (type == 4 ? 1.25f : 1.0f);
    const int base = 60 + s.key - (s.key > 6 ? 12 : 0) + (st ? st->octave : m.octave) + 12 * s.lift;
    int voicing = s.voicing == 0 && st != nullptr ? st->voicing : s.voicing;
    const int comp = st ? st->comp : 0;
    double centre = 58;

    for (int bar = 0; bar < bars; ++bar)
    {
        const double at = bar * barLen;
        const int chord = chordDeg (bar), root = degreePitch (har, chord) % 12;

        // acordes con conducción de voces: cada nota va a la octava más cercana
        std::vector<int> voices;
        double sum = 0;
        const int count = voicing == 1 ? 4 : 3;
        for (int k = 0; k < count; ++k)
        {
            int p = (s.key + degreePitch (har, chord + 2 * k)) % 12 + 48;
            while (p < centre - 6) p += 12;
            sum += p;
            voices.push_back (p + (voicing == 2 && k == 1 ? 12 : 0));
        }
        centre = (sum / count + 58.0) / 2.0;
        for (int k = 0; k < count; ++k)
        {
            if (comp == 2 && type != 1) { for (int i = k; i < steps / 2; i += count) add (2, voices[(size_t) k], 66, at + i * 0.5, 0.48); }
            else if (comp == 1 && type != 1 && type != 5) { for (int i = 2; i < steps; i += 4) add (2, voices[(size_t) k], 72, at + i * 0.25, 0.4); }
            else if (comp == 3 && type == 4) { for (int i : { 0, 3, 6, 10 }) if (i < steps) add (2, voices[(size_t) k], 70, at + i * 0.25, 0.6); }
            else add (2, voices[(size_t) k], 64, at, barLen * 0.98);
        }

        if (sec.bass && s.bassType >= 0)
        {
            static const char* const BASS[] = { "", "x-------x---x---", "x.o.x.o.x.o.x.o.", "x..x..x.x..x..x.", "..x...x...x...x.", "x...5...o...5..." };
            const juce::String bp (s.bassType > 0 ? BASS[s.bassType] : st ? st->bass : g.bass);
            const int nextRoot = degreePitch (har, chordDeg (bar + 1)) % 12;
            for (int i = 0; i < steps; ++i)
            {
                const auto c = bp[i % bp.length()];
                if (c != 'x' && c != 'o' && c != '5') continue;
                int n = 1;
                while (i + n < steps && (bp[(i + n) % bp.length()] == '-' || bp[(i + n) % bp.length()] == '.') && n < 6) ++n;
                int p = 36 + (s.key + root) % 12 + (c == 'o' ? 12 : c == '5' ? 7 : 0);
                if (s.bassSeed != 0 && i % 4 != 0 && low.nextInt (4) == 0) p += 12;
                if (i + n >= steps && i > 8 && nextRoot != root) p = 36 + (s.key + nextRoot) % 12 - 1; // nota de aproximación
                add (3, p, i == 0 ? 108 : 96, at + i * 0.25, n * 0.25 * 0.9);
            }
        }

        const int tones[3] = { root, degreePitch (har, chord + 2) % 12, degreePitch (har, chord + 4) % 12 };
        auto snap = [&] (int d) {
            for (int off : { 0, 1, -1, 2, -2, 3, -3 })
            {
                if (d + off < 0) continue;
                const int pc = degreePitch (mel, d + off) % 12;
                if (pc == tones[0] || pc == tones[1] || pc == tones[2]) return d + off;
            }
            return d;
        };

        if (sec.lead)
        {
            const bool cadence = bar % 4 == 3, answer = bar % 2 == 1, climax = bars >= 8 ? bar == 6 : bar == 2;
            const auto& c = cell[answer ? 1 : 0];
            std::vector<int> on;
            for (int i = 0; i < steps; ++i) if (c[i % c.length()] == 'x') on.push_back (i);
            if (cadence) while (on.size() > 2 && on.back() > steps - 6) on.pop_back();
            int d = snap (size / 2 + sec.lift + (climax ? 3 : 0) + (answer ? 1 : 0));
            for (size_t h = 0; h < on.size(); ++h)
            {
                const int i = on[h];
                if (h > 0)
                {
                    int mv = motif[answer ? 1 : 0][h % 16];
                    if (bar % 4 == 2 && h + 2 >= on.size()) mv = -mv; // variación del final
                    if (s.melType == 1 || (s.melType == 3 && bar % 4 < 2)) mv = std::abs (mv);
                    if (s.melType == 2 || (s.melType == 3 && bar % 4 >= 2)) mv = -std::abs (mv);
                    if (s.melType == 4) mv = bar % 2 == 0 ? std::abs (mv) : -std::abs (mv);
                    d += mv;
                }
                if (d > size + size / 2 + 3) d -= 3;
                if (d < 1) d += 3;
                const bool last = h + 1 == on.size();
                if (i % 4 == 0 || last) d = snap (d);
                if (last && bar == bars - 1) d = size;
                const double next = last ? steps * 0.25 : on[h + 1] * 0.25;
                const double len = juce::jmin (next - i * 0.25, (double) gate + (last && cadence ? 1.0 : 0.0));
                const int pitch = s.melType == 7 ? tones[h % 3] + (h % 6 > 2 ? 12 : 0) : degreePitch (mel, d);
                add (1, base + pitch, (i % 4 == 0 ? 104 : 88) + (type == 4 ? 8 : 0), at + i * 0.25 + (g.swing && i % 4 == 2 ? 0.08 : 0.0), len * 0.94);
            }
        }

        // contramelodía: responde al final de las frases; en la intro adelanta el acorde
        if (sec.counter && (type == 1 || (bar % 2 == 1 && (st == nullptr || st->counter))))
            for (int k = 0; k < 3; ++k)
                add (4, voices[(size_t) (2 - k)] + 12, 58, at + (type == 1 ? k * 1.0 : barLen - 1.5 + k * 0.5), 0.45);
    }
}

inline Idea arrange (const Settings& s)
{
    Idea idea { {}, 1, s.melType >= 1 && s.melType <= 4 ? s.melType % 4 : 0 };
    if (s.part == 1)
    {
        double at = 0;
        for (int t : SONG)
        {
            arrangeSection (s, t, SECTIONS[t].bars, at, idea);
            at += SECTIONS[t].bars * SIGS[s.sig].num * 4.0 / SIGS[s.sig].den;
        }
    }
    else arrangeSection (s, s.part == 0 ? 0 : s.part, totalBars (s), 0, idea);
    return idea;
}
