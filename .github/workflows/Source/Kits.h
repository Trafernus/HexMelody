// Muestras de batería creadas por código (sin derechos de terceros), kits por género y muestras del usuario
enum HitKind { hKick, hSnare, hClap, hHat, hPerc, hShaker, hCrash };
struct Hit { const char* name; int kind; float a, b, c, d, e, f; };
// kick: Hz inicial, Hz final, s de caída de tono, s de cola, clic, saturación · snare: Hz tono, s tono, s ruido, Hz pasa altos, golpe, saturación
// clap: separación s, s cola, Hz centro, ancho, palmas, reverb · hat: s cola, Hz corte, metal · perc: Hz, razón 2º parcial, s cola, ruido, caída de tono, nivel 2º
static const std::vector<Hit> HITS[DRUMS] = { // añadir solo al final de cada fila
 { {"Reggaetón redondo",hKick,180,52,.035f,.22f,.25f,.25f}, {"Con pegada",hKick,260,58,.022f,.17f,.55f,.35f}, {"808 largo",hKick,150,43,.05f,.7f,.15f,.35f}, {"House seco",hKick,230,50,.028f,.24f,.4f,.2f},
   {"Lo-fi",hKick,140,56,.03f,.14f,.1f,.6f}, {"Distorsionado",hKick,240,48,.03f,.32f,.5f,1.0f}, {"Profundo",hKick,120,42,.045f,.38f,.08f,.1f}, {"Acústico",hKick,130,64,.02f,.12f,.7f,.1f}, {"Techno",hKick,300,46,.03f,.34f,.35f,.5f} },
 { {"Reggaetón",hSnare,210,.06f,.11f,900,.5f,.2f}, {"Timbal urbano",hSnare,330,.12f,.07f,700,.35f,.2f}, {"Trap seca",hSnare,190,.05f,.13f,1800,.8f,.4f}, {"Pop ancha",hSnare,185,.09f,.22f,1000,.6f,.2f},
   {"Lo-fi",hSnare,170,.07f,.09f,500,.2f,.7f}, {"Rimshot",hSnare,460,.03f,.03f,1500,.9f,.3f}, {"Escobilla",hSnare,150,.02f,.18f,2200,.05f,0}, {"Ochentera",hSnare,175,.12f,.34f,800,.6f,.4f}, {"Dura",hSnare,240,.1f,.24f,1200,.9f,.9f} },
 { {"Clásico",hClap,.011f,.13f,1300,.9f,4,.1f}, {"Ancho",hClap,.013f,.24f,1500,1.2f,4,.35f}, {"Seco",hClap,.008f,.07f,1700,.8f,3,0}, {"Chasquido",hClap,.0f,.045f,2400,.35f,1,.12f}, {"Palmas de grupo",hClap,.019f,.18f,1100,1.4f,6,.25f} },
 { {"Cerrado fino",hHat,.032f,8200,.4f,0,0,0}, {"Trap",hHat,.022f,9500,.7f,0,0,0}, {"House",hHat,.045f,7600,.5f,0,0,0}, {"Lo-fi",hHat,.035f,5200,.2f,0,0,0}, {"Metálico",hHat,.05f,6800,1.0f,0,0,0}, {"Ride suave",hHat,.22f,5600,.9f,0,0,0} },
 { {"Abierto",hHat,.22f,7600,.5f,0,0,0}, {"Largo",hHat,.42f,7000,.6f,0,0,0}, {"Corto",hHat,.13f,8400,.4f,0,0,0}, {"Sucio",hHat,.26f,5200,.9f,0,0,0} },
 { {"Rim",hPerc,820,1.7f,.035f,.15f,0,.5f}, {"Conga",hPerc,240,1.5f,.2f,.05f,.2f,.2f}, {"Bongo",hPerc,420,1.6f,.11f,.05f,.25f,.2f}, {"Cencerro",hPerc,560,1.48f,.16f,0,0,.9f}, {"Clave",hPerc,2450,1.0f,.05f,0,0,0},
   {"Timbal",hPerc,380,1.9f,.24f,.1f,.1f,.5f}, {"Madera",hPerc,960,2.4f,.045f,.05f,.1f,.35f}, {"Tom grave",hPerc,110,1.5f,.32f,.05f,.35f,.15f}, {"Gota",hPerc,900,1.0f,.09f,0,-.6f,0}, {"Triángulo",hPerc,3900,1.46f,.6f,0,0,.7f} },
 { {"Suave",hShaker,.045f,6000,.012f,0,0,0}, {"Arena",hShaker,.07f,4200,.02f,0,0,0}, {"Huevo",hShaker,.03f,7800,.006f,0,0,0}, {"Pandereta",hShaker,.11f,7000,.002f,1,0,0} },
 { {"Brillante",hCrash,1.4f,4500,.8f,0,0,0}, {"Oscuro",hCrash,1.8f,2600,.5f,0,0,0}, {"Corto",hCrash,.7f,5200,.7f,0,0,0} } };

