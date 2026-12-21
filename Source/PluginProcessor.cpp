#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // real units; everything else = default
};

const std::vector<FactoryPreset>& presets()
{
    static const std::vector<FactoryPreset> p = {
        { "Default", {} },
        { "Hard Trap Master", { { "level", .55f }, { "glue", .5f }, { "punch", .65f }, { "clip", .5f }, { "loud", .7f }, { "sustain", -.25f }, { "lowratio", 3.5f }, { "bassmono", 100.f } } },
        { "Clean and Punchy", { { "level", .4f }, { "glue", .35f }, { "punch", .6f }, { "clip", .25f }, { "loud", .5f }, { "sustain", -.15f }, { "os", 2.f } } },
        { "Loud Drill", { { "level", .6f }, { "glue", .55f }, { "punch", .5f }, { "clip", .7f }, { "loud", .85f }, { "clipcurve", 5.f }, { "clipthr", -3.f }, { "sustain", -.2f }, { "bassmono", 110.f } } },
        { "808 Heavy", { { "level", .6f }, { "glue", .45f }, { "punch", .4f }, { "clip", .35f }, { "loud", .6f }, { "lowthr", -18.f }, { "lowratio", 4.f }, { "clipbass", .85f }, { "bassmono", 120.f } } },
        { "Melodic Trap", { { "level", .4f }, { "glue", .45f }, { "punch", .35f }, { "clip", .3f }, { "loud", .55f }, { "width", 1.2f }, { "sustain", .1f } } },
        { "Drum Smash", { { "level", .6f }, { "glue", .6f }, { "punch", .9f }, { "clip", .6f }, { "loud", .75f }, { "sustain", -.5f }, { "os", 2.f } } },
        { "Gentle Glue", { { "level", .25f }, { "glue", .4f }, { "punch", .2f }, { "clip", .15f }, { "loud", .3f } } },
        { "Streaming Ready", { { "level", .35f }, { "glue", .3f }, { "punch", .3f }, { "clip", .2f }, { "loud", .45f }, { "ceiling", -1.f } } },
    };
    return p;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout TrapMasterProcessor::createLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using A = AudioParameterFloatAttributes;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto num = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, float step = 0.1f)
    { layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step), def, A().withLabel (unit))); };
    auto hz = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 1.f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, r, def, A().withLabel ("Hz")));
    };
    auto ms = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 0.1f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, r, def, A().withLabel ("ms")));
    };
    auto pct = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.001f), def,
                                         A().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.f)) + " %"; })));
    };
    auto flag = [&] (const char* id, const char* name, bool def)
    { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    // big knobs
    pct ("level", "Level", 0.f, 1.f, 0.4f);
    pct ("glue", "Glue", 0.f, 1.f, 0.4f);
    pct ("punch", "Punch", 0.f, 1.f, 0.4f);
    pct ("clip", "Clip", 0.f, 1.f, 0.3f);
    pct ("loud", "Loud", 0.f, 1.f, 0.45f);

    num ("input", "Input", -12.f, 12.f, 0.f, "dB");
    num ("output", "Output", -12.f, 12.f, 0.f, "dB");
    pct ("mix", "Mix", 0.f, 1.f, 1.f);

    num ("lvlrange", "Leveler Range", 0.f, 9.f, 3.f, "dB");
    num ("lvltarget", "Leveler Target", -30.f, -10.f, -18.f, "dB");
    pct ("sustain", "Sustain", -1.f, 1.f, 0.f);

    hz ("xover1", "Low Crossover", 60.f, 300.f, 120.f);
    hz ("xover2", "High Crossover", 1500.f, 8000.f, 3500.f);
    num ("lowthr", "Low Threshold", -40.f, 0.f, -16.f, "dB");
    num ("lowratio", "Low Ratio", 1.f, 10.f, 3.f, ":1");
    num ("lowgain", "Low Gain", -6.f, 6.f, 0.f, "dB");
    num ("midthr", "Mid Threshold", -40.f, 0.f, -18.f, "dB");
    num ("midratio", "Mid Ratio", 1.f, 10.f, 2.5f, ":1");
    num ("midgain", "Mid Gain", -6.f, 6.f, 0.f, "dB");
    num ("highthr", "High Threshold", -40.f, 0.f, -20.f, "dB");
    num ("highratio", "High Ratio", 1.f, 10.f, 2.f, ":1");
    num ("highgain", "High Gain", -6.f, 6.f, 0.f, "dB");

    num ("glueratio", "Glue Ratio", 1.1f, 10.f, 2.f, ":1");
    ms ("glueattack", "Glue Attack", 0.1f, 100.f, 10.f);
    ms ("gluerel", "Glue Release", 30.f, 1200.f, 200.f);
    hz ("gluesc", "Glue Sidechain HP", 20.f, 300.f, 90.f);
    pct ("gluemix", "Glue Mix", 0.f, 1.f, 1.f);
    flag ("glueauto", "Auto Release", true);

    num ("clipthr", "Clip Threshold", -12.f, 0.f, -2.5f, "dB");
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "clipcurve", 1 }, "Clip Curve",
                                                        StringArray (curveNames()[0], curveNames()[1], curveNames()[2], curveNames()[3],
                                                                     curveNames()[4], curveNames()[5], curveNames()[6], curveNames()[7]), 0));
    pct ("clipsoft", "Clip Softness", 0.f, 1.f, 1.f);
    pct ("clipbass", "Bass Protect", 0.f, 1.f, 0.6f);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "os", 1 }, "Oversampling", StringArray ("Off", "2x", "4x", "8x"), 1));

    pct ("width", "Width", 0.f, 2.f, 1.f);
    hz ("bassmono", "Mono Bass Below", 20.f, 300.f, 90.f);
    num ("ceiling", "Ceiling", -6.f, 0.f, -0.3f, "dB");
    ms ("limrel", "Limiter Release", 10.f, 1000.f, 150.f);

    flag ("bypass", "Bypass", false);
    return layout;
}

