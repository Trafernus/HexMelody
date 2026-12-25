// Sonido y FX: estima el tipo de sonido (sidechain), lista los VST3 instalados y propone la cadena
struct Sound { const char* name; int melType, bassType, lift, energy; const char* chain; };
static const Sound SOUNDS[] = { // cadena: categoría:ajuste
 {"808 / Sub",       6,1,0,-1, "0:Corte pasa altos en 25-30 Hz|2:Drive suave, 3-6 dB|1:Ratio 3:1, attack 30 ms, release 100 ms|6:Duck de 4-6 dB con el bombo"},
 {"Bajo",            0,3,0, 0, "0:Corte en 30 Hz, limpia 250 Hz (-2 dB)|1:Ratio 4:1, 4-6 dB de reducción|2:Saturación paralela al 20-30%|6:Duck de 3-5 dB con el bombo"},
 {"Pluck",           5,0,1, 0, "0:Corte pasa altos en 150 Hz|2:Drive leve|4:1/8 con puntillo, feedback 25%, mezcla 15%|3:Decay 1.4 s, predelay 20 ms, mezcla 18%"},
 {"Pad",             6,0,0,-1, "0:Corte pasa altos en 200 Hz, -2 dB en 400 Hz|5:Rate lento, mezcla 30%|3:Decay 4 s, mezcla 30%|6:Duck de 3 dB con el bombo"},
 {"Lead",            0,0,1, 1, "0:Corte en 180 Hz, +2 dB en 3 kHz|1:Ratio 3:1, 3 dB de reducción|4:1/4, feedback 20%, mezcla 12%|3:Plate 1.8 s, mezcla 15%"},
 {"Campana / brillo",7,0,1, 0, "0:Corte en 300 Hz, suaviza 4-6 kHz|4:1/8, feedback 35%, mezcla 18%|3:Hall 2.5 s, predelay 30 ms, mezcla 22%"},
 {"Percusivo",       5,0,0, 1, "0:Corte pasa altos según el elemento|1:Attack 10 ms, release 60 ms|2:Clip suave, 2-3 dB|3:Room 0.6 s, mezcla 10%"} };
struct Category { const char *name, *stock, *words; };
static const Category CATEGORIES[] = {
 {"EQ","EQ Eight","pro-q,equalizer, eq,eq ,kirchhoff"}, {"Compresor","Compressor","comp,pro-c,la-2a,1176"},
 {"Saturación","Saturator","satur,decapitator,saturn,distort,trash"}, {"Reverb","Reverb","verb,valhalla,plate"},
 {"Delay","Delay","delay,echo,timeless"}, {"Chorus","Chorus-Ensemble","chorus,ensemble,dimension"},
 {"Sidechain","Compressor (sidechain)","kickstart,shaper,duck,lfotool,lfo tool"} };

inline int classify (const std::vector<float>& a, int count, double sr)
{
    const int frame = juce::jmax (1, (int) (sr * 0.01));
    const float coeff = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 150.0 / sr));
    std::vector<float> env;
    float low = 0, peak = 0;
    double lowEnergy = 0, total = 0;
    for (int i = 0; i + frame <= count; i += frame)
    {
        double e = 0;
        for (int j = i; j < i + frame; ++j)
        {
            const float x = a[(size_t) j];
            low += coeff * (x - low);
            lowEnergy += low * low; e += x * x;
        }
        total += e;
        env.push_back ((float) std::sqrt (e / frame));
        peak = juce::jmax (peak, env.back());
    }
    if (peak < 0.005f) return -1; // no llegó audio
    double mean = 0, attack = 0;
    int active = 0, crossings = 0, onsets = 0, rising = -1;
    for (int k = 0; k < (int) env.size(); ++k)
    {
        if (env[(size_t) k] < peak * 0.08f) { rising = -1; continue; }
        mean += env[(size_t) k] / peak; ++active;
        if (rising < 0) rising = k;
        if (rising != 1000000 && env[(size_t) k] > peak * 0.6f) { attack += (k - rising) * 0.01; ++onsets; rising = 1000000; }
        for (int j = k * frame + 1; j < (k + 1) * frame; ++j)
            if ((a[(size_t) j] >= 0) != (a[(size_t) j - 1] >= 0)) ++crossings;
    }
    mean /= juce::jmax (1, active);
    attack /= juce::jmax (1, onsets);
    const double hz = crossings / (2.0 * juce::jmax (1, active) * 0.01), lows = lowEnergy / (total + 1e-12);
    if (lows > 0.6) return hz < 90 && mean > 0.4 ? 0 : 1;
    if (hz > 3500 && mean < 0.4) return 6;
    if (lows > 0.35) return 1;
    if (attack > 0.12 && mean > 0.5) return 3;
    if (mean < 0.4) return hz > 1000 ? 5 : 2;
    return 4;
}

