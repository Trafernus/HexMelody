#pragma once
// Envío al DAW: audio por pistas, proyecto DAWproject (Bitwig, Studio One, Cubase) y conector para Ableton Live.
struct SendTrack
{
    juce::String name, vst, vendor, uid;          // vst: nombre del instrumento, si lo hay
    juce::String role, words, kit;                // para que Live elija un sonido suyo parecido
    std::vector<Note> notes; juce::File wav; juce::MemoryBlock preset; juce::String colour;
    int samples = 0;
};
struct SendJob { std::vector<SendTrack> tracks; double bpm = 100, beats = 16, rate = 44100; int num = 4, den = 4; };

inline bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& a, double rate)
{
    f.deleteFile();
    auto out = f.createOutputStream(); if (out == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (out.get(), rate, 2, 24, {}, 0));
    if (w == nullptr) return false;
    out.release();
    return w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
}
inline juce::String esc (const juce::String& t) { return t.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;"); }

inline juce::String dawXml (const SendJob& j)
{
    juce::String s, lanes; int id = 1;
    auto next = [&id] { return "id" + juce::String (id++); };
    auto num = [] (double v) { return juce::String (v, 6); };
    const auto master = next();
    s << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n<Project version=\"1.0\">\n<Application name=\"Ghost Melodys\" version=\"1.0\"/>\n<Transport><Tempo unit=\"bpm\" value=\"" << num (j.bpm)
      << "\" id=\"" << next() << "\" name=\"Tempo\"/><TimeSignature denominator=\"" << j.den << "\" numerator=\"" << j.num << "\" id=\"" << next() << "\"/></Transport>\n<Structure>\n";
    auto channel = [&] (int which, const juce::String& own, bool isMaster) {
        juce::String c; const SendTrack* t = isMaster ? nullptr : &j.tracks[(size_t) which];
        c << "<Channel audioChannels=\"2\"" << (isMaster ? "" : " destination=\"" + master + "\"") << " role=\"" << (isMaster ? "master" : "regular") << "\" solo=\"false\" id=\"" << own << "\">";
        if (t != nullptr && t->uid.isNotEmpty() && t->wav == juce::File())
            c << "<Devices><Vst3Plugin deviceID=\"" << t->uid << "\" deviceName=\"" << esc (t->vst) << "\" deviceRole=\"instrument\" deviceVendor=\"" << esc (t->vendor) << "\" loaded=\"true\" id=\"" << next() << "\" name=\"" << esc (t->vst)
              << "\"><Parameters/><Enabled value=\"true\" id=\"" << next() << "\" name=\"On/Off\"/><State path=\"plugins/" << which << ".vstpreset\"/></Vst3Plugin></Devices>";
        c << "<Mute value=\"false\" id=\"" << next() << "\" name=\"Mute\"/><Pan max=\"1.0\" min=\"0.0\" unit=\"normalized\" value=\"0.5\" id=\"" << next() << "\" name=\"Pan\"/><Volume max=\"2.0\" min=\"0.0\" unit=\"linear\" value=\"1.0\" id=\"" << next() << "\" name=\"Volume\"/></Channel>";
        return c;
    };
    for (int k = 0; k < (int) j.tracks.size(); ++k)
    {
        const auto& t = j.tracks[(size_t) k]; const auto me = next();
        const bool audio = t.wav != juce::File();
        s << "<Track contentType=\"" << (audio ? "audio" : "notes") << "\" loaded=\"true\" id=\"" << me << "\" name=\"" << esc (t.name) << "\" color=\"" << t.colour << "\">" << channel (k, next(), false) << "</Track>\n";
        lanes << "<Lanes track=\"" << me << "\" id=\"" << next() << "\"><Clips id=\"" << next() << "\"><Clip time=\"0.0\" duration=\"" << num (j.beats) << "\" playStart=\"0.0\" name=\"" << esc (t.name) << "\">";
        if (audio)
        {
            const double seconds = t.samples / j.rate;
            lanes << "<Warps contentTimeUnit=\"seconds\" timeUnit=\"beats\" id=\"" << next() << "\"><Audio algorithm=\"raw\" channels=\"2\" duration=\"" << num (seconds) << "\" sampleRate=\"" << (int) j.rate << "\" id=\"" << next() << "\"><File path=\"audio/" << k
                  << ".wav\"/></Audio><Warp time=\"0.0\" contentTime=\"0.0\"/><Warp time=\"" << num (seconds * j.bpm / 60.0) << "\" contentTime=\"" << num (seconds) << "\"/></Warps>";
        }
        else
        {
            lanes << "<Notes id=\"" << next() << "\">";
            for (auto& n : t.notes) lanes << "<Note time=\"" << num (juce::jmax (0.0, n.start)) << "\" duration=\"" << num (n.length) << "\" channel=\"0\" key=\"" << n.pitch << "\" vel=\"" << num (n.velocity / 127.0) << "\" rel=\"0.5\"/>";
            lanes << "</Notes>";
        }
        lanes << "</Clip></Clips></Lanes>\n";
    }
    s << "<Track contentType=\"audio notes\" loaded=\"true\" id=\"" << next() << "\" name=\"Master\">" << channel (0, master, true) << "</Track>\n</Structure>\n<Arrangement id=\"" << next() << "\"><Lanes timeUnit=\"beats\" id=\"" << next() << "\">\n"
      << lanes << "</Lanes></Arrangement>\n<Scenes/>\n</Project>\n";
    return s;
}
inline bool writeDawProject (const SendJob& j, const juce::File& file)
{
    juce::ZipFile::Builder zip;
    auto text = [&zip] (const juce::String& t, const char* path) { zip.addEntry (new juce::MemoryInputStream (t.toRawUTF8(), t.getNumBytesAsUTF8(), true), 9, path, juce::Time::getCurrentTime()); };
    text (dawXml (j), "project.xml");
    text ("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n<MetaData><Title>Ghost Melodys</Title></MetaData>\n", "metadata.xml");
    for (size_t k = 0; k < j.tracks.size(); ++k)
    {
        const auto& t = j.tracks[k];
        if (t.wav != juce::File()) zip.addFile (t.wav, 6, "audio/" + juce::String (k) + ".wav");
        else if (! t.preset.isEmpty()) zip.addEntry (new juce::MemoryInputStream (t.preset, true), 9, "plugins/" + juce::String (k) + ".vstpreset", juce::Time::getCurrentTime());
    }
    file.deleteFile();
    auto out = file.createOutputStream();
    return out != nullptr && zip.writeToStream (*out, nullptr);
}

struct PresetReader : juce::ExtensionsVisitor // el sonido actual de un VST en formato .vstpreset, que otros programas leen
{
    juce::MemoryBlock data;
    void visitVST3Client (const VST3Client& c) override { data = c.getPreset(); }
    juce::String uid() const { return data.getSize() > 48 ? juce::String::fromUTF8 ((const char*) data.getData() + 8, 32) : juce::String(); }
};

// Conector de Ableton Live: un script oficial de superficie de control que crea las pistas que le deja el plugin
#include "AbletonScript.h"
struct Ableton
{
    static juce::File queue() { return Library::folder().getChildFile ("ableton"); }
    // Live solo mira en la User Library que tiene configurada, y se puede haber movido: la dice su Library.cfg
    static juce::File fromConfig (const juce::File& cfg)
    {
        const auto xml = juce::parseXML (cfg); if (xml == nullptr) return {};
        std::function<const juce::XmlElement* (const juce::XmlElement&, const char*)> find = [&] (const juce::XmlElement& e, const char* tag) -> const juce::XmlElement* {
            if (e.hasTagName (tag)) return &e;
            for (auto* c : e.getChildIterator()) if (auto* f = find (*c, tag)) return f;
            return nullptr;
        };
        const auto* lib = find (*xml, "UserLibrary"); const auto* path = lib != nullptr ? find (*lib, "ProjectPath") : nullptr;
        const auto text = path != nullptr ? path->getStringAttribute ("Value") : juce::String();
        return juce::File::isAbsolutePath (text) ? library (juce::File (text)) : juce::File();
    }
    static juce::File library (const juce::File& f) // admite también la carpeta de encima o la de scripts
    {
        if (f.getFileName() == "GhostMelodys") return library (f.getParentDirectory());
        if (f.getFileName() == "Remote Scripts") return f.getParentDirectory();
        return f.getChildFile ("User Library").isDirectory() ? f.getChildFile ("User Library") : f;
    }
    static juce::File scripts()
    {
        const auto app = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
       #if JUCE_WINDOWS
        const auto prefs = app.getChildFile ("Ableton"); const auto root = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
       #else
        const auto prefs = app.getChildFile ("Preferences/Ableton"); const auto root = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
       #endif
        juce::File best; juce::Time newest; // la versión de Live usada más recientemente
        for (auto& live : prefs.findChildFiles (juce::File::findDirectories, false, "Live *"))
            for (auto& cfg : { live.getChildFile ("Preferences/Library.cfg"), live.getChildFile ("Library.cfg") })
                if (cfg.existsAsFile() && cfg.getLastModificationTime() > newest)
                    if (const auto f = fromConfig (cfg); f.isDirectory()) { best = f; newest = cfg.getLastModificationTime(); }
        return best != juce::File() ? best : root.getChildFile ("Ableton/User Library");
    }
    static juce::File target (const juce::File& userLibrary) { return userLibrary.getChildFile ("Remote Scripts/GhostMelodys"); }
    static bool install (const juce::File& userLibrary)
    {
        const auto dir = target (userLibrary);
        return dir.createDirectory().wasOk() && dir.getChildFile ("__init__.py").replaceWithText (juce::String (juce::CharPointer_UTF8 (ABLETON_SCRIPT)).replace ("@COLA@", queue().getFullPathName().replaceCharacter ('\\', '/')), false, false, "\n");
    }
    static bool installed (const juce::File& userLibrary) { return userLibrary.getChildFile ("Remote Scripts/GhostMelodys/__init__.py").existsAsFile(); }
    static bool alive() { const auto f = queue().getChildFile ("conectado.txt"); return f.existsAsFile() && (juce::Time::getCurrentTime() - f.getLastModificationTime()).inSeconds() < 30; }
    static juce::var status() { return juce::JSON::parse (queue().getChildFile ("conectado.txt").loadFileAsString()); }
    static bool current() { return (int) status().getProperty ("version", 0) >= ABLETON_VERSION; } // el script que Live tiene cargado
    static juce::var result (const juce::String& id) // lo que cuenta Live al terminar
    {
        const auto r = juce::JSON::parse (queue().getChildFile ("resultado.json").loadFileAsString());
        return r.getProperty ("id", {}).toString() == id ? r : juce::var();
    }
    static bool send (const SendJob& j, const juce::String& id = {})
    {
        const auto dir = queue(); if (! dir.createDirectory()) return false;
        juce::Array<juce::var> tracks;
        for (auto& t : j.tracks)
        {
            auto* o = new juce::DynamicObject(); tracks.add (o);
            o->setProperty ("name", t.name); o->setProperty ("vst", t.vst); o->setProperty ("colour", t.colour); o->setProperty ("role", t.role); o->setProperty ("words", t.words);
            if (t.kit.isNotEmpty()) o->setProperty ("kit", t.kit);
            if (t.wav != juce::File()) o->setProperty ("wav", t.wav.getFullPathName());
            juce::Array<juce::var> notes;
            for (auto& n : t.notes) notes.add (juce::Array<juce::var> { n.pitch, juce::jmax (0.0, n.start), n.length, n.velocity });
            o->setProperty ("notes", notes);
        }
        auto* root = new juce::DynamicObject(); juce::var all (root);
        root->setProperty ("id", id); root->setProperty ("tempo", j.bpm); root->setProperty ("beats", j.beats); root->setProperty ("num", j.num); root->setProperty ("den", j.den); root->setProperty ("tracks", tracks);
        return dir.getChildFile ("idea.json").replaceWithText (juce::JSON::toString (all)); // escribe aparte y renombra: el script nunca lo ve a medias
    }
};
