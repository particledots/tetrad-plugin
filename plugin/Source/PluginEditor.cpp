#include "PluginEditor.h"
#include "Parameters.h"
#include <TtFontData.h>

#include <cmath>

using namespace TetradStyle;

// ================================================================================================ fonts and text

namespace
{
    juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    struct Faces
    {
        juce::Typeface::Ptr regular = load (TetradFontData::SpaceGroteskRegular_ttf, TetradFontData::SpaceGroteskRegular_ttfSize);
        juce::Typeface::Ptr title   = load (TetradFontData::MarcellusRegular_ttf, TetradFontData::MarcellusRegular_ttfSize);
    };
    Faces& faces() { static Faces f; return f; }

    juce::Font make (juce::Typeface::Ptr face, float size, float spacing)
    {
        // If a font could not be read for any reason, fall back to the system font rather than draw nothing.
        juce::FontOptions o = face != nullptr ? juce::FontOptions (face) : juce::FontOptions();
        juce::Font f (o.withPointHeight (size));
        if (spacing > 0.0f)
            f = f.withExtraKerningFactor (spacing / f.getHeight());
        return f;
    }
}

juce::Font TetradStyle::font (float size, float spacing) { return make (faces().regular, size, spacing); }
juce::Font TetradStyle::titleFont() { return make (faces().title, titleSize, 8.0f); }

void TetradStyle::textIn (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                          juce::Justification just)
{
    g.setColour (c);
    g.setFont (f);
    const float asc = f.getAscent(), h = f.getHeight();
    const float w = 600.0f;
    juce::Rectangle<float> r;
    if (just == juce::Justification::centredLeft)       r = { x, y - asc, w, h };
    else if (just == juce::Justification::centredRight) r = { x - w, y - asc, w, h };
    else                                                 r = { x - w * 0.5f, y - asc, w, h };
    g.drawText (s, r, just, false);
}

float TetradStyle::widthOf (const juce::String& s, const juce::Font& f)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

namespace
{
    juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }
    const char* kOutNames[3] = { "sine", "asgn", "rect" };
    int outCc (int ch, int which) { return which == 0 ? tetrad::kSineCoarse[ch] : which == 1 ? tetrad::kAsgnCoarse[ch] : tetrad::kRectCc[ch]; }

    const juce::Font& capsFont()  { static const juce::Font f = font (11.0f, 2.0f); return f; }

    // A path with softly rounded corners through the given points.
    juce::Path run (std::initializer_list<juce::Point<float>> pts)
    {
        juce::Path p;
        std::vector<juce::Point<float>> v (pts);
        p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        return p.createPathWithRoundedCorners (4.0f);
    }
    void stroke (juce::Graphics& g, const juce::Path& p, float alpha = 1.0f)
    {
        g.setColour (gold.withAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (0.9f));
    }
    void node (juce::Graphics& g, float x, float y)
    {
        g.setColour (panel);
        g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
        g.setColour (gold);
        g.drawEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f, 0.9f);
    }
    void dot (juce::Graphics& g, float x, float y, float alpha = 1.0f)
    {
        g.setColour (gold.withAlpha (alpha));
        g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
    }

    // A lamp: lit = blue with a soft halo; off = a thin ring.
    void drawLamp (juce::Graphics& g, float cx, float cy, bool lit, float r = 3.2f)
    {
        if (lit)
        {
            g.setColour (lamp.withAlpha (0.22f));
            g.fillEllipse (cx - r * 2.2f, cy - r * 2.2f, r * 4.4f, r * 4.4f);
            g.setColour (lamp);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
        else
        {
            g.setColour (muted);
            g.drawEllipse (cx - r + 0.3f, cy - r + 0.3f, r * 2.0f - 0.6f, r * 2.0f - 0.6f, 0.9f);
        }
    }

    void drawWaveIcon (juce::Graphics& g, int wave, juce::Rectangle<float> r, juce::Colour c)
    {
        static const std::vector<std::vector<float>> pts {
            { 5, 19, 11, 5, 17, 19, 23, 5, 29, 19 },
            { 5, 5, 17, 19, 17, 5, 29, 19 },
            { 5, 19, 17, 5, 17, 19, 29, 5 },
            { 4, 19, 9, 5, 16, 5, 21, 19, 29, 19 },
            { 4, 15, 10, 15, 10, 6, 17, 6, 17, 18, 23, 18, 23, 10, 30, 10 },
            { 4, 15, 11, 6, 18, 18, 24, 10, 30, 13 },
        };
        const auto& p = pts[(size_t) juce::jlimit (0, 5, wave)];
        const float sx = (r.getWidth() - 6.0f) / 34.0f, sy = (r.getHeight() - 4.0f) / 24.0f;
        juce::Path path;
        path.startNewSubPath (r.getX() + 3.0f + p[0] * sx, r.getY() + 2.0f + p[1] * sy);
        for (size_t k = 2; k + 1 < p.size(); k += 2) path.lineTo (r.getX() + 3.0f + p[k] * sx, r.getY() + 2.0f + p[k + 1] * sy);
        g.setColour (c);
        g.strokePath (path, juce::PathStrokeType (1.3f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    }

    // A knob's gold range arc (7:30 round to 4:30) with a dot at each end.
    void drawArc (juce::Graphics& g, float cx, float cy, float size, float alpha)
    {
        const float R = size * 0.5f, u = size / 62.0f;
        juce::Path arc;
        arc.addCentredArc (cx, cy, R, R, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold.withAlpha (alpha));
        g.strokePath (arc, juce::PathStrokeType (0.9f));
        const float d = R * 0.70710678f, dr = 1.8f * juce::jmax (1.0f, u * 1.4f);
        g.fillEllipse (cx - d - dr, cy + d - dr, 2.0f * dr, 2.0f * dr);
        g.fillEllipse (cx + d - dr, cy + d - dr, 2.0f * dr, 2.0f * dr);
    }
}

// ================================================================================================ look
TetradLookAndFeel::TetradLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, menu);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampFill);
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, gold);
    setColour (juce::ComboBox::arrowColourId, gold);
    setColour (juce::BubbleComponent::backgroundColourId, menu);
    setColour (juce::BubbleComponent::outlineColourId, gold);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::Label::textColourId, text);
}

void TetradLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float u = juce::jmin (r.getWidth(), r.getHeight()) / 62.0f;     // one panel unit of the Anamnesis knob
    const auto c = r.getCentre();
    auto disc = [&] (float radius, juce::Colour fill, juce::Colour line, float lw)
    {
        g.setColour (fill);
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (line);
        g.drawEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, lw);
    };
    disc (22.0f * u, skirt, skirtLine, 1.2f * u);
    disc (16.0f * u, cap, capLine, 0.8f * u);
    const float a = start + pos * (end - start);
    const float sx = std::sin (a), sy = -std::cos (a);
    juce::Path p;
    p.startNewSubPath (c.x + 5.0f * u * sx, c.y + 5.0f * u * sy);
    p.lineTo (c.x + 15.0f * u * sx, c.y + 15.0f * u * sy);
    g.setColour (pointer);
    g.strokePath (p, juce::PathStrokeType (2.0f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void TetradLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (gold);
    g.fillRect (cx - 0.5f, (float) y + 6.0f, 1.0f, (float) h - 12.0f);
    g.setColour (cap);
    g.fillRoundedRectangle (cx - 15.0f, pos - 6.0f, 30.0f, 12.0f, 6.0f);
    g.setColour (capLine);
    g.drawRoundedRectangle (cx - 14.6f, pos - 5.6f, 29.2f, 11.2f, 5.6f, 0.8f);
    g.setColour (pointer);
    g.fillRect (cx - 8.0f, pos - 0.6f, 16.0f, 1.2f);
}

void TetradLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (gold);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 0.8f);
    juce::Path chevron;
    const float cx = (float) w - 13.0f, cy = (float) h * 0.5f;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.5f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 4.0f, cy - 2.5f);
    g.strokePath (chevron, juce::PathStrokeType (0.9f));
}

void TetradLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBorderSize (juce::BorderSize<int> (0));
    label.setBounds (0, 0, box.getWidth() - (int) comboChevronRoom, box.getHeight());
    label.setJustificationType (juce::Justification::centred);
    label.setFont (getComboBoxFont (box));
}

// ================================================================================================ choices
Choices::Choices (std::vector<Item> it, Kind k, float size, float sp) : items (std::move (it)), kind (k), fontSize (size), spacing (sp)
{
    juce::Rectangle<int> all;
    for (auto& i : items) all = all.isEmpty() ? i.area : all.getUnion (i.area);
    for (auto& i : items) i.area -= all.getPosition();
    setBounds (all);
}

void Choices::attach (juce::RangedAudioParameter& p)
{
    param = &p;
    attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v) { show (juce::roundToInt (v)); }, nullptr);
    attachment->sendInitialUpdate();
}

void Choices::choose (int index)
{
    index = juce::jlimit (0, (int) items.size() - 1, index);
    if (attachment) attachment->setValueAsCompleteGesture ((float) index);
    show (index);
    if (onChoose) onChoose (index);
}

void Choices::mouseDown (const juce::MouseEvent& e)
{
    for (int k = 0; k < (int) items.size(); ++k)
        if (items[(size_t) k].area.contains (e.getPosition())) { choose (k); return; }
}

void Choices::paint (juce::Graphics& g)
{
    const auto f = font (fontSize, spacing);
    const auto b = getLocalBounds().toFloat();

    if (kind == Kind::Pill || kind == Kind::Fill)
    {
        const auto r = b.reduced (0.5f);
        g.setColour (gold);
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 0.7f);
        for (int k = 1; k < (int) items.size(); ++k)
            g.fillRect ((float) items[(size_t) k].area.getX() - 0.35f, r.getY() + 0.5f, 0.7f, r.getHeight() - 1.0f);
    }

    for (int k = 0; k < (int) items.size(); ++k)
    {
        const auto& it = items[(size_t) k];
        const bool on = k == selected;
        const auto a = it.area.toFloat();
        const float cx = a.getCentreX(), cy = a.getCentreY();
        switch (kind)
        {
            case Kind::Pill:
            {
                textIn (g, it.label, f, cx, cy + 4.0f, on ? text : muted, juce::Justification::centred);
                if (on) drawLamp (g, cx - widthOf (it.label, f) * 0.5f - 7.0f, cy, true, 2.2f);
                break;
            }
            case Kind::Fill:
            {
                if (on)
                {
                    const auto s = a.reduced (1.5f, 2.0f);
                    g.setColour (lampFill);
                    g.fillRoundedRectangle (s, s.getHeight() * 0.5f);
                    g.setColour (lamp);
                    g.drawRoundedRectangle (s, s.getHeight() * 0.5f, 1.0f);
                }
                textIn (g, it.label, f, cx, cy + 4.0f, on ? text : muted, juce::Justification::centred);
                break;
            }
            case Kind::List:
            {
                drawLamp (g, a.getX() + 9.0f, cy, on, on ? 3.2f : 3.0f);
                textIn (g, it.label, f, a.getX() + 18.0f, cy + 4.0f, on ? text : muted, juce::Justification::centredLeft);
                break;
            }
            case Kind::Icon:
            {
                const auto r = a.reduced (0.5f);
                g.setColour (on ? lampFill : skirt);
                g.fillRoundedRectangle (r, 9.0f);
                g.setColour (on ? lamp : gold);
                g.drawRoundedRectangle (r, 9.0f, on ? 1.1f : 0.8f);
                drawWaveIcon (g, it.icon, a, on ? text : soft);
                break;
            }
        }
    }
}

// ================================================================================================ lights
LightsLayer::LightsLayer (TetradProcessor& p) : proc (p)
{
    auto set = [this] (int kind, float core, float ring, std::initializer_list<float> halos, std::initializer_list<float> alphas)
    {
        auto& sp = films[(size_t) kind];
        sp.core = core;
        sp.ring = ring;
        int k = 0; for (float h : halos) sp.halos[k++] = h;
        k = 0; for (float a : alphas) sp.alphas[k++] = a;
    };
    set (bigLight, 11.0f, 14.2f, { 26.0f, 20.0f, 14.0f }, { 0.10f, 0.20f, 0.40f });
    set (outLight, 6.0f, 8.4f, { 13.0f, 9.0f, 0.0f }, { 0.15f, 0.30f, 0.0f });
}

