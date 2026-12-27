#include <juce_audio_utils/juce_audio_utils.h>
#include "DjampBrand.h"
#include "Arranger.h"
#include "Scenes.h"
#include "Guide.h"
#include "Sounds.h"
#include "Drums.h"
#include "Host.h"
#include "Export.h"

class HexProcessor : public juce::AudioProcessor
{
public:
    HexProcessor() : AudioProcessor (BusesProperties().withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                                                       .withOutput ("Out", juce::AudioChannelSet::stereo(), true)
                                                       .withOutput ("Melodia", juce::AudioChannelSet::stereo(), false).withOutput ("Acordes", juce::AudioChannelSet::stereo(), false)
                                                       .withOutput ("Bajo", juce::AudioChannelSet::stereo(), false).withOutput ("Contramelodia", juce::AudioChannelSet::stereo(), false)
                                                       .withOutput ("Bateria", juce::AudioChannelSet::stereo(), false)) { apply (settings); drum.on = false; }
    ~HexProcessor() override { alive.reset(); }

    Settings settings;
    std::vector<Note> notes;
    std::atomic<int> loops { 0 };
    std::atomic<bool> preview { false };
    std::atomic<double> bpm { 92.0 };

    std::atomic<double> playPos { -1.0 };
    DrumState drum;
    DrumPlayer drumPlayer;
    std::array<Slot, 4> slots;               // melodía, acordes, bajo y contramelodía
    float drumGain = 1; bool drumMute = false;
    bool follow = true;                      // los sonidos propios cambian solos con cada idea
    std::atomic<int> drumStep { -1 };
    template <typename Fn> void editDrums (Fn&& fn) { { const juce::SpinLock::ScopedLockType l (lock); fn (drum); } refreshBank(); }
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
        for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().size() <= 2;
    }
    int edited = 0; // bit por canal editado a mano

    // Gancho propio: lo editado o capturado en el loop, que la canción usa en coros y drops
    struct Hook { std::vector<Note> notes; int mask = 0; double beats = 0; } hook;
    Session session;
    std::atomic<double> seek { -1.0 }; // salto de la escucha, en negras
    bool scaleOnly = false; // piano roll en modo escala
    double windowScale = 0; bool compact = false; // 0 = el último tamaño usado

    void apply (const Settings& s, int force = 30) // 30 = regenerar todas las partes
    {
        if (loopLength (s) != loopLength (settings)) edited = 0;
        const int keep = edited & ~force;
        hook.mask &= ~force;
        auto fresh = compose (s);
        auto kept = [keep] (const Note& n) { return (keep & (1 << n.channel)) != 0; };
        fresh.erase (std::remove_if (fresh.begin(), fresh.end(), kept), fresh.end());
        for (auto& n : notes) if (kept (n)) fresh.push_back (n);
        commit (s, std::move (fresh), keep);
    }

    // Cambia la estructura sin perder trabajo. from[i] = sección anterior de la que sale la nueva sección i (-1 = nueva)
    void rearrange (const Settings& s, const std::vector<int>& from)
    {
        const auto old = settings;
        if (old.part == 0 && s.part == 1 && edited != 0)
        {
            hook = { {}, edited, loopLength (old) };
            for (auto& n : notes) if ((edited & (1 << n.channel)) != 0) hook.notes.push_back (n);
        }
        auto fresh = compose (s);
        int mask = s.part == 1 && old.part == 1 ? edited : 0;
        if (s.part == 0 && hook.mask != 0 && std::abs (hook.beats - loopLength (s)) < 0.01)
        {
            replace (fresh, hook.mask, 0, hook.beats, hook.notes, 0, hook.beats);
            mask = hook.mask; hook = {};
        }
        const double bar = SIGS[s.sig].num * 4.0 / SIGS[s.sig].den;
        Block now, was;
        for (int i = 0; i < (int) from.size() && blockNumber (s, i, now); ++i)
            if (from[(size_t) i] >= 0 && blockNumber (old, from[(size_t) i], was) && was.type == now.type)
                replace (fresh, 30, now.start * bar, now.bars * bar, notes, was.start * bar, was.bars * bar);
        commit (s, std::move (fresh), mask);
    }

    struct Snapshot { Settings s; std::vector<Note> notes; int edited; Hook hook; DrumState drum; };
    std::vector<Snapshot> past;
    void remember()
    {
        past.push_back ({ settings, notes, edited, hook, drum });
        if (past.size() > 40) past.erase (past.begin());
    }
    bool undo()
    {
        if (past.empty()) return false;
        auto p = std::move (past.back()); past.pop_back();
        hook = p.hook;
        commit (p.s, std::move (p.notes), p.edited);
        editDrums ([&] (DrumState& d) { d = p.drum; });
        return true;
    }

private:
    std::vector<Note> compose (const Settings& s) const
    {
        auto fresh = arrange (s).notes;
        Block b;
        const double bar = SIGS[s.sig].num * 4.0 / SIGS[s.sig].den;
        if (s.part == 1 && hook.mask != 0 && hook.beats > 0)
            for (int i = 0; blockNumber (s, i, b); ++i)
                if (b.type == secChorus || b.type == secDrop) replace (fresh, hook.mask, b.start * bar, b.bars * bar, hook.notes, 0, hook.beats);
        return fresh;
    }
    // sustituye un tramo por otro, repitiéndolo si es más corto
    static void replace (std::vector<Note>& v, int mask, double at, double beats, const std::vector<Note>& source, double from, double length)
    {
        auto in = [&] (const Note& n, double a, double len) { return (mask & (1 << n.channel)) != 0 && n.start >= a - 0.01 && n.start < a + len - 0.01; };
        v.erase (std::remove_if (v.begin(), v.end(), [&] (const Note& n) { return in (n, at, beats); }), v.end());
        for (double t = 0; t < beats - 0.01; t += length)
            for (auto n : source)
                if (in (n, from, length) && n.start - from + t < beats - 0.01)
                {
                    n.start += at + t - from; n.length = juce::jmin (n.length, at + beats - n.start);
                    v.push_back (n);
                }
    }
    void commit (const Settings& s, std::vector<Note> fresh, int mask)
    {
        {
            const juce::SpinLock::ScopedLockType l (lock);
            edited = mask;
            if (s.genre != drum.genre || s.sig != drum.sig) drum.load (s.genre, s.sig);
            settings = s; notes.swap (fresh); flush = true;
        }
        refreshBank();
        if (follow) wearScene();
    }
    void refreshBank() // prepara fuera del cerrojo y cambia de golpe
    {
        const double rate = getSampleRate();
        if (rate <= 0) return;
        juce::String key (rate); for (auto& t : drum.sample) for (int x : t) key << "," << x; for (auto& f : drum.file) key << "," << f;
        if (key == bankKey) return;
        bankKey = key;
        auto fresh = DrumPlayer::build (drum.sample, drum.file, rate);
        const juce::SpinLock::ScopedLockType l (lock);
        drumPlayer.stop(); drumPlayer.bank.swap (fresh);
    }
