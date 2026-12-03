// The Tetrad window in the "gold sections" look (0.3.0; the look of the Anamnesis plugin, 0.3.1): a black panel, gold
// hairline frames that group the controls into sections (MODE, TEMPO, ASGN WAVE, MIDI OUT, four LFO channels, TETRAD EX),
// cream knob caps inside gold range arcs, blue lamps as the only colour (they mean "lit" or "chosen"), spaced capitals,
// and the title in Marcellus between two ornament lines. Gold flow lines show two true things: the outputs of every
// channel (and Tetrad Ex) running to MIDI OUT, and MODE leading A, which B, C and D follow (bright in phase, divide and
// multiply mode, faint in free mode).
//
// Only the look changed from 0.2.1: the control list, the names, ranges, order and the plugin codes are as before.
// The panel is drawn at its design size (920 x 600) and the editor scales it (80% to 200%), as on Ogdoad and Strange
// Drift. The window is resizable, proportions locked, and its width is saved with the project.
//
// Drawing (as in 0.2.1, now on black):
//   - everything that never moves (frames, titles, labels, knob arcs, flow lines, the names and CC numbers under the
//     output lights) is drawn once into a stored picture (PanelBackground) and copied from there;
//   - each light is a flat set of finished pictures, one per brightness step, so drawing a light is one plain copy;
//   - each light and read-out is its own small opaque patch; 30 times a second only the patches whose picture changed
//     are drawn again.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>
#include "PluginProcessor.h"

namespace TetradStyle
{
    // Colours: the Anamnesis palette.
    inline const juce::Colour panel     { 0xff0b0b0c };
    inline const juce::Colour gold      { 0xffb08d57 };   // frames, lines, outlines
    inline const juce::Colour goldText  { 0xffd4b27a };   // the title, section titles and row titles
    inline const juce::Colour text      { 0xffe8e1d0 };   // labels, chosen settings
    inline const juce::Colour soft      { 0xffb5ac98 };
    inline const juce::Colour muted     { 0xffa39886 };   // values, choices not chosen
    inline const juce::Colour faint     { 0xff5e574b };
    inline const juce::Colour lamp      { 0xff4c9bff };   // lit lamps and lights: the only colour
    inline const juce::Colour lampText  { 0xff7db6ff };
    inline const juce::Colour lampFill  { 0xff1b3a66 };   // a chosen segment
    inline const juce::Colour skirt     { 0xff121212 };   // knob skirts, light cores
    inline const juce::Colour skirtLine { 0xff2e2a22 };
    inline const juce::Colour cap       { 0xffe9e2d2 };   // knob caps, slider caps
    inline const juce::Colour capLine   { 0xffbfb6a2 };
    inline const juce::Colour pointer   { 0xff161514 };
    inline const juce::Colour menu      { 0xff16161a };   // pop-up menus
    inline constexpr float dimAlpha = 0.45f;               // Tetrad Ex while it is off

    // Space Grotesk and Marcellus are built in, so every Mac and the check measure the same. size = the draft's font size,
    // spacing = extra letter spacing in units.
    juce::Font font (float size, float spacing = 0.0f);
    juce::Font titleFont();

    // Text with y as its baseline (like the draft's SVG text).
    void textIn (juce::Graphics&, const juce::String&, const juce::Font&, float x, float y, juce::Colour, juce::Justification);
    float widthOf (const juce::String&, const juce::Font&);
    inline float textWidth (const juce::String& s, float size, float spacing = 0.0f) { return widthOf (s, font (size, spacing)); }

    // The title "TETRAD" is centred at x = 460 and must stay between these x positions at every size (inside the two
    // ornament lines; checked in the drawn pixels by the picture check).
    inline constexpr float titleLeft = 375.0f, titleRight = 545.0f, titleSize = 24.0f, titleBaseline = 33.0f;
    inline constexpr float ornamentLeftEnd = 365.0f, ornamentRightStart = 555.0f;

    // How strongly a light shines for a level from 0 to 1: a faint glow at 0, clearly lit already at 30%, full at 1
    // (Ogdoad 0.2.1's curve).
    inline float lightAlpha (double level)
    {
        return 0.10f + 0.90f * (float) std::pow (juce::jlimit (0.0, 1.0, level), 0.6);
    }

