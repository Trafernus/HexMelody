#pragma once
#include <juce_core/juce_core.h>
#include <vector>

inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

struct Note  { int channel, pitch, velocity; double start, length; }; // en negras
struct Scale { const char* name; std::vector<int> steps; bool minor; int parentOffset; };
struct Genre { const char* name; int bpm, sig, scale, prog[4]; const char *melody, *bass, *tip; bool swing; };
struct Sig   { int num, den; };

static const char* const NOTE[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
static const Sig SIGS[] = { {4,4}, {3,4}, {6,8}, {5,4}, {7,8} };

static const std::vector<Scale> SCALES = {
    { "Mayor (Jónico)",    {0,2,4,5,7,9,11}, false, 0 },  { "Dórico",           {0,2,3,5,7,9,10}, true, 2 },
    { "Frigio",            {0,1,3,5,7,8,10}, true, 4 },   { "Lidio",            {0,2,4,6,7,9,11}, false, 5 },
    { "Mixolidio",         {0,2,4,5,7,9,10}, false, 7 },  { "Menor (Eólico)",   {0,2,3,5,7,8,10}, true, 9 },
    { "Locrio",            {0,1,3,5,6,8,10}, true, 11 },  { "Menor armónica",   {0,2,3,5,7,8,11}, true, 9 },
    { "Menor melódica",    {0,2,3,5,7,9,11}, true, 9 },   { "Frigio dominante", {0,1,4,5,7,8,10}, false, 4 },
    { "Pentatónica menor", {0,3,5,7,10},     true, 9 },   { "Pentatónica mayor",{0,2,4,7,9},      false, 0 },
    { "Blues",             {0,3,5,6,7,10},   true, 9 } };

// prog = grados (0 = I). Patrones en semicorcheas: x = ataque, - = sostiene, . = silencio
static const std::vector<Genre> GENRES = {
    { "Reggaetón",  92, 0, 5,  {0,5,2,6}, "x..x..x.x..x.x..", "x..x..x.x..x..x.", "Frase corta y repetible; deja aire para la voz.", false },
    { "Dembow",    117, 0, 5,  {0,0,5,6}, "x..xx.x.x..xx.x.", "x..x..x.x..x..x.", "Motivo de 2-3 notas, muy rítmico.", false },
    { "Perreo",     96, 0, 2,  {0,1,0,1}, "x.x..x..x.x..x..", "x--x--x.x--x--x.", "El bII frigio da tensión oscura.", false },
    { "Trap latino",140,0, 7,  {0,5,3,4}, "x---..x.x---x.x.", "x-----..x---....", "Siente en half-time; usa campanas o plucks.", false },
    { "Drill",     142, 0, 7,  {0,0,5,4}, "x--x--x-..x--x..", "x--x--x---x--x--", "Acentos en tresillo y slides en el 808.", false },
    { "Pop",       110, 0, 0,  {0,4,5,3}, "x.x.x-x.x.x-x---", "x-------x-------", "Clímax en el compás 3 o 4.", false },
    { "House",     124, 0, 1,  {0,3,0,3}, "..x...x...x..x..", "..x-..x-..x-..x-", "Stabs a contratiempo; dórico suena cálido.", false },
    { "Afrobeat",  105, 0, 4,  {0,3,4,3}, "x..x.x..x.x..x..", "x.....x.x.....x.", "Síncopa y llamada-respuesta.", false },
    { "Lo-fi",      80, 0, 1,  {1,4,0,5}, "x--.x-x-..x---..", "x-----x-x-------", "Swing y velocidades suaves.", true },
    { "R&B",        72, 0, 0,  {3,2,1,0}, "x-x.x---.xxx----", "x-----..x--x----", "Melismas: notas rápidas hacia una larga.", false },
    { "Rock",      120, 0, 4,  {0,6,3,0}, "x-x-x-x-x---x-x-", "x.x.x.x.x.x.x.x.", "Pentatónica sobre riff repetido.", false },
    { "Jazz",      120, 0, 1,  {1,4,0,0}, "x.x.x.x.x.x.x-..", "x---x---x---x---", "Aterriza en 3ras y 7mas.", true },
    { "Bossa nova",130, 0, 0,  {0,1,4,0}, "x--x--x---x--x--", "x-----x-x-----x-", "Anticipa el siguiente acorde.", false },
    { "Vals",       90, 1, 0,  {0,3,4,0}, "x---x-x-x---",     "x-----------",     "Acento en el tiempo 1.", false } };

struct Settings { int key = 9, scale = 5, genre = 0, sig = 0, bars = 4, seed = 1; };

inline double loopLength (const Settings& s) { return s.bars * SIGS[s.sig].num * 4.0 / SIGS[s.sig].den; }

// Acordes: para escalas de 5/6 notas se usa la diatónica madre
inline const std::vector<int>& chordScale (const Settings& s)
{
    const auto& sc = SCALES[(size_t) s.scale];
    return sc.steps.size() == 7 ? sc.steps : SCALES[sc.minor ? 5u : 0u].steps;
}
inline int degreePitch (const std::vector<int>& st, int degree)
{
    const int n = (int) st.size();
    return 12 * (degree / n) + st[(size_t) (degree % n)];
}
inline juce::String chordName (const Settings& s, int d)
{
    const auto& st = chordScale (s);
    const int r = degreePitch (st, d), third = degreePitch (st, d + 2) - r, fifth = degreePitch (st, d + 4) - r;
    return juce::String (NOTE[(s.key + r) % 12]) + (third == 4 ? (fifth == 8 ? "+" : "") : (fifth == 6 ? "dim" : "m"));
}

inline std::vector<Note> generate (const Settings& s)
{
    std::vector<Note> out;
    juce::Random rng (s.seed);
    const auto& g = GENRES[(size_t) s.genre];
    const auto& mel = SCALES[(size_t) s.scale].steps;
    const auto& har = chordScale (s);
    const int size = (int) mel.size(), steps = SIGS[s.sig].num * 16 / SIGS[s.sig].den;
    const juce::String mp (g.melody), bp (g.bass);
    const double barLen = steps * 0.25;
    int degree = size; // empieza en la tónica
    std::vector<int> motif;

    auto time = [&] (int bar, int i) { return bar * barLen + i * 0.25 + (g.swing && (i % 4) == 2 ? 0.08 : 0.0); };
    auto duration = [&] (const juce::String& p, int i) {
        int n = 1;
        while (i + n < steps && p[(i + n) % p.length()] == '-') ++n;
        return n * 0.25 * 0.95;
    };

    for (int bar = 0; bar < s.bars; ++bar)
    {
        const int chord = g.prog[bar % 4];
        const int root = degreePitch (har, chord);
        const int tones[3] = { root % 12, degreePitch (har, chord + 2) % 12, degreePitch (har, chord + 4) % 12 };

        for (int t = 0; t < 3; ++t)
            out.push_back ({ 2, 48 + s.key + degreePitch (har, chord + 2 * t), 70, bar * barLen, barLen * 0.98 });

        int hit = 0;
        for (int i = 0; i < steps; ++i)
        {
            if (bp[i % bp.length()] == 'x')
                out.push_back ({ 3, 36 + s.key + root % 12, 100, time (bar, i), duration (bp, i) });

            if (mp[i % mp.length()] != 'x') continue;

            const bool strong = (i % 4) == 0;
            const bool repeat = (bar % 4) == 2 && hit < (int) motif.size(); // forma A A' A B
            if (repeat) degree = motif[(size_t) hit];
            else
            {
                const int r = rng.nextInt (10);
                degree += r < 4 ? 1 : r < 8 ? -1 : r == 8 ? 2 : -2;
            }
            degree = juce::jlimit (size / 2, size * 2, degree);

            if (strong) // nota del acorde más cercana en tiempo fuerte
                for (int off : { 0, 1, -1, 2, -2, 3, -3 })
                {
                    if (degree + off < 0) continue;
                    const int pc = degreePitch (mel, degree + off) % 12;
                    if (pc == tones[0] || pc == tones[1] || pc == tones[2]) { degree += off; break; }
                }

            if (bar % 4 == 0) motif.push_back (degree);
            ++hit;
            out.push_back ({ 1, 60 + s.key + degreePitch (mel, degree), strong ? 108 : 84 + rng.nextInt (10),
                             time (bar, i), duration (mp, i) });
        }
    }
    for (auto it = out.rbegin(); it != out.rend(); ++it) // cierre en la tónica
        if (it->channel == 1) { it->pitch = 60 + s.key + (it->pitch > 66 + s.key ? 12 : 0); break; }
    return out;
}