public:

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

        const int n = audio.getNumSamples();
        const bool playing = (hostPlays || preview) && ! capturing;
        if (flush || (wasPlaying && ! playing)) { silence (midi); flush = false; }
        wasPlaying = playing;
        if (capturing) record (midi, n, hostPlays, ppq);
        if (! playing) { internal = 0; playPos = -1.0; drumStep = -1; mix (audio); return; }

        const double perSample = bpm / 60.0 / getSampleRate(), block = n * perSample, len = loopLength (settings);
        if (const double to = seek.exchange (-1.0); to >= 0 && ! hostPlays) { internal = to; silence (midi); }
        const double now = hostPlays ? ppq : internal;
        internal += block;
        loops = (int) std::floor (now / len);
        playPos = std::fmod (juce::jmax (0.0, now), len);

        if (drum.on)
        {
            const double pos = juce::jmax (0.0, now);
            const int total = juce::jmax (1, juce::roundToInt (len * 4));
            drumStep = (int) (pos * 4) % (settings.part == 1 ? total : drum.steps * 2);
            for (juce::int64 k = (juce::int64) std::ceil (pos * 4 - 1e-7); k * 0.25 < pos + block - 1e-7; ++k)
            {
                const int at = juce::jlimit (0, n - 1, (int) ((k * 0.25 - pos) / perSample));
                const int step = settings.part == 1 ? (int) (k % total) : (int) (k % (drum.steps * 2));
                Block b; const int which = drumPattern (drum, settings, step, b);
                for (int r = 0; r < DRUMS; ++r)
                    if (const int v = drumHit (drum, settings, r, step); v > 0)
                    {
                        midi.addEvent (juce::MidiMessage::noteOn (10, DRUM_NOTES[r], (juce::uint8) v), at);
                        midi.addEvent (juce::MidiMessage::noteOff (10, DRUM_NOTES[r]), juce::jmin (n - 1, at + 1));
                        drumPlayer.hit (which, r, v, at);
                    }
            }
        }
        else drumStep = -1;

        auto offset = [&] (double t) { double d = std::fmod (t - now, len); return d < 0 ? d + len : d; };
        for (const bool on : { false, true }) // primero note-off
            for (const auto& nt : notes)
            {
                const double d = offset (on ? nt.start : nt.start + nt.length);
                if (d >= block) continue;
                const int at = juce::jlimit (0, n - 1, (int) (d / perSample));
                midi.addEvent (on ? juce::MidiMessage::noteOn (nt.channel, nt.pitch, (juce::uint8) nt.velocity)
                                  : juce::MidiMessage::noteOff (nt.channel, nt.pitch), at);
                auto& slot = slots[(size_t) nt.channel - 1];
                if (on) slot.on (nt.pitch, nt.velocity, at); else slot.off (nt.pitch, at);
            }
        mix (audio);
    }

    //============================== producción
    void wearScene() // pone los sonidos propios de la escena; no toca las partes con un VST
    {
        const auto& scene = SCENES[sceneOf (settings)];
        const char* const want[] = { scene.lead, scene.chords, scene.bass, scene.answer };
        for (size_t i = 0; i < 4; ++i) if (slots[i].choice.plugin.isEmpty()) setPatch ((int) i, patchNamed (want[i]));
    }
    void setPatch (int part, int patch) { const juce::SpinLock::ScopedLockType l (lock); auto& s = slots[(size_t) part]; s.patch = patch; s.synth.setPatch (patch); }
    void useOwn (int part, int patch) // vuelve a un sonido propio
    {
        swapVst (part, {}, {}); slots[(size_t) part].error = {}; setPatch (part, patch);
    }
    bool useVst (int part, const Choice& c) // abre el VST; si falla se queda el sonido propio
    {
        auto& s = slots[(size_t) part];
        if (s.vst != nullptr && s.choice.plugin == c.plugin) { Library::apply (*s.vst, c); s.choice = c; s.error = {}; return true; }
        juce::String error;
        auto made = Library::open (c.plugin, c.xml, rateOr(), juce::jmax (64, getBlockSize()), error);
        const bool ok = made != nullptr;
        if (ok) { Library::notePrograms (*made, c.plugin); made->setPlayHead (getPlayHead()); Library::apply (*made, c); }
        swapVst (part, std::move (made), ok ? c : keepMissing ? c : Choice());
        s.error = ok ? juce::String() : juce::File::createFileWithoutCheckingPath (c.plugin).getFileNameWithoutExtension() + ": " + (error.isEmpty() ? juce::String ("no se pudo abrir") : error);
        return ok;
    }
    // Un sonido para cada parte según la escena: primero los del usuario que se parezcan, si no los propios
    void autoProduce (Library& lib, bool mine)
    {
        const auto& scene = SCENES[sceneOf (settings)];
        const char* const want[] = { scene.lead, scene.chords, scene.bass, scene.answer };
        Dice d (juce::Random::getSystemRandom().nextInt64());
        for (int i = 0; i < 4; ++i)
        {
            const int patch = patchNamed (want[i]); Choice c;
            if (mine && lib.pick (i + 1, PATCHES[patch].words, d, c)) { setPatch (i, patch); if (useVst (i, c)) continue; }
            const auto error = slots[(size_t) i].error; useOwn (i, patch); slots[(size_t) i].error = error;
        }
        editDrums ([] (DrumState& x) { x.on = true; });
    }

    //============================== audio por pistas
    double rateOr() const { return getSampleRate() > 0 ? getSampleRate() : 44100.0; }
    // Una parte (0-3) o una pieza de batería (4 + pieza), a la velocidad que dé el equipo. El loop sale cerrado: su cola vuelve al principio
    juce::AudioBuffer<float> renderPart (int which)
    {
        const double rate = rateOr(), len = loopLength (settings), perSample = bpm / 60.0 / rate;
        const int body = juce::roundToInt (len / perSample), tail = (int) (rate * 3), chunk = juce::jmax (64, juce::jmin (512, getBlockSize() > 0 ? getBlockSize() : 512));
        const bool loop = settings.part != 1;
        juce::AudioBuffer<float> out (2, body + tail); out.clear();
        const juce::SpinLock::ScopedLockType l (lock); // el directo calla mientras tanto
        if (which < 4)
        {
            auto& slot = slots[(size_t) which];
            auto own = std::make_unique<PartSynth>(); own->prepare (rate); own->setPatch (slot.patch);
            juce::AudioBuffer<float> a (juce::jmax (2, slot.audio.getNumChannels()), chunk); juce::MidiBuffer m;
            slot.allOff(); if (slot.vst != nullptr) { slot.vst->setNonRealtime (true); slot.vst->reset(); }
            for (int at = 0; at < body + tail; at += chunk)
            {
                const int n = juce::jmin (chunk, body + tail - at); m.clear(); a.clear();
                for (const bool on : { false, true })
                    for (auto& x : notes)
                    {
                        if (x.channel != which + 1) continue;
                        const int when = juce::roundToInt ((on ? juce::jmax (0.0, x.start) : juce::jmin (len, x.start + x.length)) / perSample) - at;
                        if (when >= 0 && when < n) m.addEvent (on ? juce::MidiMessage::noteOn (1, x.pitch, (juce::uint8) x.velocity) : juce::MidiMessage::noteOff (1, x.pitch), when);
                    }
                if (slot.vst != nullptr) { juce::AudioBuffer<float> v (a.getArrayOfWritePointers(), a.getNumChannels(), n); slot.vst->processBlock (v, m); if (slot.vst->getTotalNumOutputChannels() == 1) a.copyFrom (1, 0, a, 0, 0, n); }
                else own->render (a.getWritePointer (0), a.getWritePointer (1), n, m, bpm);
                for (int c = 0; c < 2; ++c) out.addFrom (c, at, a, c, 0, n, slot.gain);
            }
            if (slot.vst != nullptr) { slot.vst->reset(); slot.vst->setNonRealtime (false); }
        }
        else
        {
            drumPlayer.stop();
            const int steps = juce::roundToInt (len * 4);
            for (int k = 0; k < steps; ++k)
            {
                const int at = juce::roundToInt (k * 0.25 / perSample), n = (k + 1 == steps ? body + tail : juce::roundToInt ((k + 1) * 0.25 / perSample)) - at;
                Block b; const int step = settings.part == 1 ? k : k % (drum.steps * 2), pattern = drumPattern (drum, settings, step, b);
                if (const int v = drumHit (drum, settings, which - 4, step); v > 0) drumPlayer.hit (pattern, which - 4, v, 0);
                drumPlayer.render (out.getWritePointer (0, at), out.getWritePointer (1, at), n);
            }
            drumPlayer.stop(); out.applyGain (drumGain);
        }
        if (loop) { for (int c = 0; c < 2; ++c) out.addFrom (c, 0, out, c, body, juce::jmin (tail, body)); out.setSize (2, body, true); }
        return out;
    }
    // Prepara el envío: pistas con notas y audio en una carpeta temporal. midiToo = notas aunque no haya VST
    SendJob makeJob (bool audioForAll, bool midiToo, bool audioToo = true)
    {
        SendJob j; j.bpm = bpm; j.beats = loopLength (settings); j.rate = rateOr(); j.num = SIGS[settings.sig].num; j.den = SIGS[settings.sig].den;
        const auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Ghost Melodys/" + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H%M%S")); if (audioToo) dir.createDirectory();
        static const char* const ROLE[] = { "lead", "chords", "bass", "answer" };
        static const char* const COLOURS[] = { "#8fd0f7", "#e0a177", "#8f93f0", "#c3cfdd" };
        auto audio = [&] (int which, const juce::String& name, const char* colour) {
            const auto a = renderPart (which); if (a.getMagnitude (0, a.getNumSamples()) < 0.0005f) return;
            SendTrack t; t.name = name; t.colour = colour; t.samples = a.getNumSamples(); t.wav = dir.getChildFile (juce::File::createLegalFileName (name) + ".wav");
            if (writeWav (t.wav, a, j.rate)) j.tracks.push_back (t);
        };
        for (int i = 0; i < 4; ++i)
        {
            auto& s = slots[(size_t) i]; std::vector<Note> own;
            for (auto& n : notes) if (n.channel == i + 1) own.push_back (n);
            if (own.empty()) continue;
            const bool vst = s.vst != nullptr;
            if (midiToo)
            {
                SendTrack t; t.name = U (PART_NAMES[i]) + (vst || ! audioToo ? " - " + s.name() : juce::String (" (notas)")); t.notes = own; t.role = ROLE[i]; t.words = PATCHES[s.patch].words; t.colour = COLOURS[i];
                if (vst) { const auto d = s.vst->getPluginDescription(); t.vst = d.name; t.vendor = d.manufacturerName; PresetReader r; s.vst->getExtensions (r); t.preset = r.data; t.uid = r.uid(); }
                j.tracks.push_back (t);
            }
            if (audioToo && (audioForAll || ! vst)) audio (i, U (PART_NAMES[i]) + " - " + s.name(), COLOURS[i]);
        }
        if (drum.on)
            for (int r = 0; r < DRUMS; ++r)
            {
                std::vector<Note> hits; const int steps = juce::roundToInt (j.beats * 4);
                for (int k = 0; k < steps; ++k) if (const int v = drumHit (drum, settings, r, settings.part == 1 ? k : k % (drum.steps * 2)); v > 0) hits.push_back ({ 5 + r, DRUM_NOTES[r], v, k * 0.25, 0.23 });
                if (hits.empty()) continue;
                if (midiToo) { SendTrack t; t.name = U (DRUM_NAMES[r]) + (audioToo ? " (notas)" : ""); t.notes = hits; t.kit = U (KITS[drum.kit].name); t.colour = "#7f95af"; j.tracks.push_back (t); }
                if (audioToo) audio (4 + r, U (DRUM_NAMES[r]), "#7f95af");
            }
        return j;
    }

    // 0 = todas las pistas, con la batería si está activa. from y to en negras (to < 0 = hasta el final)
    juce::File writeMidi (int channel, juce::File file, double from = 0, double to = -1) const
    {
        if (to < 0) to = loopLength (settings);
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)));
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (SIGS[settings.sig].num, SIGS[settings.sig].den));
        const double bar = SIGS[settings.sig].num * 4.0 / SIGS[settings.sig].den;
        Block b;
        if (settings.part == 1) // marcadores de sección
            for (int i = 0; blockNumber (settings, i, b); ++i)
                if (b.start * bar >= from - 0.01 && b.start * bar < to - 0.01) seq.addEvent (juce::MidiMessage::textMetaEvent (6, SECTIONS[b.type].name), (b.start * bar - from) * 960);
        juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
        for (int c = 1; c <= 4; ++c)
        {
            if (channel != 0 && channel != c) continue;
            juce::MidiMessageSequence track;
            static const char* const NAMES[] = { "Lead", "Acordes", "Bajo", "Contramelodia" };
            track.addEvent (juce::MidiMessage::textMetaEvent (3, NAMES[c - 1]));
            for (const auto& n : notes)
                if (n.channel == c && n.start >= from - 0.01 && n.start < to - 0.01)
                {
                    track.addEvent (juce::MidiMessage::noteOn (c, n.pitch, (juce::uint8) n.velocity), (n.start - from) * 960);
                    track.addEvent (juce::MidiMessage::noteOff (c, n.pitch), (juce::jmin (to, n.start + n.length) - from) * 960);
                }
            track.addEvent (juce::MidiMessage::endOfTrack(), (to - from) * 960);
            track.sort(); track.updateMatchedPairs(); mf.addTrack (track);
        }
        if (channel == 0 && drum.on) for (auto& track : drumTracks (drum, settings, from, to)) mf.addTrack (track);
        file.deleteFile();
        if (auto out = file.createOutputStream()) mf.writeTo (*out);
        return file;
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        juce::MemoryOutputStream o (data, false);
        Settings s = settings;
        for (int* v : fields (s)) o.writeInt (*v);
        o.writeInt (edited); writeNotes (o, notes); // siempre: el motor puede cambiar entre versiones
        o.writeInt (s.pattern);
        o.writeInt (drum.on ? 1 : 0);
        for (int r = 0; r < 6; ++r) o.writeInt64 ((juce::int64) drum.rows[1][r]); // lo que leían las versiones anteriores
        o.writeInt (STATE_2); o.writeString (writeSong (s));
        o.writeInt (hook.mask); o.writeDouble (hook.beats); writeNotes (o, hook.notes);
        o.writeDouble (windowScale); o.writeBool (compact);
        juce::XmlElement x ("PRODUCCION"); // lo nuevo, en texto: admite añadidos sin romper lo guardado
        x.setAttribute ("sigue", follow); x.setAttribute ("soloEscala", scaleOnly); x.setAttribute ("bateria", drumGain); x.setAttribute ("silencioBateria", drumMute);
        for (auto& slot : slots)
        {
            const auto c = slot.stored(); auto* e = x.createNewChildElement ("PARTE");
            e->setAttribute ("propio", slot.patch); e->setAttribute ("nivel", slot.gain); e->setAttribute ("silencio", slot.mute);
            if (c.plugin.isNotEmpty()) { e->setAttribute ("name", c.name); e->setAttribute ("path", c.plugin); e->setAttribute ("desc", c.xml); e->setAttribute ("state", c.state); }
        }
        auto* d = x.createNewChildElement ("BATERIA"); d->setAttribute ("kit", drum.kit); d->setAttribute ("tab", drum.tab);
        for (int r = 0; r < DRUMS; ++r)
        {
            auto* e = d->createNewChildElement ("PIEZA");
            for (int k = 0; k < 2; ++k) { e->setAttribute ("patron" + juce::String (k), juce::String ((juce::int64) drum.rows[k][r])); e->setAttribute ("muestra" + juce::String (k), drum.sample[k][r]); }
            e->setAttribute ("archivo", drum.file[r]);
        }
        o.writeInt (STATE_3); o.writeString (x.toString (juce::XmlElement::TextFormat().singleLine()));
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size < 60) return;
        juce::MemoryInputStream in (data, (size_t) size, false);
        Settings s;
        for (int* v : fields (s)) *v = in.readInt();
        const int mask = in.readInt();
        auto saved = readNotes (in);
        s.pattern = in.readInt(); // 0 en proyectos antiguos
        const bool drums = ! in.isExhausted(); // los más antiguos no traen batería
        bool on = false; uint64_t rows[6] {};
        if (drums) { on = in.readInt() != 0; for (auto& r : rows) r = (uint64_t) in.readInt64(); }
        Hook h; std::unique_ptr<juce::XmlElement> more;
        if (! in.isExhausted() && in.readInt() == STATE_2)
        {
            readSong (s, in.readString());
            h.mask = in.readInt() & 30; h.beats = in.readDouble(); h.notes = readNotes (in);
            windowScale = juce::jlimit (0.0, 2.0, in.readDouble()); compact = in.readBool();
            if (! in.isExhausted() && in.readInt() == STATE_3) more = juce::parseXML (in.readString());
        }
        else { s.songCount = 6; s.song = { { 1, 2, 3, 4, 5, 4 } }; } // la única estructura que había
        clamp (s);
        hook = h;
        if (saved.empty()) saved = compose (s);
        follow = more != nullptr && more->getBoolAttribute ("sigue"); // un proyecto antiguo conserva su sonido
        commit (s, std::move (saved), mask);
        past.clear();
        if (drums) editDrums ([&] (DrumState& d) { d.on = on; for (auto& t : d.rows) { std::copy (rows, rows + 6, t); t[6] = t[7] = 0; } });
        if (more != nullptr) readProduction (*more);
    }
    static juce::String writeSong (const Settings& s) // estructura y acordes propios, en texto
    {
        juce::String t;
        for (int i = 0; i < s.songCount; ++i) t << (int) s.song[(size_t) i] << ",";
        t << "/";
        for (int i = 0; i < s.planCount; ++i) t << (int) s.plan[(size_t) i] << ",";
        t << "/" << s.motif << "," << s.weird << "," << s.scene;
        return t;
    }
    static void readSong (Settings& s, const juce::String& t)
    {
        auto song = juce::StringArray::fromTokens (t.upToFirstOccurrenceOf ("/", false, false), ",", ""), rest = juce::StringArray::fromTokens (t.fromFirstOccurrenceOf ("/", false, false), "/", "");
        auto plan = juce::StringArray::fromTokens (rest[0], ",", "");
        const auto extra = juce::StringArray::fromTokens (rest[1], ",", ""); // vacío en proyectos anteriores
        song.removeEmptyStrings(); plan.removeEmptyStrings();
        if (! song.isEmpty()) s.songCount = juce::jmin (song.size(), (int) s.song.size());
        for (int i = 0; i < juce::jmin (song.size(), (int) s.song.size()); ++i) s.song[(size_t) i] = (uint8_t) juce::jlimit (0, 255, song[i].getIntValue());
        s.planCount = juce::jmin (plan.size(), (int) s.plan.size());
        for (int i = 0; i < s.planCount; ++i) s.plan[(size_t) i] = (int8_t) juce::jlimit (0, 6, plan[i].getIntValue());
        s.motif = juce::jlimit (0, (int) MOTIFS.size() - 1, extra[0].getIntValue()); s.weird = juce::jlimit (0, 2, extra[1].getIntValue());
        s.scene = juce::jlimit (0, SCENE_COUNT, extra[2].getIntValue());
    }

    const juce::String getName() const override { return "Ghost Melody's"; }
    void prepareToPlay (double rate, int block) override
    {
        listenPos = -1; heardAudio.assign ((size_t) (rate * 5.0), 0.0f);
        { const juce::SpinLock::ScopedLockType l (lock); for (auto& s : slots) s.prepare (rate, block); drumAudio.setSize (2, block); }
        refreshBank();
    }
    void releaseResources() override {}
    std::function<void (int)> onVstClosing;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3; }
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
        const int top[] = { 11, (int) SCALES.size() - 1, (int) GENRES.size() - 1, 4, 8, (int) MOODS.size() - 1, PROGRESSIONS - 1, 1000000, 1000001, 7, 4, 4, 5, 1, 1, 8, (int) std::size (STYLES) };
        int i = 0;
        for (int* v : fields (s)) { *v = juce::jlimit (i == 13 || i == 14 ? -1 : i == 4 ? 4 : 0, top[i], *v); ++i; }
        s.pattern = juce::jlimit (0, (int) std::size (PATTERNS), s.pattern);
        s.songCount = juce::jlimit (1, (int) s.song.size(), s.songCount);
        for (auto& b : s.song) if (b % 16 < 1 || b % 16 >= secTypes) b = secVerse;
    }
