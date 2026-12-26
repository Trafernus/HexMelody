// Drum Machine: patrones por género (2 compases), sonidos de escucha y aprendizaje
struct Beat { const char* row[6]; }; // bombo, caja, clap, hat cerrado, hat abierto, percusión
static const char* const DRUM_NAMES[6] = { "Bombo", "Caja", "Clap", "Hat cerrado", "Hat abierto", "Percusión" };
static const int DRUM_NOTES[6] = { 36, 38, 39, 42, 46, 37 }; // mapa GM / Drum Rack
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

struct DrumState
{
    uint64_t rows[6] {};
    int genre = -1, sig = -1, steps = 16; // steps por compás; el patrón tiene 2 compases
    bool on = false;
    bool get (int r, int i) const { return ((rows[r] >> i) & 1u) != 0; }
    void load (int g, int s)
    {
        genre = g; sig = s; steps = SIGS[s].num * 16 / SIGS[s].den;
        for (int r = 0; r < 6; ++r)
        {
            const juce::String p (BEATS[BEAT_OF[g]].row[r]);
            rows[r] = 0;
            for (int i = 0; i < steps * 2; ++i)
                if (p[(i % steps) % p.length()] == 'x') rows[r] |= uint64_t (1) << i;
        }
    }
};

// Batería en la canción: cada sección deja entrar unas piezas y prepara la siguiente
inline bool drumHit (const DrumState& d, const Settings& s, int r, int step)
{
    const bool beat = d.get (r, step % (d.steps * 2));
    Block b;
    if (s.part != 1 || ! blockAt (s, step / d.steps, b)) return beat;
    const int bar = step / d.steps - b.start, i = step % d.steps, left = b.bars - 1 - bar; // compases que faltan
    const bool fill = left == 0 && i >= d.steps - 4;
    switch (b.type)
    {
        case secIntro:  return r >= 3 && beat && bar >= b.bars / 2;
        case secVerse:  return r == 1 && fill ? i % 2 == 0 : beat && (b.occurrence > 0 || r < 4);
        case secPre:    return r == 0 ? beat && bar < b.bars / 2 : r == 1 && left == 0 ? i % (i >= d.steps / 2 ? 1 : 2) == 0 : beat; // redoble
        case secBridge: return (r == 2 || r == 3 || r == 5) && beat;
        case secOutro:  return left == 0 ? r == 0 && i == 0 : beat && r != 1 && r != 2;
        default:        return (r == 4 && bar == 0 && i == 0) || (r == 1 && fill && left == 0 ? i % 2 == 0 || beat : beat);
    }
}

struct DrumTaste // votos de batería por género
{
    static juce::File file() { return Taste_dir().getChildFile ("bateria.txt"); }
    static juce::File Taste_dir() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("DJAMP/GhostMelodys"); }
    static bool vote (const DrumState& d, int v)
    {
        juce::String line;
        line << v << "," << d.genre << "," << d.sig;
        for (auto r : d.rows) line << "," << juce::String ((juce::int64) r);
        return Taste_dir().createDirectory().wasOk() && file().appendText (line + "\n");
    }
    // nueva variación: base del género, inclinada hacia lo que gusta y lejos de lo descartado
    static void vary (DrumState& d)
    {
        DrumState base; base.load (d.genre, d.sig);
        double bias[6][40] {};
        int likes = 0, dislikes = 0;
        juce::StringArray lines;
        file().readLines (lines);
        for (int pass = 0; pass < 2; ++pass)
            for (auto& l : lines)
            {
                const auto v = juce::StringArray::fromTokens (l, ",", "");
                if (v.size() != 9 || v[1].getIntValue() != d.genre || v[2].getIntValue() != d.sig) continue;
                const bool good = v[0].getIntValue() > 0;
                if (pass == 0) { (good ? likes : dislikes)++; continue; }
                for (int r = 0; r < 6; ++r)
                    for (int i = 0; i < d.steps * 2; ++i)
                        if ((((uint64_t) v[3 + r].getLargeIntValue() >> i) & 1u) != 0)
                            bias[r][i] += good ? 0.5 / likes : -0.25 / dislikes;
            }
        auto& rng = juce::Random::getSystemRandom();
        for (int r = 0; r < 6; ++r)
            for (int i = 0; i < d.steps * 2; ++i)
            {
                const bool was = base.get (r, i);
                if ((r <= 2 && was && i % 4 == 0) || (r == 1 && was)) continue; // el pulso y la caja no se tocan
                double p = was ? 0.85 : r == 0 ? 0.04 : r == 3 ? 0.12 : r == 5 ? 0.06 : 0.01;
                if (i >= d.steps * 2 - 4 && (r == 3 || r == 5)) p += 0.2; // relleno al final
                p += bias[r][i];
                const auto bit = uint64_t (1) << i;
                if (rng.nextDouble() < p) base.rows[r] |= bit; else base.rows[r] &= ~bit;
            }
        for (int r = 0; r < 6; ++r) d.rows[r] = base.rows[r];
    }
};