void LightsLayer::attach (juce::Component& parent, std::array<std::array<OutputSwitch, 3>, 4>& outputs)
{
    auto add = [&parent] (std::unique_ptr<LightSpot>& spot, juce::Rectangle<int> area, std::function<void (juce::Graphics&)> painter)
    {
        spot = std::make_unique<LightSpot> (std::move (painter));
        spot->setBounds (area);
        parent.addAndMakeVisible (*spot);
    };

    // The mode light: a lamp on MODE's title line (the patch redraws that bit of the line under it).
    add (modeLight, modeLightArea(), [this] (juce::Graphics& g)
    {
        g.fillAll (panel);
        g.setColour (gold);
        g.fillRect (0.0f, 7.05f, (float) modeLightArea().getWidth(), 0.9f);
        drawLamp (g, 7.0f, 7.5f, ! drawnBlink, 3.0f);
    });
    add (tempoNote, tempoNoteArea(), [this] (juce::Graphics& g)
    {
        g.fillAll (panel);
        if (drawnMissing)
            textIn (g, "NO TEMPO", font (10.0f, 1.2f), (float) tempoNoteArea().getWidth() * 0.5f, 12.0f, text, juce::Justification::centred);
    });
    for (int ch = 0; ch < 4; ++ch)
    {
        add (channelLights[(size_t) ch], lightSpotArea (ch), [this, ch] (juce::Graphics& g) { paintChannelLight (g, ch); });
        add (readouts[(size_t) ch], readoutArea (ch), [this, ch] (juce::Graphics& g)
        {
            g.fillAll (panel);
            const float cx = (float) readoutArea (ch).getWidth() * 0.5f;
            textIn (g, drawnReadout[(size_t) ch], font (13.0f, 0.4f), cx, 14.0f, text, juce::Justification::centred);
            textIn (g, drawnUnder[(size_t) ch].toUpperCase(), font (10.0f, 1.2f), cx, 27.0f, muted, juce::Justification::centred);
        });
        for (int w = 0; w < 3; ++w)
        {
            auto& o = outputs[(size_t) ch][(size_t) w];
            outs[(size_t) ch][(size_t) w] = &o;
            o.painter = [this, ch, w] (juce::Graphics& g) { paintOutput (g, ch, w); };
        }
    }
    update();
    if (drawSettings.framesPerSecond > 0.0)
        startTimerHz (juce::roundToInt (drawSettings.framesPerSecond));
}

void LightsLayer::timerCallback()
{
    update();
}

void LightsLayer::setWaves (bool shouldShowWaves)
{
    if (waves == shouldShowWaves) return;
    waves = shouldShowWaves;
    for (int ch = 0; ch < 4; ++ch)
        if (channelLights[(size_t) ch] != nullptr)
            channelLights[(size_t) ch]->setBounds (waves ? lightArea (ch) : lightSpotArea (ch));
    if (modeLight != nullptr) updateRow (0, true);
}