private:
    void readProduction (const juce::XmlElement& x)
    {
        drumGain = juce::jlimit (0.0f, 2.0f, (float) x.getDoubleAttribute ("bateria", 1)); drumMute = x.getBoolAttribute ("silencioBateria"); scaleOnly = x.getBoolAttribute ("soloEscala");
        int part = 0;
        for (auto* e : x.getChildWithTagNameIterator ("PARTE"))
        {
            if (part >= 4) break;
            auto& slot = slots[(size_t) part];
            slot.gain = juce::jlimit (0.0f, 2.0f, (float) e->getDoubleAttribute ("nivel", 1)); slot.mute = e->getBoolAttribute ("silencio");
            setPatch (part, juce::jlimit (0, PATCH_COUNT - 1, e->getIntAttribute ("propio")));
            Choice c; c.name = e->getStringAttribute ("name"); c.plugin = e->getStringAttribute ("path"); c.xml = e->getStringAttribute ("desc"); c.state = e->getStringAttribute ("state");
            if (c.plugin.isEmpty()) swapVst (part, {}, {});
            else
            {
                { const juce::SpinLock::ScopedLockType l (lock); slot.choice = c; } // aunque falte el VST, el proyecto no lo pierde
                juce::MessageManager::callAsync ([this, part, c, w = std::weak_ptr<int> (alive)] { if (! w.expired()) { keepMissing = true; useVst (part, c); keepMissing = false; } });
            }
            ++part;
        }
        if (auto* d = x.getChildByName ("BATERIA"))
            editDrums ([&] (DrumState& s) {
                s.kit = juce::jlimit (0, KIT_COUNT - 1, d->getIntAttribute ("kit")); s.tab = d->getIntAttribute ("tab", 1) == 0 ? 0 : 1; int r = 0;
                for (auto* e : d->getChildIterator())
                {
                    if (r >= DRUMS) break;
                    for (int k = 0; k < 2; ++k) { s.rows[k][r] = (uint64_t) e->getStringAttribute ("patron" + juce::String (k)).getLargeIntValue(); s.sample[k][r] = e->getIntAttribute ("muestra" + juce::String (k)); }
                    s.file[r++] = e->getStringAttribute ("archivo");
                }
            });
    }
    void swapVst (int part, std::unique_ptr<juce::AudioPluginInstance> fresh, const Choice& c)
    {
        auto& s = slots[(size_t) part];
        if (onVstClosing) onVstClosing (part); // su ventana se cierra antes que él
        const juce::SpinLock::ScopedLockType l (lock);
        s.allOff(); s.midi.clear(); s.vst.swap (fresh); s.choice = c; s.size (juce::jmax (64, getBlockSize()));
    } // el anterior se destruye aquí, ya sin el cerrojo
    void mix (juce::AudioBuffer<float>& audio) // cada parte a su salida propia si el DAW la activó; si no, a la general
    {
        const int n = audio.getNumSamples();
        auto main = getBusBuffer (audio, false, 0);
        auto target = [&] (int part) { auto* bus = getBus (false, 1 + part); return bus != nullptr && bus->isEnabled() ? getBusBuffer (audio, false, 1 + part) : main; };
        for (int i = 0; i < 4; ++i)
        {
            auto& s = slots[(size_t) i];
            s.render (n, bpm);
            if (s.mute) continue;
            auto to = target (i);
            for (int c = 0; c < juce::jmin (2, to.getNumChannels()); ++c) to.addFrom (c, 0, s.audio, c, 0, n, s.gain);
        }
        drumAudio.setSize (2, n, false, false, true); drumAudio.clear();
        drumPlayer.render (drumAudio.getWritePointer (0), drumAudio.getWritePointer (1), n);
        if (drumMute) return;
        auto to = target (4);
        for (int c = 0; c < juce::jmin (2, to.getNumChannels()); ++c) to.addFrom (c, 0, drumAudio, c, 0, n, drumGain);
    }
    std::shared_ptr<int> alive = std::make_shared<int> (0);
    bool keepMissing = false; juce::String bankKey; juce::AudioBuffer<float> drumAudio;
    static constexpr int STATE_2 = 0x474d3032, STATE_3 = 0x474d3033;
    static void writeNotes (juce::OutputStream& o, const std::vector<Note>& v)
    {
        o.writeInt ((int) v.size());
        for (auto& n : v) { o.writeInt (n.channel); o.writeInt (n.pitch); o.writeInt (n.velocity); o.writeDouble (n.start); o.writeDouble (n.length); }
    }
    static std::vector<Note> readNotes (juce::InputStream& in)
    {
        std::vector<Note> v;
        const int count = in.readInt();
        for (int k = 0; k < juce::jmin (count, 20000) && ! in.isExhausted(); ++k)
        {
            Note n;
            n.channel = juce::jlimit (1, 4, in.readInt()); n.pitch = juce::jlimit (0, 127, in.readInt());
            n.velocity = juce::jlimit (1, 127, in.readInt()); n.start = in.readDouble(); n.length = in.readDouble();
            v.push_back (n);
        }
        return v;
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
            if (m.isNoteOn()) { opened[p] = when; slots[0].on (p, m.getVelocity(), meta.samplePosition); continue; }
            slots[0].off (p, meta.samplePosition);
            if (opened[p] >= 0 && take.size() < 2000) take.push_back ({ 1, p, 96, opened[p], juce::jmax (0.05, when - opened[p]) });
            opened[p] = -1.0;
        }
    }
    juce::MidiBuffer incoming;
    double clock = 0, opened[128] {};
    void silence (juce::MidiBuffer& m)
    {
        for (int c = 1; c <= 4; ++c) m.addEvent (juce::MidiMessage::allNotesOff (c), 0);
        for (auto& s : slots) s.allOff();
    }
    juce::SpinLock lock;
    bool flush = false, wasPlaying = false;
    double internal = 0;
};

