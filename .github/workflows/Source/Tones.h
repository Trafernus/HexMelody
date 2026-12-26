#pragma once
// Sonido de escucha: una voz por nota con ataque y caída propios de cada parte. No pretende ser un sinte final.
struct ToneSynth
{
    struct Tone { int channel = 0, pitch = 0, wait = 0; double phase = 0; float level = 0, env = 0, bright = 0; bool on = false; };
    std::array<Tone, 48> tones;

    void noteOn (int channel, int pitch, int velocity, int at)
    {
        auto* t = &tones[0];
        for (auto& x : tones) { if (x.level == 0.0f) { t = &x; break; } if (x.env < t->env) t = &x; }
        const float gain = channel == 1 ? 0.13f : channel == 2 ? 0.032f : channel == 3 ? 0.17f : 0.06f;
        *t = { channel, pitch, at, 0, gain * (0.4f + 0.6f * velocity / 127.0f), 0, 1, true };
    }
    void noteOff (int channel, int pitch) { for (auto& t : tones) if (t.on && t.channel == channel && t.pitch == pitch) { t.on = false; return; } }
    void allOff() { for (auto& t : tones) t.on = false; }

    void render (juce::AudioBuffer<float>& audio, double rate)
    {
        const int n = audio.getNumSamples();
        for (auto& t : tones)
        {
            if (t.level == 0.0f) continue;
            const double inc = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz (t.pitch) / rate;
            const float attack = 1.0f / (float) (rate * (t.channel == 2 ? 0.03 : 0.004)), release = std::exp (-1.0f / (float) (rate * (t.channel == 2 ? 0.12 : 0.05)));
            const float dim = std::exp (-1.0f / (float) (rate * (t.channel == 2 ? 1.5 : t.channel == 3 ? 0.25 : 0.16))), fall = std::exp (-1.0f / (float) (rate * (t.channel == 1 || t.channel == 4 ? 0.9 : 3.0)));
            int i = juce::jmin (t.wait, n); t.wait -= i;
            for (; i < n; ++i)
            {
                if (t.on && t.env < 1.0f && t.bright == 1.0f) t.env = juce::jmin (1.0f, t.env + attack);
                if (t.env >= 1.0f || t.bright < 1.0f) { t.bright *= dim; t.env *= t.on ? fall : release; }
                else if (! t.on) { t.bright *= dim; t.env *= release; }
                const double p = t.phase; t.phase += inc;
                if (t.phase > juce::MathConstants<double>::twoPi) t.phase -= juce::MathConstants<double>::twoPi;
                const float b = t.bright;
                const float v = (float) std::sin (p) + (0.18f + 0.32f * b) * (float) std::sin (2 * p) + (0.06f + 0.3f * b) * (float) std::sin (3 * p) + 0.18f * b * (float) std::sin (5 * p);
                const float out = v * t.env * t.level;
                for (int c = 0; c < audio.getNumChannels(); ++c) audio.addSample (c, i, out);
            }
            if (t.wait <= 0 && ! t.on && t.env < 0.0005f) t.level = 0;
        }
    }
};
