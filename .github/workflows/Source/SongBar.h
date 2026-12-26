// Barra de estructura: loop o canción por bloques. Clic elige, arrastrar ordena, sacar el bloque hacia abajo lo lleva al DAW.
class SongBar : public juce::Component
{
public:
    std::function<void (const Settings&, const std::vector<int>&)> onChange;
    std::function<void (double)> onGo;
    std::function<void (const juce::String&)> onStatus;

    explicit SongBar (HexProcessor& p) : proc (p)
    {
        pick.setTitle ("Estructura"); pick.setTooltip ("Elegir una estructura completa"); pick.onClick = [this] { choose(); };
        plus.setup (brand::icon::plus, U ("Añadir sección")); plus.onClick = [this] { insertMenu (plus, proc.settings.songCount); };
        addAndMakeVisible (pick); addChildComponent (plus);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    static juce::Colour colourOf (int type)
    {
        return type == secChorus || type == secDrop ? brand::colour::sky : type == secPre ? brand::colour::violet
             : type == secBridge ? brand::colour::copper : type == secVerse ? brand::colour::steel : brand::colour::muted;
    }
    static juce::String describe (const std::vector<uint8_t>& song)
    {
        juce::StringArray t;
        for (auto b : song) t.add (SECTIONS[b % 16].name);
        return t.joinIntoString (" - ");
    }
    void resized() override { layout(); }
    void paint (juce::Graphics& g) override
    {
        layout();
        brand::drawPanel (g, getLocalBounds().toFloat());
        const auto& s = proc.settings;
        if (s.part != 1)
        {
            g.setColour (brand::colour::soft); g.setFont (brand::bodyFont (13));
            Block b; blockNumber (s, 0, b);
            g.drawText (juce::String (SECTIONS[b.type].name) + " de " + juce::String (totalBars (s)) + U (" compases. Conviértelo en canción:"),
                        strip, juce::Justification::centredLeft, true);
            return;
        }
        const int bar = proc.playPos < 0 ? -1 : (int) (proc.playPos / barBeats (s));
        Block b;
        for (int i = 0; blockNumber (s, i, b); ++i)
        {
            const auto r = boxes[(size_t) i];
            const auto c = colourOf (b.type);
            const bool live = bar >= b.start && bar < b.start + b.bars;
            g.setColour (live ? c : c.withAlpha (i == selected ? 0.5f : 0.22f)); g.fillRoundedRectangle (r, 3.0f);
            if (i == selected) { g.setColour (c); g.drawRoundedRectangle (r.reduced (0.6f), 3.0f, 1.2f); }
            g.setColour (live ? brand::colour::ink : brand::colour::text); g.setFont (brand::bodyFont (12, true));
            const juce::String name (SECTIONS[b.type].shortName);
            g.drawFittedText (r.getWidth() < 26 ? name.substring (0, 1) : name, r.toNearestInt(), juce::Justification::centred, 1, 0.75f);
        }
        if (dragging && target >= 0)
        {
            const float x = target < s.songCount ? boxes[(size_t) target].getX() - 1.5f : boxes[(size_t) s.songCount - 1].getRight() + 1.5f;
            g.setColour (juce::Colours::white); g.fillRect (x - 1, strip.getY() + 4.0f, 2.0f, strip.getHeight() - 8.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragging = false; target = -1;
        pressed = at (e.position);
        if (pressed < 0) return;
        again = pressed == selected;
        selected = pressed;
        Block b; blockNumber (proc.settings, pressed, b);
        if (e.mods.isPopupMenu()) { blockMenu (pressed); pressed = -1; repaint(); return; }
        if (onGo) onGo (b.start * barBeats (proc.settings));
        if (onStatus) onStatus (U ("Clic de nuevo: opciones de la sección. Arrastra para ordenar, o hacia abajo para llevarla al DAW"));
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (pressed < 0 || e.getDistanceFromDragStart() < 5) return;
        if (e.position.y > getHeight() + 12.0f) // sale de la barra: MIDI de esa sección
        {
            const int i = pressed;
            pressed = -1; dragging = false; repaint();
            juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (midiOf (i).getFullPathName()), false, this);
            return;
        }
        dragging = true;
        target = 0;
        for (int i = 0; i < proc.settings.songCount; ++i) if (e.position.x > boxes[(size_t) i].getCentreX()) target = i + 1;
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        const int from = pressed, to = target;
        const bool moved = dragging;
        pressed = -1; dragging = false; target = -1;
        if (from < 0) return;
        if (moved) move (from, to); else if (again) blockMenu (from);
        repaint();
    }
    juce::File midiOf (int index) const
    {
        Block b; blockNumber (proc.settings, index, b);
        const double bar = barBeats (proc.settings);
        return proc.writeMidi (0, juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ghost_" + juce::String (index + 1) + "_" + SECTIONS[b.type].shortName + "_" + juce::String (proc.settings.melSeed) + ".mid"),
                               b.start * bar, (b.start + b.bars) * bar);
    }
    void use (int structure) // -1 = volver al loop
    {
        auto s = proc.settings;
        if (structure < 0) s.part = 0; else useStructure (s, STRUCTURES[(size_t) structure].song);
        selected = -1;
        if (onChange) onChange (s, {});
        if (onGo) onGo (0);
    }
    void move (int from, int to)
    {
        if (to == from || to == from + 1) return;
        auto [song, map] = current();
        const auto b = song[(size_t) from];
        song.erase (song.begin() + from); map.erase (map.begin() + from);
        if (to > from) --to;
        song.insert (song.begin() + to, b); map.insert (map.begin() + to, from);
        selected = to; send (song, map);
    }
    void insert (int before, int type)
    {
        auto [song, map] = current();
        if (song.size() >= proc.settings.song.size()) { if (onStatus) onStatus (U ("La canción ya tiene el máximo de 24 secciones")); return; }
        song.insert (song.begin() + before, (uint8_t) type); map.insert (map.begin() + before, -1);
        selected = before; send (song, map);
    }
    void act (int index, int what) // 1 duplicar, 2 nueva versión, 3 quitar, 10 + tipo = cambiar
    {
        auto [song, map] = current();
        const auto i = (std::ptrdiff_t) index;
        if (what == 1 && song.size() < proc.settings.song.size()) { song.insert (song.begin() + i, song[(size_t) i]); map.insert (map.begin() + i, map[(size_t) i]); }
        if (what == 2) { auto& b = song[(size_t) i]; b = (uint8_t) (b % 16 + 16 * ((b / 16 + 1) % 16)); map[(size_t) i] = -1; }
        if (what == 3 && song.size() > 1) { song.erase (song.begin() + i); map.erase (map.begin() + i); selected = -1; }
        if (what >= 10) { song[(size_t) i] = (uint8_t) (what - 10); map[(size_t) i] = -1; }
        send (song, map);
    }

private:
    std::pair<std::vector<uint8_t>, std::vector<int>> current() const
    {
        const auto& s = proc.settings;
        std::vector<uint8_t> song (s.song.begin(), s.song.begin() + s.songCount);
        std::vector<int> map;
        for (int i = 0; i < s.songCount; ++i) map.push_back (i);
        return { song, map };
    }
    void send (const std::vector<uint8_t>& song, const std::vector<int>& map)
    {
        auto s = proc.settings;
        useStructure (s, song);
        if (onChange) onChange (s, map);
    }
    int at (juce::Point<float> p) const
    {
        if (proc.settings.part != 1) return -1;
        for (int i = 0; i < (int) boxes.size(); ++i) if (boxes[(size_t) i].expanded (1.5f, 8).contains (p)) return i;
        return -1;
    }
    void layout()
    {
        const auto& s = proc.settings;
        const bool song = s.part == 1;
        auto r = getLocalBounds().reduced (8, 6);
        pick.setButtonText (song ? "Estructura" : "Elegir estructura");
        pick.setBounds (r.removeFromRight (song ? 92 : 140)); r.removeFromRight (4);
        plus.setVisible (song);
        if (song) { plus.setBounds (r.removeFromRight (28)); r.removeFromRight (4); }
        strip = r.toFloat().withTrimmedLeft (song ? 0.0f : 6.0f);
        boxes.clear();
        if (! song) return;
        Block b; float sum = 0;
        for (int i = 0; blockNumber (s, i, b); ++i) sum += b.bars > 4 ? 7.0f : 5.5f;
        float x = strip.getX();
        for (int i = 0; blockNumber (s, i, b); ++i)
        {
            const float w = (b.bars > 4 ? 7.0f : 5.5f) / sum * strip.getWidth();
            boxes.push_back ({ x, strip.getY(), w - 3, strip.getHeight() }); x += w;
        }
    }
    void choose()
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        const int genre = proc.settings.genre;
        auto fits = [genre] (const Structure& t) { return std::find (t.genres.begin(), t.genres.end(), genre) != t.genres.end(); };
        for (int pass = 0; pass < 2; ++pass)
        {
            bool head = false;
            for (int i = 0; i < (int) STRUCTURES.size(); ++i)
            {
                const auto& t = STRUCTURES[(size_t) i];
                if (fits (t) != (pass == 0)) continue;
                if (! head) menu.addSectionHeader (pass == 0 ? "Recomendadas para " + U (GENRES[(size_t) genre].name) : juce::String ("Otras"));
                head = true;
                const bool on = proc.settings.part == 1 && std::equal (t.song.begin(), t.song.end(), proc.settings.song.begin()) && (int) t.song.size() == proc.settings.songCount;
                menu.addItem (i + 1, U (t.name) + ":  " + describe (t.song), true, on);
            }
        }
        if (proc.settings.part != 0) { menu.addSeparator(); menu.addItem (100, "Volver al loop"); }
        juce::Component::SafePointer<SongBar> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&pick), [safe] (int r) { if (safe != nullptr && r > 0) safe->use (r == 100 ? -1 : r - 1); });
    }
    void insertMenu (juce::Component& target_, int before)
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        for (int t = 1; t < secTypes; ++t) menu.addItem (t, SECTIONS[t].name);
        juce::Component::SafePointer<SongBar> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target_), [safe, before] (int r) { if (safe != nullptr && r > 0) safe->insert (before, r); });
    }
    void blockMenu (int index)
    {
        juce::PopupMenu menu, swap, add;
        menu.setLookAndFeel (&getLookAndFeel());
        for (int t = 1; t < secTypes; ++t) { swap.addItem (10 + t, SECTIONS[t].name); add.addItem (30 + t, SECTIONS[t].name); }
        menu.addItem (2, U ("Otra versión de esta sección"));
        menu.addItem (1, "Duplicar");
        menu.addSubMenu ("Cambiar por", swap);
        menu.addSubMenu (U ("Añadir después"), add);
        menu.addSeparator();
        menu.addItem (3, "Quitar", proc.settings.songCount > 1);
        juce::Component::SafePointer<SongBar> safe (this);
        const auto where = localAreaToGlobal (boxes[(size_t) index].toNearestInt());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (where), [safe, index] (int r) {
            if (safe == nullptr || r == 0) return;
            if (r >= 30) safe->insert (index + 1, r - 30); else safe->act (index, r);
        });
    }

    HexProcessor& proc;
    brand::Button pick { brand::Button::filled }, plus;
    std::vector<juce::Rectangle<float>> boxes;
    juce::Rectangle<float> strip;
    int selected = -1, pressed = -1, target = -1;
    bool dragging = false, again = false;
};
