// Ghost Melody's: tema visual y piano roll editable
struct Theme : juce::LookAndFeel_V4
{
    static juce::Colour part (int ch) { return juce::Colour (ch == 2 ? 0xff6f9bd8u : ch == 3 ? 0xff52c7a0u : ch == 4 ? 0xffc58be0u : 0xffeba650u); }
    Theme()
    {
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffe9e4d8));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe9e4d8));
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff17181c));
        setColour (juce::ToggleButton::tickColourId, part (1));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1d1f26));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, part (1));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff17181c));
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff17181d));
        setColour (juce::TextEditor::textColourId, juce::Colour (0xffd8d3c8));
        setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff30333c));
    }
    static void plate (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 1.5f), 5.0f);
        g.setGradientFill ({ c.brighter (0.12f), 0, r.getY(), c.darker (0.2f), 0, r.getBottom(), false });
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.09f)); g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto c = b.getToggleState() ? part (1) : juce::Colour (0xff2a2d36);
        plate (g, b.getLocalBounds().toFloat().reduced (1.5f), down ? c.darker (0.25f) : over ? c.brighter (0.15f) : c);
    }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        plate (g, juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.5f), juce::Colour (0xff23252d));
        juce::Path p; p.addTriangle (w - 16.0f, h * 0.43f, w - 8.0f, h * 0.43f, w - 12.0f, h * 0.62f);
        g.setColour (part (1)); g.fillPath (p);
    }
};

class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll (HexProcessor& p) : proc (p)
    {
        static const char* const NAMES[] = { "Melodía", "Acordes", "Bajo", "- Notas", "+ Notas", "Corto", "Largo", "Oct -", "Oct +" };
        for (int i = 0; i < 9; ++i)
        {
            btn[i].setButtonText (U (NAMES[i]));
            btn[i].onClick = [this, i] { if (i < 3) { tab = i + 1; fit(); } else tool (i); };
            addAndMakeVisible (btn[i]);
        }
        btn[0].setToggleState (true, juce::dontSendNotification);
        startTimerHz (30);
    }

    void resized() override
    {
        auto row = getLocalBounds().removeFromTop (30);
        for (int i = 0; i < 9; ++i) { btn[i].setBounds (row.removeFromLeft (i < 3 ? 100 : 68)); if (i == 2) row.removeFromLeft (16); }
        fit();
    }

    void fit() // ajusta el rango vertical a las notas de la pestaña
    {
        int a = 127, b = 0;
        for (auto& n : proc.notes) if (n.channel == tab) { a = juce::jmin (a, n.pitch); b = juce::jmax (b, n.pitch); }
        if (a > b) { a = 60; b = 72; }
        lo = a - 4; hi = juce::jmax (b + 4, lo + 18);
        for (int i = 0; i < 3; ++i) btn[i].setToggleState (tab == i + 1, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto a = area();
        Theme::plate (g, a.expanded (44, 0).withTrimmedRight (44), juce::Colour (0xff181a20));
        const float row = a.getHeight() / (float) (hi - lo + 1);
        const int parent = proc.settings.key;
        for (int p = lo; p <= hi; ++p)
        {
            const bool black = juce::MidiMessage::isMidiNoteBlack (p);
            bool inScale = false;
            for (int st : SCALES[(size_t) proc.settings.scale].steps) inScale = inScale || (parent + st) % 12 == p % 12;
            if (inScale) { g.setColour (juce::Colours::white.withAlpha (0.035f)); g.fillRect (a.getX(), y (p), a.getWidth(), row - 1); }
            g.setColour (black ? juce::Colour (0xff24262d) : juce::Colour (0xffd9d5cb));
            g.fillRect (a.getX() - 44, y (p), 40.0f, row - 1);
            if (p % 12 == proc.settings.key)
            {
                g.setColour (Theme::part (1).darker (0.3f)); g.setFont (10.0f);
                g.drawText (juce::String (NOTE[p % 12]) + juce::String (p / 12 - 1), juce::Rectangle<float> (a.getX() - 42, y (p), 36, row), juce::Justification::centredRight);
            }
        }
        const double bar = barLength();
        for (double t = 0; t <= view(); t += 1.0)
        {
            const bool isBar = std::fmod (t + offset, bar) < 0.01;
            g.setColour (juce::Colours::white.withAlpha (isBar ? 0.22f : 0.06f));
            g.drawVerticalLine ((int) x (t + offset), a.getY(), a.getBottom());
            if (isBar) { g.setFont (10.0f); g.drawText (juce::String ((int) ((t + offset) / bar) + 1), (int) x (t + offset) + 3, (int) a.getY(), 24, 12, juce::Justification::left); }
        }
        {
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (a.toNearestInt());
            for (int pass = 0; pass < 2; ++pass) // primero las otras partes, atenuadas
                for (auto& n : proc.notes)
                {
                    if ((n.channel == tab) != (pass == 1)) continue;
                    const auto r = box (n);
                    const auto c = Theme::part (n.channel).withAlpha (pass == 1 ? 0.55f + n.velocity / 290.0f : 0.14f);
                    g.setGradientFill ({ c.brighter (0.25f), 0, r.getY(), c.darker (0.15f), 0, r.getBottom(), false });
                    g.fillRoundedRectangle (r, 3.0f);
                }
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            if (proc.playPos >= 0) g.drawVerticalLine ((int) x (proc.playPos), a.getY(), a.getBottom());
        }
        g.setColour (juce::Colours::grey); g.setFont (11.0f);
        g.drawText (U ("Arrastra: mover · borde derecho: largo · doble clic: crear/borrar · rueda: avanzar"),
                    getLocalBounds().removeFromBottom (16), juce::Justification::centredRight);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        held = hit (e.position);
        if (held < 0) return;
        original = proc.notes[(size_t) held];
        stretch = e.position.x > box (original).getRight() - 7;
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held < 0 || held >= (int) proc.notes.size() || ! e.mouseWasDraggedSinceMouseDown()) return;
        const double dt = snap (e.getDistanceFromDragStartX() / area().getWidth() * view());
        const int dp = juce::roundToInt (-e.getDistanceFromDragStartY() / (area().getHeight() / (hi - lo + 1)));
        proc.edit (tab, [&] (std::vector<Note>& v) {
            auto& n = v[(size_t) held];
            if (stretch) n.length = juce::jlimit (0.125, loopLength (proc.settings) - n.start, original.length + dt);
            else { n.start = juce::jlimit (0.0, loopLength (proc.settings) - n.length, original.start + dt); n.pitch = juce::jlimit (lo, hi, original.pitch + dp); }
        });
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { held = -1; }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! area().contains (e.position)) return;
        const int i = hit (e.position);
        const double t = std::floor ((offset + (e.position.x - area().getX()) / area().getWidth() * view()) * 4) / 4;
        const int p = hi - (int) ((e.position.y - area().getY()) / (area().getHeight() / (hi - lo + 1)));
        proc.edit (tab, [&] (std::vector<Note>& v) {
            if (i >= 0) v.erase (v.begin() + i);
            else v.push_back ({ tab, p, 96, t, 0.5 });
        });
        held = -1; repaint();
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        offset = juce::jlimit (0.0, juce::jmax (0.0, loopLength (proc.settings) - view()),
                               offset + (w.deltaY + w.deltaX < 0 ? barLength() : -barLength()));
        repaint();
    }