struct DragButton : brand::Button
{
    using brand::Button::Button;
    std::function<juce::File()> make;
    std::function<juce::StringArray()> makeAll; // varios archivos a la vez
    bool dragging = false;
    void mouseDown (const juce::MouseEvent& e) override { dragging = false; brand::Button::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent&) override
    {
        if (dragging) return;
        dragging = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles (makeAll ? makeAll() : juce::StringArray (make().getFullPathName()), false, this);
    }
};

#include "UI.h"
#include "SongBar.h"
#include "Taste.h"
#include "DrumUI.h"
#include "Capture.h"
#include "FxUI.h"
#include "StudioUI.h"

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

class MainView : public juce::Component, private juce::Timer
{
public:
    static constexpr int fullW = 1140, fullH = 760, smallW = 760, smallH = 330;
    std::function<void (bool)> onCompact;   // pedir vista compacta o completa
    std::function<void (double)> onScale;   // pedir un tamaño

    explicit MainView (HexProcessor& p) : proc (p), song (p), roll (p), drums (p), studio (p), fx (p),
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
        like.setup (icon::heart, "Me gusta: guardar en favoritos"); like.onClick = [this] { keep(); };
        dislike.setup (icon::cross, "No me gusta: dame otra distinta"); dislike.onClick = [this] { reject(); };
        back.setup (icon::undo, "Volver a la idea anterior"); back.onClick = [this] { if (proc.undo()) { modified = true; roll.fit(); show(); } };
        small.setup (icon::shrink, "Vista compacta"); small.onClick = [this] { if (onCompact) onCompact (! compact); };
        gen.setButtonText ("Generar"); gen.setTooltip (U ("Nueva melodía, acordes y bajo")); gen.onClick = [this] { change (4); };
        capture.setup (icon::record, U ("Capturar lo que tocas en esta pista")); capture.onClick = [this] { toggleCapture(); };
        suggest.setup (icon::spark, "Sugerencias para lo capturado"); suggest.onClick = [this] { suggestions(); };
        views[0].setup (icon::notes, U ("Melodía, acordes y bajo")); views[1].setup (icon::grid, "Drum Machine"); views[2].setup (icon::layers, U ("Producción: sonidos y envío al DAW")); views[3].setup (icon::wave, "Sonido y FX");
        for (int i = 0; i < 4; ++i) { views[i].onClick = [this, i] { showView (i == 3 ? 4 : i); }; addAndMakeVisible (views[i]); }
        gear.setup (icon::sliders, "Ajustes"); gear.onClick = [this] { openSettings (! settings.isVisible()); };
        for (auto* c : std::initializer_list<juce::Component*> { &play, &previous, &browser, &following, &like, &dislike, &gen, &back, &capture, &gear, &small }) addAndMakeVisible (c);
        addChildComponent (suggest);

