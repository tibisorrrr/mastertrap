#pragma once
#include "PluginProcessor.h"

class TrapLnF : public juce::LookAndFeel_V4
{
public:
    TrapLnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
};

class KnobComp : public juce::Component
{
public:
    KnobComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& title);
    void resized() override;

private:
    juce::Label title;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class ChoiceComp : public juce::Component
{
public:
    ChoiceComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& title);
    void resized() override;

private:
    juce::Label title;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

class MeterPanel : public juce::Component
{
public:
    explicit MeterPanel (MasterEngine& e) : eng (e) {}
    void paint (juce::Graphics&) override;
    void tick();

private:
    MasterEngine& eng;
    float inDb = -100.f, outDb = -100.f, gr[5] { 0.f, 0.f, 0.f, 0.f, 0.f }; // glue, limit, low, mid, high
    float inHold = -100.f, outHold = -100.f;
};

class TrapMasterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TrapMasterEditor (TrapMasterProcessor&);
    ~TrapMasterEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    KnobComp* knob (const char* id, const char* title);
    ChoiceComp* choice (const char* id, const char* title);

    struct Group
    {
        juce::String title;
        juce::Rectangle<float> r;
    };

    TrapMasterProcessor& proc;
    TrapLnF lnf;

    MeterPanel meters { proc.engine };
    juce::ComboBox presetBox;
    juce::ToggleButton bypassBtn { "BYPASS" }, autoRelBtn { "AUTO REL" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt, autoRelAtt;

    std::vector<std::unique_ptr<KnobComp>> knobs;
    std::vector<std::unique_ptr<ChoiceComp>> choices;
    std::vector<Group> groups;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrapMasterEditor)
};
