#pragma once
// Dirección creativa: cada idea pertenece a una escena. De ella salen la explicación y los sonidos de cada parte.
enum { inUrban = 1, inTrap = 2, inClub = 4, inSoul = 8, inSong = 16 }; // 1 << Family
struct Scene { const char *name, *text, *detail; int families, moods; const char *lead, *chords, *bass, *answer; }; // moods: bits de MOODS
static const Scene SCENES[] = { // añadir solo al final
 {"Playa","un beat con sonidos de playa","olas de fondo muy bajitas, marimba delante y percusión de madera",inUrban|inClub|inSong,0x98,"Marimba de playa","Guitarra limpia","808","Steel drum"},
 {"Chiringuito al atardecer","un beat de atardecer en la arena","guitarra limpia, coro ancho y shaker suave",inUrban|inSong|inSoul,0xa6,"Guitarra limpia","Pad cálido","Sub limpio","Flauta"},
 {"Isla","un ritmo de isla, con aire caribeño","steel drum, bajo redondo y congas a los lados",inUrban|inClub,0x98,"Steel drum","Órgano house","Bajo eléctrico","Marimba de playa"},
 {"Perreo de sótano","un perreo oscuro de sótano con luces rojas","lead seco, casi sin reverb, y el bajo muy delante",inUrban,0x4d,"Lead ácido","Pad oscuro","Bajo sucio","Voz cortada"},
 {"Madrugada","un tema de madrugada, volviendo a casa solo","mucho espacio, lluvia o ciudad lejana de fondo",inUrban|inTrap|inSoul|inSong,0xc3,"Campana de cristal","Pad oscuro","808","Voz cortada"},
 {"Azotea","una noche en la azotea con la ciudad encendida","synth suave, acordes con 9na y bajo que respira",inUrban|inSoul|inClub,0x86,"Lead suave","Juno","Sub limpio","Piano eléctrico"},
 {"Carretera","conducir de noche con neones","arpegio constante, caja con reverb cortada y pad ancho",inSong|inClub|inUrban,0x5a,"Lead retro","Juno","Bajo ochentero","Campana de cristal"},
 {"Estadio","un coro que canta un estadio entero","sonidos anchos, palmas en capas y bajo simple",inClub|inSong,0x18,"Supersaw","Supersaw","Sub limpio","Voz cortada"},
 {"Festival al sol","el momento de manos arriba en un festival de día","pluck que abre el filtro poco a poco y piano brillante",inClub,0x18,"Pluck tropical","Stab house","Bajo pluck","Supersaw"},
 {"Club profundo","un club oscuro a las cuatro de la mañana","pocos elementos, filtro que se mueve lento y groove constante",inClub,0x4d,"Lead ácido","Pad oscuro","Reese","Voz cortada"},
 {"Amanecer","un cierre al amanecer, emotivo pero bailable","melodía larga, cuerdas detrás y bombo suave",inClub|inSong,0x32,"Lead suave","Cuerdas","Bajo pluck","Arpa"},
 {"Selva","un ritmo de selva con madera y percusión","kalimba, troncos y voces cortadas como percusión",inUrban|inClub,0x5c,"Kalimba","Guitarra apagada","Log drum","Flauta"},
 {"Fiesta afro","una fiesta al aire libre, baile y sudor","log drum contestando a la melodía y shaker abierto",inUrban|inClub,0x9c,"Kalimba","Piano eléctrico","Log drum","Guitarra apagada"},
 {"Película de terror","un trap de película de terror","piano desafinado, campana lejana y silencios largos",inTrap|inUrban,0x41,"Campana de cristal","Piano de fieltro","808","Cuerdas"},
 {"Calle fría","una calle fría en invierno","cuerdas cortas, 808 con deslizamientos y voz cruda delante",inTrap,0x0d,"Flauta","Cuerdas","808","Campana de cristal"},
 {"Nube","un trap flotando en una nube","campanas con eco, pad de voces y batería a medio tiempo",inTrap|inSoul,0xe2,"Campana de cristal","Coro","808","Arpa"},
 {"Lujo","un tema de lujo, lento y seguro","flauta o arpa al frente y mucho silencio entre frases",inTrap|inUrban,0x0d,"Arpa","Piano de fieltro","808","Flauta"},
 {"Videojuego","un nivel secreto de videojuego","notas cortas, ondas simples y saltos de octava",inTrap|inClub|inSong,0x58,"Lead retro","Stab house","Bajo ochentero","Kalimba"},
 {"Habitación","grabar en tu cuarto con la ventana abierta","piano de fieltro cerca, ruido de cinta y batería suave",inSoul|inSong,0xa2,"Piano de fieltro","Piano eléctrico","Bajo eléctrico","Guitarra limpia"},
 {"Café con lluvia","una tarde de lluvia en un café","piano eléctrico, escobillas y vinilo de fondo",inSoul,0xe2,"Flauta","Piano eléctrico","Bajo eléctrico","Campana de cristal"},
 {"Vela encendida","una canción íntima, a media luz","voz casi susurrada, acordes largos y bajo mínimo",inSoul|inUrban|inSong,0x26,"Guitarra limpia","Piano eléctrico","Sub limpio","Coro"},
 {"Carta de despedida","una balada de despedida","piano solo al principio y cuerdas que entran en el coro",inSong|inSoul,0x22,"Piano de fieltro","Cuerdas","Sub limpio","Arpa"},
 {"Verano de los 80","un verano de los años 80","sintes brillantes, bajo a corcheas y caja enorme",inSong|inClub,0x98,"Lead retro","Juno","Bajo ochentero","Campana de cristal"},
 {"Bajo el agua","un viaje bajo el agua","sonidos filtrados que se abren, ecos largos y nada de prisa",inClub|inTrap|inSoul,0xc2,"Kalimba","Pad cálido","Sub limpio","Campana de cristal"},
 {"Fuera de este mundo","algo que no se parece a nada: extraño, pero pegajoso","sonidos raros delante y una base muy simple que los sujete",inUrban|inTrap|inClub|inSoul|inSong,0x49,"Voz cortada","Coro","Reese","Lead ácido"},
 {"Máquina","una fábrica que baila","golpes secos, bajo saturado y repetición sin descanso",inClub|inTrap,0x09,"Lead ácido","Stab house","Bajo sucio","Voz cortada"} };
