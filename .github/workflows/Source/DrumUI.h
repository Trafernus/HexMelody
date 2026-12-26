class DrumView : public juce::Component, private juce::Timer
{
public:
    explicit DrumView (HexProcessor& p) : proc (p)
    {
        on.setButtonText (U ("Batería")); on.onClick = [this] { press (0); };
        on.setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (on);
        btn[0].setButtonText ("Variar"); btn[1].setButtonText (U ("Base del género"));
        btn[2].setup (brand::icon::heart, U ("Me gusta este ritmo")); btn[3].setup (brand::icon::cross, U ("No me gusta este ritmo"));
        for (int i = 0; i < 4; ++i) { btn[i].onClick = [this, i] { press (i + 1); }; addAndMakeVisible (btn[i]); }
        drag.setIcon (brand::icon::grip); drag.setButtonText (U ("Arrastrar batería"));
        drag.make = [this] { return drumMidi (proc.drum, proc.settings, proc.bpm); };
        addAndMakeVisible (drag);
        startTimerHz (30);
    }
    std::function<void (const juce::String&)> onStatus;
    void resized() override
    {
        auto row = getLocalBounds().removeFromBottom (28);
        on.setBounds (row.removeFromLeft (92)); row.removeFromLeft (10);
        for (int i = 0; i < 4; ++i) btn[i].setBounds (row.removeFromLeft (i < 2 ? btn[i].idealWidth() + 4 : 32));
        drag.setBounds (row.removeFromRight (drag.idealWidth() + 14));
    }
    void paint (juce::Graphics& g) override
    {
        const auto a = grid();
        const int n = proc.drum.steps * 2;
        const float w = a.getWidth() / n, h = a.getHeight() / 6;
        g.setFont (brand::bodyFont (11)); g.setColour (brand::colour::muted);
        for (int bar = 0; bar < 2; ++bar) g.drawText (juce::String (bar + 1), juce::Rectangle<float> (a.getX() + bar * a.getWidth() / 2 + 2, 0, 20, 18), juce::Justification::centredLeft, false);
        for (int r = 0; r < 6; ++r)
        {
            g.setColour (brand::colour::steel); g.setFont (brand::bodyFont (13));
            g.drawText (U (DRUM_NAMES[r]), juce::Rectangle<float> (0, a.getY() + r * h, a.getX() - 4, h), juce::Justification::centredLeft, false);
            for (int i = 0; i < n; ++i)
            {
                const auto cell = juce::Rectangle<float> (a.getX() + i * w, a.getY() + r * h, w, h).reduced (1.2f, 6.0f);
                auto c = proc.drum.get (r, i) ? partColour (r == 0 ? 1 : r < 3 ? 2 : r < 5 ? 4 : 3)
                                              : juce::Colour ((i / 4) % 2 == 0 ? 0xff182c46u : 0xff101f33u);
                if (! proc.drum.on) c = c.withMultipliedAlpha (0.6f);
                g.setColour (i == proc.drumStep ? c.brighter (0.4f) : c); g.fillRoundedRectangle (cell, 2.0f);
            }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto a = grid();
        if (! a.contains (e.position)) return;
        const int i = (int) ((e.position.x - a.getX()) / a.getWidth() * proc.drum.steps * 2);
        const int r = (int) ((e.position.y - a.getY()) / a.getHeight() * 6);
        proc.editDrums ([&] (DrumState& d) { d.rows[r] ^= uint64_t (1) << i; });
        repaint();
    }
private:
    juce::Rectangle<float> grid() const { return getLocalBounds().toFloat().withTrimmedLeft (84).withTrimmedTop (20).withTrimmedBottom (36); }
    void press (int i)
    {
        if (i == 0) proc.editDrums ([] (DrumState& d) { d.on = ! d.on; });
        if (i == 1) proc.editDrums ([] (DrumState& d) { DrumTaste::vary (d); });
        if (i == 2) proc.editDrums ([] (DrumState& d) { d.load (d.genre, d.sig); });
        if (i >= 3) if (onStatus) onStatus (DrumTaste::vote (proc.drum, i == 3 ? 1 : -1) ? U ("Voto guardado: Variar lo tendrá en cuenta") : juce::String ("No se pudo guardar"));
    }
    void timerCallback() override
    {
        on.setToggleState (proc.drum.on, juce::dontSendNotification);
        repaint();
    }
    HexProcessor& proc;
    juce::ToggleButton on;
    brand::Button btn[4] { brand::Button::quiet, brand::Button::quiet, brand::Button::quiet, brand::Button::quiet };
    DragButton drag { brand::Button::quiet };
};
