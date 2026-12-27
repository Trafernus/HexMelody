// Ghost Melody's: colores por parte, acordes por compás y piano roll editable
inline juce::Colour partColour (int ch)
{
    return ch == 2 ? brand::colour::copper : ch == 3 ? brand::colour::violet : ch == 4 ? brand::colour::steel : brand::colour::sky;
}
inline double barBeats (const Settings& s) { return SIGS[s.sig].num * 4.0 / SIGS[s.sig].den; }
// Nombre del acorde que suena en un compás, leído de las notas (vale también tras capturar o editar)
inline juce::String chordInBar (const std::vector<Note>& notes, const Settings& s, int bar)
{
    const double from = bar * barBeats (s), to = from + barBeats (s);
    bool has[12] {};
    int low = 128;
    for (auto& n : notes)
        if (n.channel == 2 && n.start < to - 0.05 && n.start + n.length > from + 0.05) { has[n.pitch % 12] = true; low = juce::jmin (low, n.pitch); }
    if (low == 128) return {};
    const auto& st = chordScale (s);
    const int d = plannedDegree (s, bar);
    auto pc = [&] (int degree) { return (s.key + degreePitch (st, degree)) % 12; };
    if (has[pc (d)] && has[pc (d + 2)] && has[pc (d + 4)]) return chordName (s, d);
    static const struct { int third, fifth; const char* suffix; } KINDS[] = { {4,7,""}, {3,7,"m"}, {3,6,"dim"}, {4,8,"+"} };
    for (int i = 0; i < 12; ++i)
        for (auto& k : KINDS)
        {
            const int r = (low + i) % 12;
            if (has[r] && has[(r + k.third) % 12] && has[(r + k.fifth) % 12]) return juce::String (NOTE[r]) + k.suffix;
        }
    return NOTE[low % 12];
}

