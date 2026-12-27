#pragma once
// Marca DJAMP: colores, letra, logo, iconos y controles comunes a todos los plugins.
// No depende de ningún plugin. Reglas de uso en LEEME.md.
#include <juce_gui_basics/juce_gui_basics.h>
#include "DjampBrandData.h"

namespace brand
{
//==============================================================================
namespace colour
{
    inline const juce::Colour ink      { 0xff06101d }; // texto sobre azul hielo o acero
    inline const juce::Colour nightTop { 0xff071020 };
    inline const juce::Colour nightEnd { 0xff02060e };
    inline const juce::Colour nebula   { 0xff17395c }; // resplandor del fondo
    inline const juce::Colour strip    { 0xff02050c };
    inline const juce::Colour panel    { 0xff0a1626 };
    inline const juce::Colour raised   { 0xff10213a }; // menús y paneles flotantes
    inline const juce::Colour control  { 0xff142740 };
    inline const juce::Colour field    { 0xff1b3452 }; // control sobre un panel flotante
    inline const juce::Colour controlHi{ 0xff1f3b5b };
    inline const juce::Colour text     { 0xffeaf1f8 };
    inline const juce::Colour soft     { 0xffa9bbcf };
    inline const juce::Colour muted    { 0xff7f95af };
    inline const juce::Colour ice      { 0xffa9dbfa }; // activo
    inline const juce::Colour sky      { 0xff8fd0f7 };
    inline const juce::Colour copper   { 0xffe0a177 };
    inline const juce::Colour violet   { 0xff8f93f0 };
    inline const juce::Colour steel    { 0xffc3cfdd };
}

//==============================================================================
struct Fonts
{
    juce::Typeface::Ptr title, titleBold, text, textBold;
    Fonts()
    {
        using namespace DjampBrandData;
        title     = juce::Typeface::createSystemTypefaceFor (SairaMedium_ttf, SairaMedium_ttfSize);
        titleBold = juce::Typeface::createSystemTypefaceFor (SairaSemiBold_ttf, SairaSemiBold_ttfSize);
        text      = juce::Typeface::createSystemTypefaceFor (SairaSemiCondensedMedium_ttf, SairaSemiCondensedMedium_ttfSize);
        textBold  = juce::Typeface::createSystemTypefaceFor (SairaSemiCondensedSemiBold_ttf, SairaSemiCondensedSemiBold_ttfSize);
    }
};
// Look mantiene vivas las fuentes; estas funciones solo toman una referencia.
inline juce::Font make (juce::Typeface::Ptr t, float px) { return juce::Font (juce::FontOptions (t).withPointHeight (px)); }
inline juce::Font titleFont (float px, bool bold = true) { juce::SharedResourcePointer<Fonts> f; return make (bold ? f->titleBold : f->title, px); }
inline juce::Font bodyFont (float px, bool bold = false) { juce::SharedResourcePointer<Fonts> f; return make (bold ? f->textBold : f->text, px); }

//==============================================================================
struct Icon { const char *stroke, *fill; }; // caja de 20 x 20
namespace icon
{
    inline constexpr Icon play   { "", "M5 3L17 10L5 17Z" };
    inline constexpr Icon stop   { "", "M5 5H15V15H5Z" };
    inline constexpr Icon heart  { "M10 17C10 17 3 12.6 3 7.6A3.7 3.7 0 0 1 10 6A3.7 3.7 0 0 1 17 7.6C17 12.6 10 17 10 17Z", "" };
    inline constexpr Icon cross  { "M5 5L15 15M15 5L5 15", "" };
    inline constexpr Icon record { "M3 10A7 7 0 0 1 17 10A7 7 0 0 1 3 10Z", "M7 10A3 3 0 0 1 13 10A3 3 0 0 1 7 10Z" };
    inline constexpr Icon spark  { "M10 3L11.8 8.2L17 10L11.8 11.8L10 17L8.2 11.8L3 10L8.2 8.2Z", "" };
    inline constexpr Icon notes  { "M3 5H10M8 10H17M4 15H10", "" };
    inline constexpr Icon grid   { "M3 3H8V8H3ZM12 3H17V8H12ZM3 12H8V17H3ZM12 12H17V17H12Z", "" };
    inline constexpr Icon wave   { "M2 10C4.5 2 7.5 2 10 10C12.5 18 15.5 18 18 10", "" };
    inline constexpr Icon sliders{ "M3 6H11M15 6H17M3 14H5M9 14H17M11 6A2 2 0 0 1 15 6A2 2 0 0 1 11 6ZM5 14A2 2 0 0 1 9 14A2 2 0 0 1 5 14Z", "" };
    inline constexpr Icon redo   { "M16 10A6 6 0 1 1 14 5.5M16 2.5V6H12.5", "" };
    inline constexpr Icon grip   { "", "M6 4H8.4V6.4H6ZM11.6 4H14V6.4H11.6ZM6 8.8H8.4V11.2H6ZM11.6 8.8H14V11.2H11.6ZM6 13.6H8.4V16H6ZM11.6 13.6H14V16H11.6Z" };
    inline constexpr Icon left   { "M12 4L6 10L12 16", "" };
    inline constexpr Icon right  { "M8 4L14 10L8 16", "" };
    inline constexpr Icon down   { "M5 8L10 13L15 8", "" };
    inline constexpr Icon info   { "M3 10A7 7 0 0 1 17 10A7 7 0 0 1 3 10ZM10 9.5V14M10 6V6.4", "" };
    inline constexpr Icon undo   { "M4 7H12A4.5 4.5 0 0 1 12 16H7M7 3.5L3.5 7L7 10.5", "" };
    inline constexpr Icon shrink { "M8 3V8H3M12 17V12H17M8 8L3 3M12 12L17 17", "" };
    inline constexpr Icon grow   { "M3 8V3H8M17 12V17H12M3 3L8 8M17 17L12 12", "" };
    inline constexpr Icon plus   { "M10 4V16M4 10H16", "" };
    inline constexpr Icon layers { "M3 7L10 3.5L17 7L10 10.5ZM3 10.5L10 14L17 10.5M3 14L10 17.5L17 14", "" };
    inline constexpr Icon window { "M3 4H17V16H3ZM3 7.5H17", "" };
    inline constexpr Icon mute   { "M3 8H6L10 4.5V15.5L6 12H3ZM13 8L17 12M17 8L13 12", "" };
    inline constexpr Icon speaker{ "M3 8H6L10 4.5V15.5L6 12H3ZM13 7.5A3.5 3.5 0 0 1 13 12.5", "" };
    inline constexpr Icon save   { "M10 3V12M6 8.5L10 12.5L14 8.5M3 16.5H17", "" };
}
inline void draw (juce::Graphics& g, const Icon& i, juce::Rectangle<float> box, juce::Colour c)
{
    const auto t = juce::AffineTransform::scale (box.getWidth() / 20.0f).translated (box.getX(), box.getY());
    g.setColour (c);
    if (*i.fill != 0) g.fillPath (juce::Drawable::parseSVGPath (i.fill), t);
    if (*i.stroke != 0)
        g.strokePath (juce::Drawable::parseSVGPath (i.stroke),
                      juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
}

//==============================================================================
inline juce::ColourGradient steel (juce::Rectangle<float> r)
{
    juce::ColourGradient m (juce::Colour (0xffdfe4ec), r.getX(), r.getY(), juce::Colour (0xff8fb3ce), r.getRight(), r.getBottom(), false);
    m.addColour (0.42, juce::Colour (0xffa3b4c7));
    m.addColour (0.58, juce::Colour (0xffd9edfa));
    return m;
}
inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto p = juce::Drawable::parseSVGPath ("M484 595H1135A356 356 0 0 1 1135 1308H816L925 1160H1135A212 212 0 0 0 1135 735H625Z"
                                           "M805 889H978L612 1358H437Z");
    p.applyTransform (p.getTransformToScaleToFit (area, true));
    g.setGradientFill (steel (p.getBounds()));
    g.fillPath (p);
}
inline void drawBackground (juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto r = area.toFloat();
    g.setGradientFill ({ colour::nightTop, 0, r.getY(), colour::nightEnd, 0, r.getBottom(), false });
    g.fillRect (r);
    const juce::Point<float> c (r.getX() + r.getWidth() * 0.74f, r.getY() - 40);
    g.setGradientFill ({ colour::nebula, c.x, c.y, colour::nebula.withAlpha (0.0f), c.x + 420, c.y, true });
    g.fillRect (r);
}
constexpr int stripWidth = 54;
inline void drawStrip (juce::Graphics& g, int height, const juce::String& product, bool signature = true) // franja con logo y nombre
{
    g.setColour (colour::strip); g.fillRect (0, 0, stripWidth, height);
    drawLogo (g, { 8.0f, 18.0f, 38.0f, 28.0f });
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi).translated (0.0f, (float) height));
    const auto f = titleFont (15).withExtraKerningFactor (0.05f);
    const int w = (int) juce::GlyphArrangement::getStringWidth (f, product) + 4;
    g.setFont (f); g.setColour (colour::text);
    g.drawText (product, 18, 0, w, stripWidth, juce::Justification::centredLeft, false);
    if (! signature) return;
    g.setFont (bodyFont (13)); g.setColour (colour::muted);
    g.drawText ("by DJAMP", 18 + w + 10, 0, 80, stripWidth, juce::Justification::centredLeft, false);
}
inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c = colour::panel)
{
    g.setColour (c); g.fillRoundedRectangle (r, 6.0f);
}

