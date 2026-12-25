#include <juce_audio_utils/juce_audio_utils.h>
#include "DjampBrand.h"
#include "Arranger.h"
#include "Guide.h"
#include "Drums.h"

class HexProcessor : public juce::AudioProcessor
{
public:
    HexProcessor() : AudioProcessor (BusesProperties().withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                                                       .withOutput ("Out", juce::AudioChannelSet::stereo(), true)) { apply (settings); }

    Settings settings;
    std::vector<Note> notes;
    std::atomic<int> loops { 0 };
    int form = 0, contour = 0;
    std::atomic<bool> preview { false };
    std::atomic<double> bpm { 92.0 };

    std::atomic<double> playPos { -1.0 };
    DrumState drum;
    DrumSynth drumSynth;
    std::atomic<int> drumStep { -1 };
    template <typename Fn> void editDrums (Fn&& fn) { const juce::SpinLock::ScopedLockType l (lock); fn (drum); }
    std::atomic<bool> capturing { false };
    std::vector<Note> take;
    bool takeAligned = false;
    void startCapture()
    {
        const juce::SpinLock::ScopedLockType l (lock);
        take.clear(); take.reserve (2048); std::fill (std::begin (opened), std::end (opened), -1.0);
        preview = false; capturing = true;
    }
    std::vector<Note> stopCapture()
    {
        const juce::SpinLock::ScopedLockType l (lock);
        capturing = false; flush = true;
        return take;
    }
    std::vector<float> heardAudio;
    std::atomic<int> listenPos { -1 };
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().size() <= 2;
    }
    int edited = 0; // bit por canal editado a mano

    void apply (const Settings& s, int force = 30) // 30 = regenerar todas las partes
    {
        auto fresh = arrange (s);
        if (loopLength (s) != loopLength (settings)) edited = 0;
        const int keep = edited & ~force;
        const juce::SpinLock::ScopedLockType l (lock);
        auto kept = [keep] (const Note& n) { return (keep & (1 << n.channel)) != 0; };
        fresh.notes.erase (std::remove_if (fresh.notes.begin(), fresh.notes.end(), kept), fresh.notes.end());
        for (auto& n : notes) if (kept (n)) fresh.notes.push_back (n);
        edited = keep;
        if (s.genre != drum.genre || s.sig != drum.sig) drum.load (s.genre, s.sig);
        settings = s; notes = std::move (fresh.notes); form = fresh.form; contour = fresh.contour; flush = true;
    }

    template <typename Fn> void edit (int channel, Fn&& fn)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        fn (notes); edited |= 1 << channel; flush = true;
    }

    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        const int at = listenPos;
        if (at >= 0 && getTotalNumInputChannels() > 0)
        {
            const int take_ = juce::jmin (audio.getNumSamples(), (int) heardAudio.size() - at);
            if (take_ > 0)
            {
                std::copy (audio.getReadPointer (0), audio.getReadPointer (0) + take_, heardAudio.begin() + at);
                listenPos = at + take_;
            }
        }
        audio.clear(); incoming.clear(); incoming.swapWith (midi);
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

        const bool playing = (hostPlays || preview) && ! capturing;
        if (flush || (wasPlaying && ! playing)) { silence (midi); flush = false; }
        wasPlaying = playing;
        if (capturing) record (midi, audio.getNumSamples(), hostPlays, ppq);
        if (! playing) { internal = 0; playPos = -1.0; drumStep = -1; renderTones (audio); return; }

        const int n = audio.getNumSamples();
        const double perSample = bpm / 60.0 / getSampleRate(), block = n * perSample, len = loopLength (settings);
        const double now = hostPlays ? ppq : internal;
        internal += block;
        loops = (int) std::floor (now / len);
        playPos = std::fmod (juce::jmax (0.0, now), len);

        if (drum.on)
        {
            const int count = drum.steps * 2;
            const double cycle = count * 0.25;
            double pos = std::fmod (juce::jmax (0.0, now), cycle);
            drumStep = (int) (pos * 4);
            for (int i = 0; i < count; ++i)
            {
                double d = std::fmod (i * 0.25 - pos, cycle);
                if (d < 0) d += cycle;
                if (d >= block) continue;
                const int at = juce::jlimit (0, n - 1, (int) (d / perSample));
                for (int r = 0; r < 6; ++r)
                    if (drum.get (r, i))
                    {
                        midi.addEvent (juce::MidiMessage::noteOn (10, DRUM_NOTES[r], (juce::uint8) (i % 4 == 0 ? 112 : 88)), at);
                        midi.addEvent (juce::MidiMessage::noteOff (10, DRUM_NOTES[r]), juce::jmin (n - 1, at + 1));
                        drumSynth.wait[r] = at;
                    }
            }
        }
        else drumStep = -1;
        drumSynth.render (audio, getSampleRate());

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

        renderTones (audio);
    }

    juce::File writeMidi (int channel, juce::File file) const // 0 = todas las pistas
    {
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)));
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (SIGS[settings.sig].num, SIGS[settings.sig].den));
        juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
        for (int c = 1; c <= 4; ++c)
        {
            if (channel != 0 && channel != c) continue;
            juce::MidiMessageSequence track;
            static const char* const NAMES[] = { "Lead", "Acordes", "Bajo", "Contramelodia" };
            track.addEvent (juce::MidiMessage::textMetaEvent (3, NAMES[c - 1]));
            for (const auto& n : notes)
                if (n.channel == c)
                {
                    track.addEvent (juce::MidiMessage::noteOn (c, n.pitch, (juce::uint8) n.velocity), n.start * 960);
                    track.addEvent (juce::MidiMessage::noteOff (c, n.pitch), (n.start + n.length) * 960);
                }
            track.sort(); track.updateMatchedPairs(); mf.addTrack (track);
        }
        file.deleteFile();
        if (auto out = file.createOutputStream()) mf.writeTo (*out);
        return file;
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        juce::MemoryOutputStream o (data, false);
        Settings s = settings;
        for (int* v : fields (s)) o.writeInt (*v);
        o.writeInt (edited); o.writeInt ((int) notes.size()); // se guardan las ediciones
        for (auto& n : notes) { o.writeInt (n.channel); o.writeInt (n.pitch); o.writeInt (n.velocity); o.writeDouble (n.start); o.writeDouble (n.length); }
        o.writeInt (s.pattern);
        o.writeInt (drum.on ? 1 : 0);
        for (auto r : drum.rows) o.writeInt64 ((juce::int64) r);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size < 60) return;
        juce::MemoryInputStream in (data, (size_t) size, false);
        Settings s;
        for (int* v : fields (s)) *v = in.readInt();
        const int mask = in.readInt(), count = in.readInt();
        std::vector<Note> saved;
        for (int k = 0; k < juce::jmin (count, 20000) && ! in.isExhausted(); ++k)
        {
            Note n;
            n.channel = juce::jlimit (1, 4, in.readInt()); n.pitch = juce::jlimit (0, 127, in.readInt());
            n.velocity = juce::jlimit (1, 127, in.readInt()); n.start = in.readDouble(); n.length = in.readDouble();
            saved.push_back (n);
        }
        s.pattern = in.readInt(); // 0 en proyectos antiguos
        clamp (s);
        apply (s);
        if (! in.isExhausted()) // proyectos antiguos no traen batería
        {
            const bool on = in.readInt() != 0;
            uint64_t rows[6];
            for (auto& r : rows) r = (uint64_t) in.readInt64();
            editDrums ([&] (DrumState& d) { d.on = on; std::copy (rows, rows + 6, d.rows); });
        }
        if (mask == 0 || saved.empty()) return;
        const juce::SpinLock::ScopedLockType l (lock);
        notes = std::move (saved); edited = mask;
    }

    const juce::String getName() const override { return "Ghost Melody's"; }
    void prepareToPlay (double rate, int) override { listenPos = -1; heardAudio.assign ((size_t) (rate * 5.0), 0.0f); }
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