        // Centro
        addAndMakeVisible (song); addAndMakeVisible (roll); addChildComponent (drums); addChildComponent (studio);
        song.onChange = [this] (const Settings& s, const std::vector<int>& from) { proc.remember(); proc.rearrange (s, from); modified = true; roll.fit(); show(); };
        song.onGo = [this] (double beat) { roll.goTo (beat); proc.seek = beat; };
        song.onStatus = [this] (const juce::String& t) { say (t); };
        roll.beforeEdit = [this] { proc.remember(); };
        roll.fix.onClick = [this] { improve(); }; addChildComponent (fx);
        info.setMultiLine (true); info.setReadOnly (true); info.setFont (bodyFont (14)); info.setLineSpacing (1.15f); addChildComponent (info);
        roll.onEdit = [this] { modified = true; refreshTitle(); repaintParts(); };
        drums.onStatus = [this] (const juce::String& s) { say (s); };
        studio.onStatus = [this] (const juce::String& s) { say (s); };
        fx.onMelody = [this] (const Sound& sound) {
            Settings s = proc.settings;
            s.melType = sound.melType; s.bassType = sound.bassType; s.lift = sound.lift; s.energy = sound.energy;
            proc.remember(); s.melSeed = taste.bestSeed (s, proc.session);
            proc.apply (s); edited(); showView (0);
        };

        // Izquierda
        for (auto& g : GENRES) genre.addItem (U (g.name), genre.getNumItems() + 1);
        for (auto& m : MOODS) mood.addItem (U (m.name), mood.getNumItems() + 1);
        genre.setTitle (U ("Género")); mood.setTitle (U ("Ánimo"));
        for (auto& m : MOTIFS) motif.addItem (U (m.name), motif.getNumItems() + 1);
        weird.addItemList ({ "Normal", "Raro", "Muy raro" }, 1);
        scene.addItem (U ("Automática"), 1);
        for (auto& x : SCENES) scene.addItem (U (x.name), scene.getNumItems() + 1);
        motif.setTitle ("Motivo"); weird.setTitle ("Rareza"); scene.setTitle ("Escena");
        motif.setTooltip (U ("Qué hace la melodía")); scene.setTooltip (U ("La dirección creativa: decide los sonidos"));
        weird.setTooltip (U ("Rompe reglas a propósito, sin perder el gancho"));
        for (auto* c : { &genre, &mood, &motif, &weird, &scene }) addAndMakeVisible (*c);
        motif.onChange = [this] { recast(); if (proc.settings.motif > 0) say (U (MOTIFS[(size_t) proc.settings.motif].name) + ": " + U (MOTIFS[(size_t) proc.settings.motif].hint).toLowerCase()); };
        weird.onChange = [this] { recast(); };
        scene.onChange = [this] { Settings s = proc.settings; s.scene = scene.getSelectedId() - 1; proc.settings.scene = s.scene; if (proc.follow) proc.wearScene(); modified = true; refreshTitle(); studio.refresh(); repaintParts(); }; // no toca las notas
        genre.onChange = [this] { // el género propone escala y compás
            const auto& g = GENRES[(size_t) genre.getSelectedId() - 1];
            scale.setSelectedId (g.scale + 1, juce::dontSendNotification);
            sig.setSelectedId (g.sig + 1, juce::dontSendNotification);
            progIndex = 0; clearStyle = true; read(); proc.bpm = bpmOf (proc.settings);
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
        for (int v : { 0, 4, 1, 3, 2 }) // cantidad y forma de los acordes en una sola lista: id = forma * 10 + cantidad + 1
        {
            static const char* const SHAPES[] = { "color automático", "con 7ma", "abiertos", "con 9na", "tríadas" };
            cards[1].type.addSectionHeading (U (SHAPES[v]).substring (0, 1).toUpperCase() + U (SHAPES[v]).substring (1));
            for (int n = 0; n < 5; ++n)
                cards[1].type.addItem ((n == 0 ? juce::String ("Auto") : juce::String (n) + (n == 1 ? " acorde" : " acordes")) + ", " + U (SHAPES[v]), v * 10 + n + 1);
        }
        cards[1].type.onChange = [this] { read(); };
        dragAll.setIcon (icon::grip); dragAll.setButtonText ("Arrastrar todo al DAW"); dragAll.make = [this] { return midiFile (0); };
        addAndMakeVisible (dragAll);

        // Ajustes
        for (auto* n : NOTE) key.addItem (n, key.getNumItems() + 1);
        for (auto& s : SCALES) scale.addItem (U (s.name), scale.getNumItems() + 1);
        for (auto& s : SIGS) sig.addItem (juce::String (s.num) + "/" + juce::String (s.den), sig.getNumItems() + 1);
        bars.addItem ("4 compases", 4); bars.addItem ("8 compases", 8);
        part.addItemList ({ "Loop", U ("Canción completa"), "Verso", "Pre-coro", "Coro", "Puente", "Outro", "Drop", "Intro" }, 1);
        pattern.addItem ("Del estilo", 1);
        for (auto& p : PATTERNS) pattern.addItem (juce::String (p.name) + "   " + p.q, pattern.getNumItems() + 1);
        for (auto* c : { &key, &scale, &sig, &bars, &part, &pattern }) c->onChange = [this] { read(); };
        ref.setTextWhenNothingSelected ("Ninguna");
        int id = 1;
        std::vector<int> order; // estilos agrupados por género
        for (int k = 0; k < (int) std::size (STYLES); ++k) order.push_back (k);
        std::stable_sort (order.begin(), order.end(), [] (int a, int b) { return familyOf (STYLES[a].genre) < familyOf (STYLES[b].genre); });
        for (int k : order)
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
            s.voicing = 0; s.bassType = 0; s.melType = 0; s.pattern = 0; s.planCount = 0;
            proc.remember(); proc.apply (taste.next (s, proc.session, false)); proc.bpm = st.bpm; edited(); noteShown();
            say ("Estilo " + U (st.name) + ": pon tu DAW en " + juce::String (st.bpm) + " BPM");
        };
        settings.add (key, "Tonalidad"); settings.add (scale, "Escala");
        settings.add (sig, U ("Compás")); settings.add (bars, U ("Duración"));
        settings.add (part, U ("Sección")); settings.add (pattern, U ("Patrón rítmico"));
        settings.add (ref, "Artista de referencia");
        for (int percent : { 60, 75, 90, 100, 125, 150 }) zoom.addItem (juce::String (percent) + " %", percent);
        zoom.onChange = [this] { if (zoom.getSelectedId() > 0 && onScale) onScale (zoom.getSelectedId() / 100.0); };
        settings.add (zoom, U ("Tamaño de ventana"));
        autoBtn.setButtonText (U ("Melodía nueva sola (Auto)")); autoBtn.getProperties().set ("row", true);
        autoBtn.setMouseClickGrabsKeyboardFocus (false); autoBtn.setTooltip (U ("Cambia la melodía cada 2 vueltas mientras suena"));
        autoBtn.onClick = [this] { cards[0].redo.setToggleState (autoBtn.getToggleState(), juce::dontSendNotification); };
        advanced.setButtonText ("Modo avanzado"); advanced.setIcon (icon::right); advanced.onClick = [this] { ask (0); };
        mine.setButtonText (U ("Generar para mí")); mine.setIcon (icon::heart);
        mine.onClick = [this] {
            Settings s;
            if (! taste.forMe (s, proc.session)) { say (U ("Primero marca alguna idea con Me gusta")); openSettings (false); return; }
            proc.remember(); proc.apply (s); edited(); noteShown();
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
        show(); showView (0); noteShown(); setSize (fullW, fullH); setWantsKeyboardFocus (false);
    }