//==============================================================================
class Button : public juce::Button
{
public:
    enum Kind { flat, filled, primary, quiet, row };

    Button (Kind k = flat) : juce::Button ({}), kind (k)
    {
        setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); // el espacio sigue siendo del DAW
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void setIcon (const Icon& i) { ic = i; hasIcon = true; repaint(); }
    void setup (const Icon& i, const juce::String& name) { setIcon (i); setTitle (name); setTooltip (name); }
    void setTint (juce::Colour c) { tint = c; repaint(); }
    int idealWidth() const { return (int) juce::GlyphArrangement::getStringWidth (bodyFont (13), getButtonText()) + 14; }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat();
        const bool on = getToggleState();
        if (! isEnabled()) g.beginTransparencyLayer (0.4f);
        auto fg = on ? colour::ink : tint;
        const auto label = getButtonText();

        if (kind == primary) // único botón de acero: la acción principal
        {
            const float cut = r.getHeight() * 0.6f;
            juce::Path p;
            p.startNewSubPath (cut, 0); p.lineTo (r.getRight(), 0); p.lineTo (r.getRight() - cut, r.getBottom()); p.lineTo (0, r.getBottom());
            p.closeSubPath();
            g.setGradientFill (steel (r)); g.fillPath (p);
            if (over || down) { g.setColour (down ? juce::Colours::black.withAlpha (0.18f) : juce::Colours::white.withAlpha (0.25f)); g.fillPath (p); }
            g.setColour (colour::ink); g.setFont (titleFont (15));
            g.drawText (label, r, juce::Justification::centred, false);
        }
        else if (kind == quiet)
        {
            g.setColour (over || down ? colour::text : tint); g.setFont (bodyFont (13));
            if (hasIcon) draw (g, ic, box (label.isEmpty() ? r : r.withWidth (16), 16), over || down ? colour::text : tint);
            g.drawText (label, hasIcon ? r.withTrimmedLeft (22) : r, hasIcon ? juce::Justification::centredLeft : juce::Justification::centred, false);
        }
        else
        {
            const bool solid = kind == filled || kind == row;
            auto bg = on ? colour::ice : solid ? colour::control : colour::control.withAlpha (0.0f);
            if (kind == row) bg = on ? bg : colour::field;
            if (over && ! on) { bg = colour::controlHi; fg = colour::text; }
            if (down) bg = bg.darker (0.15f);
            g.setColour (bg); g.fillRoundedRectangle (r, 4.0f);
            if (kind == row)
            {
                g.setColour (on ? fg : colour::text); g.setFont (bodyFont (13));
                g.drawText (label, r.reduced (12, 0), juce::Justification::centredLeft, false);
                if (hasIcon) draw (g, ic, box (r.withLeft (r.getRight() - 34), 14), fg);
            }
            else if (label.isEmpty()) draw (g, ic, box (r, 18), fg);
            else
            {
                const auto f = titleFont (14);
                const float w = juce::GlyphArrangement::getStringWidth (f, label), gap = hasIcon ? 24.0f : 0.0f;
                auto line = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8, w + gap + 2), r.getHeight());
                if (hasIcon) draw (g, ic, box (line.removeFromLeft (gap), 16), fg);
                g.setColour (on ? fg : colour::text); g.setFont (f);
                g.drawText (label, line, juce::Justification::centred, false);
            }
        }
        if (! isEnabled()) g.endTransparencyLayer();
    }