    // The four channel frames (left edge of each, design coordinates; each 100 wide) and their centres.
    inline constexpr int kColX[4] = { 148, 254, 360, 466 };
    inline constexpr int kColW = 100;
    inline constexpr float kFrameTop = 52.5f, kFrameBottom = 526.5f;
    inline int colCentre (int ch) { return kColX[ch] + kColW / 2; }
    inline int outX (int ch, int which) { return colCentre (ch) + 32 * (which - 1); }   // which: 0 sine, 1 asgn, 2 rect
    inline constexpr int kLightY = 98, kOutY = 482;
    inline int exRowTop (int ch) { return 96 + 100 * ch; }                              // Tetrad Ex: channel rows
    inline constexpr int kExKnobX[3] = { 640, 684, 728 };                              // sine level, asgn level, shape
    inline constexpr int kExKnobSize = 38, kDepthKnobSize = 36;

    // A light's brightness in 64 steps: what is drawn, and what decides whether it is drawn again.
    inline int lightStep (double level01) { return juce::roundToInt (juce::jlimit (0.0, 1.0, level01) * 64.0); }
}

class TetradLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TetradLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 6; }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return TetradStyle::font (9.5f, 0.5f); }
    juce::Font getPopupMenuFont() override { return TetradStyle::font (12.0f, 0.5f); }
    juce::Font getLabelFont (juce::Label&) override { return TetradStyle::font (11.0f, 1.0f); }
    juce::Font getSliderPopupFont (juce::Slider&) override { return TetradStyle::font (12.0f); }
    static constexpr float comboChevronRoom = 14.0f;     // at the right of a menu box
};

// A row (or grid) of buttons that picks one value: the mode, the asgn wave, Hz | Logic, rect out, Lights | Waves, the
// shape target. Attached to a parameter, or (for the view) to a callback. Drawn in one of four ways:
//   Pill: a gold pill with dividers; the chosen label has a blue lamp beside it.
//   Fill: a gold pill with dividers (narrow cells); the chosen segment is filled blue.
//   List: labels stacked with a lamp each.
//   Icon: separate round-cornered buttons holding a wave picture; the chosen one is filled blue.
class Choices : public juce::Component
{
public:
    enum class Kind { Pill, Fill, List, Icon };
    struct Item { juce::Rectangle<int> area; juce::String label; int icon = -1; };   // icon: an asgn wave (0-5) instead of text
    Choices (std::vector<Item> items, Kind kind, float fontSize = 11.0f, float spacing = 1.2f);
    void attach (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void choose (int index);                       // as a click would
    void show (int index) { if (index != selected) { selected = index; repaint(); } }
    int getSelected() const { return selected; }
    std::function<void (int)> onChoose;
    int numItems() const { return (int) items.size(); }
    const std::vector<Item>& getItems() const { return items; }
    Kind getKind() const { return kind; }
    float getFontSize() const { return fontSize; }
    float getSpacing() const { return spacing; }

private:
    std::vector<Item> items;
    Kind kind;
    float fontSize, spacing;
    int selected = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::RangedAudioParameter* param = nullptr;
};

// Everything on the panel that never moves, drawn once into a picture (setBufferedToImage) and copied from there.
// Drawn again (all or part) only when Tetrad Ex is switched on or off (its labels and the flow line from it dim), the
// mode changes (the MODE lane), an output is switched on or off (its name), or the window size changes.
class PanelBackground : public juce::Component
{
public:
    PanelBackground() { setOpaque (true); setInterceptsMouseClicks (false, false); setBufferedToImage (true); }
    void paint (juce::Graphics&) override;
    void setExOn (bool on) { if (on != exOn) { exOn = on; repaint(); } }
    void setMode (int m);                                    // the lane from MODE through A to B, C, D is bright unless free
    void setOutputOn (int ch, int which, bool on);           // the name under an output light reads "off" while it is off
    static juce::Rectangle<int> outLabelArea (int ch, int which) { return { TetradStyle::outX (ch, which) - 16, 494, 32, 26 }; }
    static juce::Rectangle<int> modeLaneArea() { return { 94, 38, 466, 20 }; }
    int timesDrawn = 0;                      // for the offline checks
private:
    bool exOn = false;
    int mode = 0;
    std::array<std::array<bool, 3>, 4> outOn {{ { true, true, true }, { true, true, true }, { true, true, true }, { true, true, true } }};
};

// Tetrad Ex's on switch, a small pill: knob on the left when off, on the right and blue when on.
class ExSwitch : public juce::Button
{
public:
    ExSwitch() : juce::Button ("Ex on") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// One light (or read-out) on the panel: a small patch that paints its own background and what it shows. No clicks.
class LightSpot : public juce::Component
{
public:
    explicit LightSpot (std::function<void (juce::Graphics&)> p) : painter (std::move (p)) { setInterceptsMouseClicks (false, false); setOpaque (true); }
    void paint (juce::Graphics& g) override { painter (g); }
private:
    std::function<void (juce::Graphics&)> painter;
};

// A clickable output light: switches its output on and off, and paints its own light (a patch, as LightSpot).
class OutputSwitch : public juce::Button
{
public:
    OutputSwitch() : juce::Button ("output") { setClickingTogglesState (true); setOpaque (true); }
    void paintButton (juce::Graphics& g, bool, bool) override { if (painter) painter (g); }
    std::function<void (juce::Graphics&)> painter;
};

// Everything that moves: the channel lights, the output lights, the read-outs, the mode light, the Waves view. Not a
// component itself: it owns the light patches (added to the panel by attach), keeps what each one shows, and 30 times
// a second asks only the patches that changed to draw again.
// How the window draws. The plugin uses the defaults; the real-window cost check (windowcost.cpp) tries others to
// compare them on the build Mac.
struct LightsDrawSettings
{
    double framesPerSecond = 30.0;           // 0: the lights stand still (cost check only)
};

class LightsLayer : private juce::Timer
{
public:
    static inline LightsDrawSettings drawSettings;

