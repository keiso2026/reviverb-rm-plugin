#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

RetroVerbRmAudioProcessor::RetroVerbRmAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter    = apvts.getRawParameterValue (bypassParameterID);
    programParameter   = apvts.getRawParameterValue (programParameterID);
    decayParameter     = apvts.getRawParameterValue (decayParameterID);
    preDelayParameter  = apvts.getRawParameterValue (preDelayParameterID);
    highDecayParameter = apvts.getRawParameterValue (highDecayParameterID);
    lowDecayParameter  = apvts.getRawParameterValue (lowDecayParameterID);
    diffusionParameter = apvts.getRawParameterValue (diffusionParameterID);
    lowCutParameter    = apvts.getRawParameterValue (lowCutParameterID);
    highCutParameter   = apvts.getRawParameterValue (highCutParameterID);
    widthParameter     = apvts.getRawParameterValue (widthParameterID);
    mixParameter       = apvts.getRawParameterValue (mixParameterID);
    outputParameter    = apvts.getRawParameterValue (outputParameterID);
    presetParameter    = apvts.getRawParameterValue (presetParameterID);
}
RetroVerbRmAudioProcessor::~RetroVerbRmAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout RetroVerbRmAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { programParameterID, 1 }, "Program",
        juce::StringArray { "Ambience", "Room", "Hall", "Plate", "NonLin", "Reverse" }, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.05f, 12.0f, 0.01f), 0.8f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highDecayParameterID, 1 }, "High Decay",
        makeLogRange (2000.0f, 16000.0f, 10.0f), 8000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowDecayParameterID, 1 }, "Low Decay",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { diffusionParameterID, 1 }, "Diffusion",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 75.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowCutParameterID, 1 }, "Low Cut",
        makeLogRange (20.0f, 500.0f, 1.0f), 60.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highCutParameterID, 1 }, "High Cut",
        makeLogRange (4000.0f, 20000.0f, 10.0f), 14000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { widthParameterID, 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "80s Drum NonLin", "Ambience Foley", "Reverse Swell", "Big Hall 84" }, 0));
    return layout;
}

void RetroVerbRmAudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void RetroVerbRmAudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0) { lastPreset = preset; return; }
    if (preset == lastPreset) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults
            setParameterValue (programParameterID, (float) RmReverb::Room);
            setParameterValue (decayParameterID, 0.8f);
            setParameterValue (preDelayParameterID, 10.0f);
            setParameterValue (highDecayParameterID, 8000.0f);
            setParameterValue (lowDecayParameterID, 1.0f);
            setParameterValue (diffusionParameterID, 75.0f);
            setParameterValue (lowCutParameterID, 60.0f);
            setParameterValue (highCutParameterID, 14000.0f);
            setParameterValue (widthParameterID, 100.0f);
            setParameterValue (mixParameterID, 30.0f);
            setParameterValue (outputParameterID, 0.0f);
            break;
        case 1: // 80s Drum NonLin
            setParameterValue (programParameterID, (float) RmReverb::NonLin);
            setParameterValue (decayParameterID, 0.35f);
            setParameterValue (preDelayParameterID, 0.0f);
            break;
        case 2: // Ambience Foley
            setParameterValue (programParameterID, (float) RmReverb::Ambience);
            setParameterValue (decayParameterID, 0.4f);
            setParameterValue (mixParameterID, 40.0f);
            break;
        case 3: // Reverse Swell
            setParameterValue (programParameterID, (float) RmReverb::Reverse);
            setParameterValue (decayParameterID, 1.2f);
            break;
        case 4: // Big Hall 84
            setParameterValue (programParameterID, (float) RmReverb::Hall);
            setParameterValue (decayParameterID, 5.0f);
            setParameterValue (lowDecayParameterID, 1.3f);
            break;
        default:
            break;
    }
}

void RetroVerbRmAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate);
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    for (auto* f : { &lowCutFilterL, &lowCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::highpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (lowCutParameter->load());
        f->reset();
    }
    for (auto* f : { &highCutFilterL, &highCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (highCutParameter->load());
        f->reset();
    }

    smoothedPreDelayMs.reset (sampleRate, 0.03);
    smoothedDecay.reset (sampleRate, 0.05);
    smoothedHighDecay.reset (sampleRate, 0.05);
    smoothedLowDecay.reset (sampleRate, 0.05);
    smoothedDiffusion.reset (sampleRate, 0.05);
    smoothedLowCut.reset (sampleRate, 0.03);
    smoothedHighCut.reset (sampleRate, 0.03);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    smoothedPreDelayMs.setCurrentAndTargetValue (preDelayParameter->load());
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedHighDecay.setCurrentAndTargetValue (highDecayParameter->load());
    smoothedLowDecay.setCurrentAndTargetValue (lowDecayParameter->load());
    smoothedDiffusion.setCurrentAndTargetValue (diffusionParameter->load());
    smoothedLowCut.setCurrentAndTargetValue (lowCutParameter->load());
    smoothedHighCut.setCurrentAndTargetValue (highCutParameter->load());
    smoothedWidth.setCurrentAndTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters ((int) programParameter->load(), decayParameter->load(),
                             highDecayParameter->load(), lowDecayParameter->load(),
                             diffusionParameter->load());
    lastPreset = -1;
    setLatencySamples (0);
}

void RetroVerbRmAudioProcessor::releaseResources() {}

bool RetroVerbRmAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double RetroVerbRmAudioProcessor::getTailLengthSeconds() const
{
    const int program = (int) programParameter->load();
    const float dec = juce::jlimit (RmReverb::decayRangeMin (program),
                                     RmReverb::decayRangeMax (program),
                                     decayParameter->load());
    return (double) dec + (double) preDelayParameter->load() / 1000.0 + 0.05;
}

void RetroVerbRmAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedHighDecay.setTargetValue (highDecayParameter->load());
    smoothedLowDecay.setTargetValue (lowDecayParameter->load());
    smoothedDiffusion.setTargetValue (diffusionParameter->load());
    smoothedLowCut.setTargetValue (lowCutParameter->load());
    smoothedHighCut.setTargetValue (highCutParameter->load());
    smoothedDecay.skip (numSamples);
    smoothedHighDecay.skip (numSamples);
    smoothedLowDecay.skip (numSamples);
    smoothedDiffusion.skip (numSamples);
    smoothedLowCut.skip (numSamples);
    smoothedHighCut.skip (numSamples);
    reverb.updateParameters ((int) programParameter->load(),
                             smoothedDecay.getCurrentValue(),
                             smoothedHighDecay.getCurrentValue(),
                             smoothedLowDecay.getCurrentValue(),
                             smoothedDiffusion.getCurrentValue());
    const float lowCutHz  = smoothedLowCut.getCurrentValue();
    const float highCutHz = smoothedHighCut.getCurrentValue();
    lowCutFilterL.setCutoffFrequency (lowCutHz);
    lowCutFilterR.setCutoffFrequency (lowCutHz);
    highCutFilterL.setCutoffFrequency (highCutHz);
    highCutFilterR.setCutoffFrequency (highCutHz);

    smoothedPreDelayMs.setTargetValue (preDelayParameter->load());
    smoothedWidth.setTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const float preDelaySamples = (float) (smoothedPreDelayMs.getNextValue() / 1000.0 * currentSampleRate);
        const float width = smoothedWidth.getNextValue();
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state stays
        // live and un-bypassing never produces a click or a cold start.
        const float filteredL = lowCutFilterL.processSample (0, dryL);
        const float filteredR = lowCutFilterR.processSample (0, dryR);
        const float tankIn = (filteredL + filteredR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        preDelayLine.setDelay (preDelaySamples);
        const float delayed = preDelayLine.popSample (0);

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);
        wetL = highCutFilterL.processSample (0, wetL);
        wetR = highCutFilterR.processSample (0, wetR);

        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * width;
        wetL = mid + side;
        wetR = mid - side;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* RetroVerbRmAudioProcessor::createEditor()
{ return new RetroVerbRmAudioProcessorEditor (*this); }

void RetroVerbRmAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerbRmAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerbRmAudioProcessor(); }
