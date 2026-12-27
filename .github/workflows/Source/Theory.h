#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <array>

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
    melType = 0, chords = 0, voicing = 0, bassType = 0, energy = 0, lift = 0, part = 0, style = 0, pattern = 0;
    int songCount = 10;
    std::array<uint8_t, 24> song { { 1, 2, 3, 4, 2, 5, 3, 4, 2, 6 } }; // tipo de sección + 16 * versión
    int planCount = 0;                                               // acordes propios (captura); 0 = los de prog
    std::array<int8_t, 8> plan {};
    int motif = 0, weird = 0, scene = 0; };                          // MOTIFS; 0 normal, 1 raro, 2 muy raro; 0 = escena automática
// part: 0 loop, 1 canción completa, 2 verso, 3 pre, 4 coro, 5 puente, 6 outro, 7 drop, 8 intro
// voicing: 0 automático, 1 con 7ma, 2 abiertos, 3 con 9na, 4 tríadas

enum SectionType { secLoop, secIntro, secVerse, secPre, secChorus, secBridge, secOutro, secDrop, secTypes };
struct Section { const char *name, *shortName; int bars; bool lead, bass; };
static const Section SECTIONS[secTypes] = {
 {"Loop","Loop",4,true,true}, {"Intro","Intro",4,true,false}, {"Verso","Verso",8,true,true}, {"Pre-coro","Pre",4,true,true},
 {"Coro","Coro",8,true,true}, {"Puente","Puente",4,true,false}, {"Outro","Outro",4,true,true}, {"Drop","Drop",8,true,true} };

struct Block { int index = 0, type = 0, take = 0, start = 0, bars = 4, occurrence = 0, total = 1; }; // compases
inline bool blockNumber (const Settings& s, int index, Block& b) // sin memoria dinámica: también lo usa el audio
{
    if (s.part != 1)
    {
        b = {}; b.type = s.part == 0 ? 0 : s.part == 8 ? (int) secIntro : s.part;
        b.bars = s.part == 0 ? s.bars : SECTIONS[b.type].bars;
        return index == 0;
    }
    if (index < 0 || index >= s.songCount) return false;
    b = {}; b.index = index; b.type = s.song[(size_t) index] % 16; b.take = s.song[(size_t) index] / 16; b.bars = SECTIONS[b.type].bars; b.total = 0;
    for (int i = 0; i < s.songCount; ++i)
    {
        const int t = s.song[(size_t) i] % 16;
        if (i < index) b.start += SECTIONS[t].bars;
        if (t == b.type) { if (i < index) ++b.occurrence; ++b.total; }
    }
    return true;
}
inline bool blockAt (const Settings& s, int bar, Block& b)
{
    for (int i = 0; blockNumber (s, i, b); ++i) if (bar < b.start + b.bars) return true;
    return false;
}
inline int totalBars (const Settings& s)
{
    if (s.part == 0) return s.bars;
    Block b; int n = 0;
    for (int i = 0; blockNumber (s, i, b); ++i) n += b.bars;
    return juce::jmax (1, n);
}
struct Structure { const char* name; std::vector<uint8_t> song; std::vector<int> genres; }; // géneros a los que mejor les va
static const std::vector<Structure> STRUCTURES = {
 {"Completa",               {1,2,3,4,2,5,3,4,2,6}, {5,9,10,12,13}},
 {"Éxito pop",              {1,2,3,4,2,3,4,5,4,6}, {5,10,15,18}},
 {"Urbana directa",         {1,4,2,3,4,2,4,6},     {0,1,2,7,18}},
 {"Empieza por el coro",    {4,2,3,4,2,4,5,4},     {0,2,3,4,18}},
 {"Club con dos drops",     {1,2,3,7,5,3,7,6},     {6,14,16,17,19,20}},
 {"Club con voz",           {1,2,3,4,7,2,3,4,7,6}, {6,15,16,17}},
 {"Loop que evoluciona",    {1,2,4,2,4,6},         {3,4,7,8,9,11}},
 {"Corta para redes",       {4,2,4,6},             {0,1,3,5,16}} };
inline void useStructure (Settings& s, const std::vector<uint8_t>& song)
{
    s.part = 1; s.songCount = juce::jmin ((int) song.size(), (int) s.song.size());
    std::copy_n (song.begin(), s.songCount, s.song.begin());
}

// Progresiones comunes en éxitos, por modo (grados, 0 = I)
static const int MORE[2][20][4] = {
 { {0,4,5,3},{5,3,0,4},{3,0,4,5},{0,2,3,4},{0,3,5,4},{1,4,0,5},{3,4,2,5},{0,5,1,4},{5,4,3,4},{0,3,0,4},{3,3,5,4},{0,2,5,3},
   {3,1,5,0},{3,0,1,5},{3,0,5,5},{1,1,4,0},{3,4,0,5},{3,2,5,0},{5,3,4,0},{0,1,3,0} },
 { {0,5,2,6},{0,3,5,6},{5,6,0,0},{0,2,6,3},{5,2,6,0},{0,6,5,6},{3,0,6,5},{0,0,5,6},{5,6,0,2},{0,4,5,2},{3,5,0,6},{0,2,5,4},
   {5,3,0,2},{5,3,0,6},{0,2,6,5},{0,4,6,3},{0,6,5,4},{5,5,3,0},{3,0,5,6},{5,2,3,0} } };
constexpr int PROGRESSIONS = 24; // las 8 últimas filas salen de estudiar los temas más escuchados; añadir solo al final
inline const int* progression (const Settings& s)
{
    if (s.prog >= 4) return MORE[SCALES[(size_t) s.scale].minor ? 1 : 0][juce::jmin (s.prog - 4, 19)];
    static const int POOL[2][3][4] = { { {0,4,5,3}, {0,5,3,4}, {0,3,4,3} }, { {0,5,2,6}, {0,3,5,4}, {0,6,5,6} } };
    const auto& g = GENRES[(size_t) s.genre];
    const auto& m = MOODS[(size_t) s.mood];
    if (s.prog == 0) return g.prog;
    const bool minor = SCALES[(size_t) g.scale].minor; // el ánimo solo manda si es compatible con el género
    return SCALES[(size_t) m.scale].minor == minor ? m.prog[s.prog - 1] : POOL[minor ? 1 : 0][s.prog - 1];
}
static const char* const FORMS[5]    = { "AABA", "ABAB", "AAAB", "AABC", "ABAC" };
static const char* const CONTOURS[4] = { "arco", "descendente", "ascendente", "ola" };

inline double loopLength (const Settings& s) { return totalBars (s) * SIGS[s.sig].num * 4.0 / SIGS[s.sig].den; }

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

inline bool diminished (const Settings& s, int d)
{
    const auto& st = chordScale (s);
    return degreePitch (st, d + 4) - degreePitch (st, d) == 6;
}