    explicit LightsLayer (TetradProcessor& p);
    ~LightsLayer() override { stopTimer(); }
    void attach (juce::Component& parent, std::array<std::array<OutputSwitch, 3>, 4>& outputs);
    void update();                           // one frame (the timer calls it 30 times a second)
    void updateRow (int row, bool force);    // 0: the big lights, read-outs, mode light, "no tempo"; 1: the output lights
    void setWaves (bool shouldShowWaves);
    bool isWaves() const { return waves; }

    // The big light's patch stops just above the slider (y 130). The Waves view uses the full width (lightArea); the
    // Lights view only the width of the glow (lightSpotArea), centred on the light.
    static juce::Rectangle<int> lightArea (int ch)   { return { TetradStyle::kColX[ch] + 2, 72, TetradStyle::kColW - 4, 52 }; }
    static juce::Rectangle<int> lightSpotArea (int ch) { return { TetradStyle::colCentre (ch) - 27, 72, 54, 52 }; }
    static juce::Rectangle<int> readoutArea (int ch) { return { TetradStyle::kColX[ch] + 2, 282, TetradStyle::kColW - 4, 32 }; }
    static juce::Rectangle<int> outArea (int ch, int which) { return { TetradStyle::outX (ch, which) - 14, TetradStyle::kOutY - 14, 28, 28 }; }
    static juce::Rectangle<int> modeLightArea()      { return { 111, 45, 14, 15 }; }       // a lamp on MODE's title line
    static juce::Rectangle<int> tempoNoteArea()      { return { 24, 236, 102, 16 }; }

    int framesDrawn = 0;
    double areaDrawn = 0.0;                  // for the offline checks: total area drawn again, in panel pixels
    juce::RectangleList<int> lastFrameAreas; // for the offline checks: what the last frame asked to redraw

private:
    // A kind of light as a flat set of finished pictures: one picture of the whole light for each of its 65 brightness
    // steps (0 to 64, the black panel already in it), and for the output lights one more, the dashed ring of a switched
    // off output. A picture is made the first time its step is needed, at the window's real pixel size, and all are
    // dropped if that size changes. Drawing a light is then a single copy.
    struct Film
    {
        float core = 6.0f; float ring = 8.0f; float halos[3] {}; float alphas[3] {};
        float scale = 0.0f;
        juce::Image glow, base, lit;                 // the parts a picture is put together from
        std::array<juce::Image, 66> frames;
    };
    static constexpr int kOffFrame = 65;
    enum { bigLight = 0, outLight, numFilms };
    std::array<Film, numFilms> films;
    void drawFilm (juce::Graphics& g, int kind, float cx, float cy, int frame);
    static juce::Image makeFrame (Film& film, int frame, float scale, float reach);

    void timerCallback() override;
    juce::String readout (int ch, juce::String& under) const;
    void paintChannelLight (juce::Graphics&, int ch);
    void paintOutput (juce::Graphics&, int ch, int which);

    TetradProcessor& proc;
    bool waves = false;
    TetradProcessor::Traces traces {};
    std::array<std::unique_ptr<LightSpot>, 4> channelLights, readouts;
    std::unique_ptr<LightSpot> modeLight, tempoNote;
    std::array<std::array<OutputSwitch*, 3>, 4> outs {};