struct Kit { const char* name; int sample[2][DRUMS]; }; // [0] versos, [1] coros
static const Kit KITS[] = { // añadir solo al final
 {"Reggaetón",     {{0,0,0,0,2,0,0,2},{0,0,1,0,0,2,0,0}}}, {"Dembow",         {{1,1,2,1,2,2,2,2},{1,1,1,1,0,5,2,0}}}, {"Perreo oscuro",  {{5,1,2,4,3,8,1,1},{5,0,1,4,3,3,1,1}}},
 {"Trap",          {{2,5,3,1,2,0,2,1},{2,2,0,1,0,8,2,0}}}, {"Pop",            {{7,3,3,0,2,0,0,2},{1,3,1,0,0,0,3,0}}}, {"House",          {{3,5,3,2,2,6,0,2},{3,3,1,2,0,6,0,0}}},
 {"Afro",          {{6,5,3,3,2,1,1,2},{6,5,0,2,2,5,1,0}}}, {"Lo-fi / R&B",    {{4,4,3,3,2,0,1,1},{4,4,0,3,2,6,1,1}}}, {"Acústico / jazz", {{7,6,3,5,2,4,2,1},{7,5,3,5,2,1,2,0}}},
 {"Años 80",       {{7,7,3,0,2,3,0,2},{1,7,1,0,0,5,3,0}}}, {"Techno",         {{8,5,3,4,2,0,2,1},{8,2,2,4,3,8,2,0}}}, {"Dubstep",        {{5,8,3,1,3,8,2,1},{5,8,4,4,3,7,2,0}}},
 {"Latino orgánico",{{6,1,3,5,2,1,1,2},{0,1,4,0,2,5,3,0}}} };
constexpr int KIT_COUNT = (int) std::size (KITS);
static const int KIT_OF[] = { 0,1,2,3,3,4,5,6,7,7,4,8,12,8,9,4,5,5,0,10,11 };

