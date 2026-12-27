// Drum Machine: patrón de versos y de coros, kits, muestras por pieza y arrastre por pistas
class DrumView : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit DrumView (HexProcessor& p) : proc (p)
    {
        on.setButtonText (U ("Batería")); on.onClick = [this] { proc.editDrums ([] (DrumState& d) { d.on = ! d.on; }); };
        on.setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (on);
        static const char* const TABS[] = { "Versos", "Coros" };
        for (int i = 0; i < 2; ++i)
        {
            tab[i].setButtonText (TABS[i]); addAndMakeVisible (tab[i]);
            tab[i].setTooltip (U (i == 0 ? "Patrón de intro, versos, puente y outro" : "Patrón de pre-coro, coro y drop"));
            tab[i].onClick = [this, i] { proc.editDrums ([i] (DrumState& d) { d.tab = i; }); };
        }
        for (auto& k : KITS) kit.addItem (U (k.name), kit.getNumItems() + 1);
        kit.setTitle ("Kit"); addAndMakeVisible (kit);
        kit.onChange = [this] { const int k = kit.getSelectedId() - 1; proc.editDrums ([k] (DrumState& d) { d.useKit (k); for (auto& f : d.file) f = {}; }); };
        mine.setButtonText ("Mi carpeta"); mine.setTooltip (U ("Arma el kit con las muestras de una carpeta tuya")); mine.onClick = [this] { openFolder(); };
        addAndMakeVisible (mine);
        btn[0].setButtonText ("Variar"); btn[1].setButtonText (U ("Base del género"));
        btn[2].setup (brand::icon::heart, U ("Me gusta este ritmo")); btn[3].setup (brand::icon::cross, U ("No me gusta este ritmo"));
        for (int i = 0; i < 4; ++i) { btn[i].onClick = [this, i] { press (i); }; addAndMakeVisible (btn[i]); }
        drag.setIcon (brand::icon::grip); drag.setButtonText (U ("Arrastrar batería")); drag.setTooltip (U ("Una pista MIDI por instrumento"));
        drag.make = [this] { return drumMidi (proc.drum, proc.settings, proc.bpm); };
        addAndMakeVisible (drag);
        timerCallback(); startTimerHz (30);
    }
    std::function<void (const juce::String&)> onStatus;
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (32);
        on.setBounds (top.removeFromLeft (92)); top.removeFromLeft (14);
        for (auto& t : tab) { t.setBounds (top.removeFromLeft (74)); top.removeFromLeft (4); }
        mine.setBounds (top.removeFromRight (84)); top.removeFromRight (8); top.removeFromLeft (8);
        kit.setBounds (top);
        auto row = r.removeFromBottom (28);
        for (int i = 0; i < 4; ++i) btn[i].setBounds (row.removeFromLeft (i < 2 ? btn[i].idealWidth() + 4 : 32));
        drag.setBounds (row.removeFromRight (drag.idealWidth() + 14));
    }
    void paint (juce::Graphics& g) override
    {
        const auto a = grid(); const auto& d = proc.drum;
        const int n = d.steps * 2; Block b;
        const int shown = d.tab, playing = proc.drumStep >= 0 ? drumPattern (d, proc.settings, proc.drumStep, b) : -1;
        const float w = a.getWidth() / n, h = a.getHeight() / DRUMS;
        g.setFont (brand::bodyFont (11)); g.setColour (brand::colour::muted);
        for (int bar = 0; bar < 2; ++bar) g.drawText (juce::String (bar + 1), juce::Rectangle<float> (a.getX() + bar * a.getWidth() / 2 + 2, a.getY() - 19, 20, 18), juce::Justification::centredLeft, false);
        for (int r = 0; r < DRUMS; ++r)
        {
            const auto label = juce::Rectangle<float> (0, a.getY() + r * h, a.getX() - 8, h);
            if (r == over) { g.setColour (brand::colour::control); g.fillRoundedRectangle (label.reduced (0, 4).expanded (4, 0), 4); }
            const auto name = label.withSizeKeepingCentre (label.getWidth(), 34).withTrimmedLeft (2);
            g.setColour (brand::colour::steel); g.setFont (brand::bodyFont (13.5f));
            g.drawText (U (DRUM_NAMES[r]), name.withHeight (18), juce::Justification::centredLeft, false);
            g.setColour (d.file[r].isNotEmpty() ? brand::colour::copper : brand::colour::muted); g.setFont (brand::bodyFont (11));
            g.drawText (soundOf (r), name.withTrimmedTop (17), juce::Justification::centredLeft, true);
            for (int i = 0; i < n; ++i)
            {
                const auto cell = juce::Rectangle<float> (a.getX() + i * w, a.getY() + r * h, w, h).reduced (1.2f, 6.0f);
                auto c = d.get (shown, r, i) ? partColour (r == 0 ? 1 : r < 3 ? 2 : r < 5 ? 4 : 3)
                                             : juce::Colour ((i / 4) % 2 == 0 ? 0xff182c46u : 0xff101f33u);
                if (! d.on) c = c.withMultipliedAlpha (0.6f);
                g.setColour (playing == shown && i == proc.drumStep % n ? c.brighter (0.4f) : c); g.fillRoundedRectangle (cell, 2.0f);
            }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { hover (rowAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { hover (-1); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto a = grid(); dragged = false; held = rowAt (e.position);
        if (! a.contains (e.position)) return;
        const int i = (int) ((e.position.x - a.getX()) / a.getWidth() * proc.drum.steps * 2), r = (int) ((e.position.y - a.getY()) / a.getHeight() * DRUMS);
        proc.editDrums ([&] (DrumState& d) { d.rows[d.tab][r] ^= uint64_t (1) << i; });
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override // el nombre de la pieza se arrastra: solo ese instrumento
    {
        if (held < 0 || dragged || e.getDistanceFromDragStart() < 6) return;
        dragged = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (drumMidi (proc.drum, proc.settings, proc.bpm, held).getFullPathName()), false, this);
    }
    void mouseUp (const juce::MouseEvent&) override { if (held >= 0 && ! dragged) choose (held); held = -1; }
    // Soltar muestras encima: van a la pieza sobre la que caen, o cada una a la suya por el nombre
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (juce::File (x).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3")) return true; return false; }
    void filesDropped (const juce::StringArray& f, int x, int y) override
    {
        const auto a = grid(); const int row = y >= a.getY() && y < a.getBottom() ? juce::jlimit (0, DRUMS - 1, (int) ((y - a.getY()) / a.getHeight() * DRUMS)) : 0;
        juce::ignoreUnused (x);
        if (f.size() == 1) setFile (row, f[0]); else adopt (f);
    }
    void setFile (int row, const juce::String& path) { proc.editDrums ([&] (DrumState& d) { d.file[row] = path; }); }
    int adopt (const juce::StringArray& files) // reparte muestras por el nombre; elige al azar si hay varias
    {
        int found = 0;
        for (int r = 0; r < DRUMS; ++r)
        {
            juce::StringArray fit; for (auto& f : files) if (isHit (juce::File (f).getFileNameWithoutExtension(), r)) fit.add (f);
            if (fit.isEmpty()) continue;
            const auto pick = fit[juce::Random::getSystemRandom().nextInt (fit.size())]; ++found;
            proc.editDrums ([&] (DrumState& d) { d.file[r] = pick; });
        }
        if (onStatus) onStatus (found > 0 ? juce::String (found) + " piezas con tus sonidos" : U ("No reconocí ninguna por el nombre (kick, snare, hat...)"));
        return found;
    }
private:
    juce::Rectangle<float> grid() const { return getLocalBounds().toFloat().withTrimmedLeft (106).withTrimmedTop (60).withTrimmedBottom (36); }
    int rowAt (juce::Point<float> p) const { const auto a = grid(); return p.x < a.getX() - 8 && p.y >= a.getY() && p.y < a.getBottom() ? (int) ((p.y - a.getY()) / a.getHeight() * DRUMS) : -1; }
    void hover (int r) { if (r == over) return; over = r; setMouseCursor (r >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); }
    juce::String soundOf (int r) const
    {
        const auto& d = proc.drum;
        return d.file[r].isNotEmpty() ? juce::File (d.file[r]).getFileNameWithoutExtension() : U (HITS[r][(size_t) juce::jlimit (0, (int) HITS[r].size() - 1, d.sample[d.tab][r])].name);
    }
    void choose (int r)
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
        m.addSectionHeader (U (DRUM_NAMES[r]) + (proc.drum.tab == 0 ? " en versos" : " en coros"));
        for (int i = 0; i < (int) HITS[r].size(); ++i) m.addItem (i + 1, U (HITS[r][(size_t) i].name), true, proc.drum.file[r].isEmpty() && proc.drum.sample[proc.drum.tab][r] == i);
        m.addSeparator(); m.addItem (100, "Cargar una muestra...");
        juce::Component::SafePointer<DrumView> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (0, (int) (grid().getY() + r * grid().getHeight() / DRUMS), 100, (int) (grid().getHeight() / DRUMS)))), [safe, r] (int id) {
            if (safe == nullptr || id == 0) return;
            if (id < 100) safe->proc.editDrums ([&] (DrumState& d) { d.file[r] = {}; d.sample[d.tab][r] = id - 1; });
            else
            {
                safe->chooser = std::make_unique<juce::FileChooser> ("Muestra", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
                safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, r] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->setFile (r, c.getResult().getFullPathName()); });
            }
        });
    }
    void openFolder()
    {
        juce::Component::SafePointer<DrumView> safe (this);
        chooser = std::make_unique<juce::FileChooser> ("Carpeta con tus muestras");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& c) {
            if (safe == nullptr || ! c.getResult().isDirectory()) return;
            juce::StringArray f; for (auto& x : c.getResult().findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac")) { f.add (x.getFullPathName()); if (f.size() > 5000) break; }
            safe->adopt (f);
        });
    }
    void press (int i)
    {
        if (i == 0) proc.editDrums ([] (DrumState& d) { DrumTaste::vary (d); });
        if (i == 1) proc.editDrums ([] (DrumState& d) { const int t = d.tab; juce::String keep[DRUMS]; std::copy (d.file, d.file + DRUMS, keep); d.load (d.genre, d.sig); d.tab = t; std::copy (keep, keep + DRUMS, d.file); });
        if (i >= 2 && onStatus) onStatus (DrumTaste::vote (proc.drum, i == 2 ? 1 : -1) ? U ("Voto guardado: Variar lo tendrá en cuenta") : juce::String ("No se pudo guardar"));
    }
    void timerCallback() override
    {
        on.setToggleState (proc.drum.on, juce::dontSendNotification);
        for (int i = 0; i < 2; ++i) tab[i].setToggleState (proc.drum.tab == i, juce::dontSendNotification);
        kit.setSelectedId (proc.drum.kit + 1, juce::dontSendNotification);
        repaint();
    }
    HexProcessor& proc;
    juce::ToggleButton on;
    brand::Button tab[2] { brand::Button::filled, brand::Button::filled }, mine { brand::Button::quiet };
    juce::ComboBox kit;
    brand::Button btn[4] { brand::Button::quiet, brand::Button::quiet, brand::Button::quiet, brand::Button::quiet };
    DragButton drag { brand::Button::quiet };
    int over = -1, held = -1; bool dragged = false;
    std::unique_ptr<juce::FileChooser> chooser;
};
