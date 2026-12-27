// Producción: el sonido de cada parte (propio o un VST del usuario), autoproducir y enviar al DAW
class StudioView : public juce::Component, private juce::Timer
{
public:
    std::function<void (const juce::String&)> onStatus;
    explicit StudioView (HexProcessor& p) : proc (p)
    {
        using namespace brand;
        go.setIcon (icon::spark); go.setButtonText ("Autoproducir"); go.setTooltip (U ("Pone un sonido a cada parte según la escena")); go.onClick = [this] { produce(); };
        find.setButtonText ("Buscar mis VST"); find.setTooltip (U ("Encuentra tus instrumentos y sus presets. No abre ninguno todavía")); find.onClick = [this] { search(); };
        follow.setButtonText ("Sonidos nuevos con cada idea"); follow.setMouseClickGrabsKeyboardFocus (false);
        follow.onClick = [this] { proc.follow = follow.getToggleState(); if (proc.follow) proc.wearScene(); refresh(); };
        audio.setIcon (icon::grip); audio.setButtonText ("Arrastrar audio"); audio.setTooltip (U ("Un WAV por pista, con el sonido que oyes"));
        audio.makeAll = [this] { juce::StringArray f; const Busy busy; for (auto& t : proc.makeJob (true, false).tracks) f.add (t.wav.getFullPathName()); return f; };
        send.setIcon (icon::right); send.setButtonText ("Enviar al DAW"); send.onClick = [this] { if (Ableton::alive()) deliver (1); else sendMenu(); };
        more.setup (icon::down, U ("Más formas de enviar")); more.onClick = [this] { sendMenu(); }; addAndMakeVisible (more);
        for (auto* c : std::initializer_list<juce::Component*> { &go, &find, &follow, &audio, &send }) addAndMakeVisible (c);
        for (int i = 0; i < 5; ++i)
        {
            auto& r = rows[i];
            r.sound.setIcon (icon::down); r.sound.setTitle ("Sonido de " + nameOf (i)); r.sound.onClick = [this, i] { choose (i); };
            r.window.setup (icon::window, U ("Abrir el VST")); r.window.onClick = [this, i] { openWindow (i); };
            r.keep.setup (icon::heart, "Guardar este sonido para la autoproducción"); r.keep.onClick = [this, i] { keepSound (i); };
            r.mute.onClick = [this, i] { if (i < 4) proc.slots[(size_t) i].mute = ! proc.slots[(size_t) i].mute; else proc.drumMute = ! proc.drumMute; refresh(); };
            r.level.colour = i == 4 ? colour::steel : partColour (i + 1); r.level.setTitle ("Nivel de " + nameOf (i));
            r.level.onChange = [this, i] (float v) { if (i < 4) proc.slots[(size_t) i].gain = v; else proc.drumGain = v; };
            for (auto* c : std::initializer_list<juce::Component*> { &r.sound, &r.window, &r.keep, &r.mute, &r.level }) addAndMakeVisible (c);
        }
        proc.onVstClosing = [this] (int part) { windows[(size_t) part] = nullptr; };
        refresh(); startTimer (700);
    }
    ~StudioView() override { proc.onVstClosing = nullptr; }
    void refresh()
    {
        for (int i = 0; i < 5; ++i)
        {
            auto& r = rows[i]; const bool muted = i < 4 ? proc.slots[(size_t) i].mute : proc.drumMute, vst = i < 4 && proc.slots[(size_t) i].vst != nullptr;
            r.sound.setButtonText (i < 4 ? proc.slots[(size_t) i].name() : "Kit " + U (KITS[proc.drum.kit].name));
            r.window.setVisible (vst); r.keep.setVisible (vst);
            r.mute.setup (muted ? brand::icon::mute : brand::icon::speaker, (muted ? "Activar " : "Silenciar ") + nameOf (i));
            r.level.set (i < 4 ? proc.slots[(size_t) i].gain : proc.drumGain, muted);
        }
        follow.setToggleState (proc.follow, juce::dontSendNotification);
        timerCallback();
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (36);
        go.setBounds (top.removeFromLeft (150)); top.removeFromLeft (10); find.setBounds (top.removeFromLeft (110)); follow.setBounds (top.removeFromRight (236));
        auto bottom = r.removeFromBottom (36);
        audio.setBounds (bottom.removeFromLeft ((bottom.getWidth() - 10) / 2)); bottom.removeFromLeft (10); more.setBounds (bottom.removeFromRight (36)); bottom.removeFromRight (4); send.setBounds (bottom);
        noteArea = r.removeFromBottom (72).reduced (0, 8); r.removeFromTop (12);
        const int h = juce::jmin (78, r.getHeight() / 5);
        for (auto& x : rows)
        {
            x.area = r.removeFromTop (h).withTrimmedBottom (8);
            auto in = x.area.reduced (12, 0).withTrimmedLeft (108).withSizeKeepingCentre (x.area.getWidth() - 132, 34);
            x.mute.setBounds (in.removeFromRight (34)); x.level.setBounds (in.removeFromRight (96).reduced (4, 0));
            x.keep.setBounds (in.removeFromRight (32)); x.window.setBounds (in.removeFromRight (32)); in.removeFromRight (4);
            x.sound.setBounds (in);
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 5; ++i)
        {
            const auto a = rows[i].area; const auto c = rows[i].level.colour;
            brand::drawPanel (g, a.toFloat(), brand::colour::control.withAlpha (0.55f));
            g.setColour (c); g.fillRoundedRectangle (a.toFloat().withWidth (3), 1.5f);
            g.setFont (brand::titleFont (14)); g.drawText (nameOf (i), a.getX() + 14, a.getY(), 110, a.getHeight(), juce::Justification::centredLeft, false);
        }
        g.setColour (brand::colour::soft); g.setFont (brand::bodyFont (13));
        g.drawFittedText (note.isNotEmpty() ? note : hint(), noteArea, juce::Justification::centredLeft, 3, 0.9f);
    }
    void produce()
    {
        const Busy busy;
        if (! asked) { asked = true; crashed = Library::afterCrash(); }
        proc.autoProduce (library, library.ready);
        int own = 0; juce::StringArray errors;
        for (auto& s : proc.slots) { if (s.vst != nullptr) ++own; if (s.error.isNotEmpty()) errors.add (s.error); }
        tell (errors.isEmpty() ? U ("Escena \"") + U (SCENES[sceneOf (proc.settings)].name) + "\": " + (own > 0 ? juce::String (own) + (own == 1 ? " parte" : " partes") + " con tus VST y el resto con sonidos propios." : library.ready ? U ("sonidos propios. No encontré presets tuyos que se parezcan: abre un VST, busca el sonido y guárdalo con el corazón.") : juce::String ("sonidos propios. Pulsa Buscar mis VST para usar los tuyos."))
                               : errors.joinIntoString (". "));
        refresh();
    }
    void search()
    {
        const Busy busy;
        crashed = Library::afterCrash(); asked = true; library.scan();
        tell (juce::String (library.instruments.size()) + " instrumentos y " + juce::String ((int) library.presets.size()) + " presets encontrados. " + (crashed.isNotEmpty() ? crashed + U (" cerró el programa la última vez y no lo volveré a abrir. ") : juce::String()) + U ("Elígelos en cada parte o pulsa Autoproducir."));
    }
    bool open (int part, const Choice& c)
    {
        const Busy busy; const bool ok = proc.useVst (part, c);
        tell (ok ? c.name + U (": elige el sonido en su ventana y guárdalo con el corazón para que Autoproducir lo use.") : proc.slots[(size_t) part].error);
        refresh();
        if (ok) openWindow (part);
        return ok;
    }
    Library library;
private:
    struct Busy { Busy() { juce::MouseCursor::showWaitCursor(); } ~Busy() { juce::MouseCursor::hideWaitCursor(); } };
    struct Level : juce::Component, juce::SettableTooltipClient
    {
        std::function<void (float)> onChange; juce::Colour colour;
        void set (float v, bool m) { value = v; muted = m; repaint(); }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().withSizeKeepingCentre ((float) getWidth(), 6);
            g.setColour (juce::Colour (0xff101f33)); g.fillRoundedRectangle (r, 3);
            g.setColour (muted ? brand::colour::muted : colour); g.fillRoundedRectangle (r.withWidth (r.getWidth() * value / 1.5f), 3);
            g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre ({ juce::jlimit (6.0f, r.getRight() - 6, r.getX() + r.getWidth() * value / 1.5f), r.getCentreY() }));
        }
        void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
        void mouseDrag (const juce::MouseEvent& e) override { value = juce::jlimit (0.0f, 1.5f, e.position.x / (float) getWidth() * 1.5f); if (std::abs (value - 1) < 0.05f) value = 1; repaint(); if (onChange) onChange (value); }
        void mouseDoubleClick (const juce::MouseEvent&) override { value = 1; repaint(); if (onChange) onChange (1); }
        float value = 1; bool muted = false;
    };
    struct Row { brand::Button sound { brand::Button::row }, window, keep, mute; Level level; juce::Rectangle<int> area; };
    struct Window : juce::DocumentWindow // la ventana de un VST del usuario
    {
        std::function<void()> onClose;
        Window (const juce::String& name, juce::AudioProcessorEditor* e) : DocumentWindow (name, brand::colour::panel, closeButton) { setUsingNativeTitleBar (true); setContentOwned (e, true); setResizable (e->isResizable(), false); setAlwaysOnTop (true); centreWithSize (getWidth(), getHeight()); setVisible (true); }
        void closeButtonPressed() override { if (onClose) onClose(); }
    };
    static juce::String nameOf (int i) { return U (i < 4 ? PART_NAMES[i] : "Batería"); }
    static juce::String hint() { return U ("Autoproducir elige los sonidos de la escena. Arrastra el audio ya hecho o envía las pistas con sus notas y sus VST."); }
    void tell (const juce::String& t) { note = t; repaint(); }
    void openWindow (int i)
    {
        auto& s = proc.slots[(size_t) i]; auto& w = windows[(size_t) i];
        if (w != nullptr) { w->toFront (true); return; }
        if (s.vst == nullptr || ! juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) return;
        auto* e = s.vst->hasEditor() ? s.vst->createEditorIfNeeded() : nullptr;
        w = std::make_unique<Window> (s.choice.name, e != nullptr ? e : new juce::GenericAudioProcessorEditor (*s.vst));
        w->onClose = [safe = juce::Component::SafePointer<StudioView> (this), i] { juce::MessageManager::callAsync ([safe, i] { if (safe != nullptr) safe->windows[(size_t) i] = nullptr; }); };
    }
    void keepSound (int i)
    {
        auto c = proc.slots[(size_t) i].stored();
        naming = std::make_unique<juce::AlertWindow> ("Guardar sonido", U ("Escribe un nombre que diga cómo suena: pluck de playa, bajo oscuro, pad cálido..."), juce::MessageBoxIconType::NoIcon);
        naming->addTextEditor ("nombre", c.name.upToLastOccurrenceOf (" (", false, false)); naming->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); naming->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        naming->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<StudioView> (this), c, i] (int r) mutable {
            if (safe == nullptr) return;
            c.name = safe->naming->getTextEditorContents ("nombre").trim(); safe->naming.reset();
            if (r == 1 && c.name.isNotEmpty()) safe->store (i, c);
        }));
    }