inline std::vector<float> makeHit (const Hit& h, double rate)
{
    const float length = h.kind == hKick ? h.d * 5 : h.kind == hSnare ? juce::jmax (h.b, h.c) * 5 : h.kind == hClap ? h.b * 5 + 0.1f + h.f * 0.6f : h.kind == hPerc ? h.c * 5 : h.kind == hShaker ? 0.35f : h.a * 4;
    std::vector<float> v ((size_t) (rate * juce::jlimit (0.05f, 4.0f, length)));
    juce::Random rng (juce::String (h.name).hashCode() + h.kind);
    const float sr = (float) rate, pi2 = juce::MathConstants<float>::twoPi;
    double phase = 0, phase2 = 0, metal[6] {}; float lp = 0, lp2 = 0, bp1 = 0, bp2 = 0;
    auto fall = [sr] (size_t i, float seconds) { return std::exp (-(float) i / (seconds * sr)); };
    auto high = [&] (float x, float hz) { const float k = 1 - std::exp (-pi2 * hz / sr); lp += k * (x - lp); const float y = x - lp; lp2 += k * (y - lp2); return y - lp2; };
    static const float METAL[6] = { 2.0f, 3.02f, 4.16f, 5.43f, 6.79f, 8.21f };
    for (size_t i = 0; i < v.size(); ++i)
    {
        const float white = rng.nextFloat() * 2 - 1; float x = 0;
        switch (h.kind)
        {
            case hKick:
                phase += (h.b + (h.a - h.b) * fall (i, h.c)) / sr;
                x = std::sin (pi2 * (float) phase) * fall (i, h.d) + h.e * 0.6f * white * fall (i, 0.0025f);
                x = std::tanh (x * (1 + 4 * h.f)) / std::tanh (1 + 4 * h.f); break;
            case hSnare:
                phase += h.a * (1 + 0.6f * fall (i, 0.008f)) / sr; phase2 += h.a * 1.59f / sr;
                x = 0.6f * (std::sin (pi2 * (float) phase) + 0.5f * std::sin (pi2 * (float) phase2)) * fall (i, h.b) + 1.1f * high (white, h.d) * (0.6f * fall (i, h.c) + h.e * fall (i, 0.006f));
                x = std::tanh (x * (1 + 3 * h.f)); break;
            case hClap:
            {
                float env = 0; const int n = (int) h.e;
                for (int k = 0; k < n; ++k) { const float at = (float) i / sr - k * h.a * (1 + 0.15f * (float) std::sin (k * 7.0)); if (at >= 0) env = juce::jmax (env, std::exp (-at / (k + 1 == n ? h.b * 0.5f : 0.004f))); }
                const float g = 2 * std::sin (juce::MathConstants<float>::pi * h.c / sr); bp1 += g * bp2; bp2 += g * (white - bp1 - h.d * bp2);
                x = bp2 * (env + h.f * 0.35f * fall (i, 0.22f)); break;
            }
            case hHat:
            case hCrash:
            {
                float m = 0; const float base = h.kind == hCrash ? 310.0f : 420.0f;
                for (int k = 0; k < 6; ++k) { metal[k] += base * METAL[k] / sr; m += metal[k] - std::floor (metal[k]) < 0.5 ? 0.2f : -0.2f; }
                x = high (white * (1 - 0.6f * h.c) + m * h.c, h.b) * (h.kind == hCrash ? fall (i, h.a * 0.4f) : fall (i, h.a)); break;
            }
            case hPerc:
                phase += h.a * (1 + h.e * fall (i, 0.03f)) / sr; phase2 += h.a * h.b / sr;
                x = (std::sin (pi2 * (float) phase) + h.f * std::sin (pi2 * (float) phase2) * fall (i, h.c * 0.7f)) * fall (i, h.c) + h.d * white * fall (i, 0.01f); break;
            default:
            {
                const float t = (float) i / sr, env = t < h.c ? t / h.c : std::exp (-(t - h.c) / h.a);
                float m = 0; if (h.d > 0) for (int k = 0; k < 6; ++k) { metal[k] += 1230.0 * METAL[k] / sr; m += metal[k] - std::floor (metal[k]) < 0.5 ? 0.15f : -0.15f; }
                x = high (white + m, h.b) * env;
            }
        }
        v[i] = x;
    }
    float peak = 0.0001f; for (float x : v) peak = juce::jmax (peak, std::abs (x));
    const size_t fade = juce::jmin (v.size(), (size_t) (rate * 0.004));
    for (size_t i = 0; i < v.size(); ++i) v[i] *= 0.95f / peak * (v.size() - i < fade ? (float) (v.size() - i) / (float) fade : 1.0f);
    return v;
}
inline std::vector<float> readHit (const juce::File& f, double rate) // muestra del usuario, en mono y a la frecuencia del DAW
{
    juce::AudioFormatManager formats; formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> in (formats.createReaderFor (f));
    if (in == nullptr || in->lengthInSamples < 8 || in->sampleRate <= 0) return {};
    const int count = (int) juce::jmin ((juce::int64) (in->sampleRate * 4), in->lengthInSamples);
    juce::AudioBuffer<float> b ((int) juce::jmin (2u, in->numChannels), count);
    in->read (&b, 0, count, 0, true, true);
    std::vector<float> v ((size_t) (count * rate / in->sampleRate));
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double at = (double) i * in->sampleRate / rate; const int k = juce::jmin (count - 2, (int) at); const float frac = (float) (at - k);
        for (int c = 0; c < b.getNumChannels(); ++c) v[i] += (b.getSample (c, k) * (1 - frac) + b.getSample (c, k + 1) * frac) / (float) b.getNumChannels();
    }
    return v;
}
// Elige de una carpeta la muestra que mejor le va a cada pieza, por el nombre del archivo
static const char* const HIT_WORDS[DRUMS] = { "kick,bombo,bd,bassdrum", "snare,caja,tarola,sd", "clap,palma,snap", "closed,hihat,hi-hat,hat,hh,ch", "open,oh,abierto", "perc,conga,bongo,rim,timbal,cowbell,tom", "shaker,maraca,tamb,guiro", "crash,ride,cymbal,plato" };
inline bool isHit (const juce::String& name, int row)
{
    const auto n = " " + name.toLowerCase().replaceCharacters ("_-.()", "     ") + " ";
    if (row == 3 && (n.contains ("open") || n.contains (" oh "))) return false;
    for (auto& w : juce::StringArray::fromTokens (HIT_WORDS[row], ",", "")) if (w.length() <= 3 && w != "hat" ? n.contains (" " + w + " ") : n.contains (w)) return true;
    return false;
}

