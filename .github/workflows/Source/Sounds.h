#pragma once
// Sonidos propios por parte: siempre disponibles, sin depender de ningún VST instalado.
enum Generator { gSine, gSaw, gSquare, gTri, gFM, gString, gModal, gOrgan, gVoice };
enum { forLead = 1, forChords = 2, forBass = 4, forAnswer = 8 };
struct Patch
{
    const char *name, *words; int roles, gen;   // words: para buscar presets parecidos en los VST del usuario
    float a, d, s, r;                           // envolvente en segundos (s = nivel)
    float cut, sweep, sweepTime, res;           // filtro: Hz, octavas que abre y cuánto tarda en cerrar
    float spread; int voices;                   // cents y osciladores al unísono
    float sub, noise, ratio, index, indexTime;  // FM, o juego de parciales en gModal
    float vibrato, drive, reverb, delay, chorus, gain; int octave;
};
static const Patch PATCHES[] = { // añadir solo al final: los proyectos guardan el índice
 {"Ghost clásico","pluck,lead,soft",forLead|forChords|forBass|forAnswer,gTri, .004f,.9f,.25f,.08f, 2600,1.5f,.2f,.1f, 0,1, 0,0,0,0,0, 0,0,.08f,0,0, .269f,0},
 {"Marimba de playa","marimba,mallet,tropical,wood,pluck",forLead|forAnswer,gModal, .001f,.55f,0,.15f, 9000,0,.1f,0, 0,1, 0,.03f,0,1,0, 0,0,.18f,.12f,0, .262f,0},
 {"Pluck tropical","pluck,tropical,summer,house",forLead|forAnswer|forChords,gSaw, .002f,.28f,.0f,.12f, 700,3.2f,.12f,.25f, 9,2, 0,0,0,0,0, 0,0,.16f,.2f,.2f, .421f,0},
 {"Guitarra limpia","guitar,nylon,acoustic,clean,guitarra",forLead|forChords|forAnswer,gString, .001f,1.8f,0,.12f, 5200,0,.1f,0, 0,1, 0,0,0,.5f,0, 0,0,.14f,.08f,.15f, .749f,0},
 {"Flauta","flute,flauta,wind,pan,breath",forLead|forAnswer,gSine, .05f,.3f,.8f,.12f, 5000,0,.1f,0, 0,1, 0,.05f,0,0,0, .012f,.1f,.24f,.1f,0, .082f,1},
 {"Campana de cristal","bell,glass,campana,crystal,chime",forLead|forAnswer,gFM, .001f,1.4f,0,.5f, 12000,0,.1f,0, 0,1, 0,0,3.5f,2.2f,.5f, 0,0,.3f,.18f,0, .117f,1},
 {"Lead suave","lead,soft,smooth,mono",forLead,gSquare, .01f,.3f,.7f,.1f, 1500,1.2f,.25f,.2f, 6,2, .2f,0,0,0,0, .008f,.1f,.14f,.18f,0, .216f,0},
 {"Supersaw","saw,supersaw,lead,festival,big,anthem",forLead|forChords,gSaw, .006f,.5f,.75f,.18f, 6500,.8f,.3f,.05f, 24,5, .15f,.01f,0,0,0, 0,0,.22f,.12f,.1f, .196f,0},
 {"Lead ácido","acid,303,seq,squelch",forLead|forBass,gSaw, .002f,.25f,.35f,.06f, 420,3.4f,.16f,.8f, 0,1, 0,0,0,0,0, 0,.5f,.08f,.16f,0, .441f,0},
 {"Steel drum","steel,pan,caribbean,island,tropical",forLead|forAnswer,gModal, .001f,.8f,0,.2f, 9000,0,.1f,0, 0,1, 0,0,2,1,0, 0,.1f,.2f,.1f,0, .25f,0},
 {"Kalimba","kalimba,thumb,mbira,music box,pluck",forLead|forAnswer,gModal, .001f,.9f,0,.25f, 7000,0,.1f,0, 0,1, 0,.02f,1,1,0, 0,0,.2f,.14f,0, .211f,1},
 {"Lead retro","retro,80s,synthwave,analog,lead",forLead,gSaw, .008f,.4f,.7f,.15f, 2600,1.6f,.35f,.25f, 12,3, .2f,0,0,0,0, .01f,.1f,.2f,.25f,.2f, .233f,0},
 {"Voz cortada","vocal,vox,chop,voice,choir",forLead|forAnswer,gVoice, .01f,.3f,.6f,.08f, 7000,0,.1f,0, 8,2, 0,.02f,0,.2f,0, .012f,0,.24f,.2f,0, .131f,0},
 {"Arpa","harp,arpa,pluck,soft,dream",forLead|forChords|forAnswer,gString, .001f,2.6f,0,.4f, 3600,0,.1f,0, 0,1, 0,0,0,.35f,0, 0,0,.28f,.12f,0, .699f,0},
 {"Piano eléctrico","rhodes,electric piano,ep,keys,soul",forChords|forLead|forAnswer,gFM, .002f,1.6f,.12f,.2f, 4200,0,.1f,0, 0,1, 0,0,1,1.1f,.35f, 0,.1f,.16f,0,.3f, .228f,0},
 {"Piano de fieltro","felt,piano,soft,intimate,keys",forChords|forLead,gModal, .003f,1.8f,0,.18f, 2200,.6f,.3f,0, 0,1, 0,.02f,3,1,0, 0,0,.2f,0,0, .158f,0},
 {"Pad cálido","pad,warm,analog,soft,ambient",forChords,gSaw, .25f,1,.8f,.6f, 1100,.4f,1.0f,.1f, 14,3, .1f,.01f,0,0,0, 0,0,.34f,0,.4f, .083f,0},
 {"Pad oscuro","pad,dark,drone,texture,cinematic",forChords,gSaw, .4f,1.5f,.8f,.8f, 480,.7f,1.5f,.25f, 18,3, .3f,.03f,0,0,0, 0,.2f,.4f,.1f,.25f, .084f,0},
 {"Cuerdas","string,strings,orchestra,violin,ensemble",forChords|forAnswer,gSaw, .12f,.6f,.85f,.35f, 2800,.2f,.5f,0, 16,4, 0,.01f,0,0,0, .008f,0,.3f,0,.25f, .08f,0},
 {"Coro","choir,vox,voices,angel,ah",forChords|forAnswer,gVoice, .15f,.6f,.85f,.45f, 4200,0,.1f,0, 14,3, 0,.02f,0,.75f,0, .01f,0,.38f,0,.2f, .064f,0},
 {"Órgano house","organ,house,m1,stab",forChords|forBass|forLead,gOrgan, .002f,.25f,.55f,.06f, 5000,0,.1f,0, 0,1, 0,0,0,0,0, 0,.15f,.12f,0,0, .26f,0},
 {"Stab house","stab,chord,house,piano,dance",forChords,gSaw, .002f,.22f,.0f,.1f, 900,2.6f,.14f,.3f, 12,3, .1f,0,0,0,0, 0,.15f,.18f,.14f,.1f, .461f,0},
 {"Guitarra apagada","muted,guitar,pluck,palm,funk",forLead|forChords|forAnswer,gString, .001f,.35f,0,.08f, 3800,0,.1f,0, 0,1, 0,0,0,.65f,0, 0,.1f,.1f,.14f,.2f, 1.047f,0},
 {"Juno","juno,analog,80s,poly,warm",forChords|forLead,gSaw, .03f,.8f,.7f,.35f, 1900,.8f,.6f,.15f, 7,2, .3f,0,0,0,0, 0,0,.22f,0,.6f, .161f,0},
 {"808","808,sub,trap,bass",forBass,gSine, .002f,1.6f,.5f,.12f, 1800,0,.1f,0, 0,1, 0,0,0,0,0, 0,.45f,0,0,0, .309f,0},
 {"Sub limpio","sub,deep,clean,bass",forBass,gSine, .006f,.5f,.9f,.06f, 900,0,.1f,0, 0,1, 0,0,0,0,0, 0,.05f,0,0,0, .251f,0},
 {"Reese","reese,dark,dnb,detuned,bass",forBass,gSaw, .008f,.6f,.85f,.08f, 620,.3f,.5f,.15f, 22,3, .6f,0,0,0,0, 0,.3f,0,0,0, .286f,0},
 {"Bajo pluck","pluck,bass,house,deep,short",forBass,gSaw, .002f,.22f,.25f,.05f, 340,2.4f,.1f,.25f, 0,1, .7f,0,0,0,0, 0,.2f,0,0,0, .802f,0},
 {"Bajo eléctrico","electric,finger,bass guitar,funk,real",forBass,gString, .001f,1.6f,0,.07f, 1500,0,.1f,0, 0,1, .5f,0,0,.5f,0, 0,.2f,0,0,0, .446f,0},
 {"Log drum","log,drum,amapiano,afro,wood",forBass,gFM, .001f,.5f,0,.1f, 2200,0,.1f,0, 0,1, .3f,0,1,1.8f,.06f, 0,.4f,.04f,0,0, .563f,0},
 {"Bajo sucio","distorted,dirty,growl,dubstep,bass",forBass,gSquare, .002f,.4f,.7f,.05f, 520,1.8f,.18f,.45f, 8,2, .6f,0,0,0,0, 0,.9f,0,0,0, .337f,0},
 {"Bajo ochentero","80s,synthwave,analog,bass,moog",forBass,gSaw, .003f,.28f,.45f,.06f, 460,2.0f,.16f,.35f, 6,2, .5f,0,0,0,0, 0,.2f,0,0,0, .42f,0} };
