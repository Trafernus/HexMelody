#include <juce_audio_utils/juce_audio_utils.h>
#include "Theory.h"
#include "Guide.h"

class HexProcessor : public juce::AudioProcessor
{
public:
    HexProcessor() : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)) { apply (settings); }

    Settings settings;
    std::vector<Note> notes;
    std::atomic<int> loops { 0 };
    int form = 0, contour = 0;
    std::atomic<bool> preview { false };
    std::atomic<double> bpm { 92.0 };

    void apply (const Settings& s)
    {
        auto fresh = generate (s);
        const juce::SpinLock::ScopedLockType l (lock);
        settings = s; notes = std::move (fresh.notes); form = fresh.form; contour = fresh.contour; flush = true;
    }

    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        audio.clear(); midi.clear();
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (! l.isLocked()) return;

        bool hostPlays = false; double ppq = 0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) ppq = *q;
                hostPlays = pos->getIsPlaying();
            }

        const bool playing = hostPlays || preview;
        if (flush || (wasPlaying && ! playing)) { silence (midi); flush = false; }
        wasPlaying = playing;
        if (! playing) { internal = 0; return; }

        const int n = audio.getNumSamples();
        const double perSample = bpm / 60.0 / getSampleRate(), block = n * perSample, len = loopLength (settings);
        const double now = hostPlays ? ppq : internal;
        internal += block;
        loops = (int) std::floor (now / len);

        auto offset = [&] (double t) { double d = std::fmod (t - now, len); return d < 0 ? d + len : d; };
        for (const bool on : { false, true }) // primero note-off
            for (const auto& nt : notes)
            {
                const double d = offset (on ? nt.start : nt.start + nt.length);
                if (d >= block) continue;
                const int at = juce::jlimit (0, n - 1, (int) (d / perSample));
                midi.addEvent (on ? juce::MidiMessage::noteOn (nt.channel, nt.pitch, (juce::uint8) nt.velocity)
                                  : juce::MidiMessage::noteOff (nt.channel, nt.pitch), at);
                gain[nt.pitch] = on ? (nt.channel == 2 ? 0.035f : 0.1f) : 0.0f;
            }

        for (int p = 0; p < 128; ++p) // sinte senoidal de escucha
        {
            if (gain[p] == 0.0f) continue;
            const double inc = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz (p) / getSampleRate();
            for (int i = 0; i < n; ++i)
            {
                const float v = gain[p] * (float) std::sin (phase[p]);
                phase[p] += inc;
                for (int c = 0; c < audio.getNumChannels(); ++c) audio.addSample (c, i, v);
            }
        }
    }

    juce::File writeMidi (int channel, juce::File file) const // 0 = todas las pistas
    {
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)));
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (SIGS[settings.sig].num, SIGS[settings.sig].den));
        for (const auto& n : notes)
            if (channel == 0 || n.channel == channel)
            {
                seq.addEvent (juce::MidiMessage::noteOn (n.channel, n.pitch, (juce::uint8) n.velocity), n.start * 960);
                seq.addEvent (juce::MidiMessage::noteOff (n.channel, n.pitch), (n.start + n.length) * 960);
            }
        seq.sort(); seq.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
        file.deleteFile();
        if (auto out = file.createOutputStream()) mf.writeTo (*out);
        return file;
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        juce::MemoryOutputStream o (data, false);
        Settings s = settings;
        for (int* v : fields (s)) o.writeInt (*v);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size < 60) return;
        juce::MemoryInputStream in (data, (size_t) size, false);
        Settings s;
        for (int* v : fields (s)) *v = in.readInt();
        const int top[] = { 11, (int) SCALES.size() - 1, (int) GENRES.size() - 1, 4, 8, (int) MOODS.size() - 1, 3, 1000000, 1000001, 7, 4, 2, 5, 1, 1 };
        int i = 0;
        for (int* v : fields (s)) { *v = juce::jlimit (i >= 13 ? -1 : i == 4 ? 4 : 0, top[i], *v); ++i; }
        apply (s);
    }

    const juce::String getName() const override { return "HEX Melody"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

private:
    static std::array<int*, 15> fields (Settings& s)
    {
        return { &s.key, &s.scale, &s.genre, &s.sig, &s.bars, &s.mood, &s.prog, &s.melSeed, &s.bassSeed,
                 &s.melType, &s.chords, &s.voicing, &s.bassType, &s.energy, &s.lift };
    }
    void silence (juce::MidiBuffer& m)
    {
        for (int c = 1; c <= 3; ++c) m.addEvent (juce::MidiMessage::allNotesOff (c), 0);
        std::fill (std::begin (gain), std::end (gain), 0.0f);
    }
    juce::SpinLock lock;
    bool flush = false, wasPlaying = false;
    double internal = 0, phase[128] {};
    float gain[128] {};
};