void LightsLayer::paintChannelLight (juce::Graphics& g, int ch)
{
    g.fillAll (panel);
    const auto area = channelLights[(size_t) ch]->getBounds();
    if (waves)
    {
        const auto box = area.withZeroOrigin().toFloat().reduced (4.0f, 2.0f);
        g.setColour (skirt);
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (gold.withAlpha (0.7f));
        g.drawRoundedRectangle (box.reduced (0.3f), 4.0f, 0.6f);
        g.setColour (faint);
        g.fillRect (box.getX() + 3.0f, box.getCentreY() - 0.3f, box.getWidth() - 6.0f, 0.6f);
        for (int which = 1; which >= 0; --which)
        {
            juce::Path p;
            const int n = tetrad::Engine::kTracePoints;
            for (int k = 0; k < n; ++k)
            {
                const float x = box.getX() + 3.0f + (box.getWidth() - 6.0f) * (float) k / (float) (n - 1);
                const float y = box.getCentreY() - (box.getHeight() * 0.5f - 4.0f) * traces[(size_t) ch][(size_t) (k * 2 + which)];
                if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (which == 0 ? text : gold.withAlpha (0.9f));        // sine cream, asgn gold
            g.strokePath (p, juce::PathStrokeType (which == 0 ? 1.3f : 1.0f));
        }
    }
    else
        drawFilm (g, bigLight, (float) (colCentre (ch) - area.getX()), (float) (kLightY - area.getY()), drawnLight[(size_t) ch]);
}

// The three output lights: brightness follows the value; a switched-off output shows a dashed ring.
void LightsLayer::paintOutput (juce::Graphics& g, int ch, int which)
{
    g.fillAll (panel);
    const int code = drawnOut[(size_t) ch][(size_t) which];
    drawFilm (g, outLight, 14.0f, 14.0f, code >= 0 ? code : kOffFrame);
}

// One finished picture of a light (its whole patch of black with the light on it), at the window's pixel size: the glow
// at the light's brightness, the gold ring and dark disc, the blue disc at its brightness curve. Made once, copied each frame.
juce::Image LightsLayer::makeFrame (Film& film, int frame, float scale, float reach)
{
    const int px = juce::jmax (4, (int) std::ceil (2.0f * reach * scale));
    if (film.glow.isNull())
    {
        auto make = [&] (const std::function<void (juce::Graphics&)>& paintIt)
        {
            juce::Image part (juce::Image::ARGB, px, px, true);
            juce::Graphics sg (part);
            sg.addTransform (juce::AffineTransform::scale (scale));
            paintIt (sg);
            return part;
        };
        film.glow = make ([&] (juce::Graphics& sg)
        {
            for (int k = 0; k < 3; ++k)
                if (film.halos[k] > 0.0f)
                {
                    sg.setColour (lamp.withAlpha (film.alphas[k]));
                    sg.fillEllipse (reach - film.halos[k], reach - film.halos[k], 2.0f * film.halos[k], 2.0f * film.halos[k]);
                }
        });
        film.base = make ([&] (juce::Graphics& sg)
        {
            sg.setColour (gold.withAlpha (0.85f));
            sg.drawEllipse (reach - film.ring, reach - film.ring, 2.0f * film.ring, 2.0f * film.ring, 0.8f);
            sg.setColour (skirt);
            sg.fillEllipse (reach - film.core, reach - film.core, 2.0f * film.core, 2.0f * film.core);
            sg.setColour (skirtLine);
            sg.drawEllipse (reach - film.core, reach - film.core, 2.0f * film.core, 2.0f * film.core, 0.9f);
        });
        film.lit = make ([&] (juce::Graphics& sg) { sg.setColour (lamp); sg.fillEllipse (reach - film.core, reach - film.core, 2.0f * film.core, 2.0f * film.core); });
    }

    juce::Image img (juce::Image::RGB, px, px, false);
    juce::Graphics sg (img);
    sg.fillAll (panel);
    if (frame == kOffFrame)
    {
        sg.addTransform (juce::AffineTransform::scale (scale));
        sg.setColour (muted);
        juce::Path ring;
        ring.addEllipse (reach - 6.0f, reach - 6.0f, 12.0f, 12.0f);
        juce::Path dashed;
        const float dashes[2] = { 2.0f, 2.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashed, ring, dashes, 2);
        sg.fillPath (dashed);
        return img;
    }
    const float lv = (float) frame / 64.0f;
    if (lv > 0.0f) { sg.setOpacity (lv); sg.drawImageAt (film.glow, 0, 0); }
    sg.setOpacity (1.0f);
    sg.drawImageAt (film.base, 0, 0);
    sg.setOpacity (lightAlpha (lv));
    sg.drawImageAt (film.lit, 0, 0);
    return img;
}

void LightsLayer::drawFilm (juce::Graphics& g, int kind, float cx, float cy, int frame)
{
    auto& film = films[(size_t) kind];
    const float scale = juce::jmax (0.25f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (std::fabs (scale - film.scale) > 0.001f)
    {
        film.scale = scale;
        film.glow = film.base = film.lit = juce::Image();
        for (auto& f : film.frames) f = juce::Image();
    }
    const float reach = juce::jmax (film.halos[0], film.core) + 1.0f;            // the picture's half width, panel units
    const int which = juce::jlimit (0, kOffFrame, frame);
    auto& img = film.frames[(size_t) which];
    if (img.isNull()) img = makeFrame (film, which, scale, reach);
    g.setOpacity (1.0f);
    g.drawImageTransformed (img, juce::AffineTransform::scale (1.0f / scale).translated (cx - reach, cy - reach));
}

juce::String LightsLayer::readout (int ch, juce::String& under) const
{
    auto& vts = const_cast<TetradProcessor&> (proc).getValueTreeState();
    const int mode = juce::roundToInt (vts.getRawParameterValue (TetradParams::mode)->load());
    const bool tempo = vts.getRawParameterValue (TetradParams::tempoFollow)->load() >= 0.5f;
    const double slider = vts.getRawParameterValue (TetradParams::slider[ch])->load();
    const auto& v = proc.view[(size_t) ch];
    const bool selfTimed = mode == (int) tetrad::Mode::free || ch == 0;
    if (selfTimed && tempo)
    {
        under = "length";
        return tetrad::kLengthNames[juce::jlimit (0, tetrad::kNumLengths - 1, v.length.load())];
    }
    if (selfTimed)
    {
        under = "rate";
        return TetradParams::hzText (tetrad::sliderHz (slider));
    }
    if (mode == (int) tetrad::Mode::phase)
    {
        under = "phase";
        return juce::String (juce::roundToInt (slider * 360.0)) + utf8 ("\xc2\xb0");
    }
    if (mode == (int) tetrad::Mode::divide)
    {
        under = "divide";
        return utf8 ("\xc3\xb7") + juce::String (v.ratio.load());
    }
    under = "multiply";
    return utf8 ("\xc3\x97") + juce::String (v.ratio.load());
}

void LightsLayer::update()
{
    updateRow (0, firstFrame);
    updateRow (1, firstFrame);
    firstFrame = false;
}

void LightsLayer::updateRow (int row, bool force)
{
    if (modeLight == nullptr) return;                    // not attached yet
    auto& vts = proc.getValueTreeState();
    auto draw = [this] (juce::Component& c) { c.repaint(); lastFrameAreas.add (c.getBounds()); areaDrawn += (double) c.getWidth() * c.getHeight(); };

    if (row == 0)
    {
        lastFrameAreas.clear();
        if (waves) proc.copyTraces (traces);
        const int mode = juce::roundToInt (vts.getRawParameterValue (TetradParams::mode)->load());
        const bool missing = proc.tempoMissing.load() && vts.getRawParameterValue (TetradParams::tempoFollow)->load() >= 0.5f;

        // The mode light blinks at each 90 degrees crossed in phase mode and at each ratio change in divide / multiply.
        const double now = juce::Time::getMillisecondCounterHiRes();
        for (int ch = 0; ch < 4; ++ch)
        {
            const int m = proc.view[(size_t) ch].marker.load();
            if (drawnMarker[(size_t) ch] != -2 && m != drawnMarker[(size_t) ch] && m >= 0 && drawnMarker[(size_t) ch] >= 0 && mode == drawnMode)
                blinkUntil = now + 140.0;
            drawnMarker[(size_t) ch] = m;
        }
        const bool blink = now < blinkUntil;
        if (force || blink != drawnBlink || mode != drawnMode) { drawnBlink = blink; draw (*modeLight); }
        if (force || missing != drawnMissing) { drawnMissing = missing; draw (*tempoNote); }
        drawnMode = mode;

        for (int ch = 0; ch < 4; ++ch)
        {
            const auto c = (size_t) ch;
            const int light = TetradStyle::lightStep ((proc.view[c].sine.load() + 1.0) * 0.5);
            if (force || waves || light != drawnLight[c]) { drawnLight[c] = light; draw (*channelLights[c]); }

            juce::String under;
            const auto r = readout (ch, under);
            if (force || r != drawnReadout[c] || under != drawnUnder[c]) { drawnReadout[c] = r; drawnUnder[c] = under; draw (*readouts[c]); }
        }
        return;
    }

    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        const auto& v = proc.view[c];
        const bool on[3] = { vts.getRawParameterValue (TetradParams::sineOn[ch])->load() >= 0.5f,
                             vts.getRawParameterValue (TetradParams::asgnOn[ch])->load() >= 0.5f,
                             vts.getRawParameterValue (TetradParams::rectOn[ch])->load() >= 0.5f };
        const int level[3] = { TetradStyle::lightStep ((v.sine.load() + 1.0) * 0.5), TetradStyle::lightStep ((v.asgn.load() + 1.0) * 0.5), v.rect.load() ? 64 : 0 };
        for (int w = 0; w < 3; ++w)
        {
            const int code = on[w] ? level[w] : -1;
            if (force || code != drawnOut[c][(size_t) w]) { drawnOut[c][(size_t) w] = code; draw (*outs[c][(size_t) w]); }
        }
    }
    ++framesDrawn;
}

// ================================================================================================ the panel
namespace
{
    std::vector<Choices::Item> modeItems()
    {
        std::vector<Choices::Item> v;
        const char* names[4] = { "FREE", "PHASE", "DIVIDE", "MULTIPLY" };
        for (int k = 0; k < 4; ++k) v.push_back ({ { 24, 66 + 26 * k, 100, 26 }, names[k] });
        return v;
    }
    std::vector<Choices::Item> waveItems()
    {
        std::vector<Choices::Item> v;
        for (int k = 0; k < 6; ++k) v.push_back ({ { 24 + 34 * (k % 3), 286 + 32 * (k / 3), 32, 28 }, {}, k });
        return v;
    }
}

std::vector<TetradPanel::FrameInfo> TetradPanel::frames()
{
    std::vector<FrameInfo> f {
        { { 14.5f, 52.5f, 124.0f, 130.0f }, "MODE" },
        { { 14.5f, 192.5f, 124.0f, 70.0f }, "TEMPO" },
        { { 14.5f, 272.5f, 124.0f, 92.0f }, "ASGN WAVE" },
        { { 14.5f, 374.5f, 124.0f, 152.0f }, "MIDI OUT" } };
    for (int ch = 0; ch < 4; ++ch)
        f.push_back ({ { (float) kColX[ch] + 0.5f, kFrameTop, (float) kColW, kFrameBottom - kFrameTop }, "LFO " + TetradParams::channelLetter[ch] });
    f.push_back ({ { 576.5f, 52.5f, 329.0f, 474.0f }, "TETRAD EX" });
    return f;
}

TetradPanel::TetradPanel (TetradProcessor& p)
    : viewChoices ({ { { 746, 14, 76, 22 }, "LIGHTS" }, { { 822, 14, 76, 22 }, "WAVES" } }, Choices::Kind::Pill),
      proc (p), lights (p),
      modeChoices (modeItems(), Choices::Kind::List),
      waveChoices (waveItems(), Choices::Kind::Icon),
      tempoChoices ({ { { 25, 206, 50, 22 }, "HZ" }, { { 75, 206, 50, 22 }, "LOGIC" } }, Choices::Kind::Fill),
      rectOutChoices ({ { { 25, 464, 33, 22 }, "CC" }, { { 58, 464, 34, 22 }, "NOTE" }, { { 92, 464, 33, 22 }, "BOTH" } }, Choices::Kind::Fill, 9.5f, 0.3f)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    auto& vts = proc.getValueTreeState();

    addAndMakeVisible (background);                // the picture of everything that never moves
    lights.attach (*this, outSwitches);            // then the light patches, so the controls sit on top of them

    auto attachChoices = [&] (Choices& c, const char* id) { c.attach (*vts.getParameter (id)); addAndMakeVisible (c); };
    attachChoices (modeChoices, TetradParams::mode);
    attachChoices (waveChoices, TetradParams::asgnWave);
    attachChoices (tempoChoices, TetradParams::tempoFollow);
    attachChoices (rectOutChoices, TetradParams::rectOut);
    modeChoices.setTitle ("Mode");
    waveChoices.setTitle ("Asgn wave");
    tempoChoices.setTitle ("Tempo");
    rectOutChoices.setTitle ("Rect out");

    auto setUpKnob = [this] (juce::Slider& k, const char* name, double doubleClickValue)
    {
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * -0.75f, juce::MathConstants<float>::pi * 0.75f, true);
        k.setPopupDisplayEnabled (true, true, this);
        k.setDoubleClickReturnValue (true, doubleClickValue);
        k.setName (name);
        addAndMakeVisible (k);
    };
    // The menus show the same words as before, in capitals.
    auto upper = [] (juce::StringArray a) { for (auto& s : a) s = s.toUpperCase(); return a; };

    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        auto& s = sliders[c];
        s.setSliderStyle (juce::Slider::LinearVertical);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setName ("slider");
        addAndMakeVisible (s);
        sliderAtt[c] = std::make_unique<SliderAttachment> (vts, TetradParams::slider[ch], s);

        setUpKnob (depthKnobs[c], "depth", 0.0);
        depthAtt[c] = std::make_unique<SliderAttachment> (vts, TetradParams::modDepth[ch], depthKnobs[c]);

        auto& mf = modFromBoxes[c];
        mf.addItemList (upper (TetradParams::modFromNames (ch)), 1);
        addAndMakeVisible (mf);
        modFromAtt[c] = std::make_unique<ComboAttachment> (vts, TetradParams::modFrom[ch], mf);

        auto& rf = resetFromBoxes[c];
        rf.addItemList (upper (TetradParams::resetFromNames (ch)), 1);
        addAndMakeVisible (rf);
        resetFromAtt[c] = std::make_unique<ComboAttachment> (vts, TetradParams::resetFrom[ch], rf);

        const char* ids[3] = { TetradParams::sineOn[ch], TetradParams::asgnOn[ch], TetradParams::rectOn[ch] };
        for (int w = 0; w < 3; ++w)
        {
            auto& sw = outSwitches[c][(size_t) w];
            sw.setTooltip ("Click to switch this output on or off");
            sw.setTitle (TetradParams::channelLetter[ch] + " " + kOutNames[w] + " on");
            addAndMakeVisible (sw);
            outAtt[c][(size_t) w] = std::make_unique<ButtonAttachment> (vts, ids[w], sw);
            outLookAtt[c][(size_t) w] = std::make_unique<juce::ParameterAttachment> (*vts.getParameter (ids[w]),
                [this, ch, w] (float v) { background.setOutputOn (ch, w, v >= 0.5f); }, nullptr);
            outLookAtt[c][(size_t) w]->sendInitialUpdate();
        }

        // Tetrad Ex, channel ch.
        setUpKnob (sineLevelKnobs[c], "sine level", 1.0);
        sineLevelAtt[c] = std::make_unique<SliderAttachment> (vts, TetradParams::sineLevel[ch], sineLevelKnobs[c]);
        setUpKnob (asgnLevelKnobs[c], "asgn level", 1.0);
        asgnLevelAtt[c] = std::make_unique<SliderAttachment> (vts, TetradParams::asgnLevel[ch], asgnLevelKnobs[c]);
        setUpKnob (shapeKnobs[c], "shape", 0.0);
        shapeAtt[c] = std::make_unique<SliderAttachment> (vts, TetradParams::shapeAmount[ch], shapeKnobs[c]);

        auto& wb = exWaveBoxes[c];
        const char* shortWaves[7] = { "main", "triangle", "saw down", "saw up", "trapezoid", "step rnd", "smooth rnd" };
        for (int k = 0; k < TetradParams::exWaveNames.size(); ++k)
            wb.addItem ((juce::String ("wave: ") + shortWaves[k]).toUpperCase(), k + 1);
        addAndMakeVisible (wb);
        exWaveAtt[c] = std::make_unique<ComboAttachment> (vts, TetradParams::exWave[ch], wb);

        auto& sf = shapeFromBoxes[c];
        const auto names = TetradParams::modFromNames (ch);
        for (int k = 0; k < names.size(); ++k)
            sf.addItem (("from: " + (k < 2 ? names[k].toLowerCase() : names[k])).toUpperCase(), k + 1);
        addAndMakeVisible (sf);
        shapeFromAtt[c] = std::make_unique<ComboAttachment> (vts, TetradParams::shapeFrom[ch], sf);

        const int top = exRowTop (ch);
        shapeTargetChoices[c] = std::make_unique<Choices> (std::vector<Choices::Item> {
            { { 762, top + 70, 45, 22 }, "FOLD" }, { { 807, top + 70, 46, 22 }, "WAVE" }, { { 853, top + 70, 45, 22 }, "WIDTH" } },
            Choices::Kind::Fill, 10.0f, 1.0f);
        shapeTargetChoices[c]->setTitle (TetradParams::channelLetter[ch] + " shape target");
        attachChoices (*shapeTargetChoices[c], TetradParams::shapeTarget[ch]);
    }

    for (int n = 1; n <= 16; ++n) channelBox.addItem ("CHANNEL " + juce::String (n), n);
    addAndMakeVisible (channelBox);
    channelAtt = std::make_unique<ComboAttachment> (vts, TetradParams::outChannel, channelBox);

    exSwitch.setTitle ("Tetrad Ex on");
    exSwitch.setTooltip ("Switch Tetrad Ex on or off");
    addAndMakeVisible (exSwitch);
    exSwitchAtt = std::make_unique<ButtonAttachment> (vts, TetradParams::exOn, exSwitch);
    exLookAtt = std::make_unique<juce::ParameterAttachment> (*vts.getParameter (TetradParams::exOn), [this] (float v) { setExLook (v >= 0.5f); }, nullptr);
    exLookAtt->sendInitialUpdate();
    modeLookAtt = std::make_unique<juce::ParameterAttachment> (*vts.getParameter (TetradParams::mode), [this] (float v) { background.setMode (juce::roundToInt (v)); }, nullptr);
    modeLookAtt->sendInitialUpdate();

    // Lights | Waves: one or the other; the choice is kept in the saved state.
    viewChoices.onChoose = [this] (int k) { proc.getValueTreeState().state.setProperty (wavesViewProperty, k == 1, nullptr); };
    addAndMakeVisible (viewChoices);
    showView ((bool) vts.state.getProperty (wavesViewProperty, false));
    vts.state.addListener (this);

    setSize (kWidth, kHeight);
}

