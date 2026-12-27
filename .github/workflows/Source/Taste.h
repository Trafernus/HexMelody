// Patrones, presets y memoria de gustos (se guarda en la carpeta de usuario, compartida entre proyectos)
struct Preset { const char *name, *group; int key, scale, genre, mood, motif, weird, prog, style, scene, seed; };
static const Preset PRESETS[] = { // seguidos por grupo
 { "Perreo nocturno", "Reggaetón y perreo", 4, 2, 2, 0, 2, 0, 0, 14, 4, 37 },
 { "Reggaetón romántico", "Reggaetón y perreo", 9, 5, 0, 5, 0, 0, 0, 15, 21, 8510 },
 { "Playa de noche", "Reggaetón y perreo", 5, 5, 0, 2, 6, 0, 16, 2, 2, 12395 },
 { "Marea alta", "Reggaetón y perreo", 2, 5, 0, 7, 11, 0, 16, 13, 1, 6512 },
 { "Columna de humo", "Reggaetón y perreo", 4, 5, 0, 1, 2, 0, 17, 12, 5, 7511 },
 { "Neón y arena", "Reggaetón y perreo", 0, 5, 0, 3, 1, 0, 17, 0, 6, 12062 },
 { "Vieja escuela", "Reggaetón y perreo", 10, 5, 0, 3, 7, 0, 0, 1, 4, 2257 },
 { "Perreo sin luz", "Reggaetón y perreo", 1, 2, 2, 0, 8, 1, 20, 0, 4, 111 },
 { "Último barco", "Reggaetón y perreo", 7, 5, 0, 1, 1, 0, 22, 2, 2, 1628 },
 { "Dembow pegajoso", "Dembow y afro", 7, 5, 1, 3, 10, 0, 0, 16, 3, 2960 },
 { "Barrio encendido", "Dembow y afro", 5, 5, 1, 3, 3, 0, 20, 0, 3, 9842 },
 { "Afro de atardecer", "Dembow y afro", 6, 5, 7, 7, 11, 0, 16, 17, 2, 15244 },
 { "Tambor de selva", "Dembow y afro", 9, 5, 7, 3, 12, 0, 0, 0, 12, 11174 },
 { "Log drum party", "Dembow y afro", 0, 1, 7, 4, 1, 0, 0, 0, 13, 9213 },
 { "Isla feliz", "Dembow y afro", 7, 0, 7, 4, 5, 0, 18, 17, 3, 10545 },
 { "Verano urbano", "Urbano pop", 9, 5, 18, 4, 0, 0, 0, 4, 1, 888 },
 { "Azotea a las 2", "Urbano pop", 11, 5, 18, 2, 6, 0, 17, 4, 6, 12025 },
 { "Coro de coche", "Urbano pop", 2, 5, 18, 4, 9, 0, 16, 4, 7, 16021 },
 { "Playa y despecho", "Urbano pop", 4, 5, 18, 1, 8, 0, 22, 4, 2, 14097 },
 { "Ciudad mojada", "Urbano pop", 6, 5, 18, 1, 1, 0, 21, 0, 5, 7178 },
 { "Trap oscuro", "Trap y drill", 1, 7, 3, 0, 4, 0, 0, 3, 14, 10249 },
 { "Nube morada", "Trap y drill", 3, 5, 3, 6, 6, 0, 16, 3, 16, 4070 },
 { "Flauta de lujo", "Trap y drill", 6, 7, 3, 2, 13, 0, 20, 3, 17, 7955 },
 { "Arpa y dinero", "Trap y drill", 10, 5, 3, 2, 10, 0, 17, 3, 17, 7770 },
 { "Drill de invierno", "Trap y drill", 0, 7, 4, 0, 7, 0, 0, 23, 15, 6216 },
 { "Cuerdas al filo", "Trap y drill", 6, 5, 4, 0, 12, 0, 20, 23, 15, 37 },
 { "Trap de consola", "Trap y drill", 8, 5, 3, 3, 12, 1, 0, 0, 18, 5587 },
 { "Balada latina", "Pop", 0, 0, 5, 5, 4, 0, 0, 5, 22, 17723 },
 { "Coro eterno", "Pop", 7, 0, 5, 4, 9, 0, 18, 0, 8, 14393 },
 { "Vuelta a casa", "Pop", 9, 0, 5, 1, 1, 0, 17, 0, 19, 11137 },
 { "Camino al sol", "Pop", 2, 0, 5, 4, 5, 0, 18, 0, 23, 6068 },
 { "Baile triste", "Pop", 5, 1, 15, 1, 2, 0, 19, 0, 7, 6845 },
 { "Estribillo de cristal", "Pop", 4, 5, 15, 4, 1, 0, 18, 22, 23, 7326 },
 { "Himno de festival", "EDM y house", 5, 0, 16, 4, 9, 0, 0, 6, 8, 4514 },
 { "Manos arriba", "EDM y house", 1, 5, 16, 4, 1, 0, 18, 6, 9, 5143 },
 { "Amanecer eterno", "EDM y house", 11, 5, 16, 1, 9, 0, 18, 18, 11, 15836 },
 { "Drop en espiral", "EDM y house", 6, 5, 16, 3, 3, 0, 21, 7, 9, 8584 },
 { "Melodic house hondo", "EDM y house", 9, 5, 17, 1, 6, 0, 0, 20, 11, 11655 },
 { "Casa de cristal", "EDM y house", 7, 5, 17, 6, 2, 0, 18, 19, 24, 9139 },
 { "Tech house seco", "EDM y house", 7, 2, 19, 3, 7, 0, 0, 10, 10, 8399 },
 { "Groove de las 4", "EDM y house", 9, 1, 19, 0, 2, 0, 0, 0, 10, 10397 },
 { "Órgano de domingo", "EDM y house", 0, 1, 6, 4, 7, 0, 0, 0, 9, 16983 },
 { "House de azotea", "EDM y house", 5, 1, 6, 2, 1, 0, 0, 0, 6, 5957 },
 { "Bajo gigante", "EDM y house", 4, 2, 20, 0, 7, 0, 0, 0, 26, 4144 },
 { "Synthwave de autopista", "Retro", 6, 5, 14, 1, 5, 0, 0, 0, 7, 15910 },
 { "Neón 1986", "Retro", 9, 5, 14, 4, 1, 0, 18, 0, 23, 6290 },
 { "Persecución", "Retro", 4, 5, 14, 3, 3, 0, 19, 0, 7, 9546 },
 { "Lluvia en vinilo", "Suave y soul", 2, 1, 8, 7, 1, 0, 0, 24, 20, 13357 },
 { "Cuarto con ventana", "Suave y soul", 5, 0, 8, 5, 4, 0, 0, 0, 19, 407 },
 { "R&B a media luz", "Suave y soul", 10, 5, 9, 2, 13, 0, 16, 21, 21, 16650 },
 { "Soul bajo el agua", "Suave y soul", 1, 5, 9, 6, 6, 1, 17, 0, 24, 11803 },
 { "Bossa de ventana", "Suave y soul", 0, 0, 12, 5, 5, 0, 0, 0, 21, 9546 },
 { "Jazz de madrugada", "Suave y soul", 7, 1, 11, 6, 12, 0, 0, 0, 20, 16132 },
 { "Marciano perreando", "Raros", 4, 5, 0, 6, 2, 2, 16, 0, 25, 12136 },
 { "Juguete roto", "Raros", 9, 5, 3, 6, 12, 2, 0, 0, 18, 14134 },
 { "Reloj torcido", "Raros", 1, 5, 17, 6, 7, 2, 18, 0, 25, 12691 },
 { "Sirena de neón", "Raros", 6, 5, 18, 6, 13, 2, 17, 0, 25, 3293 },
 { "Selva eléctrica", "Raros", 11, 5, 7, 6, 10, 1, 16, 0, 12, 15022 },
 { "Robot enamorado", "Raros", 3, 5, 15, 5, 8, 2, 18, 0, 18, 17834 },
 { "Caja de música rota", "Raros", 0, 7, 3, 0, 10, 2, 20, 0, 14, 5920 },
 { "Coro invertido", "Raros", 7, 0, 5, 6, 9, 1, 22, 0, 25, 17316 },
 { "Fábrica bailable", "Raros", 5, 2, 19, 0, 3, 2, 0, 0, 26, 7807 } };

inline void usePreset (HexProcessor& proc, const Preset& p)
{
    Settings s;
    s.key = p.key; s.scale = p.scale; s.genre = p.genre; s.mood = p.mood; s.motif = p.motif; s.weird = p.weird;
    s.prog = p.prog; s.style = p.style; s.scene = p.scene; s.melSeed = p.seed; s.sig = GENRES[(size_t) p.genre].sig;
    const auto& old = proc.settings; // el preset cambia la idea, no la estructura elegida
    s.part = old.part; s.song = old.song; s.songCount = old.songCount;
    proc.apply (s); proc.bpm = bpmOf (s); // si el DAW marca su tempo, manda él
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
