// Patrones, presets y memoria de gustos (se guarda en la carpeta de usuario, compartida entre proyectos)
struct Preset { const char* name; int key, scale, genre, mood, melType, chords, pattern, style, seed; };
static const Preset PRESETS[] = {
    { "Perreo nocturno",      4, 2, 2,  0, 5, 2, 1, 0, 4111 }, { "Reggaetón romántico",  9, 5, 0,  5, 0, 4, 2, 2, 7302 },
    { "Trap oscuro",          1, 7, 3,  0, 6, 2, 6, 3, 1288 }, { "Dembow pegajoso",      7, 5, 1,  3, 5, 2, 3, 0, 9051 },
    { "Verano urbano",        9, 5, 18, 4, 0, 4, 4, 4, 3377 }, { "Balada latina",        0, 0, 5,  5, 6, 4, 0, 5, 6120 },
    { "Himno de festival",    5, 0, 16, 4, 3, 4, 2, 6, 2840 }, { "Melodic house hondo",  9, 5, 17, 1, 3, 4, 7, 0, 5594 },
    { "Synthwave de autopista",6, 5, 14, 1, 4, 4, 8, 0, 8213 }, { "Tech house seco",     7, 2, 19, 3, 5, 1, 5, 10, 1776 } };

inline void usePreset (HexProcessor& proc, const Preset& p)
{
    Settings s;
    s.key = p.key; s.scale = p.scale; s.genre = p.genre; s.mood = p.mood; s.melType = p.melType;
    s.chords = p.chords; s.pattern = p.pattern; s.style = p.style; s.melSeed = p.seed; s.sig = GENRES[(size_t) p.genre].sig;
    proc.apply (s);
}

using Features = std::array<double, 6>;
inline Features features (const std::vector<Note>& notes, double beats)
{
    std::vector<Note> m;
    for (auto& n : notes) if (n.channel == 1) m.push_back (n);
    std::sort (m.begin(), m.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    Features f {};
    if (m.size() < 2) return f;
    int low = 127, high = 0;
    for (size_t i = 0; i < m.size(); ++i)
    {
        f[1] += m[i].length;
        if (i > 0) f[2] += std::abs (m[i].pitch - m[i - 1].pitch);
        if (std::fmod (m[i].start, 1.0) > 0.1) f[3] += 1;
        low = juce::jmin (low, m[i].pitch); high = juce::jmax (high, m[i].pitch);
    }
    const double n = (double) m.size();
    f[5] = juce::jmax (0.0, 1.0 - f[1] / beats); // aire
    f[0] = n * 4.0 / beats; f[1] /= n; f[2] /= n - 1; f[3] /= n; f[4] = high - low;
    return f;
}

struct Taste
{
    struct Entry { int vote; Settings s; std::vector<Note> notes; };
    std::vector<Entry> entries;

    static juce::File file()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("DJAMP/GhostMelodys/gustos.txt");
    }
    void load()
    {
        entries.clear();
        juce::StringArray lines;
        file().readLines (lines);
        for (auto& line : lines)
        {
            const auto part = juce::StringArray::fromTokens (line, "|", "");
            if (part.size() < 3) continue;
            const auto v = juce::StringArray::fromTokens (part[1], ",", "");
            Entry e;
            e.vote = part[0].getIntValue() > 0 ? 1 : -1;
            auto f = HexProcessor::fields (e.s);
            if (v.size() != (int) f.size() + 1) continue;
            for (size_t i = 0; i < f.size(); ++i) *f[i] = v[(int) i].getIntValue();
            e.s.pattern = v[(int) f.size()].getIntValue();
            HexProcessor::clamp (e.s);
            for (auto& t : juce::StringArray::fromTokens (part[2], ";", ""))
            {
                const auto x = juce::StringArray::fromTokens (t, ",", "");
                if (x.size() == 5) e.notes.push_back ({ juce::jlimit (1, 4, x[0].getIntValue()), juce::jlimit (0, 127, x[1].getIntValue()),
                                                        juce::jlimit (1, 127, x[2].getIntValue()), x[3].getDoubleValue(), x[4].getDoubleValue() });
            }
            entries.push_back (std::move (e));
        }
    }
    bool add (int vote, Settings s, const std::vector<Note>& notes) // votar de nuevo la misma idea reemplaza el voto
    {
        load();
        juce::String values, data;
        for (int* v : HexProcessor::fields (s)) values << *v << ",";
        values << s.pattern;
        for (auto& n : notes) data << n.channel << "," << n.pitch << "," << n.velocity << "," << n.start << "," << n.length << ";";
        juce::StringArray lines;
        file().readLines (lines);
        for (int i = lines.size(); --i >= 0;)
            if (lines[i].isEmpty() || lines[i].fromFirstOccurrenceOf ("|", false, false) == values + "|" + data) lines.remove (i);
        lines.add (juce::String (vote) + "|" + values + "|" + data);
        while (lines.size() > 500) lines.remove (0);
        const bool ok = file().getParentDirectory().createDirectory().wasOk() && file().replaceWithText (lines.joinIntoString ("\n"));
        load();
        return ok;
    }
    int count (int vote) const
    {
        int c = 0;
        for (auto& e : entries) c += e.vote == vote ? 1 : 0;
        return c;
    }
    // más alto = más parecido a lo que gusta y más lejos de lo rechazado
    double score (const Features& f) const
    {
        static const double SPREAD[] = { 3.0, 0.5, 1.5, 0.2, 6.0, 0.2 };
        double result = 0;
        for (int vote : { 1, -1 })
        {
            const int c = count (vote);
            if (c == 0) continue;
            Features mean {};
            for (auto& e : entries)
                if (e.vote == vote)
                {
                    const auto g = features (e.notes, loopLength (e.s));
                    for (size_t i = 0; i < 6; ++i) mean[i] += g[i] / c;
                }
            double d = 0;
            for (size_t i = 0; i < 6; ++i) d += std::pow ((f[i] - mean[i]) / SPREAD[i], 2.0);
            result += vote > 0 ? -d : 0.5 * juce::jmin (d, 6.0);
        }
        return result;
    }
    // prueba 24 melodías y devuelve una de las 3 mejores, para no repetir siempre la misma
    int bestSeed (Settings s) const
    {
        auto& r = juce::Random::getSystemRandom();
        if (entries.empty()) return r.nextInt (1000000);
        std::vector<std::pair<double, int>> tries;
        for (int i = 0; i < 24; ++i)
        {
            s.melSeed = r.nextInt (1000000);
            tries.push_back ({ score (features (arrange (s).notes, loopLength (s))), s.melSeed });
        }
        std::sort (tries.rbegin(), tries.rend());
        return tries[(size_t) r.nextInt (3)].second;
    }
    bool forMe (Settings& s) const // parte de un favorito al azar
    {
        std::vector<const Entry*> liked;
        for (auto& e : entries) if (e.vote > 0) liked.push_back (&e);
        if (liked.empty()) return false;
        s = liked[(size_t) juce::Random::getSystemRandom().nextInt ((int) liked.size())]->s;
        s.melSeed = bestSeed (s);
        return true;
    }
};