TetradPanel::~TetradPanel()
{
    proc.getValueTreeState().state.removeListener (this);
    setLookAndFeel (nullptr);
}

void TetradPanel::setExLook (bool on)
{
    // While Ex is off its controls stay usable (set them up first, then switch on) but are dimmed.
    background.setExOn (on);
    const float a = on ? 1.0f : dimAlpha;
    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        for (juce::Component* x : { (juce::Component*) &sineLevelKnobs[c], (juce::Component*) &asgnLevelKnobs[c], (juce::Component*) &shapeKnobs[c],
                                    (juce::Component*) &exWaveBoxes[c], (juce::Component*) &shapeFromBoxes[c], (juce::Component*) shapeTargetChoices[c].get() })
            x->setAlpha (a);
    }
}

void TetradPanel::showView (bool waves)
{
    lights.setWaves (waves);
    viewChoices.show (waves ? 1 : 0);
}

void TetradPanel::valueTreeRedirected (juce::ValueTree& tree)
{
    if (tree == proc.getValueTreeState().state)
        showView ((bool) tree.getProperty (wavesViewProperty, false));
}

void TetradPanel::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (property == wavesViewProperty && tree == proc.getValueTreeState().state)
        showView ((bool) tree.getProperty (wavesViewProperty, false));
}