private:
    void tool (int what)
    {
        proc.edit (tab, [&] (std::vector<Note>& v) {
            int pick = -1;
            auto weight = [] (const Note& n) { return n.length + (std::fmod (n.start, 1.0) < 0.01 ? 10.0 : 0.0); };
            for (int i = 0; i < (int) v.size(); ++i)
                if (v[(size_t) i].channel == tab && (pick < 0 || (what == 3 ? weight (v[(size_t) i]) < weight (v[(size_t) pick])
                                                                          : v[(size_t) i].length > v[(size_t) pick].length))) pick = i;
            if (what == 3 && pick >= 0) v.erase (v.begin() + pick);
            if (what == 4 && pick >= 0 && v[(size_t) pick].length >= 0.3) // divide la nota más larga con una de paso
            {
                auto extra = v[(size_t) pick];
                v[(size_t) pick].length *= 0.5;
                extra.length *= 0.5; extra.start += extra.length; extra.velocity = juce::jmax (1, extra.velocity - 12);
                extra.pitch = nextInScale (extra.pitch);
                v.push_back (extra);
            }
            for (auto& n : v)
            {
                if (n.channel != tab) continue;
                if (what == 5) n.length = juce::jmax (0.125, n.length * 0.5);
                if (what == 6)
                {
                    double limit = loopLength (proc.settings) - n.start;
                    for (auto& o : v) if (o.channel == tab && o.start > n.start + 0.05) limit = juce::jmin (limit, o.start - n.start);
                    n.length = juce::jmin (n.length * 1.5, limit);
                }
                if (what == 7 && n.pitch >= 36) n.pitch -= 12;
                if (what == 8 && n.pitch <= 96) n.pitch += 12;
            }
        });
        if (what >= 7) fit(); else repaint();
    }
    int nextInScale (int p) const
    {
        for (int up = 1; up < 5; ++up)
            for (int st : SCALES[(size_t) proc.settings.scale].steps)
                if ((proc.settings.key + st) % 12 == (p + up) % 12) return p + up;
        return p + 2;
    }
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().withTrimmedTop (36).withTrimmedBottom (18).withTrimmedLeft (44); }
    double barLength() const { return SIGS[proc.settings.sig].num * 4.0 / SIGS[proc.settings.sig].den; }
    double view() const { return juce::jmin (loopLength (proc.settings), 8 * barLength()); }
    static double snap (double t) { return std::round (t * 4) / 4; }
    float x (double t) const { return area().getX() + (float) ((t - offset) / view()) * area().getWidth(); }
    float y (int p) const { return area().getY() + (hi - p) * area().getHeight() / (hi - lo + 1); }
    juce::Rectangle<float> box (const Note& n) const
    {
        return { x (n.start), y (n.pitch) + 1, juce::jmax (4.0f, x (n.start + n.length) - x (n.start) - 1), area().getHeight() / (hi - lo + 1) - 2 };
    }
    int hit (juce::Point<float> p) const
    {
        for (int i = (int) proc.notes.size(); --i >= 0;)
            if (proc.notes[(size_t) i].channel == tab && box (proc.notes[(size_t) i]).contains (p)) return i;
        return -1;
    }
    void timerCallback() override
    {
        if (offset > juce::jmax (0.0, loopLength (proc.settings) - view())) offset = 0;
        if (proc.playPos >= 0 && held < 0 && (proc.playPos < offset || proc.playPos >= offset + view()))
            offset = std::floor (proc.playPos / view()) * view();
        repaint();
    }

    HexProcessor& proc;
    juce::TextButton btn[9];
    Note original {};
    int tab = 1, held = -1, lo = 56, hi = 80;
    bool stretch = false;
    double offset = 0;
};