class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll (HexProcessor& p) : proc (p)
    {
        static const char* const NAMES[] = { "Menos", "Más", "Corto", "Largo", "Octava −", "Octava +" };
        for (int i = 0; i < 6; ++i)
        {
            btn[i].setButtonText (U (NAMES[i]));
            btn[i].onClick = [this, i] { if (beforeEdit) beforeEdit(); tool (i + 3); };
            addAndMakeVisible (btn[i]);
        }
        fix.setIcon (brand::icon::spark); fix.setButtonText ("Arreglar"); fix.setTint (brand::colour::ice);
        fix.setTooltip (U ("Conserva la idea y corrige solo lo flojo de la melodía"));
        addAndMakeVisible (fix);
        scaleMode.onClick = [this] { proc.scaleOnly = ! proc.scaleOnly; fit(); };
        addAndMakeVisible (scaleMode);
        startTimerHz (30);
    }
    std::function<void()> onEdit, beforeEdit;
    brand::Button fix { brand::Button::quiet }, scaleMode { brand::Button::quiet };
    void goTo (double beat)
    {
        offset = juce::jlimit (0.0, juce::jmax (0.0, loopLength (proc.settings) - view()), beat);
        repaint();
    }
    int part() const { return tab; }
    void setPart (int channel) { tab = channel; fit(); }

    void resized() override
    {
        auto row = getLocalBounds().removeFromBottom (28);
        row.removeFromLeft (64); // nombre de la parte
        for (auto& b : btn) b.setBounds (row.removeFromLeft (b.idealWidth() - 2));
        fix.setBounds (row.removeFromRight (fix.idealWidth() + 12)); row.removeFromRight (6);
        scaleMode.setBounds (row.removeFromRight (scaleMode.idealWidth()));
        fit();
    }

    void fit() // ajusta el rango vertical a las notas de la parte elegida
    {
        int a = 127, b = 0;
        for (auto& n : proc.notes) if (n.channel == tab) { a = juce::jmin (a, n.pitch); b = juce::jmax (b, n.pitch); }
        if (a > b) { a = 60; b = 72; }
        lo = a - 4; hi = juce::jmax (b + 4, lo + 18);
        scaleMode.setButtonText (U (proc.scaleOnly ? "Ver todas" : "Solo escala")); scaleMode.setToggleState (proc.scaleOnly, juce::dontSendNotification);
        scaleMode.setTooltip (U (proc.scaleOnly ? "Vuelve al piano roll normal" : "Muestra solo las notas de la escala"));
        const int w = scaleMode.idealWidth(); scaleMode.setBounds (fix.getX() - 6 - w, fix.getY(), w, fix.getHeight());
        layout(); repaint();
    }

    void paint (juce::Graphics& g) override
    {
        if (held < 0) layout();
        const auto a = area();
        const float row = rowHeight();
        const auto& s = proc.settings;
        for (int p : shown)
        {
            const bool black = juce::MidiMessage::isMidiNoteBlack (p), inScale = fits (p);
            if (inScale) { g.setColour (juce::Colour (0xff8fb6e0).withAlpha (0.05f)); g.fillRect (a.getX(), y (p), a.getWidth(), row - 1); }
            g.setColour (black ? juce::Colour (0xff17263b) : juce::Colour (0xffaebccc));
            g.fillRect (0.0f, y (p), black ? 28.0f : 38.0f, row - 1);
            if (proc.scaleOnly && ! inScale) { g.setColour (brand::colour::copper.withAlpha (0.12f)); g.fillRect (a.getX(), y (p), a.getWidth(), row - 1); }
            if (p % 12 == s.key || proc.scaleOnly)
            {
                g.setColour (black ? brand::colour::text : brand::colour::ink); g.setFont (brand::bodyFont (10, true));
                g.drawText (juce::String (NOTE[p % 12]) + juce::String (p / 12 - 1), juce::Rectangle<float> (0, y (p), black ? 25.0f : 34.0f, row), juce::Justification::centredRight, false);
            }
        }
        const double bar = barLength(), end = offset + view();
        for (double t = offset; t < end + 0.001; t += 1.0) // cada negra
        {
            if (std::fmod (t, bar) < 0.01) continue;
            g.setColour (juce::Colour (0xff9cc3ea).withAlpha (0.06f)); g.drawVerticalLine ((int) x (t), a.getY(), a.getBottom());
        }
        for (int b = (int) std::ceil (offset / bar - 0.01); b * bar < end - 0.01; ++b)
        {
            const float left = x (b * bar);
            g.setColour (juce::Colour (0xff9cc3ea).withAlpha (0.24f)); g.drawVerticalLine ((int) left, 0, a.getBottom());
            const juce::String number (b + 1);
            const float w = juce::GlyphArrangement::getStringWidth (brand::bodyFont (11), number);
            g.setColour (brand::colour::muted); g.setFont (brand::bodyFont (11));
            g.drawText (number, juce::Rectangle<float> (left + 6, 0, w + 4, 18), juce::Justification::centredLeft, false);
            g.setColour (partColour (2)); g.setFont (brand::bodyFont (11, true));
            g.drawText (chordInBar (proc.notes, s, b), juce::Rectangle<float> (left + w + 13, 0, 44, 18), juce::Justification::centredLeft, false);
        }
        {
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (a.toNearestInt());
            for (int pass = 0; pass < 2; ++pass) // primero las otras partes, atenuadas
                for (auto& n : proc.notes)
                {
                    if ((n.channel == tab) != (pass == 1) || (pass == 0 && proc.scaleOnly && rowOf (n.pitch) < 0)) continue;
                    const auto r = box (n);
                    const auto c = partColour (n.channel);
                    if (pass == 1) // resplandor de la parte que se edita
                        for (int glow = 1; glow <= 3; ++glow) { g.setColour (c.withAlpha (0.07f)); g.fillRoundedRectangle (r.expanded (glow * 1.5f), 2.0f + glow); }
                    g.setColour (pass == 1 ? juce::Colour (0xff16304c).interpolatedWith (c, juce::jlimit (0.45f, 1.0f, 0.35f + n.velocity / 150.0f)) : c.withAlpha (0.16f));
                    g.fillRoundedRectangle (r, 2.0f);
                }
        }
        if (proc.playPos >= 0)
        {
            const float px = x (proc.playPos);
            juce::Path head; head.addTriangle (px - 5, 0, px + 5, 0, px, 7);
            g.setColour (juce::Colours::white); g.fillPath (head); g.drawVerticalLine ((int) px, 0, a.getBottom());
        }
        g.setColour (partColour (tab)); g.setFont (brand::bodyFont (13, true));
        g.drawText (U (tab == 1 ? "Melodía" : tab == 2 ? "Acordes" : "Bajo"), getLocalBounds().removeFromBottom (28).removeFromLeft (64), juce::Justification::centredLeft, false);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        held = hit (e.position); moved = false;
        if (held < 0) return;
        original = proc.notes[(size_t) held]; startRow = juce::jmax (0, rowOf (original.pitch));
        stretch = e.position.x > box (original).getRight() - 7;
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held < 0 || held >= (int) proc.notes.size() || ! e.mouseWasDraggedSinceMouseDown()) return;
        if (! moved && beforeEdit) beforeEdit();
        moved = true;
        const double dt = snap (e.getDistanceFromDragStartX() / area().getWidth() * view());
        const int to = shown[(size_t) juce::jlimit (0, (int) shown.size() - 1, startRow + juce::roundToInt (e.getDistanceFromDragStartY() / rowHeight()))]; // en modo escala salta de nota en nota
        proc.edit (tab, [&] (std::vector<Note>& v) {
            auto& n = v[(size_t) held];
            if (stretch) n.length = juce::jlimit (0.125, loopLength (proc.settings) - n.start, original.length + dt);
            else { n.start = juce::jlimit (0.0, loopLength (proc.settings) - n.length, original.start + dt); n.pitch = to; }
        });
        repaint();
        if (onEdit) onEdit();
    }
    void mouseUp (const juce::MouseEvent&) override { held = -1; }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! area().contains (e.position)) return;
        if (beforeEdit) beforeEdit();
        const int i = hit (e.position);
        const double t = std::floor ((offset + (e.position.x - area().getX()) / area().getWidth() * view()) * 4) / 4;
        const int p = shown[(size_t) juce::jlimit (0, (int) shown.size() - 1, (int) ((e.position.y - area().getY()) / rowHeight()))];
        proc.edit (tab, [&] (std::vector<Note>& v) {
            if (i >= 0) v.erase (v.begin() + i);
            else v.push_back ({ tab, p, 96, t, 0.5 });
        });
        held = -1; repaint();
        if (onEdit) onEdit();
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
        if (onEdit) onEdit();
    }
    int nextInScale (int p) const
    {
        for (int up = 1; up < 5; ++up)
            for (int st : SCALES[(size_t) proc.settings.scale].steps)
                if ((proc.settings.key + st) % 12 == (p + up) % 12) return p + up;
        return p + 2;
    }
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().withTrimmedTop (20).withTrimmedBottom (36).withTrimmedLeft (44); }
    double barLength() const { return barBeats (proc.settings); }
    double view() const { return juce::jmin (loopLength (proc.settings), 8 * barLength()); }
    static double snap (double t) { return std::round (t * 4) / 4; }
    float x (double t) const { return area().getX() + (float) ((t - offset) / view()) * area().getWidth(); }
    bool fits (int p) const { for (int st : SCALES[(size_t) proc.settings.scale].steps) if ((proc.settings.key + st) % 12 == p % 12) return true; return false; }
    void layout() // filas visibles, de aguda a grave. En modo escala, una nota ajena solo sale si la melodía la usa
    {
        shown.clear();
        for (int p = hi; p >= lo; --p)
        {
            bool in = ! proc.scaleOnly || fits (p);
            for (auto& n : proc.notes) in = in || (n.channel == tab && n.pitch == p);
            if (in) shown.push_back (p);
        }
    }
    float rowHeight() const { return area().getHeight() / (float) juce::jmax (1, (int) shown.size()); }
    int rowOf (int p) const { const auto i = std::find (shown.begin(), shown.end(), p); return i == shown.end() ? -1 : (int) (i - shown.begin()); }
    float y (int p) const
    {
        if (const int r = rowOf (p); r >= 0) return area().getY() + (float) r * rowHeight();
        return p > hi ? area().getY() - (float) (p - hi) * rowHeight() : area().getBottom() + (float) (lo - p) * rowHeight();
    }
    juce::Rectangle<float> box (const Note& n) const
    {
        return { x (n.start), y (n.pitch) + 1, juce::jmax (4.0f, x (n.start + n.length) - x (n.start) - 1), rowHeight() - 2 };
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

    static constexpr auto Q = brand::Button::quiet;
    HexProcessor& proc;
    brand::Button btn[6] { Q, Q, Q, Q, Q, Q };
    Note original {};
    std::vector<int> shown;
    int tab = 1, held = -1, lo = 56, hi = 80, startRow = 0;
    bool stretch = false, moved = false;
    double offset = 0;
};