private:
    static juce::Rectangle<float> box (juce::Rectangle<float> r, float s) { return r.withSizeKeepingCentre (s, s); }
    Kind kind;
    Icon ic { "", "" };
    bool hasIcon = false;
    juce::Colour tint = colour::soft;
};

//==============================================================================
struct Look : juce::LookAndFeel_V4 // listas, menús, interruptores, texto y ayudas
{
    Look()
    {
        setColour (juce::ComboBox::textColourId, colour::text);
        setColour (juce::ComboBox::backgroundColourId, colour::control);
        setColour (juce::Label::textColourId, colour::text);
        setColour (juce::PopupMenu::backgroundColourId, colour::raised);
        setColour (juce::PopupMenu::textColourId, colour::text);
        setColour (juce::PopupMenu::headerTextColourId, colour::muted);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::ice);
        setColour (juce::PopupMenu::highlightedTextColourId, colour::ink);
        setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::textColourId, colour::text);
        setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::highlightColourId, colour::controlHi);
        setColour (juce::ScrollBar::thumbColourId, colour::controlHi);
        setColour (juce::ToggleButton::textColourId, colour::text);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return bodyFont (13.5f); }
    juce::Font getPopupMenuFont() override { return bodyFont (14); }
    juce::Font getLabelFont (juce::Label&) override { return bodyFont (13.5f); }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) override
    {
        const auto bg = c.findColour (juce::ComboBox::backgroundColourId);
        g.setColour (c.isMouseOver (true) ? bg.brighter (0.12f) : bg);
        g.fillRoundedRectangle (0, 0, (float) w, (float) h, 4.0f);
        draw (g, icon::down, { w - 24.0f, h * 0.5f - 7, 14, 14 }, colour::soft);
    }
    void positionComboBoxText (juce::ComboBox& c, juce::Label& l) override
    {
        l.setBounds (4, 0, c.getWidth() - 28, c.getHeight()); l.setFont (getComboBoxFont (c));
    }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (colour::raised);
        g.setColour (colour::controlHi); g.drawRect (0, 0, w, h);
    }
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        if (b.getProperties()["row"]) { g.setColour (over ? colour::controlHi : colour::field); g.fillRoundedRectangle (r, 4.0f); r.reduce (12, 0); }
        const auto pill = r.removeFromRight (30).withSizeKeepingCentre (30, 16);
        const bool on = b.getToggleState();
        g.setColour (on ? colour::ice : juce::Colour (0xff2b4260)); g.fillRoundedRectangle (pill, 8);
        g.setColour (on ? colour::ink : colour::soft);
        g.fillEllipse (on ? pill.getRight() - 14 : pill.getX() + 2, pill.getY() + 2, 12, 12);
        g.setColour (b.findColour (juce::ToggleButton::textColourId)); g.setFont (bodyFont (13));
        g.drawText (b.getButtonText(), r, juce::Justification::centredLeft, false);
    }
    void drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool) override
    {
        g.setColour (over ? colour::ice : colour::muted);
        for (float k : { 0.35f, 0.65f }) g.drawLine (w * k, h - 3.0f, w - 3.0f, h * k, 1.4f);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> parent) override
    {
        const int w = (int) juce::GlyphArrangement::getStringWidth (bodyFont (13), t) + 20;
        return juce::Rectangle<int> (p.x + 12, p.y + 18, w, 26).constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override
    {
        g.fillAll (colour::controlHi);
        g.setColour (colour::text); g.setFont (bodyFont (13));
        g.drawText (t, 0, 0, w, h, juce::Justification::centred, false);
    }
private:
    juce::SharedResourcePointer<Fonts> fonts;
};
} // namespace brand
