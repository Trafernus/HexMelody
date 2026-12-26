#pragma once
#include "Theory.h"

struct Idea { std::vector<Note> notes; int form, contour; };

// q/a = ritmo de pregunta y respuesta (semicorcheas). Bajo: x raíz, o octava, 5 quinta.
// gate = duración máxima de una nota en negras (evita huecos). comp: 0 sostenido, 1 stabs, 2 arpegio, 3 rítmico
struct Style { const char* name; int genre, bpm, scale, prog[4]; const char *q, *a, *bass;
               float gate; int leap, octave, voicing, comp; bool counter; const char* artists; };
static const Style STYLES[] = {
 {"Reggaetón clásico",0,95,5,{0,0,4,4},"x..x..x.x.x...x.","x..x..x...x.x...","x..x..x.x..x..x.",0.75f,15,0,0,1,false,
  "Daddy Yankee|Don Omar|Ivy Queen|Tego Calderón|Vico C|Wisin & Yandel|Wisin|Yandel|Nicky Jam|Alexis & Fido|J Alvarez|Gotay|De La Ghetto|Jowell & Randy|Darell"},
 {"Reggaetón atmosférico",0,92,5,{5,6,0,0},"x..x..x...x..x..","..x.x..x..x.....","x..x..x.x.....5.",1.5f,20,0,1,0,true,
  "Feid|Mora|Jhayco|J Balvin|Ozuna|Sech|Lenny Tavárez|Alejo|Rauw Alejandro|Lyanno|Dei V"},
 {"Trap latino",3,140,7,{0,5,3,4},"x.....x.x..x....","x...x..x....x.x.","x.....x...o.....",2.0f,30,0,0,0,true,
  "Bad Bunny|Anuel AA|Arcángel|Eladio Carrión|Bryant Myers|Myke Towers|Pablo Chill-E|Yovngchimi|Darkiel|Brytiago|Amenazzy|Lit Killah|Ovi"},
 {"Urban pop",18,100,5,{5,2,6,0},"x.x..x.xx.x...x.","x..x.x..x.x.x...","x..x..x.x..5..x.",1.0f,20,0,1,3,true,
  "Karol G|Maluma|Blessd|Bizarrap|Tiago PZK|Natti Natasha|Kevin Roldán|Boza|Juan Duque|Pailita|Joyce Santana|Farruko|Fariana|Keityn|Shakira|Manuel Turizo|Sebastián Yatra|Camilo|Becky G|María Becerra|CNCO|Piso 21|Chyno Miranda|Gente de Zona|Aitana|Rels B"},
 {"Pop latino / balada",5,92,0,{0,4,5,3},"x...x.x.x..x....","x.x.x...x...x...","x.......x...5...",2.0f,30,0,0,2,true,
  "Prince Royce|Carlos Vives|Luis Fonsi|Alejandro Sanz|Reik|Gusttavo Lima"},
 {"Festival melódico",16,126,0,{5,3,0,4},"x..x..x.x.x.x...","x..x..x.x..x.x..","..x...x...x...x.",1.0f,35,12,0,3,false,
  "Avicii|Martin Garrix"},
 {"Big room",16,128,5,{0,5,2,6},"x..x..x...x.x.x.","x..x..x..x..x.x.","..x...x...o...o.",0.75f,35,12,0,1,false,
  "Tiësto|Dimitri Vegas & Like Mike"},
 {"Dance pop",16,124,5,{0,5,2,6},"x.x.x..x.x..x...","x.x.x..x..x.x...","..x...o...x...o.",1.0f,20,0,0,1,true,
  "David Guetta|Calvin Harris|The Chainsmokers"},
 {"French / filter house",6,120,1,{0,3,0,3},"..x.x..x..x.x...","x..x..x...x.....","x..o..x.x..o..5.",0.5f,30,0,1,1,false,
  "Daft Punk"},
 {"Tech house",19,127,2,{0,0,1,0},"..x..x....x..x..","..x..x..x.......","..x.xx...xx...x.",0.4f,10,0,0,1,true,
  "John Summit|Mochakk|Odd Mob"},
 {"Bass music",20,145,9,{0,1,0,6},"x..x..x.x.......","x.x...x..x..x...","x.....x.o...x...",0.75f,45,0,0,0,true,
  "Skrillex|Knock2|Crankdat|Ninajirachi"},
 // Añadir siempre al final: los proyectos guardan la posición
 {"Urbano melódico",0,98,5,{0,5,2,6},"x.xx..x.x..x..x.","..x.x.x.x..x....","x..x..x.x..x..x.",1.0f,20,0,3,0,true,
  "Quevedo|Saiko|Rels B|Lola Índigo|Abraham Mateo|Aitana|Ana Mena|Omar Montes"},
 {"Reggaetón de playa",0,96,5,{5,6,0,2},"..x.x.x...x.x.x.","x..x..x.x.......","x.....x.x.....x.",1.5f,18,0,1,0,true,
  "Bad Bunny (reggaetón)|Tainy|Álvaro Díaz|Omar Courtz|Chencho Corleone|Danny Ocean|Beéle|Kapo"},
 {"Perreo actual",2,98,2,{0,0,1,0},"x.xx.xx.x.x.....","x.xx.x..x.x.x...","x..x..x.x..x..x.",0.6f,12,0,0,1,false,
  "Bad Gyal|Young Miko|Tokischa|Cris MJ|FloyyMenor|El Bogueto|Yeri Mua|Villano Antillano|El Malilla"},
 {"Reggaetón romántico 2000",0,92,5,{0,5,2,6},"x..x..x...x.x.x.","x.x...x.x.......","x..x..x.x..x..x.",1.25f,25,0,0,2,true,
  "Plan B|Zion & Lennox|Tony Dize|RKM & Ken-Y|Héctor & Tito|Baby Rasta & Gringo|Lunay"},
 {"Dembow dominicano",1,118,5,{0,0,5,6},"x.xx.xx.x.xx....","xx.x..x.x.x.....","x..x..x.x..x..x.",0.4f,10,0,0,1,false,
  "El Alfa|Rochy RD|Chimbala|Kiko el Crazy|Angel Dior|Donaty"},
 {"Afrobeats",7,104,5,{0,5,2,6},"..x.x..x..x.x...","x..x.x....x..x..","x.....x...x...x.",0.75f,18,0,3,3,true,
  "Burna Boy|Wizkid|Rema|Tems|Ayra Starr|Davido|Omah Lay|Tyla"},
 {"Progressive house",16,128,0,{5,3,0,4},"x.xx.x.xx.x.x...","x.xx.x.x..x.x.x.","..x...x...x...x.",0.75f,30,12,3,3,false,
  "Swedish House Mafia|Alesso|Axwell|Nicky Romero|Zedd|Hardwell|Eric Prydz"},
 {"Tropical house",17,108,0,{3,4,5,0},"x..x..x..x.x....","..x.x..x..x.x...","x..x..x...x.....",0.6f,25,12,3,3,true,
  "Kygo|Lost Frequencies|Sam Feldt|Matoma|Jonas Blue"},
 {"Melodic techno",17,124,5,{0,0,5,6},"x..x..x..x..x..x","x..x..x.....x...","..x...x...x...x.",0.6f,15,0,0,0,true,
  "Anyma|Tale Of Us|ARTBAT|CamelPhat|Fred again..|Rüfüs Du Sol|Argy"},
 {"R&B oscuro",9,75,5,{5,6,0,2},"..x.xxx...x.....","x...x.xx..x.....","x.....x...x.....",1.5f,22,0,3,0,true,
  "The Weeknd (R&B)|SZA|Bryson Tiller|Brent Faiyaz|PARTYNEXTDOOR|Kali Uchis"},
 {"Synth pop actual",15,116,5,{5,6,0,4},"x.x.x..x..x.x...","x.x.x..x.x......","x.x.x.x.x.x.x.x.",0.9f,28,0,0,0,true,
  "The Weeknd|Dua Lipa|Harry Styles|Tame Impala|M83"},
 {"Drill",4,142,7,{0,5,0,4},"x..x..x...x..x..","..x..x....x.....","x.....x....x..x.",0.75f,25,0,0,0,true,
  "Central Cee|Pop Smoke|Ice Spice|Headie One|Morad"},
 {"Lo-fi",8,80,1,{1,4,0,5},"x.....x.x.x.....","..x.x.....x.....","x.....x.x.......",1.5f,28,0,3,0,false,
  "Nujabes|J Dilla|Joji|Jinsang|idealism"} };

struct Pattern { const char *name, *q, *a; };
static const Pattern PATTERNS[] = {
    {"Tresillo",     "x..x..x.x..x..x.", "x..x..x...x.x..."}, {"Dembow",       "x..x..x..x.x..x.", "...x..x....x..x."},
    {"Contratiempo", "..x...x...x...x.", "..x..x....x..x.."}, {"Corcheas",     "x.x.x.x.x.x.x...", "x.x.x.x.x...x..."},
    {"Llamada corta","x.xx.x..........", "........x.xx.x.."}, {"Trap rebote",  "x.....xx..x.....", "x..x....x.....x."},
    {"Progresivo",   "x..x..x..x..x.x.", "x..x..x.x..x...."}, {"Arpegio 16",   "xxxxxxxxxxxxxxxx", "xxx.xxx.xxx.xx.."} };

#include "Composer.h"
#include "Critic.h"