public:
    static std::array<int*, 17> fields (Settings& s)
    {
        return { &s.key, &s.scale, &s.genre, &s.sig, &s.bars, &s.mood, &s.prog, &s.melSeed, &s.bassSeed,
                 &s.melType, &s.chords, &s.voicing, &s.bassType, &s.energy, &s.lift, &s.part, &s.style };
    }
    static void clamp (Settings& s)
    {
        const int top[] = { 11, (int) SCALES.size() - 1, (int) GENRES.size() - 1, 4, 8, (int) MOODS.size() - 1, 3, 1000000, 1000001, 7, 4, 2, 5, 1, 1, 5, (int) std::size (STYLES) };
        int i = 0;
        for (int* v : fields (s)) { *v = juce::jlimit (i == 13 || i == 14 ? -1 : i == 4 ? 4 : 0, top[i], *v); ++i; }
        s.pattern = juce::jlimit (0, (int) std::size (PATTERNS), s.pattern);
    }
private:
    void renderTones (juce::AudioBuffer<float>& audio)
    {
        const int n = audio.getNumSamples();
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
    void record (juce::MidiBuffer& out, int n, bool hostPlays, double ppq)
    {
        const double perSample = bpm / 60.0 / getSampleRate(), from = hostPlays ? ppq : clock;
        clock += n * perSample;
        takeAligned = hostPlays;
        for (const auto meta : incoming)
        {
            const auto m = meta.getMessage();
            if (! m.isNoteOnOrOff()) continue;
            const int p = m.getNoteNumber();
            const double when = from + meta.samplePosition * perSample;
            out.addEvent (m, meta.samplePosition);
            if (m.isNoteOn()) { opened[p] = when; gain[p] = 0.1f; continue; }
            gain[p] = 0.0f;
            if (opened[p] >= 0 && take.size() < 2000) take.push_back ({ 1, p, 96, opened[p], juce::jmax (0.05, when - opened[p]) });
            opened[p] = -1.0;
        }
    }
    juce::MidiBuffer incoming;
    double clock = 0, opened[128] {};
    void silence (juce::MidiBuffer& m)
    {
        for (int c = 1; c <= 4; ++c) m.addEvent (juce::MidiMessage::allNotesOff (c), 0);
        std::fill (std::begin (gain), std::end (gain), 0.0f);
    }
    juce::SpinLock lock;
    bool flush = false, wasPlaying = false;
    double internal = 0, phase[128] {};
    float gain[128] {};
};

struct DragButton : brand::Button
{
    using brand::Button::Button;
    std::function<juce::File()> make;
    bool dragging = false;
    void mouseDown (const juce::MouseEvent& e) override { dragging = false; brand::Button::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent&) override
    {
        if (dragging) return;
        dragging = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (make().getFullPathName()), false, this);
    }
};

#include "UI.h"
#include "Taste.h"
#include "DrumUI.h"
#include "Capture.h"
#include "FxUI.h"

