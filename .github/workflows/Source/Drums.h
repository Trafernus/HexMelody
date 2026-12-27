// Drum Machine: patrones por género (2 compases), uno para versos y otro para coros, kits propios y aprendizaje
constexpr int DRUMS = 8;
struct Beat { const char* row[6]; }; // bombo, caja, clap, hat cerrado, hat abierto, percusión
static const char* const DRUM_NAMES[DRUMS] = { "Bombo", "Caja", "Clap", "Hat cerrado", "Hat abierto", "Percusión", "Shaker", "Crash" };
static const int DRUM_NOTES[DRUMS] = { 36, 38, 39, 42, 46, 37, 70, 49 }; // mapa GM / Drum Rack
static const Beat BEATS[] = {
 {{"x...x...x...x...","...x..x....x..x.","................","x.x.x.x.x.x.x.x.","................","................"}}, // 0 reggaetón
 {{"x...x...x...x...","...x..x....x..x.","....x.......x...","x.xxx.x.x.xxx.x.","..............x.","..x.......x....."}}, // 1 dembow
 {{"x...x...x...x..x","...x..x....x..x.","................","..x...x...x...x.","................",".......x......x."}}, // 2 perreo
 {{"x......x..x.....","................","........x.......","x.x.x.x.x.x.xxxx","......x.........","................"}}, // 3 trap
 {{"x.....x....x..x.","........x.......","................","x..x..x.x..x..x.","................","...x.......x...."}}, // 4 drill
 {{"x.......x.x.....","....x.......x...","................","x.x.x.x.x.x.x.x.","..............x.","................"}}, // 5 pop / rock
 {{"x...x...x...x...","................","....x.......x...","x...x...x...x...","..x...x...x...x.","................"}}, // 6 house / EDM
 {{"x...x...x...x...","................","....x.......x...","xx.xxx.xxx.xxx.x","..x...x...x...x.","...x..x..x....x."}}, // 7 tech house
 {{"x.....x...x.....","............x...","....x...........","x.xxx.x.x.xxx.x.","................","...x..x...x..x.."}}, // 8 afro
 {{"x......x.x......","....x.......x...","................","x.x.x.x.x.x.x.x.","................","................"}}, // 9 lo-fi / R&B
 {{"x.......x.......","................","................","x...x.xxx...x.xx","................","....x.......x..."}}, // 10 jazz
 {{"x..xx..xx..xx..x","................","................","x.x.x.x.x.x.x.x.","................","x..x..x...x..x.."}}, // 11 bossa
 {{"x...........",    "....x...x...",    "............",    "x.x.x.x.x.x.",    "............",    "............"}},       // 12 vals
 {{"x.........x.....","........x.......","........x.......","x.x.x.x.x.x.x.x.","..............x.","................"}}  // 13 dubstep
};
static const int BEAT_OF[] = { 0,1,2,3,4,5,6,8,9,9,5,10,11,12,5,5,6,6,0,7,13 };
static const char* const SHAKERS[] = { "x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx", "..x...x...x...x.", "................", "................", "x.x.x.x.x.x.x.x.", "..x...x...x...x.",
                                       "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "..x...x...x...x.", "................", "xxxxxxxxxxxxxxxx", "............", "................" };
#include "Kits.h"

struct DrumState
{
    uint64_t rows[2][DRUMS] {};           // [0] versos, [1] coros
    int genre = -1, sig = -1, steps = 16; // steps por compás; el patrón tiene 2 compases
    int tab = 1, kit = 0;                 // tab: el que suena en loop y se edita
    int sample[2][DRUMS] {};
    juce::String file[DRUMS];             // muestra del usuario; vacío = la del kit
    bool on = false;
    bool get (int t, int r, int i) const { return ((rows[t][r] >> i) & 1u) != 0; }
    void useKit (int k) { kit = juce::jlimit (0, KIT_COUNT - 1, k); for (int t = 0; t < 2; ++t) for (int r = 0; r < DRUMS; ++r) sample[t][r] = KITS[kit].sample[t][r]; }
    void load (int g, int s)
    {
        genre = g; sig = s; steps = SIGS[s].num * 16 / SIGS[s].den;
        useKit (KIT_OF[g]);
        for (int t = 0; t < 2; ++t)
            for (int r = 0; r < DRUMS; ++r)
            {
                const juce::String p (r < 6 ? BEATS[BEAT_OF[g]].row[r] : r == 6 ? SHAKERS[BEAT_OF[g]] : "................");
                rows[t][r] = 0;
                if (t == 0 && (r == 4 || r == 6)) continue; // el verso va más vacío; el coro suma piezas
                for (int i = 0; i < steps * 2; ++i)
                    if (p[(i % steps) % p.length()] == 'x' || (t == 1 && r == 4 && i == steps * 2 - 2)) rows[t][r] |= uint64_t (1) << i;
            }
    }
};

inline int drumPattern (const DrumState& d, const Settings& s, int step, Block& b) // qué patrón suena en este paso
{
    if (s.part != 1 || ! blockAt (s, step / d.steps, b)) { b.type = secLoop; return d.tab; }
    return b.type == secPre || b.type == secChorus || b.type == secDrop ? 1 : 0;
}
// Batería en la canción: cada sección deja entrar unas piezas y prepara la siguiente. Devuelve la intensidad (0 = no suena)
inline int drumHit (const DrumState& d, const Settings& s, int r, int step)
{
    Block b;
    const int t = drumPattern (d, s, step, b), i = step % d.steps;
    const bool beat = d.get (t, r, step % (d.steps * 2));
    const int accent = r == 0 ? (i == 0 ? 118 : 108) : r == 3 || r == 6 ? (i % 4 == 0 ? 96 : i % 2 == 0 ? 80 : 58) : r == 5 ? (i % 4 == 0 ? 90 : 76) : i % 2 == 0 ? 108 : 84;
    if (b.type == secLoop) return beat ? accent : 0;
    const int bar = step / d.steps - b.start, left = b.bars - 1 - bar; // compases que faltan
    const bool fill = left == 0 && i >= d.steps - 4;
    bool hit = beat;
    switch (b.type)
    {
        case secIntro:  hit = r >= 3 && beat && bar >= b.bars / 2; break;
        case secVerse:  hit = r == 1 && fill ? i % 2 == 0 : beat && (b.occurrence > 0 || r < 4 || bar >= b.bars / 2); break;
        case secPre:    hit = r == 0 ? beat && bar < b.bars / 2 : r == 1 && left == 0 ? i % (i >= d.steps / 2 ? 1 : 2) == 0 : beat; break; // redoble
        case secBridge: hit = (r == 2 || r == 3 || r == 5) && beat; break;
        case secOutro:  hit = left == 0 ? r == 0 && i == 0 : beat && r != 1 && r != 2; break;
        default:        hit = (r == 7 && bar == 0 && i == 0) || (r == 1 && fill ? i % 2 == 0 || beat : r == 0 && left == 0 && i >= d.steps - 2 ? false : beat);
    }
    return hit ? (r == 1 && b.type == secPre && left == 0 ? 60 + 50 * i / d.steps : accent) : 0;
}

struct DrumTaste // votos de batería por género
{
    static juce::File file() { return folder().getChildFile ("bateria.txt"); }
    static juce::File folder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("DJAMP/GhostMelodys"); }
    static bool vote (const DrumState& d, int v)
    {
        juce::String line;
        line << v << "," << d.genre << "," << d.sig;
        for (auto r : d.rows[d.tab]) line << "," << juce::String ((juce::int64) r);
        return folder().createDirectory().wasOk() && file().appendText (line + "\n");
    }
    // nueva variación: base del género, inclinada hacia lo que gusta y lejos de lo descartado
    static void vary (DrumState& d)
    {
        DrumState base; base.load (d.genre, d.sig);
        auto& row = base.rows[d.tab];
        double bias[DRUMS][40] {};
        int likes = 0, dislikes = 0;
        juce::StringArray lines;
        file().readLines (lines);
        for (int pass = 0; pass < 2; ++pass)
            for (auto& l : lines)
            {
                const auto v = juce::StringArray::fromTokens (l, ",", "");
                if (v.size() < 9 || v[1].getIntValue() != d.genre || v[2].getIntValue() != d.sig) continue; // 6 filas en votos antiguos
                const bool good = v[0].getIntValue() > 0;
                if (pass == 0) { (good ? likes : dislikes)++; continue; }
                for (int r = 0; r < juce::jmin (DRUMS, v.size() - 3); ++r)
                    for (int i = 0; i < d.steps * 2; ++i)
                        if ((((uint64_t) v[3 + r].getLargeIntValue() >> i) & 1u) != 0)
                            bias[r][i] += good ? 0.5 / likes : -0.25 / dislikes;
            }
        auto& rng = juce::Random::getSystemRandom();
        for (int r = 0; r < DRUMS - 1; ++r) // el crash lo pone la estructura
            for (int i = 0; i < d.steps * 2; ++i)
            {
                const bool was = base.get (d.tab, r, i);
                if ((r <= 2 && was && i % 4 == 0) || (r == 1 && was)) continue; // el pulso y la caja no se tocan
                double p = was ? 0.85 : r == 0 ? 0.04 : r == 3 ? 0.12 : r == 5 ? 0.06 : 0.01;
                if (i >= d.steps * 2 - 4 && (r == 3 || r == 5)) p += 0.2; // relleno al final
                p += bias[r][i];
                const auto bit = uint64_t (1) << i;
                if (rng.nextDouble() < p) row[r] |= bit; else row[r] &= ~bit;
            }
        for (int r = 0; r < DRUMS; ++r) d.rows[d.tab][r] = row[r];
    }
};