public:
    void store (int i, const Choice& c) // las palabras de la escena actual ayudan a encontrarlo después
    {
        const bool ok = Library::save (c, i + 1, U (PATCHES[proc.slots[(size_t) i].patch].words));
        tell (ok ? "Guardado: " + c.name + U (". Autoproducir lo usará cuando le vaya a la escena.") : juce::String ("No se pudo guardar"));
    }
private:
    void choose (int i)
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
        juce::Component::SafePointer<StudioView> safe (this);
        const auto options = juce::PopupMenu::Options().withTargetComponent (&rows[i].sound);
        if (i == 4)
        {
            for (int k = 0; k < KIT_COUNT; ++k) m.addItem (k + 1, U (KITS[k].name), true, proc.drum.kit == k);
            m.showMenuAsync (options, [safe] (int id) { if (safe == nullptr || id == 0) return; safe->proc.editDrums ([id] (DrumState& d) { d.useKit (id - 1); d.on = true; for (auto& f : d.file) f = {}; }); safe->refresh(); });
            return;
        }
        auto choices = std::make_shared<std::vector<Choice>>();
        auto add = [&] (juce::PopupMenu& to, const Choice& c, const juce::String& text) { choices->push_back (c); to.addItem (1000 + (int) choices->size(), text, ! Library::isBlocked (c.plugin)); };
        const auto& slot = proc.slots[(size_t) i];
        m.addSectionHeader ("Sonidos propios");
        for (int pass = 0; pass < 2; ++pass)
        {
            juce::PopupMenu rest;
            for (int k = 0; k < PATCH_COUNT; ++k) if (((PATCHES[k].roles & (1 << i)) != 0) == (pass == 0)) (pass == 0 ? m : rest).addItem (k + 1, U (PATCHES[k].name), true, slot.vst == nullptr && slot.patch == k);
            if (pass == 1) m.addSubMenu ("Otros", rest);
        }
        const auto kept = Library::saved(); bool head = false;
        for (auto& s : kept) if (s.role == i + 1) { if (! head) { m.addSectionHeader ("Mis sonidos guardados"); head = true; } add (m, s.c, s.c.name); }
        m.addSectionHeader ("Mis VST");
        if (! library.ready) m.addItem (999, "Buscar mis VST");
        else
        {
            juce::PopupMenu other;
            for (auto& f : library.instruments)
            {
                juce::PopupMenu inside; const auto name = f.getFileNameWithoutExtension(); const auto path = f.getFullPathName();
                add (inside, { name, path, {}, {}, {}, -1 }, "Abrir"); int count = 0;
                for (auto& p : library.presets) if (p.plugin == path && count++ < 400) add (inside, p, p.name.upToLastOccurrenceOf (" (", false, false));
                if (count == 0) add (m, choices->back(), name); else m.addSubMenu (name, inside);
            }
            for (auto& f : library.others) add (other, { f.getFileNameWithoutExtension(), f.getFullPathName(), {}, {}, {}, -1 }, f.getFileNameWithoutExtension());
            if (! library.others.isEmpty()) m.addSubMenu ("Otros plugins", other);
        }
        m.showMenuAsync (options, [safe, i, choices] (int id) {
            if (safe == nullptr || id == 0) return;
            if (id == 999) { safe->search(); return; }
            if (id > 1000) { safe->open (i, (*choices)[(size_t) id - 1001]); return; }
            safe->proc.useOwn (i, id - 1); safe->proc.follow = false; safe->refresh(); // elegido a mano: ya no cambia solo
        });
    }
    void sendMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
        m.addItem (1, "Ableton Live: pistas MIDI con sus sintes"); m.addItem (5, "Ableton Live: pistas de audio"); m.addItem (4, "Ableton Live: reinstalar el conector..."); m.addItem (2, "Bitwig, Studio One o Cubase 14: proyecto con pistas..."); m.addItem (3, "Cualquier DAW: carpeta con audio y MIDI");
        juce::Component::SafePointer<StudioView> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&more), [safe] (int id) { if (safe != nullptr && id > 0) safe->deliver (id); });
    }
    void deliver (int id)
    {
        if (id == 1 || id == 5)
        {
            const auto lib = Ableton::scripts();
            if (Ableton::alive()) // ya funciona: da igual en qué carpeta esté
            {
                if (Ableton::current()) { toAbleton (id == 5); return; }
                if (! Ableton::installed (lib)) { askLibrary (lib); return; }
                connect (lib); return; // Live tiene cargado un conector antiguo
            }
            if (! lib.isDirectory()) { askLibrary (lib); return; }
            if (! Ableton::installed (lib)) { connect (lib); return; }
            Ableton::install (lib); toAbleton (id == 5); return;
        }
        if (id == 4) { askLibrary (Ableton::scripts()); return; }
        if (id == 2)
        {
            chooser = std::make_unique<juce::FileChooser> ("Guardar proyecto", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Ghost Melodys.dawproject"), "*.dawproject");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe = juce::Component::SafePointer<StudioView> (this)] (const juce::FileChooser& c) {
                if (safe == nullptr || c.getResult() == juce::File()) return;
                const Busy busy; const auto f = c.getResult().withFileExtension ("dawproject");
                safe->tell (writeDawProject (safe->proc.makeJob (false, true), f) ? U ("Listo. Abre o importa ") + f.getFileName() + U (" en tu DAW: trae las notas, tus VST con su sonido y el audio de los sonidos propios.") : juce::String ("No se pudo guardar"));
            });
            return;
        }
        const Busy busy; const auto job = proc.makeJob (true, false);
        if (job.tracks.empty()) { tell ("No hay nada que enviar"); return; }
        const auto dir = job.tracks[0].wav.getParentDirectory(); proc.writeMidi (0, dir.getChildFile ("Todo.mid"));
        dir.revealToUser(); tell (U ("Guardado en Música > Ghost Melodys > ") + dir.getFileName());
    }
    void askLibrary (const juce::File& guess)
    {
        chooser = std::make_unique<juce::FileChooser> ("Elige la carpeta User Library que usa Live", guess);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe = juce::Component::SafePointer<StudioView> (this)] (const juce::FileChooser& c) {
            if (safe != nullptr && c.getResult().isDirectory()) safe->connect (Ableton::library (c.getResult()));
        });
    }
    void connect (const juce::File& lib)
    {
        if (! Ableton::install (lib)) { tell (U ("No pude escribir en ") + lib.getFullPathName()); return; }
        Ableton::target (lib).revealToUser();
        tell (U ("Conector instalado en ") + Ableton::target (lib).getFullPathName() + U (". Cierra Live del todo, ábrelo y elige GhostMelodys en Superficie de control."));
    }
    void toAbleton (bool asAudio)
    {
        const Busy busy; const bool live = Ableton::alive(); const auto id = juce::Uuid().toString();
        if (! Ableton::send (asAudio ? proc.makeJob (true, false) : proc.makeJob (false, true, false), id)) { tell ("No se pudo enviar"); return; }
        waiting = id; sentAt = juce::Time::getMillisecondCounter();
        tell (live ? U ("Live está creando las pistas...")
                   : U ("Preparado, pero Live no contesta. Ábrelo y elige GhostMelodys en Preferencias > Link, Tempo y MIDI > Superficie de control: las pistas aparecerán solas."));
    }
    void timerCallback() override
    {
        const bool live = Ableton::alive();
        send.setButtonText (live ? "Crear pistas en Live" : "Enviar al DAW");
        if (waiting.isEmpty()) return;
        const auto r = Ableton::result (waiting);
        if (r.isObject())
        {
            waiting = {}; const int n = r.getProperty ("tracks", 0), loaded = r.getProperty ("loaded", 0); juce::StringArray bad;
            if (auto* e = r.getProperty ("errors", {}).getArray()) for (auto& x : *e) bad.add (x.toString());
            tell ("Live: " + juce::String (n) + " pistas creadas" + (loaded > 0 ? ", " + juce::String (loaded) + " con instrumento" : juce::String()) + (bad.isEmpty() ? juce::String (". Dale al play.") : ". Avisos: " + bad.joinIntoString (" | ")));
        }
        else if (live && juce::Time::getMillisecondCounter() - sentAt > 90000) { waiting = {}; tell (U ("Live recibió la idea pero no terminó. Prueba otra vez con menos partes o reinicia Live.")); }
    }
    HexProcessor& proc;
    brand::Button more; juce::String waiting; juce::uint32 sentAt = 0;
    brand::Button go { brand::Button::filled }, find { brand::Button::quiet }, send { brand::Button::filled };
    DragButton audio { brand::Button::filled };
    juce::ToggleButton follow;
    Row rows[5];
    std::array<std::unique_ptr<Window>, 5> windows;
    std::unique_ptr<juce::AlertWindow> naming;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> noteArea;
    juce::String note, crashed; bool asked = false;
};