    // What each patch shows (what it was last asked to draw).
    std::array<int, 4> drawnLight {};
    std::array<std::array<int, 3>, 4> drawnOut {};      // light step 0-64, or -1 for switched off
    std::array<juce::String, 4> drawnReadout, drawnUnder;
    std::array<int, 4> drawnMarker { -2, -2, -2, -2 };
    bool drawnBlink = false, drawnMissing = false, firstFrame = true;
    double blinkUntil = 0.0;
    int drawnMode = -1;
};

// The whole panel at its design size (920 x 600). The editor below scales it to the window.
class TetradPanel : public juce::Component, private juce::ValueTree::Listener
{
public:
    explicit TetradPanel (TetradProcessor&);
    ~TetradPanel() override;

    void resized() override;

    // For the offline checks: every control and the parameter it moves.
    struct ControlInfo { juce::Component* control; juce::String paramId; };
    std::vector<ControlInfo> controls();

    // Lights | Waves: what the channel lights show. Saved with the project (not an audio parameter).
    Choices viewChoices;
    bool isWavesView() const { return lights.isWaves(); }
    const LightsLayer& lightsLayer() const { return lights; }
    LightsLayer& lightsLayer() { return lights; }
    const PanelBackground& panelBackground() const { return background; }
    PanelBackground& panelBackground() { return background; }
    bool exControlsDimmed() const { return sineLevelKnobs[0].getAlpha() < 1.0f; }
    const Choices& modeChoicesRef() const { return modeChoices; }
    static inline const juce::Identifier wavesViewProperty { "wavesView" };

    // The fixed frames of the panel (design coordinates, with their titles), for the text-fit check.
    struct FrameInfo { juce::Rectangle<float> area; juce::String title; };
    static std::vector<FrameInfo> frames();

    static constexpr int kWidth = 920, kHeight = 600;      // the design size; everything is laid out at this size

private:
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void valueTreeRedirected (juce::ValueTree&) override;
    void showView (bool waves);
    void setExLook (bool on);

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    TetradProcessor& proc;
    TetradLookAndFeel lnf;
    PanelBackground background;
    LightsLayer lights;

    Choices modeChoices, waveChoices, tempoChoices, rectOutChoices;
    std::array<juce::Slider, 4> sliders, depthKnobs;
    std::array<juce::ComboBox, 4> modFromBoxes, resetFromBoxes;
    std::array<std::array<OutputSwitch, 3>, 4> outSwitches;
    juce::ComboBox channelBox;

    std::array<std::unique_ptr<SliderAttachment>, 4> sliderAtt, depthAtt;
    std::array<std::unique_ptr<ComboAttachment>, 4> modFromAtt, resetFromAtt;
    std::array<std::array<std::unique_ptr<ButtonAttachment>, 3>, 4> outAtt;
    std::unique_ptr<ComboAttachment> channelAtt;

    // Tetrad Ex
    ExSwitch exSwitch;
    std::array<juce::Slider, 4> sineLevelKnobs, asgnLevelKnobs, shapeKnobs;
    std::array<juce::ComboBox, 4> exWaveBoxes, shapeFromBoxes;
    std::array<std::unique_ptr<Choices>, 4> shapeTargetChoices;
    std::unique_ptr<ButtonAttachment> exSwitchAtt;
    std::array<std::unique_ptr<SliderAttachment>, 4> sineLevelAtt, asgnLevelAtt, shapeAtt;
    std::array<std::unique_ptr<ComboAttachment>, 4> exWaveAtt, shapeFromAtt;
    std::unique_ptr<juce::ParameterAttachment> exLookAtt, modeLookAtt;
    std::array<std::array<std::unique_ptr<juce::ParameterAttachment>, 3>, 4> outLookAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TetradPanel)
};

// The plugin window: resizable between 80% and 200% of the design size, proportions locked. The panel is drawn at its
// design size and scaled to fit, so every control, light and letter grows together. The width is saved with the project.
class TetradEditor : public juce::AudioProcessorEditor
{
public:
    explicit TetradEditor (TetradProcessor&);
    ~TetradEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    std::vector<TetradPanel::ControlInfo> controls() { return panel.controls(); }
    bool isWavesView() const { return panel.isWavesView(); }

    static constexpr int kWidth = TetradPanel::kWidth, kHeight = TetradPanel::kHeight;
    static constexpr int kMinWidth = 736, kMaxWidth = 1840;     // 80% and 200%
    static inline const juce::Identifier widthProperty { "editorWidth" };
    static int heightForWidth (int width) { return juce::roundToInt ((double) width * kHeight / kWidth); }

    TetradPanel panel;

private:
    TetradProcessor& proc;
    juce::ComponentBoundsConstrainer constrainer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TetradEditor)
};
