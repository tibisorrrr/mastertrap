#include "PluginEditor.h"

namespace
{
using juce::Colour;
using juce::Graphics;
using juce::Rectangle;

const Colour kBg (0xff17191e);
const Colour kPanel (0xff23262d);
const Colour kPanelEdge (0xff343843);
const Colour kAccent (0xffff8a2a);
const Colour kRed (0xffff5a4a);
const Colour kAccent2 (0xff39d0c0);
const Colour kText (0xffe8eaf0);
const Colour kDim (0xff8b91a0);

constexpr float kRefW = 1100.f, kRefH = 720.f;
constexpr float kPi = juce::MathConstants<float>::pi;
} // namespace

// ===========================================================================
// Look and feel
// ===========================================================================
TrapLnF::TrapLnF()
{
    setColour (juce::Slider::textBoxTextColourId, kText);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, kText);
    setColour (juce::ComboBox::backgroundColourId, Colour (0xff2c303a));
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::ComboBox::outlineColourId, kPanelEdge);
    setColour (juce::ComboBox::arrowColourId, kAccent);
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff22252c));
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

juce::Font TrapLnF::getComboBoxFont (juce::ComboBox& b)
{
    return juce::Font (juce::FontOptions (juce::jmin (16.f, (float) b.getHeight() * 0.5f), juce::Font::bold));
}

juce::Font TrapLnF::getLabelFont (juce::Label& l)
{
    return juce::Font (juce::FontOptions (l.getFont().getHeight(), juce::Font::bold));
}

void TrapLnF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();

    // body
    g.setColour (Colour (0xff0e0f12));
    g.fillEllipse (Rectangle<float> (r * 2.f, r * 2.f).withCentre (c).translated (0.f, 2.f));
    g.setGradientFill (juce::ColourGradient (Colour (0xff3a3e49), c.x, c.y - r, Colour (0xff22252c), c.x, c.y + r, false));
    g.fillEllipse (Rectangle<float> (r * 2.f, r * 2.f).withCentre (c));

    // value arc
    const float ar = r * 0.86f;
    const float ang = a0 + (a1 - a0) * pos;
    juce::Path track, val;
    track.addCentredArc (c.x, c.y, ar, ar, 0.f, a0, a1, true);
    g.setColour (Colour (0xff12141a));
    g.strokePath (track, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // arcs start at the middle for bipolar parameters
    const auto range = s.getRange();
    const bool bipolar = range.getStart() < 0.0 && range.getEnd() > 0.0 && std::abs (range.getStart() + range.getEnd()) < 1e-6 + 0.01 * range.getLength();
    const float from = bipolar ? a0 + (a1 - a0) * 0.5f : a0;
    val.addCentredArc (c.x, c.y, ar, ar, 0.f, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (s.isEnabled() ? kAccent : kDim);
    g.strokePath (val, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pointer
    g.setColour (kText);
    const juce::Point<float> p1 (c.x + r * 0.30f * std::sin (ang), c.y - r * 0.30f * std::cos (ang));
    const juce::Point<float> p2 (c.x + r * 0.68f * std::sin (ang), c.y - r * 0.68f * std::cos (ang));
    g.drawLine (juce::Line<float> (p1, p2), r * 0.09f);
}

void TrapLnF::drawToggleButton (Graphics& g, juce::ToggleButton& b, bool hl, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.f);
    const bool on = b.getToggleState();
    g.setColour (on ? kAccent : Colour (0xff2c303a));
    g.fillRoundedRectangle (r, r.getHeight() * 0.3f);
    g.setColour (hl ? kAccent.brighter (0.3f) : kPanelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.3f, 1.5f);
    g.setColour (on ? juce::Colours::black : kText);
    g.setFont (juce::Font (juce::FontOptions (r.getHeight() * 0.42f, juce::Font::bold)));
    g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
}

void TrapLnF::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (r, 6.f, 1.5f);
    juce::Path arrow;
    const float ax = r.getRight() - 16.f, ay = r.getCentreY();
    arrow.addTriangle (ax - 5.f, ay - 3.f, ax + 5.f, ay - 3.f, ax, ay + 4.f);
    g.setColour (kAccent);
    g.fillPath (arrow);
}