// Una pista por instrumento, cada una con su nota y su canal. from y to en negras; only = una sola pieza
inline std::vector<juce::MidiMessageSequence> drumTracks (const DrumState& d, const Settings& s, double from, double to, int only = -1)
{
    std::vector<juce::MidiMessageSequence> tracks;
    for (int r = 0; r < DRUMS; ++r)
    {
        if (only >= 0 && r != only) continue;
        juce::MidiMessageSequence seq;
        bool any = false;
        seq.addEvent (juce::MidiMessage::textMetaEvent (3, U (DRUM_NAMES[r])));
        for (int i = juce::roundToInt (from * 4); i < juce::roundToInt (to * 4); ++i)
            if (const int v = drumHit (d, s, r, i); v > 0)
            {
                const double t = (i * 0.25 - from) * 960; any = true;
                seq.addEvent (juce::MidiMessage::noteOn (5 + r, DRUM_NOTES[r], (juce::uint8) v), t);
                seq.addEvent (juce::MidiMessage::noteOff (5 + r, DRUM_NOTES[r]), t + 220.0);
            }
        if (! any && only < 0) continue;
        seq.addEvent (juce::MidiMessage::endOfTrack(), (to - from) * 960); // conserva los compases completos
        seq.sort(); seq.updateMatchedPairs(); tracks.push_back (std::move (seq));
    }
    return tracks;
}
inline juce::File drumMidi (const DrumState& d, const Settings& s, double bpm, int only = -1)
{
    juce::MidiMessageSequence head;
    head.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)));
    head.addEvent (juce::MidiMessage::timeSignatureMetaEvent (SIGS[d.sig].num, SIGS[d.sig].den));
    juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (head);
    for (auto& t : drumTracks (d, s, 0, s.part == 1 ? loopLength (s) : d.steps * 0.5, only)) mf.addTrack (t);
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ghost_drums_" + juce::String (juce::Time::getMillisecondCounter()) + "_" + juce::String (only + 1) + ".mid");
    f.deleteFile();
    if (auto out = f.createOutputStream()) mf.writeTo (*out);
    return f;
}