class FxView : public juce::Component, private juce::Timer
{
public:
    std::function<void (const Sound&)> onMelody;
    explicit FxView (HexProcessor& p) : proc (p)
    {
        static const char* const NAMES[] = { "Escuchar sonido", "Analizar mis plugins", "Melodía para este sonido", "Copiar cadena" };
        for (int i = 0; i < 4; ++i)
        {
            btn[i].setButtonText (U (NAMES[i]));
            btn[i].onClick = [this, i] { press (i); };
            addAndMakeVisible (btn[i]);
        }
        for (auto& s : SOUNDS) type.addItem (s.name, type.getNumItems() + 1);
        type.setSelectedId (3, juce::dontSendNotification); type.setTitle ("Tipo de sonido");
        type.onChange = [this] { show(); };
        addAndMakeVisible (type);
        show();
    }
    void resized() override
    {
        auto r = getLocalBounds();
        auto row = r.removeFromTop (34);
        btn[0].setBounds (row.removeFromLeft (190)); row.removeFromLeft (8); type.setBounds (row);
        row = r.removeFromBottom (34);
        const int w = (row.getWidth() - 16) / 3;
        for (int i = 1; i < 4; ++i) { btn[i].setBounds (row.removeFromLeft (w)); row.removeFromLeft (8); }
        body = r.reduced (0, 14);
    }
    void paint (juce::Graphics& g) override
    {
        auto r = body;
        g.setColour (brand::colour::text); g.setFont (brand::titleFont (16));
        g.drawText ("Cadena para " + U (SOUNDS[type.getSelectedId() - 1].name), r.removeFromTop (26), juce::Justification::centredLeft, false);
        g.setColour (note.isEmpty() ? brand::colour::muted : brand::colour::ice); g.setFont (brand::bodyFont (13));
        g.drawFittedText (note.isNotEmpty() ? note : scanned ? juce::String (installed.size()) + " plugins VST3 encontrados, clasificados por su nombre"
                                                             : juce::String ("Pulsa Analizar mis plugins para usar los tuyos"),
                          r.removeFromTop (36), juce::Justification::topLeft, 2);
        int step = 1;
        for (auto& s : steps) // el orden importa: es una cadena
        {
            auto row = r.removeFromTop (78);
            brand::drawPanel (g, row.withTrimmedBottom (8).toFloat(), brand::colour::control);
            row = row.withTrimmedBottom (8).reduced (14, 10);
            g.setColour (brand::colour::ice); g.setFont (brand::titleFont (20));
            g.drawText (juce::String (step++), row.removeFromLeft (28), juce::Justification::centredLeft, false);
            auto top = row.removeFromTop (26);
            g.setColour (brand::colour::text); g.setFont (brand::titleFont (14));
            g.drawText (s[0], top.removeFromLeft (110), juce::Justification::centredLeft, false);
            g.setColour (brand::colour::copper); g.setFont (brand::bodyFont (13));
            g.drawText (s[1], top, juce::Justification::centredRight, true);
            g.setColour (brand::colour::soft);
            g.drawText (s[2], row, juce::Justification::centredLeft, true);
        }
    }
private:
    void press (int i)
    {
        if (i == 0)
        {
            if (proc.getTotalNumInputChannels() == 0) { show (U ("Activa el sidechain del plugin y elige como fuente la pista del sonido.")); return; }
            proc.listenPos = 0; startTimer (5000); show ("Escuchando 5 segundos: reproduce el sonido...");
        }
        if (i == 1) { scan(); show(); }
        if (i == 2 && onMelody) onMelody (SOUNDS[type.getSelectedId() - 1]);
        if (i == 3) juce::SystemClipboard::copyTextToClipboard (text);
    }
    void timerCallback() override
    {
        stopTimer();
        const int count = proc.listenPos.exchange (-1);
        const int found = count > 0 ? classify (proc.heardAudio, count, proc.getSampleRate()) : -1;
        if (found < 0) { show (U ("No llegó audio. Revisa el sidechain y que el DAW esté reproduciendo.")); return; }
        type.setSelectedId (found + 1, juce::dontSendNotification);
        show (juce::String ("Parece: ") + SOUNDS[found].name + U (" (estimación; puedes cambiarlo arriba)"));
    }
    void scan()
    {
        juce::Array<juce::File> roots;
       #if JUCE_WINDOWS
        roots.add (juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files/VST3"));
       #elif JUCE_MAC
        roots.add (juce::File ("/Library/Audio/Plug-Ins/VST3"));
        roots.add (juce::File ("~/Library/Audio/Plug-Ins/VST3"));
       #else
        roots.add (juce::File ("~/.vst3"));
       #endif
        installed.clear();
        for (auto& root : roots)
            for (auto& f : root.findChildFiles (juce::File::findFilesAndDirectories, true, "*.vst3"))
                if (! f.getParentDirectory().getFullPathName().contains (".vst3")) installed.addIfNotAlreadyThere (f.getFileNameWithoutExtension());
        installed.sort (true);
        scanned = true;
    }
    void show (const juce::String& message = {})
    {
        note = message; steps.clear();
        const auto& s = SOUNDS[type.getSelectedId() - 1];
        juce::String t;
        if (note.isNotEmpty()) t << note << "\n\n";
        t << "CADENA PARA " << U (s.name) << " (en este orden)\n\n";
        int step = 1;
        for (auto& item : juce::StringArray::fromTokens (U (s.chain), "|", ""))
        {
            const auto& c = CATEGORIES[item.getIntValue()];
            juce::StringArray mine;
            for (auto& name : installed)
                for (auto& word : juce::StringArray::fromTokens (c.words, ",", ""))
                    if ((" " + name + " ").containsIgnoreCase (word)) { mine.addIfNotAlreadyThere (name); break; }
            mine.removeRange (3, mine.size());
            const auto tools = mine.isEmpty() ? juce::String (c.stock) + " (de Ableton)" : mine.joinIntoString (" / ");
            const auto setting = item.fromFirstOccurrenceOf (":", false, false);
            t << step++ << ". " << U (c.name) << ": " << tools << "\n     " << setting << "\n";
            steps.push_back ({ U (c.name), tools, setting });
        }
        t << "\n" << (scanned ? juce::String (installed.size()) + " plugins VST3 encontrados. Se clasifican por su nombre."
                              : juce::String ("Pulsa \"Analizar mis plugins\" para usar los tuyos."));
        text = t; // lo que copia Copiar cadena
        repaint();
    }
    HexProcessor& proc;
    brand::Button btn[4] { brand::Button::filled, brand::Button::filled, brand::Button::filled, brand::Button::filled };
    juce::ComboBox type;
    juce::String text, note;
    std::vector<std::array<juce::String, 3>> steps;
    juce::Rectangle<int> body;
    juce::StringArray installed;
    bool scanned = false;
};
