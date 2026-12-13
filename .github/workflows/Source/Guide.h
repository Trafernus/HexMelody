#pragma once
// Mismo orden que GENRES: tonos y tempo | lead | acordes | bajo | efectos y ajustes
static const char* const GUIDE[] = {
 "Am, Fm, C#m | 88-96|Pluck o campana corta|Pad suave o piano filtrado|Sub 808 con glide corto|Delay 1/8, reverb corta, sidechain leve",
 "Fm, Gm | 115-125|Lead cuadrado corto|Stabs secos|808 seco|Casi sin reverb, saturación",
 "Bbm, Fm | 92-100|Lead oscuro monofónico|Pad grave|808 distorsionado|Filtro pasa-bajos, reverb oscura",
 "C#m, Em | 130-150|Campana o flauta|Piano o coro etéreo|808 largo con slides|Reverb larga, half-time",
 "Cm, F#m | 138-145|Piano o cuerdas en staccato|Cuerdas oscuras|808 con slides|Hats en tresillo, reverb media",
 "C, G, D | 100-120|Synth brillante|Piano y guitarra|Bajo eléctrico o synth|Compresión suave, delay 1/4",
 "Am, Dm | 120-126|Pluck o voz cortada|Stabs de Rhodes|Bajo redondo a contratiempo|Sidechain, swing ligero",
 "Am, Em | 100-115|Marimba o kalimba|Guitarra limpia|Log drum o sub|Delay corto, paneo de percusión",
 "Dm, F | 70-85|Rhodes o guitarra|Acordes con 7ma|Bajo cálido|Vinilo, wow and flutter, pasa-bajos",
 "Eb, Ab | 65-80|Rhodes o synth suave|7mas y 9nas|Sub redondo|Chorus, plate reverb",
 "Em, A | 110-140|Guitarra eléctrica|Power chords|Bajo con púa|Overdrive, room reverb",
 "F, Bb | 100-160|Saxo o piano|7mas abiertas|Contrabajo|Reverb de sala",
 "D, G | 120-140|Flauta o voz|Guitarra de nylon|Contrabajo suave|Poca compresión",
 "C, G | 85-95 (3/4)|Violín o piano|Cuerdas|Bajo en el tiempo 1|Reverb de sala",
 "Am, Fm | 80-118|Saw con chorus (Juno)|Pad analógico|Bajo en corcheas|Reverb con gate, delay de cinta",
 "C, A | 105-125|Pluck o lead de pulso|Pad brillante|Synth bass en corcheas|Chorus, delay 1/8 con puntillo",
 "Fm, G#m | 126-130|Supersaw (7 voces, detune medio)|Supersaw ancho|Bajo a contratiempo|Sidechain fuerte, riser, reverb grande",
 "Am, F#m | 120-125|Pluck con decay corto|Pad con filtro lento|Sub rodante|Sidechain suave, delay ping-pong",
 "Am, C#m | 90-105|Pluck o guitarra|Piano o pad|Sub con glide|Delay 1/8, sidechain leve",
 "Gm, Am | 125-130|Stab o voz cortada|Stabs cortos|Bajo FM percutivo|Saturación, sidechain, filtro automatizado",
 "Fm, F#m | 140-150|Wavetable con LFO al filtro|Pad oscuro|Sub más growl medio|Distorsión, OTT, sub en mono" };

// Referencias: {género (-1 = sin perfil), artistas}
struct Ref { int genre; const char* names; };
static const Ref REFS[] = {
 {16,"Avicii|Tiësto|David Guetta|Dimitri Vegas & Like Mike|Martin Garrix|Calvin Harris"},
 {15,"The Chainsmokers"}, {6,"Daft Punk"}, {19,"John Summit|Mochakk|Odd Mob"}, {20,"Skrillex|Knock2|Crankdat|Ninajirachi"},
 {0,"Daddy Yankee|Don Omar|Ivy Queen|Tego Calderón|Vico C|Wisin & Yandel|Wisin|Yandel|Nicky Jam|J Balvin|Feid|Ozuna|Mora|Jhayco|Sech|Lenny Tavárez|J Alvarez|Alexis & Fido|Gotay|Alejo"},
 {2,"Jowell & Randy|De La Ghetto|Darell|Brytiago|Amenazzy|Ovi"},
 {3,"Bad Bunny|Anuel AA|Arcángel|Eladio Carrión|Bryant Myers|Myke Towers|Pablo Chill-E|Yovngchimi|Darkiel|Dei V|Lit Killah"},
 {1,"Totoy El Frio"}, {9,"Rels B"},
 {18,"Karol G|Rauw Alejandro|Maluma|Blessd|Bizarrap|Tiago PZK|Natti Natasha|Kevin Roldán|Boza|Lyanno|Juan Duque|Pailita|Joyce Santana|Farruko|Fariana|Keityn|Shakira|Manuel Turizo|Sebastián Yatra|Camilo|Becky G|María Becerra|CNCO|Piso 21|Chyno Miranda|Gente de Zona|Prince Royce|Carlos Vives|Luis Fonsi|Alejandro Sanz|Reik|Aitana|Gusttavo Lima"},
 {-1,"Sam Clayton|IWARO|ALOU Productions|Milo Mae|Robi|Dekko|Jotaerre|Ainara|Lil Catra|Luzardo|Leo Bash|Kevin Calderón|Rey Cruz|Ufell|Dj Pacman"} };