struct DrumPlayer
{
    using Bank = std::array<std::array<std::vector<float>, DRUMS>, 2>;
    Bank bank;
    struct Voice { const std::vector<float>* data = nullptr; int at = 0, wait = 0; float gain = 0, fade = 1; bool stopping = false; };
    std::array<std::array<Voice, 2>, DRUMS> voices; // dos por pieza: la nueva entra mientras la anterior se apaga
    void hit (int t, int r, int velocity, int wait)
    {
        auto& pair = voices[(size_t) r];
        for (auto& v : pair) v.stopping = true;
        if (r == 3) for (auto& v : voices[4]) v.stopping = true; // el cerrado corta al abierto
        auto& v = pair[0].data == nullptr || pair[0].at > pair[1].at ? pair[0] : pair[1];
        v = { &bank[(size_t) t][(size_t) r], 0, wait, GAIN[r] * std::pow (velocity / 127.0f, 1.4f), 1, false };
    }
    void stop() { for (auto& p : voices) for (auto& v : p) v.data = nullptr; }
    void render (float* l, float* r, int n)
    {
        for (int k = 0; k < DRUMS; ++k)
            for (auto& v : voices[(size_t) k])
            {
                if (v.data == nullptr) continue;
                const float left = v.gain * (1 - juce::jmax (0.0f, PAN[k])), right = v.gain * (1 + juce::jmin (0.0f, PAN[k]));
                int i = juce::jmin (v.wait, n); v.wait -= i;
                for (; i < n && v.at < (int) v.data->size(); ++i)
                {
                    if (v.stopping) { v.fade *= 0.994f; if (v.fade < 0.001f) { v.data = nullptr; break; } }
                    const float x = (*v.data)[(size_t) v.at++] * v.fade; l[i] += x * left; r[i] += x * right;
                }
                if (v.data != nullptr && v.at >= (int) v.data->size()) v.data = nullptr;
            }
    }
    static Bank build (const int (&sample)[2][DRUMS], const juce::String (&file)[DRUMS], double rate)
    {
        Bank b;
        for (size_t r = 0; r < DRUMS; ++r)
        {
            if (file[r].isNotEmpty()) b[0][r] = b[1][r] = readHit (juce::File (file[r]), rate);
            for (size_t t = 0; t < 2; ++t) if (b[t][r].empty()) b[t][r] = makeHit (HITS[r][(size_t) juce::jlimit (0, (int) HITS[r].size() - 1, sample[t][r])], rate);
        }
        return b;
    }
private:
    static constexpr float GAIN[DRUMS] = { 0.31f, 0.2f, 0.17f, 0.075f, 0.075f, 0.13f, 0.05f, 0.1f }, PAN[DRUMS] = { 0, 0, 0, 0.18f, 0.22f, -0.35f, -0.25f, 0.1f };
};