std::vector<TetradPanel::ControlInfo> TetradPanel::controls()
{
    std::vector<ControlInfo> v {
        { &modeChoices, TetradParams::mode }, { &waveChoices, TetradParams::asgnWave },
        { &tempoChoices, TetradParams::tempoFollow }, { &rectOutChoices, TetradParams::rectOut },
        { &channelBox, TetradParams::outChannel } };
    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        v.push_back ({ &sliders[c], TetradParams::slider[ch] });
        v.push_back ({ &modFromBoxes[c], TetradParams::modFrom[ch] });
        v.push_back ({ &depthKnobs[c], TetradParams::modDepth[ch] });
        v.push_back ({ &resetFromBoxes[c], TetradParams::resetFrom[ch] });
        v.push_back ({ &outSwitches[c][0], TetradParams::sineOn[ch] });
        v.push_back ({ &outSwitches[c][1], TetradParams::asgnOn[ch] });
        v.push_back ({ &outSwitches[c][2], TetradParams::rectOn[ch] });
    }
    v.push_back ({ &exSwitch, TetradParams::exOn });
    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        v.push_back ({ &sineLevelKnobs[c], TetradParams::sineLevel[ch] });
        v.push_back ({ &asgnLevelKnobs[c], TetradParams::asgnLevel[ch] });
        v.push_back ({ &exWaveBoxes[c], TetradParams::exWave[ch] });
        v.push_back ({ &shapeKnobs[c], TetradParams::shapeAmount[ch] });
        v.push_back ({ &shapeFromBoxes[c], TetradParams::shapeFrom[ch] });
        v.push_back ({ shapeTargetChoices[c].get(), TetradParams::shapeTarget[ch] });
    }
    return v;
}