constexpr int PATCH_COUNT = (int) std::size (PATCHES);
inline int patchNamed (const char* name) { for (int i = 0; i < PATCH_COUNT; ++i) if (juce::CharPointer_UTF8 (PATCHES[i].name).compare (juce::CharPointer_UTF8 (name)) == 0) return i; jassertfalse; return 0; }

// Un sinte por parte. render() suma en 'out' y no reserva memoria.
class PartSynth
{
public:
    void prepare (double r)
    {
        rate = r;
        for (auto& v : voices) { v.string.assign ((size_t) (rate / 25.0) + 4, 0.0f); v.level = 0; }
        for (auto& e : echo) e.assign ((size_t) (rate * 1.5) + 1, 0.0f);
        for (auto& c : wide) c.assign (4096, 0.0f);
        room.setSampleRate (rate); setPatch (patch); allOff();
    }
    void setPatch (int p)
    {
        p = juce::jlimit (0, PATCH_COUNT - 1, p);
        if (p != patch) for (auto& v : voices) v.level = 0; // una voz empezada no sirve para otro generador
        patch = p;
        juce::Reverb::Parameters q; q.roomSize = 0.45f + PATCHES[patch].reverb; q.damping = 0.45f; q.width = 1; q.dryLevel = 0; q.wetLevel = PATCHES[patch].reverb;
        room.setParameters (q);
    }
    void allOff() { for (auto& v : voices) v.on = false; }
    void render (float* left, float* right, int n, const juce::MidiBuffer& midi, double bpm)
    {
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage(); const int at = juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition);
            if (m.isNoteOn()) start (m.getNoteNumber(), m.getFloatVelocity(), at);
            else if (m.isNoteOff()) { for (auto& v : voices) if (v.level > 0 && v.on && v.pitch == m.getNoteNumber()) { v.on = false; v.offAt = at; break; } }
            else if (m.isAllNotesOff()) allOff();
        }
        bool busy = false; for (auto& v : voices) busy = busy || v.level > 0;
        quiet = busy ? 0 : quiet + n;
        if (quiet > rate * 6) return; // ni voces ni colas
        if (wide[0].empty()) return; // aún sin preparar
        const auto& p = PATCHES[patch];
        for (int from = 0; from < n; from += CHUNK)
        {
            const int len = juce::jmin (CHUNK, n - from);
            float l[CHUNK] {}, r[CHUNK] {};
            for (auto& v : voices) if (v.level > 0) sound (v, p, l, r, len);
            effects (p, l, r, len, bpm);
            juce::FloatVectorOperations::add (left + from, l, len); juce::FloatVectorOperations::add (right + from, r, len);
        }
    }