// ===========================================================================
// KnobComp / ChoiceComp
// ===========================================================================
KnobComp::KnobComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& t)
{
    title.setText (t, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (title);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setRotaryParameters (1.2f * kPi, 2.8f * kPi, true);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);

    // show the unit next to the value
    if (auto* p = apvts.getParameter (id))
    {
        slider.textFromValueFunction = [p] (double v)
        {
            const auto label = p->getLabel();
            return p->getText (p->convertTo0to1 ((float) v), 0) + (label.isNotEmpty() ? " " + label : juce::String());
        };
        slider.updateText();
    }
}

void KnobComp::resized()
{
    auto r = getLocalBounds();
    const int th = juce::jmax (12, (int) ((float) r.getHeight() * 0.11f));
    title.setFont (juce::Font (juce::FontOptions ((float) th * 0.9f, juce::Font::bold)));
    title.setBounds (r.removeFromTop (th));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (40, r.getWidth()), th + 2);
    slider.setBounds (r);
}

ChoiceComp::ChoiceComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& t)
{
    title.setText (t, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centredLeft);
    title.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (title);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
        box.addItemList (p->choices, 1);
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, id, box);
}

void ChoiceComp::resized()
{
    auto r = getLocalBounds();
    const int th = juce::jmax (12, (int) ((float) r.getHeight() * 0.34f));
    title.setFont (juce::Font (juce::FontOptions ((float) th * 0.78f, juce::Font::bold)));
    title.setBounds (r.removeFromTop (th));
    box.setBounds (r);
}

// ===========================================================================
// MeterPanel
// ===========================================================================
void MeterPanel::tick()
{
    auto toDb = [] (float lin) { return lin > 1e-5f ? 20.f * std::log10 (lin) : -100.f; };
    const float i = toDb (eng.inPeak.exchange (0.f)), o = toDb (eng.outPeak.exchange (0.f));
    inDb = i > inDb ? i : inDb - 2.f;
    outDb = o > outDb ? o : outDb - 2.f;
    inHold = juce::jmax (i, inHold - 0.25f);
    outHold = juce::jmax (o, outHold - 0.25f);
    const float g[5] = { eng.grGlue.exchange (0.f), eng.grLimit.exchange (0.f), eng.grBand[0].exchange (0.f), eng.grBand[1].exchange (0.f), eng.grBand[2].exchange (0.f) };
    for (int k = 0; k < 5; ++k)
        gr[k] = g[k] > gr[k] ? g[k] : gr[k] * 0.9f;
    repaint();
}

void MeterPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float rows = 7.f, rowH = r.getHeight() / rows;
    auto row = [&] (const char* name, float norm, float hold, Colour c, const juce::String& txt)
    {
        auto rr = r.removeFromTop (rowH).reduced (0.f, rowH * 0.14f);
        auto label = rr.removeFromLeft (rr.getWidth() * 0.2f);
        g.setColour (kDim);
        g.setFont (juce::Font (juce::FontOptions (rr.getHeight() * 0.62f, juce::Font::bold)));
        g.drawText (name, label, juce::Justification::centredLeft, false);
        auto val = rr.removeFromRight (rr.getWidth() * 0.22f);
        g.setColour (kText);
        g.drawText (txt, val, juce::Justification::centredRight, false);
        g.setColour (Colour (0xff101216));
        g.fillRoundedRectangle (rr, rr.getHeight() * 0.3f);
        auto fill = rr.reduced (2.f);
        fill.setWidth (fill.getWidth() * juce::jlimit (0.f, 1.f, norm));
        g.setColour (c);
        g.fillRoundedRectangle (fill, fill.getHeight() * 0.3f);
        if (hold >= 0.f)
        {
            g.setColour (kText);
            g.fillRect (rr.getX() + 2.f + (rr.getWidth() - 4.f) * juce::jlimit (0.f, 1.f, hold), rr.getY() + 1.f, 2.f, rr.getHeight() - 2.f);
        }
    };
    auto norm = [] (float db) { return (db + 48.f) / 48.f; };
    auto dbTxt = [] (float db) { return db > -90.f ? juce::String (db, 1) : juce::String ("-inf"); };

    row ("IN", norm (inDb), norm (inHold), inDb > -0.5f ? kRed : kAccent2, dbTxt (inHold));
    row ("OUT", norm (outDb), norm (outHold), outDb > -0.5f ? kRed : kAccent2, dbTxt (outHold));
    row ("GLUE", gr[0] / 12.f, -1.f, kAccent, "-" + juce::String (gr[0], 1));
    row ("LIMIT", gr[1] / 15.f, -1.f, kAccent, "-" + juce::String (gr[1], 1));
    row ("LOW", gr[2] / 12.f, -1.f, kAccent.darker (0.2f), "-" + juce::String (gr[2], 1));
    row ("MID", gr[3] / 12.f, -1.f, kAccent.darker (0.2f), "-" + juce::String (gr[3], 1));
    row ("HIGH", gr[4] / 12.f, -1.f, kAccent.darker (0.2f), "-" + juce::String (gr[4], 1));
}