constexpr int SCENE_COUNT = (int) std::size (SCENES);

inline int sceneOf (const Settings& s)
{
    if (s.scene > 0) return s.scene - 1;
    Dice d (s.melSeed * 101LL + s.genre * 5 + s.mood);
    if (s.weird == 2 && d.chance (40)) return 24;
    std::vector<int> fits;
    for (int pass = 0; pass < 2 && fits.empty(); ++pass) // si ninguna casa con el ánimo, basta con el género
        for (int i = 0; i < SCENE_COUNT; ++i)
            if ((SCENES[i].families & (1 << familyOf (s.genre))) != 0 && (pass == 1 || (SCENES[i].moods & (1 << s.mood)) != 0)) fits.push_back (i);
    return fits[(size_t) d.below ((int) fits.size())];
}
// Explica la idea con lo que de verdad tiene la melodía
inline juce::String direction (const Settings& s, const std::vector<Note>& notes)
{
    const auto& scene = SCENES[sceneOf (s)];
    const auto f = features (notes, loopLength (s), SIGS[s.sig].num * 4.0 / SIGS[s.sig].den);
    juce::String t;
    t << U ("Esta melodía está pensada para ") << U (scene.text) << ": " << U (scene.detail) << ". ";
    t << U (f[fDensity] < 3.2 ? "Va lenta y deja mucho sitio a la voz" : f[fDensity] < 5.5 ? "Va a paso medio" : "Va rápida y lleva ella el movimiento")
      << U (f[fSync] > 0.55 ? ", empujando entre los golpes" : f[fSync] < 0.3 ? ", apoyada en el pulso" : ", jugando con el pulso") << ".";
    if (const int tricks = tricksOf (s); tricks != 0)
    {
        juce::StringArray list;
        for (int i = 0; i < trCount; ++i) if ((tricks & (1 << i)) != 0) list.add (U (TRICKS[i]));
        t << " Lo raro: " << (list.size() > 1 ? list.joinIntoString (", ", 0, list.size() - 1) + " y " + list[list.size() - 1] : list[0]) << ".";
    }
    return t;
}