private:
    static constexpr int CHUNK = 64;
    struct SynthVoice
    {
        int pitch = 0, wait = 0, offAt = -1, age = 0, stringLen = 0, stringPos = 0;
        bool on = false; float level = 0, env = 0, index = 0, sweep = 0; int stage = 0;
        double phase[5] {}, mod = 0, sub = 0, lfo = 0;
        float ic1 = 0, ic2 = 0, damp = 0, partial[4] {}, form[6] {};
        std::vector<float> string;
    };
    void start (int pitch, float velocity, int at)
    {
        auto* v = &voices[0];
        for (auto& x : voices) { if (x.level <= 0) { v = &x; break; } if (x.age > v->age) v = &x; }
        const auto& p = PATCHES[patch];
        if (p.roles == forBass) for (auto& x : voices) if (x.on) { x.on = false; x.offAt = at; } // los bajos son de una voz
        v->pitch = juce::jlimit (0, 127, pitch + 12 * p.octave); v->wait = at; v->offAt = -1; v->on = true; v->env = 0; v->stage = 0; v->age = 0;
        v->level = 0.5f * p.gain * (0.35f + 0.65f * velocity); v->index = v->sweep = 1;
        for (int i = 0; i < 5; ++i) v->phase[i] = p.voices > 1 ? rng.nextDouble() : 0.0;
        v->mod = v->sub = 0; v->lfo = 0; v->ic1 = v->ic2 = v->damp = 0;
        for (auto& x : v->partial) x = 1; for (auto& x : v->form) x = 0;
        if (p.gen == gString && ! v->string.empty())
        {
            v->stringLen = juce::jlimit (2, (int) v->string.size() - 1, (int) (rate / hz (v->pitch))); v->stringPos = 0;
            float last = 0;
            for (int i = 0; i < v->stringLen; ++i) { const float w = rng.nextFloat() * 2 - 1; last += p.index * (w - last); v->string[(size_t) i] = last * 1.4f; }
        }
        quiet = 0;
    }
    static double hz (int pitch) { return juce::MidiMessage::getMidiNoteInHertz (pitch); }
    static float blep (double t, double dt) // suaviza el salto: sin ruido digital en agudos
    {
        if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1); }
        if (t > 1 - dt) { const double x = (t - 1) / dt; return (float) (x * x + x + x + 1); }
        return 0;
    }
    static float wave (int gen, double t, double dt)
    {
        if (gen == gSaw) return (float) (2 * t - 1) - blep (t, dt);
        if (gen == gSquare) { double u = t + 0.5; if (u >= 1) u -= 1; return (t < 0.5 ? 1.0f : -1.0f) + blep (t, dt) - blep (u, dt); }
        if (gen == gTri) return (float) (t < 0.5 ? 4 * t - 1 : 3 - 4 * t);
        return (float) std::sin (t * juce::MathConstants<double>::twoPi);
    }
    void sound (SynthVoice& v, const Patch& p, float* l, float* r, int n)
    {
        // parciales: marimba, kalimba, steel drum y piano: razón, nivel y rapidez con que se apagan
        static const float PARTS[4][4][3] = { {{1,1,1},{3.93f,.28f,3},{9.2f,.1f,7},{0,0,0}}, {{1,1,1},{5.4f,.16f,4},{2,.12f,2},{0,0,0}},
                                              {{1,1,1},{2,.6f,1.3f},{3,.32f,1.8f},{4.03f,.16f,3}}, {{1,1,1},{2.002f,.42f,1.5f},{3.006f,.2f,2.2f},{4.01f,.1f,3}} };
        const double base = hz (v.pitch) / rate, sr = rate;
        const float attack = 1.0f / (float) juce::jmax (1.0, p.a * sr), decay = std::exp (-3.0f / (float) (p.d * sr)), release = std::exp (-5.0f / (float) (p.r * sr));
        const float indexFall = std::exp (-1.0f / (float) (juce::jmax (0.01f, p.indexTime) * sr)), sweepFall = std::exp (-1.0f / (float) (juce::jmax (0.01f, p.sweepTime) * sr));
        const float track = std::pow (2.0f, (v.pitch - 60) / 24.0f), k = 2.0f - 1.9f * p.res;
        float cut = juce::jmin ((float) sr * 0.42f, p.cut * track * std::pow (2.0f, p.sweep * v.sweep)), g = std::tan (juce::MathConstants<float>::pi * cut / (float) sr);
        int i = juce::jmin (v.wait, n); v.wait -= i;
        for (; i < n; ++i)
        {
            if (v.offAt >= 0 && v.on == false && v.stage != 3 && --v.offAt < 0) v.stage = 3;
            if (! v.on && v.offAt < 0) v.stage = 3;
            if (v.stage == 0) { v.env += attack; if (v.env >= 1) { v.env = 1; v.stage = 1; } }
            else if (v.stage == 1) v.env = p.s + (v.env - p.s) * decay;
            else if (v.stage == 3) v.env *= release;
            v.index *= indexFall; v.sweep *= sweepFall; ++v.age;
            if ((v.age & 31) == 0 && p.sweep > 0) { cut = juce::jmin ((float) sr * 0.42f, p.cut * track * std::pow (2.0f, p.sweep * v.sweep)); g = std::tan (juce::MathConstants<float>::pi * cut / (float) sr); }
            v.lfo += 5.2 / sr; if (v.lfo >= 1) v.lfo -= 1;
            const double inc = base * (1.0 + (p.vibrato > 0 ? p.vibrato * juce::jmin (1.0, v.age / (sr * 0.35)) * std::sin (v.lfo * juce::MathConstants<double>::twoPi) : 0.0)
                                       + (p.gen == gSine && p.roles == forBass ? 1.6 * std::exp (-v.age / (sr * 0.012)) : 0.0));
            float a = 0, b = 0;
            if (p.gen == gString)
            {
                const int next = (v.stringPos + 1) % v.stringLen;
                const float x = v.string[(size_t) v.stringPos]; v.damp = 0.5f * (x + v.string[(size_t) next]);
                v.string[(size_t) v.stringPos] = v.damp * std::exp (-3.0f * (float) v.stringLen / (float) (p.d * sr)); v.stringPos = next; a = b = x;
            }
            else if (p.gen == gModal)
            {
                const auto& set = PARTS[juce::jlimit (0, 3, (int) p.ratio)];
                v.phase[0] += inc;
                for (int q = 0; q < 4; ++q)
                {
                    if (set[q][1] == 0.0f || inc * set[q][0] > 0.45) continue;
                    a += set[q][1] * v.partial[q] * (float) std::sin (v.phase[0] * set[q][0] * juce::MathConstants<double>::twoPi);
                    v.partial[q] *= std::exp (-set[q][2] / (p.d * (float) sr));
                }
                b = a;
            }
            else if (p.gen == gFM)
            {
                v.mod += inc * p.ratio; v.phase[0] += inc;
                a = b = (float) std::sin (juce::MathConstants<double>::twoPi * v.phase[0] + p.index * v.index * std::sin (juce::MathConstants<double>::twoPi * v.mod));
            }
            else if (p.gen == gOrgan)
            {
                v.phase[0] += inc;
                for (double h : { 1.0, 2.0, 3.0, 4.0 }) a += (float) (std::sin (v.phase[0] * h * juce::MathConstants<double>::twoPi) * (h == 3.0 ? 0.7 : 1.0 / h));
                b = a;
            }
            else
            {
                const int gen = p.gen == gVoice ? (int) gSaw : p.gen;
                for (int u = 0; u < p.voices; ++u)
                {
                    const float where = p.voices == 1 ? 0.0f : u / (float) (p.voices - 1) * 2 - 1;
                    const double dt = inc * (1.0 + where * p.spread * 0.000578);
                    v.phase[u] += dt; if (v.phase[u] >= 1) v.phase[u] -= std::floor (v.phase[u]);
                    const float w = wave (gen, v.phase[u], dt) / std::sqrt ((float) p.voices);
                    a += w * (1 - 0.45f * where); b += w * (1 + 0.45f * where);
                }
            }
            if (p.sub > 0) { v.sub += inc * (p.roles == forBass ? 1.0 : 0.5); const float w = p.sub * (float) std::sin (v.sub * juce::MathConstants<double>::twoPi); a += w; b += w; }
            if (p.noise > 0) { const float w = p.noise * (rng.nextFloat() * 2 - 1) * (p.a < 0.01f ? v.index : 1.0f); a += w; b += w; }
            const float mid = (a + b) * 0.5f, side = (a - b) * 0.5f;
            float out;
            if (p.gen == gVoice) // dos formantes: 'a' abierta u 'o' cerrada
            {
                out = 0;
                for (int f = 0; f < 3; ++f)
                {
                    static const float OPEN[3] = { 800, 1200, 2700 }, CLOSED[3] = { 450, 850, 2500 };
                    const float fc = CLOSED[f] + (OPEN[f] - CLOSED[f]) * p.index, gg = 2 * std::sin (juce::MathConstants<float>::pi * fc / (float) sr);
                    auto& low = v.form[f * 2]; auto& band = v.form[f * 2 + 1];
                    low += gg * band; band += gg * (mid - low - 0.12f * band);
                    out += band * (f == 0 ? 0.5f : f == 1 ? 0.35f : 0.12f);
                }
            }
            else // filtro pasa bajos de estado variable
            {
                const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = mid - v.ic2, v1 = a1 * v.ic1 + a2 * v3, v2 = v.ic2 + a2 * v.ic1 + a3 * v3;
                v.ic1 = 2 * v1 - v.ic1; v.ic2 = 2 * v2 - v.ic2; out = v2;
            }
            if (p.drive > 0) { const float amount = 1 + 5 * p.drive; out = std::tanh (out * amount) / std::sqrt (amount); }
            const float gain = v.env * v.level;
            l[i] += (out + side * 0.6f) * gain; r[i] += (out - side * 0.6f) * gain;
        }
        if (v.wait <= 0 && v.stage != 0 && v.env < 0.0004f) v.level = 0;
        if (v.age > (int) (sr * p.d * 3) && p.s == 0.0f) v.level = 0;
    }
    void effects (const Patch& p, float* l, float* r, int n, double bpm)
    {
        if (p.chorus > 0)
            for (int i = 0; i < n; ++i)
            {
                wide[0][(size_t) wideAt] = l[i]; wide[1][(size_t) wideAt] = r[i];
                chorusLfo += 0.55 / rate; if (chorusLfo >= 1) chorusLfo -= 1;
                const double s = std::sin (chorusLfo * juce::MathConstants<double>::twoPi);
                l[i] += p.chorus * tap (wide[0], wideAt, rate * (0.009 + 0.003 * s)); r[i] += p.chorus * tap (wide[1], wideAt, rate * (0.009 - 0.003 * s));
                wideAt = (wideAt + 1) & 4095;
            }
        if (p.delay > 0 && ! echo[0].empty())
        {
            const int size = (int) echo[0].size(), time = juce::jlimit (1, size - 1, (int) (rate * 45.0 / juce::jlimit (60.0, 220.0, bpm))); // corchea con puntillo
            for (int i = 0; i < n; ++i)
            {
                const int from = (echoAt - time + size) % size;
                const float a = echo[0][(size_t) from], b = echo[1][(size_t) from];
                echo[0][(size_t) echoAt] = (l[i] + r[i]) * 0.5f + b * 0.35f; echo[1][(size_t) echoAt] = a * 0.8f;
                l[i] += a * p.delay * 1.4f; r[i] += b * p.delay * 1.4f; echoAt = (echoAt + 1) % size;
            }
        }
        if (p.reverb > 0)
        {
            float wl[CHUNK], wr[CHUNK];
            for (int i = 0; i < n; ++i) { wl[i] = l[i]; wr[i] = r[i]; }
            room.processStereo (wl, wr, n);
            for (int i = 0; i < n; ++i) { l[i] += wl[i]; r[i] += wr[i]; }
        }
    }
    static float tap (const std::vector<float>& line, int at, double delay)
    {
        const int whole = (int) delay; const float frac = (float) (delay - whole);
        return line[(size_t) ((at - whole) & 4095)] * (1 - frac) + line[(size_t) ((at - whole - 1) & 4095)] * frac;
    }
    double rate = 44100, chorusLfo = 0; int patch = 0, echoAt = 0, wideAt = 0; double quiet = 1e9;
    std::array<SynthVoice, 14> voices;
    std::array<std::vector<float>, 2> echo, wide;
    juce::Reverb room; juce::Random rng;
};