    ~MainView() override { proc.capturing = false; setLookAndFeel (nullptr); }

    void setCompact (bool c)
    {
        compact = c;
        small.setup (c ? brand::icon::grow : brand::icon::shrink, c ? "Vista completa" : "Vista compacta");
        openSettings (false);
        for (auto* x : std::initializer_list<juce::Component*> { &genre, &mood, &motif, &weird, &scene, &guide, &capture, &gear, &song }) x->setVisible (! c);
        for (auto& v : views) v.setVisible (! c);
        suggest.setVisible (! c && ! heard.melody.empty());
        if (c) for (auto* x : std::initializer_list<juce::Component*> { &roll, &drums, &studio, &fx, &info }) x->setVisible (false);
        else showView (0);
        if (c) say (U ("Genera, escucha y arrastra. La flecha abre la vista completa"));
        setSize (c ? smallW : fullW, c ? smallH : fullH);
        resized(); repaint();
    }
    void showScale (double scale) { zoom.setText (juce::String (juce::roundToInt (scale * 100)) + " %", juce::dontSendNotification); }

    void resized() override
    {
        auto r = getLocalBounds().withTrimmedLeft (brand::stripWidth + 14).withTrimmedRight (16).withTrimmedBottom (16);
        auto top = r.removeFromTop (70).withTrimmedTop (16).withHeight (40);
        auto put = [&top] (juce::Component& c, int w, int gap) { c.setBounds (top.removeFromLeft (w)); top.removeFromLeft (gap); };
        const int name = compact ? 160 : 228;
        put (play, 52, 8);
        browserArea = top.withWidth (name + 72);
        put (previous, 36, 0); put (browser, name, 0); put (following, 36, 8);
        put (like, 40, 2); put (dislike, 40, 2); put (back, 40, 10); put (gen, compact ? 120 : 136, 10);
        small.setBounds (top.removeFromRight (40)); top.removeFromRight (4);
        settings.setBounds (getLocalBounds());
        if (compact)
        {
            auto bottom = r.removeFromBottom (44); r.removeFromBottom (10);
            chordsArea = bottom.removeFromLeft (194).withSizeKeepingCentre (194, 34);
            dragAll.setBounds (bottom.removeFromRight (200));
            statusArea = bottom.reduced (12, 0);
            const int w = (r.getWidth() - 20) / 3;
            for (auto& c : cards) { c.setBounds (r.removeFromLeft (w)); r.removeFromLeft (10); }
            return;
        }
        put (capture, 40, 2); put (suggest, 40, 0);
        gear.setBounds (top.removeFromRight (40)); top.removeFromRight (8);
        for (int i = 4; --i >= 0;) { views[i].setBounds (top.removeFromRight (40)); top.removeFromRight (4); }

        left = r.removeFromLeft (238); r.removeFromLeft (12);
        auto right = r.removeFromRight (230); r.removeFromRight (12);
        song.setBounds (r.removeFromTop (44)); r.removeFromTop (8);
        centre = r;
        for (auto* c : std::initializer_list<juce::Component*> { &roll, &drums, &studio, &fx }) c->setBounds (centre.reduced (12, 10));
        info.setBounds (centre.reduced (16, 14));

        dragAll.setBounds (right.removeFromBottom (50)); right.removeFromBottom (10);
        const int h = (right.getHeight() - 20) / 3;
        for (auto& c : cards) { c.setBounds (right.removeFromTop (h)); right.removeFromTop (10); }

        auto l = left.reduced (14);
        circle = l.removeFromTop (162).withSizeKeepingCentre (162, 162).toFloat();
        l.removeFromTop (12);
        for (auto* c : { &genre, &mood, &motif, &weird, &scene }) { c->setBounds (l.removeFromTop (30).withTrimmedLeft (66)); l.removeFromTop (5); }
        l.removeFromTop (6); chordsArea = l.removeFromTop (34);
        l.removeFromTop (9); theoryArea = l.removeFromTop (62);
        guide.setBounds (l.removeFromBottom (24));
        statusArea = l.removeFromBottom (36).withTrimmedBottom (4);
        l.removeFromTop (6); directionArea = l.withTrimmedBottom (4);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace brand;
        drawBackground (g, getLocalBounds());
        drawStrip (g, getHeight(), "GHOST MELODYS", ! compact);
        drawPanel (g, browserArea.toFloat(), colour::panel);
        g.setColour (colour::ice); g.setFont (bodyFont (12.5f));
        if (compact) g.drawFittedText (status, statusArea, juce::Justification::centredLeft, 2, 0.9f);
        else
        {
            drawPanel (g, left.toFloat()); drawPanel (g, centre.toFloat());
            g.setColour (colour::ice);
            g.drawFittedText (status, statusArea, juce::Justification::bottomLeft, 2, 0.85f);
            g.setColour (colour::soft); g.setFont (bodyFont (12.5f));
            g.drawFittedText (words, directionArea, juce::Justification::topLeft, 8, 0.9f);
        }

        if (! compact)
        {
            g.setColour (colour::muted); g.setFont (bodyFont (12.5f));
            for (auto* c : { &genre, &mood, &motif, &weird, &scene }) g.drawText (c->getTitle(), left.getX() + 14, c->getY(), 64, c->getHeight(), juce::Justification::centredLeft, false);
        }
        const auto& s = proc.settings;
        const int now = playingBar();
        for (int i = 0; i < 4; ++i)
        {
            const int bar = (now < 0 ? 0 : now / 4 * 4) + i;
            const auto box = juce::Rectangle<float> (chordsArea.getX() + i * (chordsArea.getWidth() + 4) / 4.0f, (float) chordsArea.getY(), (chordsArea.getWidth() + 4) / 4.0f - 4, 34);
            drawPanel (g, box, bar == now ? colour::copper : colour::control);
            g.setColour (bar == now ? colour::ink : colour::copper); g.setFont (titleFont (13.5f));
            g.drawFittedText (chordInBar (proc.notes, s, bar), box.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.7f);
        }
        if (compact) return;

        const auto& sc = SCALES[(size_t) s.scale];
        const int parent = (s.key - sc.parentOffset + 12) % 12;
        auto line = [&] (int y, const juce::String& name, const juce::StringArray& items, int offset) {
            g.setColour (colour::muted); g.setFont (bodyFont (12.5f));
            g.drawText (name, theoryArea.getX(), theoryArea.getY() + y, theoryArea.getWidth(), 20, juce::Justification::centredLeft, false);
            g.setColour (colour::text); g.setFont (bodyFont (14));
            g.drawText (items.joinIntoString ("  "), theoryArea.getX() + offset, theoryArea.getY() + y + (offset == 0 ? 19 : 0), theoryArea.getWidth() - offset, 20, juce::Justification::centredLeft, true);
        };
        juce::StringArray scaleNotes, friends;
        for (int st : sc.steps) scaleNotes.add (NOTE[(s.key + st) % 12]);
        const juce::String own = juce::String (NOTE[s.key]) + (sc.minor ? "m" : "");
        const int base = parent + (sc.minor ? 9 : 0);
        const juce::String suffix (sc.minor ? "m" : "");
        friends.add (sc.minor ? juce::String (NOTE[parent]) : juce::String (NOTE[(parent + 9) % 12]) + "m");
        for (int d : { 7, 5, 0 }) friends.add (NOTE[(base + d) % 12] + suffix);
        friends.removeString (own); friends.removeRange (3, friends.size());
        line (0, "Notas de la escala", scaleNotes, 0);
        line (42, "Combina con (" + juce::String ((parent * 7 % 12 + 7) % 12 + 1) + (sc.minor ? "A)" : "B)"), friends, 108);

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
                g.setFont (bodyFont (ring == 0 ? 12.0f : 10.0f, on));
                g.drawText (juce::String (NOTE[(i * 7 + (ring == 0 ? 0 : 9)) % 12]) + (ring ? "m" : ""), juce::Rectangle<float> (36, 18).withCentre (
                    { c.x + rad * std::sin (i * step), c.y - rad * std::cos (i * step) }), juce::Justification::centred, false);
            }
        g.setColour (juce::Colours::white); g.setFont (titleFont (20));
        g.drawText (own, juce::Rectangle<float> (74, 30).withCentre ({ c.x, c.y - 6 }), juce::Justification::centred, false);
        g.setColour (colour::soft); g.setFont (bodyFont (11));
        g.drawFittedText (U (sc.name).upToFirstOccurrenceOf (" (", false, false), juce::Rectangle<float> (60, 24).withCentre ({ c.x, c.y + 16 }).toNearestInt(), juce::Justification::centredTop, 2, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override // clic en el círculo = cambiar tonalidad
    {
        if (compact) return;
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
    void repaintParts()
    {
        const auto [s, n] = idea(); words = direction (s, n);
        for (auto& c : cards) c.repaint(); repaint (left);
    }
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
        proc.remember();
        current = nameOf (index); currentIndex = index;
        if (index < count) usePreset (proc, PRESETS[index]);
        else
        {
            const auto e = taste.entries[(size_t) favs[(size_t) (index - count)]];
            proc.apply (e.s);
            proc.edit (1, [&] (std::vector<Note>& v) { v = e.notes; });
            proc.edited = 30; // conserva la versión guardada con sus ediciones
        }
        roll.fit(); modified = false; show(); noteShown();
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
        juce::PopupMenu group; juce::String title;
        auto close = [&] { if (title.isNotEmpty()) menu.addSubMenu (title, group); group.clear(); };
        for (int i = 0; i < count; ++i)
        {
            if (U (PRESETS[i].group) != title) { close(); title = U (PRESETS[i].group); }
            group.addItem (i + 1, nameOf (i), true, i == currentIndex);
        }
        close();
        if (total > count) menu.addSectionHeader ("Mis favoritos");
        for (int i = count; i < total; ++i) menu.addItem (i + 1, nameOf (i), true, i == currentIndex);
        juce::Component::SafePointer<MainView> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&browser).withMinimumWidth (browser.getWidth()),
                            [safe] (int r) { if (safe != nullptr && r > 0) safe->load (r - 1); });
    }
    void refreshTitle() { browser.setButtonText (current.isEmpty() ? juce::String ("Elegir preset") : current + (modified ? " *" : "")); }

    void read()
    {
        Settings s = proc.settings;
        s.key = key.getSelectedId() - 1; s.scale = scale.getSelectedId() - 1; s.genre = genre.getSelectedId() - 1;
        s.sig = sig.getSelectedId() - 1; s.bars = bars.getSelectedId(); s.mood = mood.getSelectedId() - 1;
        s.motif = motif.getSelectedId() - 1; s.weird = weird.getSelectedId() - 1;
        s.part = part.getSelectedId() - 1;
        if (clearStyle) { s.style = 0; clearStyle = false; }
        s.pattern = pattern.getSelectedId() - 1;
        s.melType = cards[0].type.getSelectedId() - 1; s.bassType = cards[2].type.getSelectedId() - 1;
        const int c = cards[1].type.getSelectedId() - 1;
        s.chords = c % 10; s.voicing = c / 10;
        if (progIndex >= 0) { s.prog = progIndex; s.planCount = 0; progIndex = -1; }
        proc.remember();
        if (s.part != proc.settings.part && s.part <= 1) proc.rearrange (s, {}); // pasar de loop a canción conserva lo editado
        else proc.apply (s);
        edited();
    }

    void recast() // motivo o rareza nuevos: la mejor melodía con ese carácter
    {
        Settings s = proc.settings;
        s.motif = motif.getSelectedId() - 1; s.weird = weird.getSelectedId() - 1;
        proc.remember(); s = taste.next (s, proc.session, false);
        proc.apply (s, s.weird != proc.settings.weird || tricksOf (s) != tricksOf (proc.settings) ? 30 : 2 | 16); // un acorde prestado cambia todas las partes
        edited(); noteShown();
    }

    void change (int what) // 1 melodía, 2 acordes, 3 bajo, 4 todo
    {
        auto& r = juce::Random::getSystemRandom();
        Settings s = proc.settings;
        proc.remember();
        if (what == 1 || what == 4) s = taste.next (s, proc.session, what == 4);
        if (what == 2) { s.prog = (s.prog + 1 + r.nextInt (PROGRESSIONS - 1)) % PROGRESSIONS; s.planCount = 0; }
        if (what == 3 || what == 4) s.bassSeed = 1 + r.nextInt (1000000);
        const bool loan = ((tricksOf (s) | tricksOf (proc.settings)) & (1 << trLoan)) != 0; // la melodía rara puede pedir otros acordes
        const int parts[] = { 0, loan ? 30 : 2 | 16, 4, 8, 30 };
        proc.apply (s, parts[what]); edited(); noteShown();
    }

    // La idea de base: en modo canción, el gancho del que sale todo
    std::pair<Settings, std::vector<Note>> idea() const
    {
        Settings s = proc.settings;
        if (s.part != 1) return { s, proc.notes };
        s.part = 0;
        auto notes = arrange (s).notes;
        if ((proc.hook.mask & 2) != 0)
        {
            notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const Note& n) { return n.channel == 1; }), notes.end());
            for (auto& n : proc.hook.notes) if (n.channel == 1) notes.push_back (n);
        }
        return { s, notes };
    }
    void noteShown() { const auto [s, n] = idea(); proc.session.show (n, s); }
    void keep()
    {
        const auto [s, n] = idea();
        proc.session.like (n, s);
        vote (1);
    }
    void reject() // aprende la causa y entrega al momento algo distinto
    {
        const auto [s, n] = idea();
        const auto why = proc.session.reject (n, s, taste.usualFor (s));
        vote (-1);
        change (4);
        say (why);
    }
    void improve()
    {
        auto v = proc.notes;
        const auto done = repair (v, proc.settings);
        proc.remember();
        proc.edit (1, [&] (std::vector<Note>& notes) { notes = v; });
        modified = true; roll.fit(); refreshTitle(); repaintParts();
        say (done.isEmpty() ? U ("No encontré nada flojo. Te propongo otro final para la frase") : U ("Corregido: ") + done.joinIntoString (", "));
    }

    void showView (int v) // 0 piano roll, 1 batería, 2 producción, 3 guía, 4 sonido y FX
    {
        if (compact) return;
        roll.setVisible (v == 0); drums.setVisible (v == 1); studio.setVisible (v == 2); fx.setVisible (v == 4); info.setVisible (v == 3);
        for (int i = 0; i < 4; ++i) views[i].setToggleState (v == (i == 3 ? 4 : i), juce::dontSendNotification);
        for (int i = 0; i < 3; ++i) cards[i].setSelected (v == 0 && roll.part() == i + 1);
        say (U (v == 0 ? "Doble clic en el piano roll para crear o borrar una nota"
              : v == 1 ? "Arrastra el nombre de una pieza para llevarte solo esa" : v == 2 ? "Clic en un sonido para cambiarlo" : ""));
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
        setPlan (s, harmonize (heard, beats(), ideas.harmony));
        s.bassType = ideas.bass == 0 ? 0 : ideas.bass == 1 ? 1 : ideas.bass == 2 ? 3 : 4;
        proc.remember();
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
        juce::Component::SafePointer<MainView> safe (this);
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
        juce::Component::SafePointer<MainView> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&advanced), [safe, step] (int r) {
            if (safe == nullptr || r == 0) return;
            auto& d = safe->draft;
            const int a = r - 1;
            if (step == 0) { d.energy = a - 1; d.bars = a == 2 ? 8 : 4; d.part = a == 1 ? 2 : a == 2 ? 4 : 0; }
            if (step == 1) { d.lift = a; if (a == 0) d.energy = juce::jmax (-1, d.energy - 1); }
            if (step == 2) d.melType = a;
            if (step == 3) d.chords = a;
            if (step == 4) { d.bassType = a; safe->proc.remember(); safe->proc.apply (safe->taste.next (d, safe->proc.session, false)); safe->edited(); safe->noteShown(); }
            else safe->ask (step + 1);
        });
    }

    void timerCallback() override // Auto: melodía nueva cada 2 vueltas
    {
        const int block = proc.loops / 2;
        if (autoBtn.getToggleState() && block != lastBlock && (proc.edited & 2) == 0) change (1);
        lastBlock = block;
        refreshPlay();
        back.setEnabled (! proc.past.empty());
        if (const int bar = playingBar(); bar != lastBar) { lastBar = bar; repaint (chordsArea); song.repaint(); }
    }

    void show()
    {
        const auto s = proc.settings;
        key.setSelectedId (s.key + 1, juce::dontSendNotification);   scale.setSelectedId (s.scale + 1, juce::dontSendNotification);
        genre.setSelectedId (s.genre + 1, juce::dontSendNotification); sig.setSelectedId (s.sig + 1, juce::dontSendNotification);
        bars.setSelectedId (s.bars, juce::dontSendNotification);
        part.setSelectedId (s.part + 1, juce::dontSendNotification);
        mood.setSelectedId (s.mood + 1, juce::dontSendNotification);
        motif.setSelectedId (s.motif + 1, juce::dontSendNotification); weird.setSelectedId (s.weird + 1, juce::dontSendNotification); scene.setSelectedId (s.scene + 1, juce::dontSendNotification);
        studio.refresh();
        pattern.setSelectedId (s.pattern + 1, juce::dontSendNotification);
        cards[0].type.setSelectedId (s.melType + 1, juce::dontSendNotification);
        cards[1].type.setSelectedId (s.voicing * 10 + s.chords + 1, juce::dontSendNotification);
        cards[2].type.setSelectedId (s.bassType + 1, juce::dontSendNotification);
        if (s.style == 0) ref.setSelectedId (0, juce::dontSendNotification);
        refreshTitle(); repaintParts(); song.repaint();
        back.setEnabled (! proc.past.empty());

        const auto& g = GENRES[(size_t) s.genre];
        const auto& sc = SCALES[(size_t) s.scale];
        const int parent = (s.key - sc.parentOffset + 12) % 12;
        auto n = [] (int pc) { return juce::String (NOTE[pc % 12]); };
        auto camelot = [&] (int pc, const char* l) { return juce::String ((pc * 7 % 12 + 7) % 12 + 1) + l; };

        juce::String t;
        t << U ("DIRECCIÓN: ") << words << "\n\n";
        if (s.style > 0)
            t << "ESTILO: " << U (STYLES[s.style - 1].name) << " (pon tu DAW en " << STYLES[s.style - 1].bpm << " BPM)\n";
        if (s.part == 1) 
        {
            t << "ESTRUCTURA (compases): ";
            Block b;
            for (int i = 0; blockNumber (s, i, b); ++i) t << (i > 0 ? " > " : "") << SECTIONS[b.type].name << " " << b.bars;
            t << "\n";
        }
        t << "NOTAS: ";
        for (int st : sc.steps) t << n (s.key + st) << " ";
        t << U ("\n\nPROGRESIÓN SUGERIDA: ");
        for (int i = 0; i < 4; ++i) t << chordInBar (proc.notes, s, i) << "  "; // lo que suena, también si hay un acorde prestado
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
    SongBar song;
    PianoRoll roll;
    DrumView drums;
    StudioView studio;
    FxView fx;
    PartCard cards[3];
    SettingsPanel settings;
    juce::TextEditor info;
    using B = brand::Button;
    B play { B::filled }, previous, browser, following, like, dislike, gen { B::primary }, back, small, capture, suggest, views[4], gear;
    B guide { B::quiet }, advanced { B::row }, mine { B::row }, save { B::row };
    DragButton dragAll { B::filled };
    juce::ToggleButton autoBtn;
    juce::ComboBox key, scale, genre, sig, bars, mood, motif, weird, scene, ref, part, pattern, zoom;
    juce::TooltipWindow tips { this, 600 };
    Analysis heard;
    Ideas ideas;
    Taste taste;
    Settings draft;
    juce::Array<int> refGenre;
    juce::String status, current, words;
    bool clearStyle = false, modified = false, compact = false;
    int progIndex = -1, lastBlock = 0, lastBar = -1, currentIndex = -1;
    juce::Rectangle<int> left, centre, browserArea, statusArea, chordsArea, theoryArea, directionArea;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<float> circle;
};