// ================================================================================================
void ExSwitch::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState();
    const auto b = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (on ? lampFill : skirt);
    g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
    g.setColour (on ? lamp : (over ? goldText : gold));
    g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 0.9f);
    const float d = b.getHeight() - 5.0f;
    const float x = on ? b.getRight() - 2.5f - d : b.getX() + 2.5f;
    if (on)
    {
        g.setColour (lamp.withAlpha (0.22f));
        g.fillEllipse (x - 3.0f, b.getY() - 0.5f, d + 6.0f, d + 6.0f);
    }
    g.setColour (on ? lamp : muted);
    g.fillEllipse (x, b.getY() + 2.5f, d, d);
}

void PanelBackground::setOutputOn (int ch, int which, bool on)
{
    auto& o = outOn[(size_t) ch][(size_t) which];
    if (o != on) { o = on; repaint (outLabelArea (ch, which)); }
}

void PanelBackground::setMode (int m)
{
    if (m == mode) return;
    const bool wasFree = mode == 0;
    mode = m;
    if (wasFree != (m == 0)) repaint (modeLaneArea());
}

void PanelBackground::paint (juce::Graphics& g)
{
    ++timesDrawn;
    g.fillAll (panel);

    // Header: the title between two ornament lines, PARTICLEDOTS, and the label of the view switch
    textIn (g, "TETRAD", titleFont(), 460.0f, titleBaseline, goldText, juce::Justification::centred);
    g.setColour (gold);
    g.fillRect (285.0f, 24.6f, ornamentLeftEnd - 285.0f, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, 635.0f - ornamentRightStart, 0.8f);
    g.fillEllipse (283.2f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse (633.2f, 23.2f, 3.6f, 3.6f);
    textIn (g, "PARTICLEDOTS", font (11.0f, 2.5f), 22.0f, 29.0f, muted, juce::Justification::centredLeft);
    textIn (g, "VIEW", font (11.0f, 1.5f), 738.0f, 29.0f, goldText, juce::Justification::centredRight);

    // Section frames, each with its title set into the top line
    for (const auto& f : TetradPanel::frames())
    {
        const auto& a = f.area;
        g.setColour (gold);
        g.drawRoundedRectangle (a.getX(), a.getY(), a.getWidth(), a.getHeight(), 10.0f, 0.9f);
        const float tw = widthOf (f.title, capsFont());
        const bool centred = f.title.startsWith ("LFO");
        const float tx = centred ? a.getX() + a.getWidth() * 0.5f - tw * 0.5f : a.getX() + 18.0f;
        g.setColour (panel);
        g.fillRect (tx - 6.0f, a.getY() - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, f.title, capsFont(), tx, a.getY() + 4.0f, goldText, juce::Justification::centredLeft);
    }

    // Left strip: row titles
    textIn (g, "CHANNEL", font (11.0f, 1.5f), 26.0f, 401.0f, goldText, juce::Justification::centredLeft);
    textIn (g, "RECT OUT", font (11.0f, 1.5f), 26.0f, 457.0f, goldText, juce::Justification::centredLeft);

    // The four channels: slider scale, row titles, depth knob arcs, the name and CC number under each output light
    const auto rowFont = font (10.0f, 1.5f);
    for (int ch = 0; ch < 4; ++ch)
    {
        const float x0 = (float) kColX[ch], cx = (float) colCentre (ch);
        g.setColour (gold.withAlpha (0.7f));
        for (int k = 0; k < 5; ++k)
        {
            const float y = 136.0f + 35.0f * (float) k;
            g.fillRect (cx - 20.0f, y - 0.4f, k % 2 == 0 ? 8.0f : 6.0f, 0.8f);
        }
        textIn (g, "MOD FROM", rowFont, x0 + 10.0f, 334.0f, goldText, juce::Justification::centredLeft);
        textIn (g, "DEPTH", rowFont, x0 + 10.0f, 396.0f, goldText, juce::Justification::centredLeft);
        textIn (g, "RESET FROM", rowFont, x0 + 10.0f, 430.0f, goldText, juce::Justification::centredLeft);
        drawArc (g, x0 + 70.0f, 392.0f, (float) kDepthKnobSize, 1.0f);

        for (int w = 0; w < 3; ++w)
        {
            const bool on = outOn[(size_t) ch][(size_t) w];
            const float ox = (float) outX (ch, w);
            textIn (g, on ? juce::String (kOutNames[w]).toUpperCase() : juce::String ("OFF"), font (9.5f, 0.4f), ox, 505.0f, on ? soft : faint, juce::Justification::centred);
            textIn (g, juce::String (outCc (ch, w)), font (9.5f, 0.3f), ox, 517.0f, on ? muted : faint, juce::Justification::centred);
        }
    }
    // Tetrad Ex: its labels, knob arcs and separators (the controls are real components on top). Dimmed while Ex is off.
    const float exA = exOn ? 1.0f : dimAlpha;
    textIn (g, exOn ? "ON" : "OFF", font (11.0f, 1.5f), 842.0f, 77.0f, exOn ? lampText : muted, juce::Justification::centredRight);
    for (int ch = 0; ch < 4; ++ch)
    {
        const float T = (float) exRowTop (ch);
        if (ch > 0)
        {
            g.setColour (gold.withAlpha (0.35f * (exOn ? 1.0f : 0.6f)));
            g.fillRect (590.0f, T - 4.3f, 302.0f, 0.6f);
        }
        textIn (g, TetradParams::channelLetter[ch], font (14.0f), 596.0f, T + 38.0f, exOn ? goldText : muted.withAlpha (exA), juce::Justification::centredLeft);
        const char* names[3] = { "SINE", "ASGN", "SHAPE" };
        for (int k = 0; k < 3; ++k)
        {
            drawArc (g, (float) kExKnobX[k], T + 34.0f, (float) kExKnobSize, exA);
            textIn (g, names[k], font (10.0f, 1.0f), (float) kExKnobX[k], T + 70.0f, exOn ? text : faint, juce::Justification::centred);
        }
    }
    textIn (g, utf8 ("shape: fold the sine \xc2\xb7 switch the asgn wave \xc2\xb7 rect width"), font (10.5f), 741.0f, 516.0f, exOn ? muted : faint, juce::Justification::centred);

    // Flow line 1: every channel's outputs (and Tetrad Ex, which shapes them) run to MIDI OUT.
    {
        const float lane = 540.0f, bottom = kFrameBottom;
        const float xs3 = (float) colCentre (3), exx = 740.0f, midx = 76.5f;
        stroke (g, run ({ { exx, bottom }, { exx, lane }, { xs3, lane } }), exOn ? 1.0f : 0.28f);
        stroke (g, run ({ { xs3, lane }, { midx, lane }, { midx, bottom } }));
        for (int ch = 0; ch < 4; ++ch)
        {
            const float x = (float) colCentre (ch);
            stroke (g, run ({ { x, bottom }, { x, lane } }));
            node (g, x, bottom);
            dot (g, x, lane);
        }
        node (g, exx, bottom);
        node (g, midx, bottom);
    }

    // Flow line 2: MODE leads A, which B, C and D follow in phase, divide and multiply mode (faint in free mode).
    {
        const float a = mode != 0 ? 1.0f : 0.28f, top = 43.5f;
        const float first = (float) kColX[0] + 84.0f, last = (float) kColX[3] + 84.0f;
        stroke (g, run ({ { 100.0f, 52.5f }, { 100.0f, top }, { first, top } }), a);
        stroke (g, run ({ { first, top }, { last, top } }), a);
        node (g, 100.0f, 52.5f);
        for (int ch = 0; ch < 4; ++ch)
        {
            const float x = (float) kColX[ch] + 84.0f;
            stroke (g, run ({ { x, top }, { x, 52.5f } }), a);
            node (g, x, 52.5f);
            dot (g, x, top, a);
        }
    }

    // Footer
    textIn (g, utf8 ("PARTICLEDOTS \xc2\xb7 NOT AFFILIATED WITH ANY MODULE MAKER"), font (10.0f, 1.5f), 22.0f, 586.0f, faint, juce::Justification::centredLeft);
    textIn (g, "V" + juce::String (JucePlugin_VersionString), font (10.0f, 1.5f), 898.0f, 586.0f, muted, juce::Justification::centredRight);
}

void TetradPanel::resized()
{
    background.setBounds (getLocalBounds());
    for (int ch = 0; ch < 4; ++ch)
    {
        const auto c = (size_t) ch;
        const int x = kColX[ch], cx = colCentre (ch);
        sliders[c].setBounds (cx - 20, 130, 40, 142);
        modFromBoxes[c].setBounds (x + 6, 340, 88, 22);
        depthKnobs[c].setBounds (x + 70 - kDepthKnobSize / 2, 392 - kDepthKnobSize / 2, kDepthKnobSize, kDepthKnobSize);
        resetFromBoxes[c].setBounds (x + 6, 436, 88, 22);
        for (int w = 0; w < 3; ++w)
            outSwitches[c][(size_t) w].setBounds (outX (ch, w) - 14, kOutY - 14, 28, 28);

        const int top = exRowTop (ch);
        const int h = kExKnobSize / 2;
        sineLevelKnobs[c].setBounds (kExKnobX[0] - h, top + 34 - h, kExKnobSize, kExKnobSize);
        asgnLevelKnobs[c].setBounds (kExKnobX[1] - h, top + 34 - h, kExKnobSize, kExKnobSize);
        shapeKnobs[c].setBounds (kExKnobX[2] - h, top + 34 - h, kExKnobSize, kExKnobSize);
        exWaveBoxes[c].setBounds (762, top + 14, 136, 22);
        shapeFromBoxes[c].setBounds (762, top + 42, 136, 22);
    }
    channelBox.setBounds (25, 408, 100, 22);
    exSwitch.setBounds (850, 66, 40, 20);
}

// ================================================================================================
TetradEditor::TetradEditor (TetradProcessor& p)
    : AudioProcessorEditor (&p), panel (p), proc (p)
{
    addAndMakeVisible (panel);

    constrainer.setFixedAspectRatio ((double) kWidth / (double) kHeight);
    constrainer.setSizeLimits (kMinWidth, heightForWidth (kMinWidth), kMaxWidth, heightForWidth (kMaxWidth));
    setConstrainer (&constrainer);
    setResizable (true, true);                       // with the drag corner

    const int saved = (int) proc.getValueTreeState().state.getProperty (widthProperty, kWidth);
    const int width = juce::jlimit (kMinWidth, kMaxWidth, saved);
    setSize (width, heightForWidth (width));
}

TetradEditor::~TetradEditor() = default;

void TetradEditor::paint (juce::Graphics& g)
{
    g.fillAll (TetradStyle::panel);
}

void TetradEditor::resized()
{
    const double scale = juce::jmin ((double) getWidth() / kWidth, (double) getHeight() / kHeight);
    panel.setTransform (juce::AffineTransform::scale ((float) scale));
    panel.setBounds (0, 0, kWidth, kHeight);

    // Keep the chosen size with the project.
    auto& state = proc.getValueTreeState().state;
    if ((int) state.getProperty (widthProperty, -1) != getWidth())
        state.setProperty (widthProperty, getWidth(), nullptr);
}