struct DragButton : juce::TextButton
{
    std::function<juce::File()> make;
    bool dragging = false;
    void mouseDown (const juce::MouseEvent& e) override { dragging = false; TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent&) override
    {
        if (dragging) return;
        dragging = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (make().getFullPathName()), false, this);
    }
};

class HexEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HexEditor (HexProcessor& p) : AudioProcessorEditor (p), proc (p)
    {
        for (auto* n : NOTE) key.addItem (n, key.getNumItems() + 1);
        for (auto& s : SCALES) scale.addItem (U (s.name), scale.getNumItems() + 1);
        for (auto& g : GENRES) genre.addItem (U (g.name), genre.getNumItems() + 1);
        for (auto& s : SIGS) sig.addItem (juce::String (s.num) + "/" + juce::String (s.den), sig.getNumItems() + 1);
        bars.addItem ("4 compases", 4); bars.addItem ("8 compases", 8);
        for (auto& m : MOODS) mood.addItem (U (m.name), mood.getNumItems() + 1);
        for (auto* c : { &key, &scale, &genre, &sig, &bars, &mood }) { addAndMakeVisible (c); c->onChange = [this] { read(); }; }
        genre.onChange = [this] { // el género propone escala y compás
            const auto& g = GENRES[(size_t) genre.getSelectedId() - 1];
            scale.setSelectedId (g.scale + 1, juce::dontSendNotification);
            sig.setSelectedId (g.sig + 1, juce::dontSendNotification);
            progIndex = 0; read();
        };
        mood.onChange = [this] {
            const int want = MOODS[(size_t) mood.getSelectedId() - 1].scale, own = GENRES[(size_t) genre.getSelectedId() - 1].scale;
            scale.setSelectedId ((SCALES[(size_t) want].minor == SCALES[(size_t) own].minor ? want : own) + 1, juce::dontSendNotification);
            progIndex = 1; read();
        };
        ref.setTextWhenNothingSelected ("Referencia...");
        int id = 1;
        for (auto& r : REFS)
        {
            ref.addSectionHeading (r.genre < 0 ? juce::String ("Sin perfil verificado") : U (GENRES[(size_t) r.genre].name));
            for (auto& a : juce::StringArray::fromTokens (U (r.names), "|", "")) { ref.addItem (a, id++); refGenre.add (r.genre); }
        }
        ref.onChange = [this] {
            const int g = refGenre[ref.getSelectedId() - 1];
            if (g >= 0) genre.setSelectedId (g + 1); else show();
        };
        addAndMakeVisible (ref);

        auto fill = [this] (juce::ComboBox& c, const char* items) {
            c.addItemList (juce::StringArray::fromTokens (U (items), "|", ""), 1);
            c.onChange = [this] { read(); };
            addAndMakeVisible (c);
        };
        fill (melType, "Melodía: auto|Ascendente|Descendente|Arco|Ola|Sincopada|Notas largas|Arpegiada");
        fill (chords,  "Acordes: auto|1 acorde|2 acordes|3 acordes|4 acordes");
        fill (voicing, "Tríadas|Con 7ma|Abiertos");
        fill (bass,    "Bajo: género|Largo (808)|Octavas|Sincopado|Contratiempo|Caminante");
        advanced.setButtonText ("Modo avanzado"); advanced.onClick = [this] { ask (0); };
        addAndMakeVisible (advanced);

        addAndMakeVisible (autoBtn); autoBtn.setButtonText ("Auto"); startTimerHz (5);

        gen.setButtonText ("Cambiar..."); gen.onClick = [this] {
            juce::PopupMenu menu;
            menu.addSectionHeader (U ("¿Qué quieres cambiar?"));
            menu.addItem (1, U ("Melodía")); menu.addItem (2, "Acordes"); menu.addItem (3, "Bajo"); menu.addItem (4, "Todo");
            juce::Component::SafePointer<HexEditor> safe (this);
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gen),
                                [safe] (int r) { if (safe != nullptr && r > 0) safe->change (r); });
        };
        play.setButtonText (U ("Escuchar / Parar")); play.onClick = [this] { proc.preview = ! proc.preview; };
        save.setButtonText ("Guardar .mid"); save.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser> ("Guardar MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("hex.mid"), "*.mid");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                [this] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) proc.writeMidi (0, fc.getResult()); });
        };
        for (auto* b : { &gen, &play, &save }) addAndMakeVisible (b);

        const char* names[] = { "Arrastrar TODO", "Arrastrar melodia", "Arrastrar acordes", "Arrastrar bajo" };
        for (int i = 0; i < 4; ++i)
        {
            drag[i].setButtonText (names[i]);
            drag[i].make = [this, i] { return proc.writeMidi (i, juce::File::getSpecialLocation (juce::File::tempDirectory)
                .getChildFile ("hex_" + juce::String (i) + "_" + juce::String (proc.settings.melSeed) + "_" + juce::String (proc.settings.prog) + "_" + juce::String (proc.settings.bassSeed) + ".mid")); };
            addAndMakeVisible (drag[i]);
        }
        info.setMultiLine (true); info.setReadOnly (true); addAndMakeVisible (info);
        show(); setSize (900, 680); setWantsKeyboardFocus (false);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        auto row = r.removeFromTop (30);
        for (auto* c : { &key, &scale, &genre, &sig, &bars, &mood }) c->setBounds (row.removeFromLeft (146).reduced (3, 0));
        r.removeFromTop (8);
        row = r.removeFromTop (30);
        for (juce::Button* b : { (juce::Button*) &gen, (juce::Button*) &play, (juce::Button*) &drag[0], (juce::Button*) &drag[1], (juce::Button*) &drag[2], (juce::Button*) &drag[3], (juce::Button*) &save, (juce::Button*) &autoBtn })
            b->setBounds (row.removeFromLeft (110).reduced (3, 0));
        r.removeFromTop (8);
        row = r.removeFromTop (30);
        for (juce::Component* c : { (juce::Component*) &ref, (juce::Component*) &melType, (juce::Component*) &chords, (juce::Component*) &voicing, (juce::Component*) &bass, (juce::Component*) &advanced })
            c->setBounds (row.removeFromLeft (146).reduced (3, 0));
        r.removeFromTop (8);
        auto top = r.removeFromTop (340);
        circle = top.removeFromLeft (340).toFloat();
        info.setBounds (top.reduced (8, 0));
        roll = r.reduced (0, 8);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff141218));
        const auto c = circle.getCentre();
        const float R = circle.getWidth() / 2 - 4, step = juce::MathConstants<float>::twoPi / 12;
        const auto& s = proc.settings;
        const int parent = (s.key - SCALES[(size_t) s.scale].parentOffset + 12) % 12;
        const int here = (parent * 7) % 12;

        for (int i = 0; i < 12; ++i)
            for (int ring = 0; ring < 2; ++ring)
            {
                const float outer = ring == 0 ? R : R * 0.68f, inner = ring == 0 ? 0.7f : 0.55f;
                juce::Path w;
                w.addPieSegment (c.x - outer, c.y - outer, outer * 2, outer * 2, (i - 0.48f) * step, (i + 0.48f) * step, inner);
                const int dist = juce::jmin ((i - here + 12) % 12, (here - i + 12) % 12);
                g.setColour (juce::Colour (dist == 0 ? 0xffb347ffu : dist == 1 ? 0xff5b3a7au : 0xff2a2633u));
                g.fillPath (w);
                const float rad = outer * (1 + inner) / 2;
                const int pc = (i * 7 + (ring == 0 ? 0 : 9)) % 12;
                g.setColour (juce::Colours::white);
                g.drawText (juce::String (NOTE[pc]) + (ring ? "m" : ""), juce::Rectangle<float> (36, 18).withCentre (
                    { c.x + rad * std::sin (i * step), c.y - rad * std::cos (i * step) }), juce::Justification::centred);
            }

        g.setColour (juce::Colour (0xff1e1b25)); g.fillRect (roll);
        const float len = (float) loopLength (s);
        for (const auto& n : proc.notes)
        {
            g.setColour (juce::Colour (n.channel == 1 ? 0xffb347ffu : n.channel == 2 ? 0xff4a6fa5u : 0xff3ddc97u));
            g.fillRect (roll.getX() + (float) n.start / len * roll.getWidth(),
                        roll.getBottom() - (n.pitch - 35) / 62.0f * roll.getHeight(),
                        (float) n.length / len * roll.getWidth(), 4.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override // clic en el círculo = cambiar tonalidad
    {
        const auto d = e.position - circle.getCentre();
        const float R = circle.getWidth() / 2, dist = d.getDistanceFromOrigin();
        if (dist > R || dist < R * 0.35f) return;
        const float a = std::atan2 (d.x, -d.y);
        const int i = (juce::roundToInt (a / (juce::MathConstants<float>::twoPi / 12)) + 12) % 12;
        const bool minor = dist < R * 0.69f;
        key.setSelectedId ((i * 7 + (minor ? 9 : 0)) % 12 + 1, juce::dontSendNotification);
        scale.setSelectedId (minor ? 6 : 1, juce::dontSendNotification);
        read();
    }

private:
    void read()
    {
        Settings s = proc.settings;
        s.key = key.getSelectedId() - 1; s.scale = scale.getSelectedId() - 1; s.genre = genre.getSelectedId() - 1;
        s.sig = sig.getSelectedId() - 1; s.bars = bars.getSelectedId(); s.mood = mood.getSelectedId() - 1;
        s.melType = melType.getSelectedId() - 1; s.chords = chords.getSelectedId() - 1;
        s.voicing = voicing.getSelectedId() - 1; s.bassType = bass.getSelectedId() - 1;
        if (progIndex >= 0) { s.prog = progIndex; progIndex = -1; }
        proc.apply (s); show();
    }

    void change (int what) // 1 melodía, 2 acordes, 3 bajo, 4 todo
    {
        auto& r = juce::Random::getSystemRandom();
        Settings s = proc.settings;
        if (what == 1 || what == 4) s.melSeed = r.nextInt (1000000);
        if (what == 2 || what == 4) s.prog = (s.prog + 1 + r.nextInt (3)) % 4;
        if (what == 3 || what == 4) s.bassSeed = 1 + r.nextInt (1000000);
        proc.apply (s); show();
    }

    void ask (int step) // cuestionario del modo avanzado
    {
        static const char* const Q[][2] = {
            { "1/5 ¿Qué sección?", "Intro|Verso|Coro / Drop" },
            { "2/5 ¿Quién es protagonista?", "La voz|El synth" },
            { "3/5 ¿Dirección de la melodía?", "Que decida|Ascendente|Descendente|Arco|Ola|Sincopada|Notas largas|Arpegiada" },
            { "4/5 ¿Cuántos acordes?", "Que decida|1|2|3|4" },
            { "5/5 ¿Cómo va el bajo?", "Como el género|Largo (808)|Octavas|Sincopado|Contratiempo|Caminante" } };
        if (step == 0) draft = proc.settings;
        juce::PopupMenu menu;
        menu.addSectionHeader (U (Q[step][0]));
        int id = 1;
        for (auto& o : juce::StringArray::fromTokens (U (Q[step][1]), "|", "")) menu.addItem (id++, o);
        juce::Component::SafePointer<HexEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&advanced), [safe, step] (int r) {
            if (safe == nullptr || r == 0) return;
            auto& d = safe->draft;
            const int a = r - 1;
            if (step == 0) { d.energy = a - 1; d.bars = a == 2 ? 8 : 4; }
            if (step == 1) { d.lift = a; if (a == 0) d.energy = juce::jmax (-1, d.energy - 1); }
            if (step == 2) d.melType = a;
            if (step == 3) d.chords = a;
            if (step == 4) { d.bassType = a; d.melSeed = juce::Random::getSystemRandom().nextInt (1000000); safe->proc.apply (d); safe->show(); }
            else safe->ask (step + 1);
        });
    }

    void timerCallback() override // Auto: melodía nueva cada 2 vueltas
    {
        const int block = proc.loops / 2;
        if (autoBtn.getToggleState() && block != lastBlock) change (1);
        lastBlock = block;
    }

    void show()
    {
        const auto s = proc.settings;
        key.setSelectedId (s.key + 1, juce::dontSendNotification);   scale.setSelectedId (s.scale + 1, juce::dontSendNotification);
        genre.setSelectedId (s.genre + 1, juce::dontSendNotification); sig.setSelectedId (s.sig + 1, juce::dontSendNotification);
        bars.setSelectedId (s.bars, juce::dontSendNotification);
        mood.setSelectedId (s.mood + 1, juce::dontSendNotification);
        melType.setSelectedId (s.melType + 1, juce::dontSendNotification); chords.setSelectedId (s.chords + 1, juce::dontSendNotification);
        voicing.setSelectedId (s.voicing + 1, juce::dontSendNotification); bass.setSelectedId (s.bassType + 1, juce::dontSendNotification);

        const auto& g = GENRES[(size_t) s.genre];
        const auto& sc = SCALES[(size_t) s.scale];
        const int parent = (s.key - sc.parentOffset + 12) % 12;
        auto n = [] (int pc) { return juce::String (NOTE[pc % 12]); };
        auto camelot = [&] (int pc, const char* l) { return juce::String ((pc * 7 % 12 + 7) % 12 + 1) + l; };

        juce::String t = "NOTAS: ";
        for (int st : sc.steps) t << n (s.key + st) << " ";
        t << U ("\n\nPROGRESIÓN SUGERIDA: ");
        for (int i = 0; i < 4; ++i) t << chordName (s, chordAt (s, i)) << "  ";
        t << "\nForma " << FORMS[proc.form] << ", contorno " << CONTOURS[proc.contour];
        t << U ("\n\nACORDES DIATÓNICOS: ");
        for (int d = 0; d < 7; ++d) t << chordName (s, d) << " ";
        t << U ("\n\nCOMPATIBILIDAD (Camelot ") << camelot (parent, sc.minor ? "A" : "B") << ")\n"
          << "Relativa mayor/menor: " << n (parent) << " / " << n (parent + 9) << "m\n"
          << U ("Vecinas en quintas: ") << n (parent + 7) << " y " << n (parent + 5) << "\n"
          << "Paralela: " << n (s.key) << (sc.minor ? " mayor" : " menor")
          << U ("\n\nRitmo melodía: ") << g.melody << "\nRitmo bajo:    " << g.bass;
        auto part = juce::StringArray::fromTokens (U (GUIDE[s.genre]), "|", "");
        t << "\n\nCOMPLEMENTO\nTonos y tempo: " << part[0] << " / " << part[1] << " BPM (ajusta el tempo en tu DAW)"
          << "\nLead: " << part[2] << "\nAcordes: " << part[3] << "\nBajo: " << part[4] << "\nFX: " << part[5];
        info.setText (t);
        repaint();
    }

    HexProcessor& proc;
    juce::ComboBox key, scale, genre, sig, bars, mood, ref, melType, chords, voicing, bass;
    juce::TextButton advanced;
    juce::Array<int> refGenre;
    Settings draft;
    juce::ToggleButton autoBtn;
    int progIndex = -1, lastBlock = 0;
    juce::TextButton gen, play, save;
    DragButton drag[4];
    juce::TextEditor info;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<float> circle;
    juce::Rectangle<int> roll;
};

juce::AudioProcessorEditor* HexProcessor::createEditor() { return new HexEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HexProcessor(); }