// Ventana: escala toda la interfaz, mantiene la proporción y recuerda el último tamaño
class HexEditor : public juce::AudioProcessorEditor
{
public:
    explicit HexEditor (HexProcessor& p) : AudioProcessorEditor (p), proc (p), view (p)
    {
        setLookAndFeel (&look);
        addAndMakeVisible (view);
        double scale = proc.windowScale; bool compact = proc.compact;
        if (scale <= 0) // proyecto nuevo: como se dejó la última vez
        {
            const auto t = juce::StringArray::fromTokens (file().loadFileAsString(), ",", "");
            scale = t.size() == 2 ? t[0].getDoubleValue() : 1.0; compact = t.size() == 2 && t[1].getIntValue() == 1;
        }
        view.onCompact = [this] (bool c) { fit (c, scaleNow()); };
        view.onScale = [this] (double s) { fit (view.getWidth() == MainView::smallW, s); };
        setResizable (true, true);
        fit (compact, juce::jlimit (LOW, HIGH, scale));
    }
    ~HexEditor() override
    {
        if (file().getParentDirectory().createDirectory().wasOk()) file().replaceWithText (juce::String (proc.windowScale) + "," + (proc.compact ? "1" : "0"));
        setLookAndFeel (nullptr);
    }
    void paint (juce::Graphics& g) override { g.fillAll (brand::colour::nightEnd); }
    void resized() override
    {
        if (busy) return;
        const double s = scaleNow();
        view.setTransform (juce::AffineTransform::scale ((float) s));
        view.showScale (s);
        proc.windowScale = s; proc.compact = view.getWidth() == MainView::smallW;
    }
private:
    static constexpr double LOW = 0.5, HIGH = 1.75;
    static juce::File file() { return Taste::file().getSiblingFile ("ventana.txt"); }
    double scaleNow() const { return juce::jlimit (LOW, HIGH, getWidth() / (double) view.getWidth()); }
    void fit (bool compact, double scale)
    {
        busy = true; // el cambio de vista y de tamaño llega como uno solo
        view.setCompact (compact);
        const int w = view.getWidth(), h = view.getHeight();
        if (auto* c = getConstrainer())
        {
            c->setFixedAspectRatio (w / (double) h);
            c->setSizeLimits (juce::roundToInt (w * LOW), juce::roundToInt (h * LOW), juce::roundToInt (w * HIGH), juce::roundToInt (h * HIGH));
        }
        busy = false;
        const int newW = juce::roundToInt (w * scale), newH = juce::roundToInt (h * scale);
        if (newW == getWidth() && newH == getHeight()) resized(); else setSize (newW, newH);
    }
    HexProcessor& proc;
    brand::Look look;
    MainView view;
    bool busy = false;
};

juce::AudioProcessorEditor* HexProcessor::createEditor() { return new HexEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HexProcessor(); }
