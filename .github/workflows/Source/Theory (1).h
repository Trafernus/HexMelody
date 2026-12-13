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
    { "Vals",       90, 1, 0,  {0,3,4,0}, "x---x-x-x---",     "x-----------",     "Acento en el tiempo 1.", false },
    { "Synthwave",     100, 0, 5, {0,5,2,6}, "x--.x-x-x---..x.", "x.x.x.x.x.x.x.x.", "", false },
    { "Synth pop",     116, 0, 0, {0,4,5,3}, "x.x.x--.x.x.x---", "x.x.x.x.x.x.x.x.", "", false },
    { "EDM",           128, 0, 5, {0,5,2,6}, "x..x..x.x..x..x.", "..x...x...x...x.", "", false },
    { "Melodic house", 123, 0, 5, {0,6,5,6}, "x..x..x..x..x.x.", "..x-..x-..x-..x-", "", false },
    { "Urban pop",     100, 0, 5, {0,5,2,6}, "x.x..x-.x.x..x--", "x-....x-x-....x-", "", false },
    { "Tech house",    127, 0, 1, {0,0,0,3}, "..x..x....x..x..", "..x..x.x..x..x.x", "", false },
    { "Bass / Dubstep",140, 0, 2, {0,0,1,0}, "x..x..x.x---..x.", "x-----..x-x-....", "", false } };

struct Mood { const char* name; int scale, prog[3][4], density, leap, octave, vel; };
static const std::vector<Mood> MOODS = { // densidad -1/0/1, salto %, octava
    { "Oscuro",      2, {{0,1,0,1},{0,5,1,0},{0,3,1,0}}, -1, 15, -12, 96 },
    { "Melancólico", 5, {{0,5,2,6},{0,3,5,4},{5,6,0,0}}, -1, 25,   0, 88 },
    { "Sensual",     1, {{0,3,0,3},{1,4,0,0},{3,2,1,0}},  0, 20,   0, 84 },
    { "Energético",  7, {{0,0,5,4},{0,5,3,4},{0,3,4,0}},  1, 30,   0, 108 },
    { "Eufórico",    0, {{0,4,5,3},{3,4,5,0},{0,3,4,3}},  1, 40,  12, 106 },
    { "Romántico",   0, {{0,5,3,4},{3,4,2,5},{1,4,0,5}},  0, 30,   0, 90 },
    { "Misterioso",  9, {{0,1,0,6},{0,1,6,0},{0,3,1,0}}, -1, 35,   0, 86 },
    { "Chill",       3, {{0,1,0,1},{3,2,1,0},{0,5,1,4}},  0, 15,   0, 76 } };

struct Settings { int key = 9, scale = 5, genre = 0, sig = 0, bars = 4, mood = 1, prog = 0, melSeed = 1, bassSeed = 0,
    melType = 0, chords = 0, voicing = 0, bassType = 0, energy = 0, lift = 0; };
inline const int* progression (const Settings& s)
{
    static const int POOL[2][3][4] = { { {0,4,5,3}, {0,5,3,4}, {0,3,4,3} }, { {0,5,2,6}, {0,3,5,4}, {0,6,5,6} } };
    const auto& g = GENRES[(size_t) s.genre];
    const auto& m = MOODS[(size_t) s.mood];
    if (s.prog == 0) return g.prog;
    const bool minor = SCALES[(size_t) g.scale].minor; // el ánimo solo manda si es compatible con el género
    return SCALES[(size_t) m.scale].minor == minor ? m.prog[s.prog - 1] : POOL[minor ? 1 : 0][s.prog - 1];
}
inline int chordAt (const Settings& s, int bar) { return progression (s)[(bar % 4) % (s.chords == 0 ? 4 : s.chords)]; }
static const char* const FORMS[5]    = { "AABA", "ABAB", "AAAB", "AABC", "ABAC" };
static const char* const CONTOURS[4] = { "arco", "descendente", "ascendente", "ola" };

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

// quita o agrega ataques sin tocar el primero
inline juce::String mutate (juce::String p, juce::Random& r, int density)
{
    juce::String out;
    for (int i = 0; i < p.length(); ++i)
    {
        auto c = p[i];
        const int roll = r.nextInt (100);
        if (i > 0 && c == 'x' && (i % 4) != 0 && roll < (density < 0 ? 45 : 15)) c = '.';
        else if (c == '.' && (i % 2) == 0 && roll < (density > 0 ? 45 : 10)) c = 'x';
        out += juce::String::charToString (c);
    }
    return out;
}

struct Idea { std::vector<Note> notes; int form, contour; };