// Panel flotante de ajustes. Un clic fuera lo cierra.
class SettingsPanel : public juce::Component
{
public:
    SettingsPanel() { setVisible (false); }
    struct Field { juce::ComboBox* box; juce::String name; };
    std::vector<Field> fields;
    std::vector<juce::Component*> actions;
    std::function<void()> onClose;
    void add (juce::ComboBox& c, const juce::String& name)
    {
        c.setTitle (name); c.setColour (juce::ComboBox::backgroundColourId, brand::colour::field);
        fields.push_back ({ &c, name }); addAndMakeVisible (c);
    }
    void addAction (juce::Component& c) { actions.push_back (&c); addAndMakeVisible (c); }
    void resized() override
    {
        const int rows = ((int) fields.size() + 1) / 2, extra = ((int) actions.size() + 1) / 2;
        card = juce::Rectangle<int> (getWidth() - 16 - 480, 64, 480, 56 + rows * 66 + 12 + extra * 46 + 12);
        for (size_t i = 0; i < fields.size(); ++i)
        {
            const bool wide = i + 1 == fields.size() && i % 2 == 0;
            fields[i].box->setBounds (cell ((int) i, wide).translated (0, 56 + 20).withHeight (32));
        }
        for (size_t i = 0; i < actions.size(); ++i)
        {
            auto c = cell ((int) i, false);
            actions[i]->setBounds (c.getX(), card.getY() + 56 + rows * 66 + 12 + (int) (i / 2) * 46, c.getWidth(), 36);
        }
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.35f));
        juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 30, { 0, 10 }).drawForRectangle (g, card);
        brand::drawPanel (g, card.toFloat(), brand::colour::raised);
        g.setColour (brand::colour::text); g.setFont (brand::titleFont (17));
        g.drawText ("Ajustes", card.getX() + 20, card.getY() + 14, 200, 30, juce::Justification::centredLeft, false);
        g.setColour (brand::colour::muted); g.setFont (brand::bodyFont (12));
        for (auto& f : fields) g.drawText (f.name, f.box->getX(), f.box->getY() - 20, 200, 18, juce::Justification::centredLeft, false);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! card.contains (e.getPosition()) && onClose) onClose(); }
private:
    juce::Rectangle<int> cell (int i, bool wide) const
    {
        const int w = (card.getWidth() - 40 - 14) / 2;
        return { card.getX() + 20 + (i % 2) * (w + 14), card.getY() + (i / 2) * 66, wide ? card.getWidth() - 40 : w, 66 };
    }
    juce::Rectangle<int> card;
};

class HexEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HexEditor (HexProcessor& p) : AudioProcessorEditor (p), proc (p), roll (p), drums (p), fx (p),
        cards { { p, 1, "Melodía" }, { p, 2, "Acordes" }, { p, 3, "Bajo" } }
    {
        setLookAndFeel (&look);
        using namespace brand;

        // Barra superior
        play.setup (icon::play, "Escuchar / Parar"); play.setTint (juce::Colours::white);
        play.onClick = [this] { proc.preview = ! proc.preview; refreshPlay(); };
        previous.setup (icon::left, "Preset anterior"); previous.onClick = [this] { step (-1); };
        following.setup (icon::right, "Preset siguiente"); following.onClick = [this] { step (1); };
        browser.setTooltip ("Presets y favoritos"); browser.onClick = [this] { browse(); };
        like.setup (icon::heart, "Me gusta: guardar en favoritos"); like.onClick = [this] { vote (1); };
        dislike.setup (icon::cross, "No me gusta: evitar ideas parecidas"); dislike.onClick = [this] { vote (-1); };
        gen.setButtonText ("Generar"); gen.setTooltip (U ("Nueva melodía, acordes y bajo")); gen.onClick = [this] { change (4); };
        capture.setup (icon::record, U ("Capturar lo que tocas en esta pista")); capture.onClick = [this] { toggleCapture(); };
        suggest.setup (icon::spark, "Sugerencias para lo capturado"); suggest.onClick = [this] { suggestions(); };
        views[0].setup (icon::notes, U ("Melodía, acordes y bajo")); views[1].setup (icon::grid, "Drum Machine"); views[2].setup (icon::wave, "Sonido y FX");
        for (int i = 0; i < 3; ++i) { views[i].onClick = [this, i] { showView (i); }; addAndMakeVisible (views[i]); }
        gear.setup (icon::sliders, "Ajustes"); gear.onClick = [this] { openSettings (! settings.isVisible()); };
        for (auto* c : std::initializer_list<juce::Component*> { &play, &previous, &browser, &following, &like, &dislike, &gen, &capture, &gear }) addAndMakeVisible (c);
        addChildComponent (suggest);

        // Centro
        addAndMakeVisible (roll); addChildComponent (drums); addChildComponent (fx);
        info.setMultiLine (true); info.setReadOnly (true); info.setFont (bodyFont (14)); info.setLineSpacing (1.15f); addChildComponent (info);
        roll.onEdit = [this] { modified = true; refreshTitle(); repaintParts(); };
        drums.onStatus = [this] (const juce::String& s) { say (s); };
        fx.onMelody = [this] (const Sound& sound) {
            Settings s = proc.settings;
            s.melType = sound.melType; s.bassType = sound.bassType; s.lift = sound.lift; s.energy = sound.energy;
            s.melSeed = taste.bestSeed (s);
            proc.apply (s); edited(); showView (0);
        };

        // Izquierda
        for (auto& g : GENRES) genre.addItem (U (g.name), genre.getNumItems() + 1);
        for (auto& m : MOODS) mood.addItem (U (m.name), mood.getNumItems() + 1);
        genre.setTitle (U ("Género")); mood.setTitle (U ("Ánimo"));
        addAndMakeVisible (genre); addAndMakeVisible (mood);
        genre.onChange = [this] { // el género propone escala y compás
            const auto& g = GENRES[(size_t) genre.getSelectedId() - 1];
            scale.setSelectedId (g.scale + 1, juce::dontSendNotification);
            sig.setSelectedId (g.sig + 1, juce::dontSendNotification);
            progIndex = 0; clearStyle = true; read();
        };
        mood.onChange = [this] {
            const int want = MOODS[(size_t) mood.getSelectedId() - 1].scale, own = GENRES[(size_t) genre.getSelectedId() - 1].scale;
            scale.setSelectedId ((SCALES[(size_t) want].minor == SCALES[(size_t) own].minor ? want : own) + 1, juce::dontSendNotification);
            progIndex = 1; read();
        };
        guide.setIcon (icon::info); guide.setButtonText (U ("Guía de sonido y teoría")); guide.setTint (colour::ice);
        guide.onClick = [this] { showView (info.isVisible() ? 0 : 3); };
        addAndMakeVisible (guide);

        // Tarjetas
        for (int i = 0; i < 3; ++i)
        {
            cards[i].onSelect = [this, i] { roll.setPart (i + 1); showView (0); };
            cards[i].redo.onClick = [this, i] { change (i + 1); };
            cards[i].drag.make = [this, i] { return midiFile (i + 1); };
            addAndMakeVisible (cards[i]);
        }
        fill (cards[0].type, "Automática|Ascendente|Descendente|Arco|Ola|Sincopada|Notas largas|Arpegiada");
        fill (cards[2].type, "Según el género|Largo (808)|Octavas|Sincopado|Contratiempo|Caminante");
        for (int v = 0; v < 3; ++v) // cantidad y forma de los acordes en una sola lista: id = forma * 10 + cantidad + 1
        {
            static const char* const SHAPES[] = { "tríadas", "con 7ma", "abiertos" };
            cards[1].type.addSectionHeading (U (v == 0 ? "Tríadas" : v == 1 ? "Con 7ma" : "Abiertos"));
            for (int n = 0; n < 5; ++n)
                cards[1].type.addItem ((n == 0 ? juce::String (U ("Automáticos")) : juce::String (n) + (n == 1 ? " acorde" : " acordes")) + ", " + U (SHAPES[v]), v * 10 + n + 1);
        }
        cards[1].type.onChange = [this] { read(); };
        dragAll.setIcon (icon::grip); dragAll.setButtonText ("Arrastrar todo al DAW"); dragAll.make = [this] { return midiFile (0); };
        addAndMakeVisible (dragAll);

        // Ajustes
        for (auto* n : NOTE) key.addItem (n, key.getNumItems() + 1);
        for (auto& s : SCALES) scale.addItem (U (s.name), scale.getNumItems() + 1);
        for (auto& s : SIGS) sig.addItem (juce::String (s.num) + "/" + juce::String (s.den), sig.getNumItems() + 1);
        bars.addItem ("4 compases", 4); bars.addItem ("8 compases", 8);
        part.addItemList ({ "Loop", U ("Canción completa"), "Verso", "Pre-coro", "Coro", "Puente" }, 1);
        pattern.addItem ("Del estilo", 1);
        for (auto& p : PATTERNS) pattern.addItem (juce::String (p.name) + "   " + p.q, pattern.getNumItems() + 1);
        for (auto* c : { &key, &scale, &sig, &bars, &part, &pattern }) c->onChange = [this] { read(); };
        ref.setTextWhenNothingSelected ("Ninguna");
        int id = 1;
        for (int k = 0; k < (int) std::size (STYLES); ++k)
        {
            ref.addSectionHeading (U (STYLES[k].name));
            for (auto& a : juce::StringArray::fromTokens (U (STYLES[k].artists), "|", "")) { ref.addItem (a, id++); refGenre.add (k); }
        }
        ref.onChange = [this] { // la referencia carga el estilo completo
            if (ref.getSelectedId() == 0) return;
            const int k = refGenre[ref.getSelectedId() - 1];
            const auto& st = STYLES[k];
            Settings s = proc.settings;
            s.style = k + 1; s.genre = st.genre; s.scale = st.scale; s.sig = 0; s.prog = 0; s.chords = 0;
            s.voicing = 0; s.bassType = 0; s.melType = 0;
            proc.apply (s); edited();
            say ("Estilo " + U (st.name) + ": pon tu DAW en " + juce::String (st.bpm) + " BPM");
        };
        settings.add (key, "Tonalidad"); settings.add (scale, "Escala");
        settings.add (sig, U ("Compás")); settings.add (bars, U ("Duración"));
        settings.add (part, U ("Sección")); settings.add (pattern, U ("Patrón rítmico"));
        settings.add (ref, "Artista de referencia");
        autoBtn.setButtonText (U ("Melodía nueva sola (Auto)")); autoBtn.getProperties().set ("row", true);
        autoBtn.setMouseClickGrabsKeyboardFocus (false); autoBtn.setTooltip (U ("Cambia la melodía cada 2 vueltas mientras suena"));
        autoBtn.onClick = [this] { cards[0].redo.setToggleState (autoBtn.getToggleState(), juce::dontSendNotification); };
        advanced.setButtonText ("Modo avanzado"); advanced.setIcon (icon::right); advanced.onClick = [this] { ask (0); };
        mine.setButtonText (U ("Generar para mí")); mine.setIcon (icon::heart);
        mine.onClick = [this] {
            Settings s;
            if (! taste.forMe (s)) { say (U ("Primero marca alguna idea con Me gusta")); openSettings (false); return; }
            proc.apply (s); edited();
        };
        save.setButtonText ("Guardar .mid"); save.setIcon (icon::save); save.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser> ("Guardar MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("ghost_melodys.mid"), "*.mid");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                [this] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) proc.writeMidi (0, fc.getResult()); });
        };
        for (auto* c : std::initializer_list<juce::Component*> { &autoBtn, &advanced, &mine, &save }) settings.addAction (*c);
        settings.onClose = [this] { openSettings (false); };
        addChildComponent (settings);

        taste.load();
        startTimerHz (10);
        show(); showView (0); setSize (1140, 760); setWantsKeyboardFocus (false);
    }

    ~HexEditor() override { proc.capturing = false; setLookAndFeel (nullptr); }

    void resized() override
    {
        auto r = getLocalBounds().withTrimmedLeft (brand::stripWidth + 14).withTrimmedRight (16).withTrimmedBottom (16);
        auto top = r.removeFromTop (70).withTrimmedTop (16).withHeight (40);
        auto put = [&top] (juce::Component& c, int w, int gap) { c.setBounds (top.removeFromLeft (w)); top.removeFromLeft (gap); };
        put (play, 52, 8);
        browserArea = top.withWidth (300);
        put (previous, 36, 0); put (browser, 228, 0); put (following, 36, 8);
        put (like, 40, 2); put (dislike, 40, 10); put (gen, 136, 10); put (capture, 40, 2);
        gear.setBounds (top.removeFromRight (40)); top.removeFromRight (8);
        for (int i = 3; --i >= 0;) { views[i].setBounds (top.removeFromRight (40)); top.removeFromRight (4); }
        suggest.setBounds (top.removeFromLeft (40)); top.removeFromLeft (6);
        statusArea = top.withTrimmedRight (10);

        left = r.removeFromLeft (218); r.removeFromLeft (12);
        auto right = r.removeFromRight (230); r.removeFromRight (12);
        centre = r;
        for (auto* c : std::initializer_list<juce::Component*> { &roll, &drums, &fx, &info }) c->setBounds (centre.reduced (12, 10));
        info.setBounds (centre.reduced (16, 14));

        dragAll.setBounds (right.removeFromBottom (50)); right.removeFromBottom (10);
        const int h = (right.getHeight() - 20) / 3;
        for (auto& c : cards) { c.setBounds (right.removeFromTop (h)); right.removeFromTop (10); }

        auto l = left.reduced (14);
        circle = l.removeFromTop (190).toFloat();
        l.removeFromTop (34); genre.setBounds (l.removeFromTop (32));
        l.removeFromTop (38); mood.setBounds (l.removeFromTop (32));
        l.removeFromTop (38); chordsArea = l.removeFromTop (34);
        l.removeFromTop (16); theoryArea = l.removeFromTop (110);
        guide.setBounds (l.removeFromBottom (24));
        settings.setBounds (getLocalBounds());
    }

    void paint (juce::Graphics& g) override
    {
        using namespace brand;
        drawBackground (g, getLocalBounds());
        drawStrip (g, getHeight(), "GHOST MELODYS");
        drawPanel (g, browserArea.toFloat(), colour::panel);
        drawPanel (g, left.toFloat()); drawPanel (g, centre.toFloat());
        g.setColour (colour::soft); g.setFont (bodyFont (12.5f));
        g.drawFittedText (status, statusArea, juce::Justification::centredLeft, 2, 1.0f);

        auto label = [&g] (const juce::String& t, int x, int y) {
            g.setColour (colour::muted); g.setFont (bodyFont (12));
            g.drawText (t, x, y, 190, 18, juce::Justification::centredLeft, false);
        };
        label (U ("Género"), genre.getX(), genre.getY() - 21);
        label (U ("Ánimo"), mood.getX(), mood.getY() - 21);
        label (U ("Progresión"), chordsArea.getX(), chordsArea.getY() - 21);
        const auto& s = proc.settings;
        const int now = playingBar();
        for (int i = 0; i < 4; ++i)
        {
            const int bar = (now < 0 ? 0 : now / 4 * 4) + i;
            const auto box = juce::Rectangle<float> (chordsArea.getX() + i * 48.5f, (float) chordsArea.getY(), 44.5f, 34);
            drawPanel (g, box, bar == now ? colour::copper : colour::control);
            g.setColour (bar == now ? colour::ink : colour::copper); g.setFont (titleFont (13.5f));
            g.drawFittedText (chordInBar (proc.notes, s, bar), box.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.7f);
        }

        const auto& sc = SCALES[(size_t) s.scale];
        const int parent = (s.key - sc.parentOffset + 12) % 12;
        auto line = [&] (int y, const juce::String& name, const juce::StringArray& items) {
            label (name, theoryArea.getX(), theoryArea.getY() + y);
            g.setColour (colour::text); g.setFont (bodyFont (14));
            g.drawText (items.joinIntoString ("   "), theoryArea.getX(), theoryArea.getY() + y + 20, theoryArea.getWidth(), 20, juce::Justification::centredLeft, true);
        };
        juce::StringArray scaleNotes, friends;
        for (int st : sc.steps) scaleNotes.add (NOTE[(s.key + st) % 12]);
        const juce::String own = juce::String (NOTE[s.key]) + (sc.minor ? "m" : "");
        const int base = parent + (sc.minor ? 9 : 0);
        const juce::String suffix (sc.minor ? "m" : "");
        friends.add (sc.minor ? juce::String (NOTE[parent]) : juce::String (NOTE[(parent + 9) % 12]) + "m");
        for (int d : { 7, 5, 0 }) friends.add (NOTE[(base + d) % 12] + suffix);
        friends.removeString (own); friends.removeRange (3, friends.size());
        line (0, "Notas de la escala", scaleNotes);
        line (58, "Combina con (Camelot " + juce::String ((parent * 7 % 12 + 7) % 12 + 1) + (sc.minor ? "A)" : "B)"), friends);

        // Círculo de quintas
        const auto c = circle.getCentre();
        const float R = circle.getWidth() / 2 - 1, step = juce::MathConstants<float>::twoPi / 12;
        const int here = (parent * 7) % 12, mark = ((s.key + (sc.minor ? 3 : 0)) * 7) % 12;
        for (int i = 0; i < 12; ++i)
            for (int ring = 0; ring < 2; ++ring)
            {
                const float outer = ring == 0 ? R : R * 0.71f, inner = ring == 0 ? 0.74f : 0.62f;
                juce::Path w;
                w.addPieSegment (c.x - outer, c.y - outer, outer * 2, outer * 2, (i - 0.47f) * step, (i + 0.47f) * step, inner);
                const int dist = juce::jmin ((i - here + 12) % 12, (here - i + 12) % 12);
                const bool on = i == mark && ring == (sc.minor ? 1 : 0);
                g.setColour (on ? colour::ice : juce::Colour (dist == 0 ? 0xff33587cu : dist == 1 ? 0xff1d3854u : 0xff101f33u));
                g.fillPath (w);
                const float rad = outer * (1 + inner) / 2;
                g.setColour (on ? colour::ink : dist < 2 ? colour::text : colour::muted);
                g.setFont (bodyFont (ring == 0 ? 13.0f : 11.0f, on));
                g.drawText (juce::String (NOTE[(i * 7 + (ring == 0 ? 0 : 9)) % 12]) + (ring ? "m" : ""), juce::Rectangle<float> (36, 18).withCentre (
                    { c.x + rad * std::sin (i * step), c.y - rad * std::cos (i * step) }), juce::Justification::centred, false);
            }
        g.setColour (juce::Colours::white); g.setFont (titleFont (24));
        g.drawText (own, juce::Rectangle<float> (74, 30).withCentre ({ c.x, c.y - 6 }), juce::Justification::centred, false);
        g.setColour (colour::soft); g.setFont (bodyFont (11));
        g.drawFittedText (U (sc.name).upToFirstOccurrenceOf (" (", false, false), juce::Rectangle<float> (68, 24).withCentre ({ c.x, c.y + 18 }).toNearestInt(), juce::Justification::centredTop, 2, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override // clic en el círculo = cambiar tonalidad
    {
        const auto d = e.position - circle.getCentre();
        const float R = circle.getWidth() / 2, dist = d.getDistanceFromOrigin();
        if (dist > R || dist < R * 0.44f) return;
        const float a = std::atan2 (d.x, -d.y);
        const int i = (juce::roundToInt (a / (juce::MathConstants<float>::twoPi / 12)) + 12) % 12;
        const bool minor = dist < R * 0.72f;
        key.setSelectedId ((i * 7 + (minor ? 9 : 0)) % 12 + 1, juce::dontSendNotification);
        scale.setSelectedId (minor ? 6 : 1, juce::dontSendNotification);
        read();
    }

private:
    void fill (juce::ComboBox& c, const char* items)
    {
        c.addItemList (juce::StringArray::fromTokens (U (items), "|", ""), 1);
        c.onChange = [this] { read(); };
    }
    void say (const juce::String& s) { status = s; repaint (statusArea); }
    void repaintParts() { for (auto& c : cards) c.repaint(); repaint (left); }
    void edited() { modified = true; roll.fit(); show(); } // tras cambiar la idea
    void openSettings (bool open)
    {
        settings.setVisible (open); if (open) settings.toFront (false);
        gear.setToggleState (open, juce::dontSendNotification);
    }
    void refreshPlay()
    {
        if (play.getToggleState() == proc.preview.load()) return;
        play.setToggleState (proc.preview, juce::dontSendNotification);
        play.setIcon (proc.preview ? brand::icon::stop : brand::icon::play);
    }
    int playingBar() const { return proc.playPos < 0 ? -1 : (int) (proc.playPos / barBeats (proc.settings)); }
    juce::File midiFile (int channel) const
    {
        const auto& s = proc.settings;
        return proc.writeMidi (channel, juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("ghost_" + juce::String (channel) + "_" + juce::String (s.melSeed) + "_" + juce::String (s.prog) + "_" + juce::String (s.bassSeed) + ".mid"));
    }

    // Presets y favoritos: primero los presets, luego los favoritos del más nuevo al más viejo
    std::vector<int> favourites() const
    {
        std::vector<int> ids;
        for (int i = (int) taste.entries.size(); --i >= 0;) if (taste.entries[(size_t) i].vote > 0) ids.push_back (i);
        return ids;
    }
    juce::String nameOf (int index) const
    {
        const int count = (int) std::size (PRESETS);
        if (index < count) return U (PRESETS[index].name);
        const int i = favourites()[(size_t) (index - count)];
        const auto& e = taste.entries[(size_t) i];
        return juce::String (i + 1) + ". " + U (GENRES[(size_t) e.s.genre].name) + " en " + NOTE[e.s.key];
    }
    void load (int index)
    {
        const int count = (int) std::size (PRESETS);
        const auto favs = favourites();
        if (index < 0 || index >= count + (int) favs.size()) return;
        current = nameOf (index); currentIndex = index;
        if (index < count) usePreset (proc, PRESETS[index]);
        else
        {
            const auto e = taste.entries[(size_t) favs[(size_t) (index - count)]];
            proc.apply (e.s);
            proc.edit (1, [&] (std::vector<Note>& v) { v = e.notes; });
            proc.edited = 30; // conserva la versión guardada con sus ediciones
        }
        roll.fit(); modified = false; show();
    }
    void step (int by)
    {
        const int total = (int) std::size (PRESETS) + (int) favourites().size();
        load (currentIndex < 0 ? (by > 0 ? 0 : total - 1) : (currentIndex + by + total) % total);
    }
    void browse()
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&look);
        const int count = (int) std::size (PRESETS), total = count + (int) favourites().size();
        menu.addSectionHeader ("Presets");
        for (int i = 0; i < total; ++i)
        {
            if (i == count) menu.addSectionHeader ("Mis favoritos");
            menu.addItem (i + 1, nameOf (i), true, i == currentIndex);
        }
        juce::Component::SafePointer<HexEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&browser).withMinimumWidth (browser.getWidth()),
                            [safe] (int r) { if (safe != nullptr && r > 0) safe->load (r - 1); });
    }
    void refreshTitle() { browser.setButtonText (current.isEmpty() ? juce::String ("Elegir preset") : current + (modified ? " *" : "")); }

    void read()
    {
        Settings s = proc.settings;
        s.key = key.getSelectedId() - 1; s.scale = scale.getSelectedId() - 1; s.genre = genre.getSelectedId() - 1;
        s.sig = sig.getSelectedId() - 1; s.bars = bars.getSelectedId(); s.mood = mood.getSelectedId() - 1;
        s.part = part.getSelectedId() - 1;
        if (clearStyle) { s.style = 0; clearStyle = false; }
        s.pattern = pattern.getSelectedId() - 1;
        s.melType = cards[0].type.getSelectedId() - 1; s.bassType = cards[2].type.getSelectedId() - 1;
        const int c = cards[1].type.getSelectedId() - 1;
        s.chords = c % 10; s.voicing = c / 10;
        if (progIndex >= 0) { s.prog = progIndex; progIndex = -1; }
        proc.apply (s); edited();
    }

    void change (int what) // 1 melodía, 2 acordes, 3 bajo, 4 todo
    {
        auto& r = juce::Random::getSystemRandom();
        Settings s = proc.settings;
        if (what == 1 || what == 4) { taste.load(); s.melSeed = taste.bestSeed (s); }
        if (what == 2 || what == 4) s.prog = (s.prog + 1 + r.nextInt (3)) % 4;
        if (what == 3 || what == 4) s.bassSeed = 1 + r.nextInt (1000000);
        const int parts[] = { 0, 2 | 16, 4, 8, 30 };
        proc.apply (s, parts[what]); edited();
    }

    void showView (int v) // 0 piano roll, 1 batería, 2 sonido y FX, 3 guía
    {
        roll.setVisible (v == 0); drums.setVisible (v == 1); fx.setVisible (v == 2); info.setVisible (v == 3);
        for (int i = 0; i < 3; ++i) views[i].setToggleState (v == i, juce::dontSendNotification);
        for (int i = 0; i < 3; ++i) cards[i].setSelected (v == 0 && roll.part() == i + 1);
        say (U (v == 0 ? "Doble clic en el piano roll para crear o borrar una nota"
              : v == 1 ? "Clic en una casilla para editar. Suena por el canal MIDI 10" : ""));
    }
    void toggleCapture()
    {
        if (! proc.capturing)
        {
            proc.startCapture();
            capture.setup (brand::icon::stop, "Detener captura"); capture.setToggleState (true, juce::dontSendNotification);
            say (U ("Grabando: toca o reproduce un clip en esta pista"));
            return;
        }
        const auto take = proc.stopCapture();
        capture.setup (brand::icon::record, U ("Capturar lo que tocas en esta pista")); capture.setToggleState (false, juce::dontSendNotification);
        Analysis found;
        if (! analyze (take, beats(), proc.takeAligned, found)) { say (U ("No se captaron notas suficientes (mínimo 3)")); return; }
        heard = found; ideas = {}; suggest.setVisible (true);
        useCapture();
    }
    double beats() const { return barBeats (proc.settings); }
    juce::String chordsOf (int variant) const
    {
        Settings s = proc.settings;
        s.key = heard.key; s.scale = heard.minor ? 5 : 0;
        juce::String text;
        for (int d : harmonize (heard, beats(), variant)) text << chordName (s, d) << "  ";
        return text;
    }
    void useCapture()
    {
        Settings s = proc.settings;
        s.key = heard.key; s.scale = heard.minor ? 5 : 0; s.part = 0; s.bars = heard.bars; s.style = 0; s.prog = 0; s.chords = 0;
        const auto notes = buildCapture (heard, s, beats(), ideas);
        proc.apply (s);
        proc.edit (1, [&] (std::vector<Note>& v) { v = notes; });
        proc.edited = 30;
        current = {}; currentIndex = -1; showView (0); edited();
        say (juce::String ("Detectado: ") + NOTE[heard.key] + (heard.minor ? " menor" : " mayor") + ". Pulsa la estrella para ver sugerencias");
        info.setText (juce::String ("TU MELODIA: ") + NOTE[heard.key] + (heard.minor ? " menor" : " mayor")
                      + "\nACORDES: " + chordsOf (ideas.harmony) + "\n\n" + info.getText());
    }
    void suggestions()
    {
        if (heard.melody.empty()) { say ("Primero usa Capturar"); return; }
        juce::PopupMenu menu;
        menu.setLookAndFeel (&look);
        menu.addSectionHeader ("Acordes");
        menu.addItem (1, "A, fiel: " + chordsOf (0), true, ideas.harmony == 0);
        menu.addItem (2, "B, alternativa: " + chordsOf (1), true, ideas.harmony == 1);
        menu.addItem (3, "C, emotiva: " + chordsOf (2), true, ideas.harmony == 2);
        menu.addSectionHeader (U ("Melodía"));
        menu.addItem (4, "Corregir a la escala", true, ideas.inScale);
        menu.addItem (5, "Frase y respuesta", true, ideas.answer);
        menu.addItem (6, U ("Subir una octava"), true, ideas.octave == 1);
        menu.addSectionHeader ("Bajo");
        menu.addItem (7, U ("Siguiente patrón de bajo"));
        juce::Component::SafePointer<HexEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&suggest), [safe] (int r) {
            if (safe == nullptr || r == 0) return;
            auto& i = safe->ideas;
            if (r <= 3) i.harmony = r - 1;
            if (r == 4) i.inScale = ! i.inScale;
            if (r == 5) i.answer = ! i.answer;
            if (r == 6) i.octave = 1 - i.octave;
            if (r == 7) i.bass = (i.bass + 1) % 4;
            safe->useCapture();
        });
    }

    void vote (int v)
    {
        const bool ok = taste.add (v, proc.settings, proc.notes);
        say (ok ? juce::String (taste.count (1)) + " me gusta, " + juce::String (taste.count (-1)) + " descartadas"
                    : juce::String ("No se pudo guardar el voto"));
        // votar la misma idea cambia las posiciones: se vuelve a localizar por nombre al navegar
        if (currentIndex >= (int) std::size (PRESETS)) currentIndex = -1;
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
        menu.setLookAndFeel (&look);
        menu.addSectionHeader (U (Q[step][0]));
        int id = 1;
        for (auto& o : juce::StringArray::fromTokens (U (Q[step][1]), "|", "")) menu.addItem (id++, o);
        juce::Component::SafePointer<HexEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&advanced), [safe, step] (int r) {
            if (safe == nullptr || r == 0) return;
            auto& d = safe->draft;
            const int a = r - 1;
            if (step == 0) { d.energy = a - 1; d.bars = a == 2 ? 8 : 4; d.part = a == 1 ? 2 : a == 2 ? 4 : 0; }
            if (step == 1) { d.lift = a; if (a == 0) d.energy = juce::jmax (-1, d.energy - 1); }
            if (step == 2) d.melType = a;
            if (step == 3) d.chords = a;
            if (step == 4) { d.bassType = a; d.melSeed = juce::Random::getSystemRandom().nextInt (1000000); safe->proc.apply (d); safe->edited(); }
            else safe->ask (step + 1);
        });
    }

    void timerCallback() override // Auto: melodía nueva cada 2 vueltas
    {
        const int block = proc.loops / 2;
        if (autoBtn.getToggleState() && block != lastBlock && (proc.edited & 2) == 0) change (1);
        lastBlock = block;
        refreshPlay();
        if (const int bar = playingBar(); bar != lastBar) { lastBar = bar; repaint (chordsArea); }
    }

    void show()
    {
        const auto s = proc.settings;
        key.setSelectedId (s.key + 1, juce::dontSendNotification);   scale.setSelectedId (s.scale + 1, juce::dontSendNotification);
        genre.setSelectedId (s.genre + 1, juce::dontSendNotification); sig.setSelectedId (s.sig + 1, juce::dontSendNotification);
        bars.setSelectedId (s.bars, juce::dontSendNotification);
        part.setSelectedId (s.part + 1, juce::dontSendNotification);
        mood.setSelectedId (s.mood + 1, juce::dontSendNotification);
        pattern.setSelectedId (s.pattern + 1, juce::dontSendNotification);
        cards[0].type.setSelectedId (s.melType + 1, juce::dontSendNotification);
        cards[1].type.setSelectedId (s.voicing * 10 + s.chords + 1, juce::dontSendNotification);
        cards[2].type.setSelectedId (s.bassType + 1, juce::dontSendNotification);
        if (s.style == 0) ref.setSelectedId (0, juce::dontSendNotification);
        refreshTitle(); repaintParts();

        const auto& g = GENRES[(size_t) s.genre];
        const auto& sc = SCALES[(size_t) s.scale];
        const int parent = (s.key - sc.parentOffset + 12) % 12;
        auto n = [] (int pc) { return juce::String (NOTE[pc % 12]); };
        auto camelot = [&] (int pc, const char* l) { return juce::String ((pc * 7 % 12 + 7) % 12 + 1) + l; };

        juce::String t;
        if (s.style > 0)
            t << "ESTILO: " << U (STYLES[s.style - 1].name) << " (pon tu DAW en " << STYLES[s.style - 1].bpm << " BPM)\n";
        if (s.part == 1) t << "ESTRUCTURA (compases): Intro 4 > Verso 8 > Pre 4 > Coro 8 > Puente 4 > Coro 8\n";
        t << "NOTAS: ";
        for (int st : sc.steps) t << n (s.key + st) << " ";
        t << U ("\n\nPROGRESIÓN SUGERIDA: ");
        for (int i = 0; i < 4; ++i) t << chordName (s, s.style > 0 && s.prog == 0 ? STYLES[s.style - 1].prog[i % (s.chords == 0 ? 4 : s.chords)] : chordAt (s, i)) << "  ";
        t << U ("\nFrase: pregunta, respuesta, variación y cadencia");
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
        t << U ("\n\nEDITAR NOTAS\nArrastra una nota para moverla y su borde derecho para alargarla. Doble clic crea o borra. La rueda avanza por los compases.");
        info.setText (t);
        repaint();
    }

    brand::Look look;
    HexProcessor& proc;
    PianoRoll roll;
    DrumView drums;
    FxView fx;
    PartCard cards[3];
    SettingsPanel settings;
    juce::TextEditor info;
    using B = brand::Button;
    B play { B::filled }, previous, browser, following, like, dislike, gen { B::primary }, capture, suggest, views[3], gear;
    B guide { B::quiet }, advanced { B::row }, mine { B::row }, save { B::row };
    DragButton dragAll { B::filled };
    juce::ToggleButton autoBtn;
    juce::ComboBox key, scale, genre, sig, bars, mood, ref, part, pattern;
    juce::TooltipWindow tips { this, 600 };
    Analysis heard;
    Ideas ideas;
    Taste taste;
    Settings draft;
    juce::Array<int> refGenre;
    juce::String status, current;
    bool clearStyle = false, modified = false;
    int progIndex = -1, lastBlock = 0, lastBar = -1, currentIndex = -1;
    juce::Rectangle<int> left, centre, browserArea, statusArea, chordsArea, theoryArea;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<float> circle;
};

juce::AudioProcessorEditor* HexProcessor::createEditor() { return new HexEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HexProcessor(); }