// Tarjeta de una parte: elegirla para editar, regenerarla, arrastrarla y escoger su tipo
class PartCard : public juce::Component
{
public:
    std::function<void()> onSelect;
    brand::Button redo;
    DragButton drag;
    juce::ComboBox type;

    PartCard (HexProcessor& p, int channel_, const char* name_) : proc (p), channel (channel_), name (U (name_))
    {
        redo.setup (brand::icon::redo, U ("Regenerar ") + name.toLowerCase());
        drag.setup (brand::icon::grip, "Arrastrar " + name.toLowerCase() + " al DAW");
        type.setTitle (U ("Tipo de ") + name.toLowerCase());
        for (auto* c : std::initializer_list<juce::Component*> { &redo, &drag, &type }) addAndMakeVisible (c);
        setTitle (name); setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void setSelected (bool b)
    {
        selected = b;
        type.setColour (juce::ComboBox::backgroundColourId, b ? brand::colour::controlHi : brand::colour::control);
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (14, 12).withTrimmedLeft (3);
        type.setBounds (r.removeFromBottom (32));
        auto top = r.removeFromTop (28);
        drag.setBounds (top.removeFromRight (30)); redo.setBounds (top.removeFromRight (30));
        preview = r.reduced (0, 14).toFloat();
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const auto c = partColour (channel);
        {
            juce::Graphics::ScopedSaveState save (g);
            juce::Path clip; clip.addRoundedRectangle (r, 6.0f); g.reduceClipRegion (clip);
            g.setColour (selected ? juce::Colour (0xff142a44) : isMouseOver (true) ? brand::colour::panel.brighter (0.05f) : brand::colour::panel); g.fillRect (r);
            g.setColour (c); g.fillRect (r.withWidth (3));
        }
        g.setColour (c); g.setFont (brand::titleFont (16));
        g.drawText (name, 17, 12, 110, 28, juce::Justification::centredLeft, false);

        int lo = 127, hi = 0;
        for (auto& n : proc.notes) if (n.channel == channel) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
        if (lo > hi)
        {
            g.setColour (brand::colour::muted); g.setFont (brand::bodyFont (12));
            g.drawText (U ("Sin notas en esta sección"), preview, juce::Justification::centredLeft, false);
            return;
        }
        const double len = loopLength (proc.settings);
        const float step = (preview.getHeight() - 3) / (float) juce::jmax (12, hi - lo), base = preview.getCentreY() + (hi - lo) * step / 2;
        for (auto& n : proc.notes)
            if (n.channel == channel)
                g.fillRoundedRectangle (preview.getX() + (float) (n.start / len) * preview.getWidth(), base - (n.pitch - lo) * step - 1.5f,
                                        juce::jmax (2.0f, (float) (n.length / len) * preview.getWidth() - 1), 3.0f, 1.0f);
    }
    void mouseDown (const juce::MouseEvent&) override { if (onSelect) onSelect(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    HexProcessor& proc;
    int channel;
    juce::String name;
    bool selected = false;
    juce::Rectangle<float> preview;
};