// ===========================================================================
// Editor
// ===========================================================================
KnobComp* TrapMasterEditor::knob (const char* id, const char* title)
{
    knobs.push_back (std::make_unique<KnobComp> (proc.apvts, id, title));
    addAndMakeVisible (*knobs.back());
    return knobs.back().get();
}

ChoiceComp* TrapMasterEditor::choice (const char* id, const char* title)
{
    choices.push_back (std::make_unique<ChoiceComp> (proc.apvts, id, title));
    addAndMakeVisible (*choices.back());
    return choices.back().get();
}

TrapMasterEditor::TrapMasterEditor (TrapMasterProcessor& p) : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (meters);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (bypassBtn);
    addAndMakeVisible (autoRelBtn);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "bypass", bypassBtn);
    autoRelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "glueauto", autoRelBtn);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };

    // creation order = layout order (see resized)
    knob ("level", "LEVEL"); knob ("glue", "GLUE"); knob ("punch", "PUNCH"); knob ("clip", "CLIP"); knob ("loud", "LOUD");
    // leveler & punch
    knob ("lvlrange", "RANGE"); knob ("lvltarget", "TARGET"); knob ("sustain", "SUSTAIN");
    // low
    knob ("xover1", "CROSSOVER"); knob ("lowthr", "THRESH"); knob ("lowratio", "RATIO"); knob ("lowgain", "GAIN");
    // mid
    knob ("midthr", "THRESH"); knob ("midratio", "RATIO"); knob ("midgain", "GAIN");
    // high
    knob ("xover2", "CROSSOVER"); knob ("highthr", "THRESH"); knob ("highratio", "RATIO"); knob ("highgain", "GAIN");
    // glue
    knob ("glueratio", "RATIO"); knob ("glueattack", "ATTACK"); knob ("gluerel", "RELEASE"); knob ("gluesc", "SC HP"); knob ("gluemix", "MIX");
    // clipper
    knob ("clipthr", "THRESH"); knob ("clipsoft", "SOFTNESS"); knob ("clipbass", "BASS SAFE");
    // output
    knob ("input", "INPUT"); knob ("width", "WIDTH"); knob ("bassmono", "MONO BASS"); knob ("ceiling", "CEILING"); knob ("limrel", "LIM REL"); knob ("output", "OUTPUT");
    choice ("clipcurve", "CURVE"); choice ("os", "OVERSAMPLING");

    groups = { { "MASTER CONTROLS", { 20.f, 78.f, 760.f, 210.f } },
               { "METERS", { 790.f, 78.f, 290.f, 210.f } },
               { "LEVELER + PUNCH", { 20.f, 298.f, 260.f, 200.f } },
               { "LOW BAND", { 290.f, 298.f, 330.f, 200.f } },
               { "MID BAND", { 630.f, 298.f, 230.f, 200.f } },
               { "HIGH BAND", { 870.f, 298.f, 210.f, 200.f } },
               { "GLUE COMPRESSOR", { 20.f, 508.f, 400.f, 200.f } },
               { "SOFT CLIPPER", { 430.f, 508.f, 290.f, 200.f } },
               { "STEREO + LIMITER + OUT", { 730.f, 508.f, 350.f, 200.f } } };

    // Resizing invokes resized() synchronously. Create the controls and
    // layout groups first so that the initial layout can safely use them.
    setResizable (true, true);
    setResizeLimits (770, 504, 2200, 1440);
    getConstrainer()->setFixedAspectRatio ((double) kRefW / (double) kRefH);
    setSize (1100, 720);
    startTimerHz (30);
}