TrapMasterProcessor::TrapMasterProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
}

bool TrapMasterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
           && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TrapMasterProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block);
    reportedLatency = -1;
}

MasterSettings TrapMasterProcessor::readSettings() const
{
    MasterSettings s;
    s.level = raw ("level");
    s.glue = raw ("glue");
    s.punch = raw ("punch");
    s.clip = raw ("clip");
    s.loud = raw ("loud");
    s.inputDb = raw ("input");
    s.outputDb = raw ("output");
    s.mix = raw ("mix");
    s.lvlRange = raw ("lvlrange");
    s.lvlTarget = raw ("lvltarget");
    s.sustain = raw ("sustain");
    s.xo1 = raw ("xover1");
    s.xo2 = raw ("xover2");
    s.thr[0] = raw ("lowthr");   s.ratio[0] = raw ("lowratio");  s.gainDb[0] = raw ("lowgain");
    s.thr[1] = raw ("midthr");   s.ratio[1] = raw ("midratio");  s.gainDb[1] = raw ("midgain");
    s.thr[2] = raw ("highthr");  s.ratio[2] = raw ("highratio"); s.gainDb[2] = raw ("highgain");
    s.gRatio = raw ("glueratio");
    s.gAttack = raw ("glueattack");
    s.gRelease = raw ("gluerel");
    s.gSc = raw ("gluesc");
    s.gMix = raw ("gluemix");
    s.gAuto = raw ("glueauto") > 0.5f;
    s.clipThr = raw ("clipthr");
    s.clipCurve = juce::roundToInt (raw ("clipcurve"));
    s.clipSoft = raw ("clipsoft");
    s.clipBass = raw ("clipbass");
    s.os = juce::roundToInt (raw ("os"));
    s.width = raw ("width");
    s.bassMono = raw ("bassmono");
    s.ceilingDb = raw ("ceiling");
    s.limRel = raw ("limrel");
    s.bypass = raw ("bypass") > 0.5f;
    return s;
}

void TrapMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(), readSettings());

    if (engine.getLatencySamples() != reportedLatency)
    {
        reportedLatency = engine.getLatencySamples();
        setLatencySamples (reportedLatency);
    }
}

int TrapMasterProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String TrapMasterProcessor::getProgramName (int index)
{
    return presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, index)].name;
}

void TrapMasterProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, (int) presets().size() - 1, index);
    currentProgram = index;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp != bypassParam)
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& kv : presets()[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
}

void TrapMasterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void TrapMasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, (int) presets().size() - 1, (int) vt.getProperty ("program", 0));
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* TrapMasterProcessor::createEditor() { return new TrapMasterEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TrapMasterProcessor(); }