struct DrumSynth // sonidos sintetizados solo para escuchar el patrón
{
    double phase = 0;
    float env[6] {}, last = 0;
    int wait[6] { -1, -1, -1, -1, -1, -1 };
    juce::Random noise;
    void render (juce::AudioBuffer<float>& a, double sr)
    {
        static const float DECAY[] = { 0.18f, 0.12f, 0.09f, 0.035f, 0.2f, 0.05f };
        for (int i = 0; i < a.getNumSamples(); ++i)
        {
            for (int r = 0; r < 6; ++r) if (wait[r] >= 0 && wait[r]-- == 0) { env[r] = 1.0f; if (r == 0) phase = 0; }
            const float white = noise.nextFloat() * 2 - 1, high = white - last;
            last = white;
            phase += juce::MathConstants<double>::twoPi * (45.0 + 110.0 * env[0] * env[0] * env[0]) / sr;
            const float out = 0.45f * env[0] * (float) std::sin (phase) + 0.14f * env[1] * white + 0.11f * env[2] * white
                            + 0.05f * env[3] * high + 0.05f * env[4] * high + 0.08f * env[5] * high;
            for (int c = 0; c < a.getNumChannels(); ++c) a.addSample (c, i, out);
            for (int r = 0; r < 6; ++r) env[r] *= std::exp ((float) (-1.0 / (DECAY[r] * sr)));
        }
    }
};

// from y to en negras
inline juce::MidiMessageSequence drumTrack (const DrumState& d, const Settings& s, double from, double to)
{
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Bateria"));
    for (int i = juce::roundToInt (from * 4); i < juce::roundToInt (to * 4); ++i)
        for (int r = 0; r < 6; ++r)
            if (drumHit (d, s, r, i))
            {
                const double t = (i * 0.25 - from) * 960;
                seq.addEvent (juce::MidiMessage::noteOn (10, DRUM_NOTES[r], (juce::uint8) (i % 4 == 0 ? 112 : 88)), t);
                seq.addEvent (juce::MidiMessage::noteOff (10, DRUM_NOTES[r]), t + 220.0);
            }
    seq.addEvent (juce::MidiMessage::endOfTrack(), (to - from) * 960); // conserva los compases completos
    seq.sort(); seq.updateMatchedPairs();
    return seq;
}
inline juce::File drumMidi (const DrumState& d, const Settings& s, double bpm)
{
    auto seq = drumTrack (d, s, 0, s.part == 1 ? loopLength (s) : d.steps * 0.5);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)));
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (SIGS[d.sig].num, SIGS[d.sig].den));
    seq.sort(); seq.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ghost_drums_" + juce::String (juce::Time::getMillisecondCounter()) + ".mid");
    if (auto out = f.createOutputStream()) mf.writeTo (*out);
    return f;
}