inline Idea generate (const Settings& s)
{
    juce::Random rng (s.melSeed), low (s.bassSeed * 7919 + 77);
    const auto& g = GENRES[(size_t) s.genre];
    const auto& m = MOODS[(size_t) s.mood];
    const auto& mel = SCALES[(size_t) s.scale].steps;
    const auto& har = chordScale (s);
    const int size = (int) mel.size(), steps = SIGS[s.sig].num * 16 / SIGS[s.sig].den;
    const double barLen = steps * 0.25;
    Idea idea { {}, rng.nextInt (5), rng.nextInt (4) };
    static const int CURVE[4][4] = { {0,2,4,0}, {4,2,1,0}, {0,1,3,4}, {0,3,0,3} };

    static const char* const BASS[] = { "", "x-------x---x---", "x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "..x...x...x...x.", "x---x---x---x---" };
    static const char* const SHAPE[] = { "x..x..x...x.x...", "x-------x---x---", "x.x.x.x.x.x.x.x." };
    const juce::String base (s.bassType == 0 ? g.bass : BASS[s.bassType]);
    const juce::String bp = s.bassSeed == 0 ? base : mutate (base, low, 0);
    const int density = m.density + s.energy, octave = juce::jlimit (-12, 12, m.octave + 12 * s.lift);
    juce::String rhythm[3];
    rhythm[0] = mutate (g.melody, rng, density);
    rhythm[1] = mutate (g.melody, rng, density);
    rhythm[2] = mutate (rhythm[1], rng, density);
    std::vector<int> motif[3];
    if (s.melType >= 5) for (auto& p : rhythm) p = SHAPE[s.melType - 5];
    if (s.melType >= 1 && s.melType <= 4) { static const int C[] = { 2, 1, 0, 3 }; idea.contour = C[s.melType - 1]; }

    auto time = [&] (int bar, int i) { return bar * barLen + i * 0.25 + (g.swing && (i % 4) == 2 ? 0.08 : 0.0); };
    auto duration = [&] (const juce::String& p, int i) {
        int n = 1;
        while (i + n < steps && p[(i + n) % p.length()] == '-') ++n;
        return n * 0.25 * 0.95;
    };

    int degree = size;
    for (int bar = 0; bar < s.bars; ++bar)
    {
        const int chord = chordAt (s, bar);
        const int root = degreePitch (har, chord);
        const int tones[3] = { root % 12, degreePitch (har, chord + 2) % 12, degreePitch (har, chord + 4) % 12 };

        for (int t = 0; t < 3; ++t)
            idea.notes.push_back ({ 2, 48 + s.key + degreePitch (har, chord + 2 * t) + (s.voicing == 2 && t == 1 ? 12 : 0), 70, bar * barLen, barLen * 0.98 });
        if (s.voicing == 1)
            idea.notes.push_back ({ 2, 48 + s.key + degreePitch (har, chord + 6), 64, bar * barLen, barLen * 0.98 });

        const int letter = FORMS[idea.form][bar % 4] - 'A';
        const auto& mp = rhythm[letter];
        const bool climax = (bar % 4) == 2, ending = bar == s.bars - 1;
        const int target = size + CURVE[idea.contour][bar % 4];
        int hit = 0, low_hit = 0;

        for (int i = 0; i < steps; ++i)
        {
            if (bp[i % bp.length()] == 'x')
            {
                const bool jump = s.bassSeed != 0 && i > 0 && low.nextInt (4) == 0;
                const int walk = s.bassType == 5 ? (tones[low_hit % 3] - root % 12 + 12) % 12 : 0;
                const int oct = s.bassType == 2 && (low_hit % 2) == 1 ? 12 : 0;
                ++low_hit;
                idea.notes.push_back ({ 3, 36 + s.key + root % 12 + walk + oct + (jump ? 12 : 0), 100, time (bar, i), duration (bp, i) });
            }
            if (mp[i % mp.length()] != 'x') continue;

            const bool strong = (i % 4) == 0;
            if (s.melType == 1 || s.melType == 2)
            {
                float done = (bar * steps + i) / (float) (s.bars * steps);
                if (s.melType == 2) done = 1.0f - done;
                degree = size / 2 + juce::roundToInt (done * 1.4f * (float) size) + rng.nextInt (2);
            }
            else if (hit < (int) motif[letter].size() && ! ending)
                degree = motif[letter][(size_t) hit] + (climax ? 2 : 0);
            else
            {
                const int up = degree < target ? 65 : 35;
                const int stride = rng.nextInt (100) < m.leap ? 2 + rng.nextInt (2) : 1;
                degree += rng.nextInt (100) < up ? stride : -stride;
            }
            degree = juce::jlimit (size / 2, size * 2, degree);

            if (strong && s.melType != 7)
                for (int off : { 0, 1, -1, 2, -2, 3, -3 })
                {
                    if (degree + off < 0) continue;
                    const int pc = degreePitch (mel, degree + off) % 12;
                    if (pc == tones[0] || pc == tones[1] || pc == tones[2]) { degree += off; break; }
                }

            if (hit >= (int) motif[letter].size()) motif[letter].push_back (degree);
            ++hit;
            const int pitch = s.melType == 7 ? tones[(hit - 1) % 3] : degreePitch (mel, degree);
            idea.notes.push_back ({ 1, 60 + octave + s.key + pitch,
                                    juce::jlimit (1, 127, m.vel + (strong ? 10 : -rng.nextInt (10))), time (bar, i), duration (mp, i) });
        }
    }
    for (auto it = idea.notes.rbegin(); it != idea.notes.rend(); ++it)
        if (it->channel == 1) { it->pitch = 60 + octave + s.key + (it->pitch > 66 + octave + s.key ? 12 : 0); break; }
    return idea;
}
