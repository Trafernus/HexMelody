// Prueba de la interfaz: abre el editor, pulsa los controles y guarda capturas en la carpeta indicada.
// cmake -B build -DGHOST_TESTS=ON && cmake --build build --target GhostTest
#include "../Source/Plugin.cpp"
#include <iostream>

static int failures = 0;
static void check (bool ok, const char* what) { std::cout << (ok ? "ok    " : "FALLO ") << what << "\n"; failures += ok ? 0 : 1; }

template <typename T> static T* find (juce::Component& root, const juce::String& name) // por título o texto
{
    for (auto* c : root.getChildren())
    {
        if (auto* t = dynamic_cast<T*> (c))
        {
            auto* b = dynamic_cast<juce::Button*> (c);
            if (c->getTitle() == name || (b != nullptr && b->getButtonText() == name)) return t;
        }
        if (auto* t = find<T> (*c, name)) return t;
    }
    return nullptr;
}
static juce::Component* top = nullptr;
static void press (const char* name)
{
    auto* b = find<juce::Button> (*top, U (name));
    if (b == nullptr) { check (false, name); return; }
    if (auto* t = dynamic_cast<juce::ToggleButton*> (b)) t->setToggleState (! t->getToggleState(), juce::dontSendNotification);
    b->onClick();
}
static void choose (const char* name, int id)
{
    auto* c = find<juce::ComboBox> (*top, U (name));
    if (c == nullptr) { check (false, name); return; }
    c->setSelectedId (id, juce::dontSendNotification); c->onChange();
}
static std::vector<Note> only (HexProcessor& p, int ch) { std::vector<Note> v; for (auto& n : p.notes) if (n.channel == ch) v.push_back (n); return v; }
static bool same (const std::vector<Note>& a, const std::vector<Note>& b)
{
    return a.size() == b.size() && std::equal (a.begin(), a.end(), b.begin(), [] (const Note& x, const Note& y) { return x.pitch == y.pitch && std::abs (x.start - y.start) < 0.001 && std::abs (x.length - y.length) < 0.001; });
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (Taste::file().existsAsFile()) { std::cout << "Hay votos reales guardados: ejecuta con otra carpeta de usuario\n"; return 2; }
    const auto out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "capturas");
    out.createDirectory();
    if (argc > 2) // proyecto guardado con la versión anterior: estado y notas esperadas
    {
        juce::MemoryBlock st; juce::File (argv[2]).loadFileAsData (st);
        HexProcessor old; old.setStateInformation (st.getData(), (int) st.getSize());
        juce::String t; for (auto& n : old.notes) t << n.channel << " " << n.pitch << " " << n.velocity << " " << juce::String (n.start, 4) << " " << juce::String (n.length, 4) << "\n";
        check (t.isNotEmpty() && t == juce::File (juce::String (argv[2]) + ".txt").loadFileAsString(), "un proyecto antiguo sin editar conserva sus notas");
    }
    HexProcessor p;
    p.setPlayConfigDetails (0, 2, 44100, 512); p.prepareToPlay (44100, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    top = ed.get();
    auto shot = [&] (const char* name) {
        const auto file = out.getChildFile (juce::String (name) + ".png"); file.deleteFile();
        juce::FileOutputStream s (file); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), s);
    };
    auto run = [&] (int blocks) { juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer m; for (int i = 0; i < blocks; ++i) { m.clear(); p.processBlock (a, m); } };

    press ("Preset siguiente"); press ("Preset siguiente");
    check (p.settings.genre == 0 && p.settings.mood == 5 && p.settings.melSeed == 7302, "las flechas recorren los presets");
    check (find<juce::Button> (*ed, U ("Reggaetón romántico")) != nullptr, "el nombre del preset se ve");
    press ("Escuchar / Parar"); check (p.preview, "escuchar"); run (300); shot ("1-principal");
    press ("Escuchar / Parar"); check (! p.preview, "parar"); run (1);

    auto mel = only (p, 1), cho = only (p, 2), bas = only (p, 3);
    press ("Regenerar melodía");
    check (! same (mel, only (p, 1)) && same (cho, only (p, 2)) && same (bas, only (p, 3)), "regenerar melodía solo cambia la melodía");
    press ("Regenerar acordes"); check (! same (cho, only (p, 2)), "regenerar acordes");
    mel = only (p, 1); cho = only (p, 2);
    const int bassSeed = p.settings.bassSeed; press ("Regenerar bajo"); check (p.settings.bassSeed != bassSeed && same (mel, only (p, 1)) && same (cho, only (p, 2)), "regenerar bajo solo cambia el bajo");
    const int seed = p.settings.melSeed; press ("Generar"); check (p.settings.melSeed != seed, "generar todo");

    choose ("Tipo de melodía", 4); check (p.settings.melType == 3, "tipo de melodía");
    choose ("Tipo de acordes", 24); check (p.settings.voicing == 2 && p.settings.chords == 3, "cantidad y forma de acordes");
    choose ("Tipo de bajo", 5); check (p.settings.bassType == 4, "tipo de bajo");
    choose ("Género", 14); check (p.settings.genre == 13 && p.settings.sig == 1 && p.settings.scale == 0, "el género propone escala y compás");
    choose ("Ánimo", 5); check (p.settings.mood == 4 && p.settings.prog == 1, "ánimo");
    press ("Ajustes");
    choose ("Tonalidad", 3); check (p.settings.key == 2, "tonalidad");
    choose ("Escala", 2); check (p.settings.scale == 1, "escala");
    choose ("Compás", 1); check (p.settings.sig == 0, "compás");
    choose ("Duración", 8); check (p.settings.bars == 8, "duración");
    choose ("Sección", 2); check (totalBars (p.settings) == 60, "canción completa");
    choose ("Patrón rítmico", 3); check (p.settings.pattern == 2, "patrón");
    choose ("Artista de referencia", 1); check (p.settings.style == 1 && p.settings.genre == 0, "referencia");
    press ("Melodía nueva sola (Auto)"); shot ("2-ajustes"); press ("Melodía nueva sola (Auto)");
    press ("Ajustes"); shot ("3-cancion");
    choose ("Sección", 1);

    size_t before = only (p, 1).size();
    press ("Menos notas"); check (only (p, 1).size() == before - 1, "menos notas");
    press ("Más notas"); check (only (p, 1).size() == before, "más notas");
    mel = only (p, 1); press ("Octava +"); check (only (p, 1)[0].pitch == mel[0].pitch + 12, "octava +");
    press ("Octava −"); check (same (only (p, 1), mel), "octava −");
    press ("Corto"); check (only (p, 1)[0].length < mel[0].length, "corto"); press ("Largo");
    juce::MemoryBlock state; p.getStateInformation (state);
    HexProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    check (same (only (p, 1), only (q, 1)), "el proyecto conserva las ediciones");

    before = only (p, 1).size();
    press ("Me gusta: guardar en favoritos"); check (Taste::file().existsAsFile(), "favorito guardado");
    auto liked = only (p, 1); press ("Generar"); press ("Preset siguiente"); 
    press ("Preset anterior"); press ("Preset anterior");
    for (int i = 0; i < 11 && ! same (liked, only (p, 1)); ++i) press ("Preset siguiente");
    check (same (liked, only (p, 1)), "el favorito vuelve con sus notas");
    press ("No me gusta: dame otra distinta"); press ("Generar para mí");

    // Rechazo: siempre otra idea, nunca parecida a lo rechazado
    {
        double worst = 0; const int first = p.session.rejected();
        for (int i = 0; i < 12; ++i)
        {
            const auto no = Session::describe (p.notes, p.settings);
            press ("No me gusta: dame otra distinta");
            const auto now = Session::describe (p.notes, p.settings);
            for (auto& x : p.session.shown) if (x.verdict < 0) worst = juce::jmax (worst, Session::alike (now, x));
            if (now.prog == no.prog) worst = 1;
        }
        std::cout << "ok    parecido máximo con lo rechazado: " << worst << "\n";
        check (worst < 0.6 && p.session.rejected() == first + 12, "rechazar trae algo distinto");
        const auto now = p.notes; press ("Generar"); press ("Volver a la idea anterior"); check (same (now, p.notes), "volver a la idea anterior");
    }
    shot ("8-rechazo");
    press ("Arreglar"); check (totalBars (p.settings) == p.settings.bars, "arreglar conserva la duración");

    // Estructuras
    {
        choose ("Sección", 1);
        const auto loop = only (p, 1);
        press ("Más notas"); const auto hand = only (p, 1);
        auto* bar = find<juce::Button> (*ed, "Elegir estructura"); check (bar != nullptr, "botón de estructura");
        auto* song = bar == nullptr ? nullptr : dynamic_cast<SongBar*> (bar->getParentComponent());
        if (song == nullptr) return 1;
        for (int k = 0; k < (int) STRUCTURES.size(); ++k)
        {
            song->use (k);
            int bars = 0; for (auto b : STRUCTURES[(size_t) k].song) bars += SECTIONS[b].bars;
            check (totalBars (p.settings) == bars && p.settings.songCount == (int) STRUCTURES[(size_t) k].song.size(), STRUCTURES[(size_t) k].name);
        }
        song->use (0); shot ("9-estructura");
        auto part = [&] (int index) { Block b; blockNumber (p.settings, index, b); const double l = barBeats (p.settings); std::vector<Note> v;
                                      for (auto& n : p.notes) if (n.channel == 1 && n.start >= b.start * l - 0.1 && n.start < (b.start + b.bars) * l - 0.1) { v.push_back (n); v.back().start -= b.start * l; } return v; };
        auto chorus = part (3); chorus.resize (juce::jmin (chorus.size(), hand.size()));
        check (same (chorus, hand), "el coro usa la melodía editada a mano");
        check (! same (part (2), part (6)) || ! same (part (1), part (4)) , "las secciones repetidas varían");
        const auto moved = part (5); song->move (5, 1);
        check (p.settings.song[1] == 5 && same (moved, part (1)), "mover una sección conserva sus notas");
        song->act (1, 3); check (p.settings.songCount == 9, "quitar"); song->insert (2, 7); check (p.settings.song[2] == 7 && p.settings.songCount == 10, "añadir drop");
        const auto version = part (1); song->act (1, 2); check (! same (version, part (1)), "otra versión de la sección");
        juce::MemoryBlock st; p.getStateInformation (st); HexProcessor q2; q2.setStateInformation (st.getData(), (int) st.getSize());
        check (same (q2.notes, p.notes) && q2.settings.song == p.settings.song, "el proyecto conserva la canción");
        p.drum.on = true;
        for (int i : { 0, 4 })
        {
            juce::MidiFile mf; juce::FileInputStream in (song->midiOf (i)); Block b; blockNumber (p.settings, i, b);
            const bool read = in.openedOk() && mf.readFrom (in); double end = 0; bool drums = false;
            for (int t = 0; t < mf.getNumTracks(); ++t) { end = juce::jmax (end, mf.getTrack (t)->getEndTime()); for (auto* e : *mf.getTrack (t)) drums = drums || e->message.getChannel() == 10; }
            check (read && end <= b.bars * barBeats (p.settings) * 960 + 1 && drums, "MIDI de una sección, con batería");
        }
        p.preview = true; run (6000); p.preview = false; run (1); p.drum.on = false;
        song->use (-1); check (p.settings.part == 0 && same (only (p, 1), hand), "volver al loop recupera lo editado");
        juce::ignoreUnused (loop);
    }

    // Ventana
    const int fullWidth = ed->getWidth();
    choose ("Tamaño de ventana", 60); check (ed->getWidth() == juce::roundToInt (1140 * 0.6), "ventana al 60 %"); shot ("10-pequena");
    ed->setSize (1425, 950); check (std::abs (p.windowScale - 1.25) < 0.001, "esquina: escala libre");
    press ("Vista compacta"); check (ed->getWidth() == 950 && p.compact, "vista compacta"); shot ("11-compacta");
    press ("Generar"); press ("Vista completa"); check (! p.compact, "vista completa"); 
    choose ("Tamaño de ventana", 75);
    { std::unique_ptr<juce::AudioProcessorEditor> other; HexProcessor q3; ed = nullptr; top = nullptr; other.reset (q3.createEditor()); check (other->getWidth() == 855, "recuerda el tamaño"); }
    ed.reset (p.createEditor()); top = ed.get(); choose ("Tamaño de ventana", 100); check (ed->getWidth() == fullWidth, "ventana al 100 %");

    press ("Drum Machine"); press ("Batería"); check (p.drum.on, "activar batería");
    p.preview = true; run (150); shot ("4-bateria"); p.preview = false; run (1);
    press ("Sonido y FX"); press ("Analizar mis plugins"); shot ("5-sonido-fx");
    press ("Copiar cadena");
    press ("Melodía para este sonido"); check (p.settings.melType == 5, "melodía para el sonido");
    press ("Guía de sonido y teoría"); shot ("6-guia"); press ("Guía de sonido y teoría");

    press ("Capturar lo que tocas en esta pista"); check (p.capturing, "capturar");
    {
        juce::AudioBuffer<float> a (2, 512); int block = 0;
        for (int pitch : { 62, 65, 69, 67, 65, 64, 62, 62 })
            for (int i = 0; i < 40; ++i, ++block)
            {
                juce::MidiBuffer m;
                if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, pitch, (juce::uint8) 100), 0);
                if (i == 35) m.addEvent (juce::MidiMessage::noteOff (1, pitch), 0);
                p.processBlock (a, m);
            }
    }
    press ("Detener captura"); check (! p.capturing && p.edited == 30, "la captura crea la idea");
    auto* s = find<juce::Button> (*ed, "Sugerencias para lo capturado"); check (s != nullptr && s->isVisible(), "aparecen las sugerencias");
    shot ("7-captura");
    for (int ch = 0; ch < 4; ++ch) check (p.writeMidi (ch, out.getChildFile ("prueba.mid")).getSize() > 50, "MIDI para arrastrar");
    out.getChildFile ("prueba.mid").deleteFile();
    ed = nullptr;
    std::cout << (failures == 0 ? "TODO BIEN\n" : "HAY FALLOS\n");
    return failures == 0 ? 0 : 1;
}