TrapMasterEditor::~TrapMasterEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TrapMasterEditor::timerCallback()
{
    meters.tick();
    const int cur = proc.getCurrentProgram();
    if (presetBox.getSelectedItemIndex() != cur && ! presetBox.isPopupActive())
        presetBox.setSelectedItemIndex (cur, juce::dontSendNotification);
}

void TrapMasterEditor::paint (Graphics& g)
{
    const float s = (float) getWidth() / kRefW;
    g.fillAll (kBg);

    g.setColour (kText);
    g.setFont (juce::Font (juce::FontOptions (38.f * s, juce::Font::bold)));
    g.drawText ("TRAP", Rectangle<float> (22.f * s, 12.f * s, 120.f * s, 50.f * s), juce::Justification::centredLeft, false);
    g.setColour (kAccent);
    g.drawText ("MASTER", Rectangle<float> (128.f * s, 12.f * s, 200.f * s, 50.f * s), juce::Justification::centredLeft, false);
    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (13.f * s, juce::Font::bold)));
    g.drawText ("level  /  glue  /  punch  /  clip  /  limit", Rectangle<float> (300.f * s, 30.f * s, 360.f * s, 22.f * s), juce::Justification::centredLeft, false);
    g.drawText ("PRESET", Rectangle<float> (700.f * s, 14.f * s, 80.f * s, 18.f * s), juce::Justification::centredLeft, false);

    for (const auto& gr : groups)
    {
        const auto r = Rectangle<float> (gr.r.getX() * s, gr.r.getY() * s, gr.r.getWidth() * s, gr.r.getHeight() * s);
        g.setColour (kPanel);
        g.fillRoundedRectangle (r, 12.f * s);
        g.setColour (kPanelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 12.f * s, 1.5f);
        g.setColour (kAccent);
        g.setFont (juce::Font (juce::FontOptions (12.f * s, juce::Font::bold)));
        g.drawText (gr.title, r.withTrimmedLeft (14.f * s).withHeight (24.f * s), juce::Justification::centredLeft, false);
    }
}

void TrapMasterEditor::resized()
{
    if (groups.size() < 9 || knobs.size() < 33 || choices.size() < 2)
        return;
    const float s = (float) getWidth() / kRefW;
    auto sc = [s] (float x, float y, float w, float h) { return Rectangle<int> ((int) (x * s), (int) (y * s), (int) (w * s), (int) (h * s)); };

    presetBox.setBounds (sc (700.f, 34.f, 270.f, 30.f));
    bypassBtn.setBounds (sc (984.f, 34.f, 96.f, 30.f));

    // fill knobs 'first..first+count' evenly into a group; optional extra width reserved on the right
    size_t next = 0;
    auto fill = [&] (int gi, int count, float reserveRight = 0.f, float topPad = 0.f)
    {
        const auto& gr = groups[(size_t) gi].r;
        const float x0 = gr.getX() + 6.f, y0 = gr.getY() + 28.f + topPad, h = gr.getHeight() - 34.f - topPad;
        const float w = (gr.getWidth() - 12.f - reserveRight) / (float) count;
        for (int k = 0; k < count; ++k)
            knobs[next++]->setBounds (sc (x0 + w * (float) k, y0, w, h));
    };

    fill (0, 5);
    meters.setBounds (sc (800.f, 108.f, 270.f, 170.f));
    fill (2, 3);
    fill (3, 4);
    fill (4, 3);
    fill (5, 4);
    fill (6, 5, 0.f, 0.f);
    fill (7, 3, 100.f, 0.f);
    fill (8, 6);

    // glue auto release toggle sits in the title strip; clipper dropdowns on the right of the clipper group
    const auto& gg = groups[6].r;
    autoRelBtn.setBounds (sc (gg.getRight() - 112.f, gg.getY() + 4.f, 104.f, 22.f));
    const auto& cg = groups[7].r;
    choices[0]->setBounds (sc (cg.getRight() - 98.f, cg.getY() + 38.f, 90.f, 56.f));
    choices[1]->setBounds (sc (cg.getRight() - 98.f, cg.getY() + 108.f, 90.f, 56.f));
}
