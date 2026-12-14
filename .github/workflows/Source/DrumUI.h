class DrumView : public juce::Component, private juce::Timer
{
public:
    explicit DrumView (HexProcessor& p) : proc (p)
    {
        static const char* const NAMES[] = { "Activar", "Variar", "Base del género", "Me gusta", "No me gusta" };
        for (int i = 0; i < 5; ++i)
        {
            btn[i].setButtonText (U (NAMES[i]));
            btn[i].onClick = [this, i] { press (i); };
            addAndMakeVisible (btn[i]);
        }
        drag.setButtonText (U ("Arrastrar batería"));
        drag.make = [this] { return drumMidi (proc.drum, proc.bpm); };
        addAndMakeVisible (drag);
        startTimerHz (30);
    }
    void resized() override
    {
        auto row = getLocalBounds().removeFromTop (32);
        const int w = row.getWidth() / 6;
        for (auto& b : btn) b.setBounds (row.removeFromLeft (w).reduced (2));
        drag.setBounds (row.reduced (2));
    }
    void paint (juce::Graphics& g) override
    {
        const auto a = grid();
        Theme::plate (g, a.withTrimmedLeft (-100).expanded (0, 6), juce::Colour (0xff181a20));
        const int n = proc.drum.steps * 2;
        const float w = a.getWidth() / n, h = a.getHeight() / 6;
        for (int r = 0; r < 6; ++r)
        {
            g.setColour (juce::Colour (0xffd9d5cb)); g.setFont (13.0f);
            g.drawText (U (DRUM_NAMES[r]), juce::Rectangle<float> (a.getX() - 94, a.getY() + r * h, 90, h), juce::Justification::centredLeft);
            for (int i = 0; i < n; ++i)
            {
                const juce::Rectangle<float> cell (a.getX() + i * w, a.getY() + r * h, w, h);
                auto c = proc.drum.get (r, i) ? Theme::part (r == 0 ? 1 : r < 3 ? 4 : r < 5 ? 2 : 3)
                                              : juce::Colour ((i / 4) % 2 == 0 ? 0xff2c2f38u : 0xff23262eu);
                if (i == proc.drumStep) c = c.brighter (0.4f);
                g.setColour (c); g.fillRoundedRectangle (cell.reduced (1.5f, 4.0f), 3.0f);
            }
        }
        g.setColour (Theme::part (1)); g.fillRect (a.getX() + a.getWidth() / 2 - 1, a.getY(), 2.0f, a.getHeight());
        g.setColour (juce::Colours::grey); g.setFont (12.0f);
        g.drawText (status, getLocalBounds().removeFromBottom (18), juce::Justification::centredRight);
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
    juce::Rectangle<float> grid() const { return getLocalBounds().toFloat().withTrimmedLeft (100).withTrimmedTop (44).withTrimmedBottom (26).withTrimmedRight (6); }
    void press (int i)
    {
        if (i == 0) proc.editDrums ([] (DrumState& d) { d.on = ! d.on; });
        if (i == 1) proc.editDrums ([] (DrumState& d) { DrumTaste::vary (d); });
        if (i == 2) proc.editDrums ([] (DrumState& d) { d.load (d.genre, d.sig); });
        if (i >= 3) status = DrumTaste::vote (proc.drum, i == 3 ? 1 : -1) ? U ("Voto guardado: Variar lo tendrá en cuenta") : juce::String ("No se pudo guardar");
    }
    void timerCallback() override
    {
        btn[0].setToggleState (proc.drum.on, juce::dontSendNotification);
        repaint();
    }
    HexProcessor& proc;
    juce::TextButton btn[5];
    DragButton drag;
    juce::String status { U ("Activar para oírla · clic en una casilla para editar · canal MIDI 10") };
};
