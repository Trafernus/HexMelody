#pragma once
// Producción: qué suena en cada parte. Un sonido propio siempre listo y, si el usuario quiere, uno de sus VST3 dentro del plugin.
struct Choice { juce::String name, plugin, xml, state; juce::File preset; int program = -1; }; // un sonido de los VST del usuario

class Library // sonidos y VST del usuario; solo desde el hilo de la interfaz
{
public:
    static juce::File folder() { return DrumTaste::folder(); }
    static juce::Array<juce::File> vst3Files()
    {
        juce::Array<juce::File> roots, found;
       #if JUCE_WINDOWS
        roots.add (juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files/VST3"));
        roots.add (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Programs/Common/VST3"));
       #elif JUCE_MAC
        roots.add (juce::File ("/Library/Audio/Plug-Ins/VST3")); roots.add (juce::File ("~/Library/Audio/Plug-Ins/VST3"));
       #else
        roots.add (juce::File ("~/.vst3")); roots.add (juce::File ("/usr/lib/vst3"));
       #endif
        for (auto& root : roots)
            for (auto& f : root.findChildFiles (juce::File::findFilesAndDirectories, true, "*.vst3"))
                if (! f.getParentDirectory().getFullPathName().containsIgnoreCase (".vst3")) found.addIfNotAlreadyThere (f);
        std::sort (found.begin(), found.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });
        return found;
    }
    // ¿Instrumento? Se mira su ficha o el nombre, sin cargarlo
    static bool isInstrument (const juce::File& f)
    {
        const auto n = f.getFileNameWithoutExtension();
        if (n.containsIgnoreCase ("ghost melody")) return false;
        const auto card = f.getChildFile ("Contents/Resources/moduleinfo.json");
        if (card.existsAsFile()) { const auto t = card.loadFileAsString(); if (t.contains ("Sub Categories")) return t.contains ("Instrument"); }
        static const char* const WORDS = "serum,vital,sylenth,massive,omnisphere,kontakt,nexus,purity,electrax,diva,hive,spire,pigments,analog lab,keyscape,trilian,surge,dexed,phase plant,avenger,arturia,mini v,jup-8,juno,prophet,cs-80,dx7,synplant,tal-,u-no,zebra,repro,ana 2,ana2,predator,rapid,icarus,falcon,labs,spitfire,halion,padshop,retrologue,addictive keys,piano,rhodes,organ,synth,serum2,flex,kick 2,808,bass,odin,helm,kars,nekobi,battery,reaktor,monark,fm8,absynth,iris,sublab,scaler,xpand,sampletank,syntronik,rob papen,blade,subboom,minimoog,model d,equator,current,lush,sektor,komplete kontrol,maschine,play,opus,augmented";
        for (auto& w : juce::StringArray::fromTokens (WORDS, ",", "")) if (n.containsIgnoreCase (w)) return true;
        return false;
    }
    //================ cargar un VST con red de seguridad: si cierra el DAW, no se vuelve a cargar solo
    static juce::File guard() { return folder().getChildFile ("cargando.txt"); }
    static juce::File blocked() { return folder().getChildFile ("vst_bloqueados.txt"); }
    static bool isBlocked (const juce::String& path) { juce::StringArray l; blocked().readLines (l); return l.contains (path); }
    static juce::String afterCrash() // si la última carga no terminó, apunta el culpable y devuelve su nombre
    {
        const auto path = guard().loadFileAsString().trim();
        if (path.isEmpty()) return {};
        guard().deleteFile();
        if (! isBlocked (path)) blocked().appendText (path + "\n");
        return juce::File::createFileWithoutCheckingPath (path).getFileNameWithoutExtension();
    }
    static std::unique_ptr<juce::AudioPluginInstance> open (const juce::String& path, const juce::String& xml, double rate, int block, juce::String& error)
    {
        if (isBlocked (path)) { error = U ("cerró el programa la última vez. Para probarlo otra vez, bórralo de vst_bloqueados.txt"); return {}; }
        folder().createDirectory(); guard().replaceWithText (path);
        std::unique_ptr<juce::AudioPluginInstance> made;
        juce::VST3PluginFormat format;
        juce::PluginDescription d;
        if (const auto e = juce::parseXML (xml)) { d.loadFromXml (*e); d.fileOrIdentifier = path; } // el VST da la ruta de su archivo interno, que no sirve para abrirlo
        if (d.fileOrIdentifier.isNotEmpty()) made = format.createInstanceFromDescription (d, rate, block, error);
        if (made == nullptr) // sin ficha, o cambió de versión
        {
            d = {}; error = {};
            juce::OwnedArray<juce::PluginDescription> all; format.findAllTypesForFile (all, path);
            for (auto* x : all) if (x->isInstrument || all.size() == 1) { d = *x; break; }
        }
        if (d.fileOrIdentifier.isEmpty()) error = "no lo encuentro o no es un instrumento";
        else if (made == nullptr) made = format.createInstanceFromDescription (d, rate, block, error);
        if (made != nullptr) { made->enableAllBuses(); made->setRateAndBufferSizeDetails (rate, block); made->prepareToPlay (rate, block); }
        guard().deleteFile();
        return made;
    }

    //================ sonidos guardados por el usuario
    struct Saved { Choice c; int role; juce::String words; };
    static juce::File savedFile() { return folder().getChildFile ("mis_sonidos.xml"); }
    static std::vector<Saved> saved()
    {
        std::vector<Saved> v;
        if (const auto x = juce::parseXML (savedFile()))
            for (auto* e : x->getChildIterator()) { Saved s; s.c.name = e->getStringAttribute ("name"); s.c.plugin = e->getStringAttribute ("path"); s.c.xml = e->getStringAttribute ("desc"); s.c.state = e->getStringAttribute ("state"); s.role = e->getIntAttribute ("role"); s.words = e->getStringAttribute ("words"); v.push_back (s); }
        return v;
    }
    static bool save (const Choice& c, int role, const juce::String& words)
    {
        auto x = juce::parseXML (savedFile()); if (x == nullptr) x = std::make_unique<juce::XmlElement> ("SONIDOS");
        for (auto* e = x->getFirstChildElement(); e != nullptr;) { auto* next = e->getNextElement(); if (e->getStringAttribute ("name") == c.name && e->getIntAttribute ("role") == role) x->removeChildElement (e, true); e = next; }
        auto* e = x->createNewChildElement ("SONIDO");
        e->setAttribute ("name", c.name); e->setAttribute ("path", c.plugin); e->setAttribute ("desc", c.xml); e->setAttribute ("state", c.state); e->setAttribute ("role", role); e->setAttribute ("words", words);
        return folder().createDirectory().wasOk() && x->writeTo (savedFile());
    }

    //================ presets que se pueden leer: .vstpreset, .vital y las listas de programas ya vistas
    static juce::File programsOf (const juce::String& plugin) { return folder().getChildFile ("programas").getChildFile (juce::File::createLegalFileName (juce::File::createFileWithoutCheckingPath (plugin).getFileNameWithoutExtension()) + ".txt"); }
    void scan()
    {
        instruments.clear(); others.clear(); presets.clear();
        for (auto& f : vst3Files()) if (! f.getFileName().containsIgnoreCase ("ghost melody")) (isInstrument (f) ? instruments : others).add (f);
        juce::Array<juce::File> roots { juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("VST3 Presets"), juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("VST3 Presets"),
                                        juce::File ("~/.vst3/presets") };
        for (auto& i : instruments)
        {
            const auto name = i.getFileNameWithoutExtension(); const auto path = i.getFullPathName();
            if (isBlocked (path)) continue;
            for (auto& root : roots)
                for (auto& f : root.findChildFiles (juce::File::findFiles, true, "*.vstpreset"))
                    if (f.getFullPathName().containsIgnoreCase (juce::File::getSeparatorString() + name) && presets.size() < 20000) presets.push_back ({ f.getFileNameWithoutExtension() + " (" + name + ")", path, {}, {}, f, -1 });
            if (name.startsWithIgnoreCase ("vital"))
                for (auto& f : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Vital").findChildFiles (juce::File::findFiles, true, "*.vital"))
                    if (presets.size() < 20000) presets.push_back ({ f.getFileNameWithoutExtension() + " (Vital)", path, {}, {}, f, -1 });
            juce::StringArray list; programsOf (path).readLines (list);
            for (int k = 0; k < list.size(); ++k) if (list[k].isNotEmpty()) presets.push_back ({ list[k] + " (" + name + ")", path, {}, {}, {}, k });
        }
        ready = true;
    }
    // El sonido del usuario que más se parece a lo que pide la escena. Nada, si nada se parece.
    bool pick (int role, const char* words, Dice& d, Choice& out) const
    {
        const auto want = juce::StringArray::fromTokens (U (words), ",", "");
        auto points = [&] (const juce::String& text) { int n = 0; for (auto& w : want) if (hasWord (text, w)) ++n; return n; };
        auto bassy = [] (const juce::String& t) { for (auto* w : { "bass", "808", "sub", "bajo", "reese" }) if (hasWord (t, w)) return true; return t.startsWithIgnoreCase ("ba ") || t.startsWithIgnoreCase ("bs "); };
        int best = 0; std::vector<Choice> top;
        auto offer = [&] (const Choice& c, int score) { if (score < best || score < 1) return; if (score > best) { best = score; top.clear(); } top.push_back (c); };
        for (auto& s : saved()) if (s.role == role && ! isBlocked (s.c.plugin)) offer (s.c, 2 + 3 * points (s.words + " " + s.c.name)); // lo que el usuario eligió va primero
        for (auto& p : presets)
        {
            const auto text = p.preset != juce::File() ? p.preset.getFileNameWithoutExtension() + " " + p.preset.getParentDirectory().getFileName() : p.name.upToLastOccurrenceOf (" (", false, false);
            if (bassy (text) == (role == 3)) offer (p, points (text));
        }
        if (top.empty()) return false;
        out = top[(size_t) d.below ((int) top.size())];
        return true;
    }
    static bool hasWord (const juce::String& text, const juce::String& w)
    {
        for (int at = text.indexOfIgnoreCase (w); at >= 0;)
        {
            if (at == 0 || ! juce::CharacterFunctions::isLetter (text[at - 1])) return true; // al principio de una palabra
            const int next = text.substring (at + 1).indexOfIgnoreCase (w); at = next < 0 ? -1 : at + 1 + next;
        }
        return false;
    }
    // Aplica a un VST ya abierto su preset, su programa o su estado guardado
    static void apply (juce::AudioPluginInstance& v, const Choice& c)
    {
        juce::MemoryBlock data;
        if (c.state.isNotEmpty()) { if (data.fromBase64Encoding (c.state)) v.setStateInformation (data.getData(), (int) data.getSize()); return; }
        if (c.preset.existsAsFile() && c.preset.loadFileAsData (data))
        {
            if (c.preset.hasFileExtension ("vstpreset")) juce::VST3PluginFormat::setStateFromVSTPresetFile (&v, data);
            else // .vital: el archivo es el mismo texto que el sinte guarda como estado
            {
                juce::XmlElement x ("VST3PluginState"); x.createNewChildElement ("IComponent")->addTextElement (data.toBase64Encoding());
                juce::MemoryBlock packed; juce::AudioProcessor::copyXmlToBinary (x, packed); v.setStateInformation (packed.getData(), (int) packed.getSize());
            }
            return;
        }
        if (c.program >= 0 && c.program < v.getNumPrograms()) v.setCurrentProgram (c.program);
    }
    static void notePrograms (juce::AudioPluginInstance& v, const juce::String& path)
    {
        if (v.getNumPrograms() < 2) return;
        juce::StringArray names; for (int i = 0; i < juce::jmin (6000, v.getNumPrograms()); ++i) names.add (v.getProgramName (i).removeCharacters ("\r\n"));
        const auto f = programsOf (path); f.getParentDirectory().createDirectory(); f.replaceWithText (names.joinIntoString ("\n"));
    }
    juce::Array<juce::File> instruments, others;
    std::vector<Choice> presets;
    bool ready = false;
};

struct Slot // lo que suena en una parte
{
    int patch = 0; float gain = 1; bool mute = false;
    Choice choice;                                     // el VST pedido; vacío = sonido propio
    juce::String error;
    std::unique_ptr<juce::AudioPluginInstance> vst;    // se cambia siempre con el cerrojo del audio
    PartSynth synth; juce::MidiBuffer midi, remapped; juce::AudioBuffer<float> audio;
    std::bitset<128> held;                             // notas encendidas, para apagarlas sin depender del VST

    juce::String name() const { return choice.plugin.isNotEmpty() && vst != nullptr ? choice.name : U (PATCHES[patch].name); }
    void prepare (double rate, int block)
    {
        synth.prepare (rate); synth.setPatch (patch); midi.ensureSize (8192); remapped.ensureSize (8192);
        size (block);
        if (vst != nullptr) { vst->releaseResources(); vst->setRateAndBufferSizeDetails (rate, block); vst->prepareToPlay (rate, block); }
    }
    void size (int block) { audio.setSize (vst == nullptr ? 2 : juce::jmax (2, vst->getTotalNumInputChannels(), vst->getTotalNumOutputChannels()), block, false, true, true); }
    void on (int pitch, int velocity, int at) { midi.addEvent (juce::MidiMessage::noteOn (1, pitch, (juce::uint8) velocity), at); held.set ((size_t) pitch); }
    void off (int pitch, int at) { midi.addEvent (juce::MidiMessage::noteOff (1, pitch), at); held.reset ((size_t) pitch); }
    void allOff() { if (held.none()) return; for (int p = 0; p < 128; ++p) if (held[(size_t) p]) off (p, 0); midi.addEvent (juce::MidiMessage::allNotesOff (1), 0); }
    void render (int n, double bpm) // deja el sonido en audio
    {
        audio.setSize (juce::jmax (2, audio.getNumChannels()), n, false, false, true);
        audio.clear();
        if (vst != nullptr) { const juce::ScopedTryLock l (vst->getCallbackLock()); if (l.isLocked()) vst->processBlock (audio, midi); }
        else synth.render (audio.getWritePointer (0), audio.getWritePointer (1), n, midi, bpm);
        if (vst != nullptr && vst->getTotalNumOutputChannels() == 1) audio.copyFrom (1, 0, audio, 0, 0, n);
        midi.clear();
    }
    Choice stored() // con el estado de ahora mismo
    {
        auto c = choice;
        if (vst != nullptr && juce::MessageManager::existsAndIsCurrentThread())
        {
            juce::MemoryBlock b; vst->getStateInformation (b); c.state = b.toBase64Encoding();
            if (const auto x = vst->getPluginDescription().createXml()) c.xml = x->toString (juce::XmlElement::TextFormat().singleLine());
        }
        return c;
    }
};
static const char* const PART_NAMES[] = { "Melodía", "Acordes", "Bajo", "Contramelodía" };
