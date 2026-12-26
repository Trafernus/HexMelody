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
    const auto& old = proc.settings; // el preset cambia la idea, no la estructura elegida
    s.part = old.part; s.song = old.song; s.songCount = old.songCount;
    proc.apply (s);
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
            if (part.size() > 3) HexProcessor::readSong (e.s, part[3]);
            else HexProcessor::readSong (e.s, "1,2,3,4,5,4"); // favoritos antiguos: la única estructura que había
            entries.push_back (std::move (e));
        }
        liked = disliked = {};
        for (auto& e : entries)
        {
            const auto f = features (e.notes, loopLength (e.s), SIGS[e.s.sig].num * 4.0 / SIGS[e.s.sig].den);
            for (size_t i = 0; i < fCount; ++i) (e.vote > 0 ? liked : disliked)[i] += f[i] / count (e.vote);
        }
    }
    bool add (int vote, Settings s, const std::vector<Note>& notes) // votar de nuevo la misma idea reemplaza el voto
    {
        load();
        juce::String values, data;
        for (int* v : HexProcessor::fields (s)) values << *v << ",";
        values << s.pattern;
        for (auto& n : notes) data << n.channel << "," << n.pitch << "," << n.velocity << "," << n.start << "," << n.length << ";";
        data << "|" << HexProcessor::writeSong (s);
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
        double result = 0;
        for (int vote : { 1, -1 })
        {
            const int c = count (vote);
            if (c == 0) continue;
            double d = 0;
            const auto& mean = vote > 0 ? liked : disliked;
            for (size_t i = 0; i < fCount; ++i) d += std::pow ((f[i] - mean[i]) / SPREAD[i], 2.0) / fCount;
            result += vote > 0 ? -juce::jmin (d, 6.0) : 0.5 * juce::jmin (d, 6.0);
        }
        return result;
    }
    // Compone muchas candidatas y elige: que suene bien, que se parezca a lo que gusta y que no repita lo de hoy
    Settings next (Settings s, const Session& session, bool newChords)
    {
        auto& r = juce::Random::getSystemRandom();
        std::vector<int> progs; // acordes que no se acaban de rechazar
        if (newChords && s.planCount == 0)
        {
            std::vector<int> used { s.prog };
            for (size_t i = session.shown.size(); i-- > 0 && used.size() < 6;) if (session.shown[i].verdict < 0 && session.shown[i].genre == s.genre) used.push_back (session.shown[i].prog);
            for (int i = 0; i < PROGRESSIONS; ++i) if (std::find (used.begin(), used.end(), i) == used.end()) progs.push_back (i);
        }
        struct Try { Settings s; Session::Shown d; double q; };
        std::vector<Try> tries;
        Features usual {};
        constexpr int COUNT = 60;
        for (int i = 0; i < COUNT; ++i)
        {
            auto c = s;
            c.melSeed = r.nextInt (1000000);
            if (! progs.empty()) c.prog = progs[(size_t) r.nextInt ((int) progs.size())];
            auto test = c; if (test.part == 1) test.part = 0; // se juzga la idea, no la canción entera
            const auto notes = arrange (test).notes;
            tries.push_back ({ c, Session::describe (notes, test), quality (notes, test) });
            for (size_t k = 0; k < fCount; ++k) usual[k] += tries.back().d.f[k] / COUNT;
        }
        for (auto& t : tries) t.q = 1.5 * t.q + 0.6 * score (t.d.f) + session.fit (t.d, usual);
        return std::max_element (tries.begin(), tries.end(), [] (const Try& a, const Try& b) { return a.q < b.q; })->s;
    }
    int bestSeed (const Settings& s, const Session& session) { return next (s, session, false).melSeed; }
    bool forMe (Settings& s, const Session& session) // parte de un favorito al azar
    {
        std::vector<const Entry*> good;
        for (auto& e : entries) if (e.vote > 0) good.push_back (&e);
        if (good.empty()) return false;
        s = good[(size_t) juce::Random::getSystemRandom().nextInt ((int) good.size())]->s;
        s.melSeed = bestSeed (s, session);
        return true;
    }
    Features usualFor (Settings s) const // lo normal con estos ajustes, para comparar un rechazo
    {
        Features u {};
        if (s.part == 1) s.part = 0;
        for (int i = 0; i < 40; ++i) { s.melSeed = 7919 * i + 13; const auto f = features (arrange (s).notes, loopLength (s), SIGS[s.sig].num * 4.0 / SIGS[s.sig].den); for (size_t k = 0; k < fCount; ++k) u[k] += f[k] / 40; }
        return u;
    }
private:
    Features liked {}, disliked {}; // medias de lo votado
};
