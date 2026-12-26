#pragma once
#include <JuceHeader.h>
#include "RmReverb.h"
#include "ParameterSnapshot.h"

// ReviVerb RM - digital reverb in the style of a classic
// early-1980s hardware unit (sonic model only; the product
// name / GUI use neither the maker's nor the model's name).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs.
//  program   choice Ambience/Room/Hall/Plate/NonLin/Reverse, default Room.
//            Program sets the tank tuning, the Decay range and (for
//            NonLin / Reverse) the tail envelope shape.
//  decay     0.05..12.0 s (log), default 0.8. Effective range is clamped
//            per program in RmReverb (see SPEC.md section 4).
//  preDelay  0..250 ms, default 10.
//  highDecay 2000..16000 Hz (log), default 8000. Feedback lowpass.
//  lowDecay  0.5..2.0 x, default 1.0. Low-band decay-time multiplier.
//  diffusion 0..100 %, default 75.
//  lowCut    20..500 Hz (log), default 60. Input highpass.
//  highCut   4000..20000 Hz (log), default 14000. Wet output lowpass.
//  width     0..100 %, default 100.
//  mix       0..100 %, default 100 (v1.1; the user uses sends, not
//            inserts. Was 30 in v1.0.0).
//  output    -24..+12 dB, default 0.
//  preset    choice Init/80s Drum NonLin/Ambience Foley/Reverse Swell/
//            Big Hall 84/Vocal Plate/Snare Room/Tight Ambience/Dark Hall/
//            Bright Plate/Long Reverse/Big Gate (12 factory presets since
//            v1.2). Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
// User presets (v1.1): named snapshots saved as JSON files, shown in
//            the editor's preset menu as "User: <name>" (see
//            ParameterSnapshot.h). A/B comparison (v1.1): two
//            snapshots auto-kept while editing, persisted in the DAW
//            state. Both exclude the preset selector itself.
class RetroVerbRmAudioProcessor final : public juce::AudioProcessor
{
public:
    RetroVerbRmAudioProcessor();
    ~RetroVerbRmAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    RmReverb& getReverb() { return reverb; }

    // --- Parameter snapshots (user presets + A/B; message thread) ---
    // Captures / applies the plain values of every parameter except
    // the factory preset selector.
    rvrm::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const rvrm::ParameterSnapshot& snapshot);

    // --- A/B comparison ---
    // Switching slots auto-keeps the current edits in the outgoing
    // slot; an uninitialised incoming slot starts as a copy of the
    // current settings, an initialised one is applied.
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    // Copies A into B (v1.2, same design as ReviVerb 480). When A is
    // the active side, the current edits are folded into A first; when
    // neither slot has been used yet, A starts from the current
    // settings. The active side and the current sound do not change.
    void copyABSlotAtoB();
    const rvrm::ParameterSnapshot& getABSlot (int slot) const
    { return slot == 1 ? abSlotB : abSlotA; }

    // --- User presets (file IO; message thread only) ---
    juce::StringArray getUserPresetNames() const { return rvrm::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return rvrm::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return rvrm::deleteUserPreset (name); }

    // GUI preset-menu re-selection (v1.2 fix, template pattern):
    // choosing the factory preset that is ALREADY current changes
    // no parameter value, so the processBlock change poll
    // (applyPresetIfChanged) would never re-apply it. The editor
    // calls this right after setting the preset parameter from the
    // menu; the next processBlock then applies that preset once
    // more. Keep together with the editor half (PresetMenuButton +
    // the editor's own PopupMenu).
    void requestPresetReapply (int index) { pendingPresetReapply.store (index); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID    = "bypass";
    static constexpr const char* programParameterID   = "program";
    static constexpr const char* decayParameterID     = "decay";
    static constexpr const char* preDelayParameterID  = "preDelay";
    static constexpr const char* highDecayParameterID = "highDecay";
    static constexpr const char* lowDecayParameterID  = "lowDecay";
    static constexpr const char* diffusionParameterID = "diffusion";
    static constexpr const char* lowCutParameterID    = "lowCut";
    static constexpr const char* highCutParameterID   = "highCut";
    static constexpr const char* widthParameterID     = "width";
    static constexpr const char* mixParameterID       = "mix";
    static constexpr const char* outputParameterID    = "output";
    static constexpr const char* presetParameterID    = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* programParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* highDecayParameter = nullptr;
    std::atomic<float>* lowDecayParameter = nullptr;
    std::atomic<float>* diffusionParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;
    // Editor-requested re-application of the current factory
    // preset; consumed by applyPresetIfChanged(). -1 = none.
    std::atomic<int> pendingPresetReapply { -1 };

    // A/B slots (message-thread owned; the audio thread never reads
    // them - switching applies values through the parameters).
    rvrm::ParameterSnapshot abSlotA, abSlotB;
    int activeABSlot = 0;

    RmReverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    // Pre-Delay dual-tap crossfade (v1.1 fix): the delay time itself
    // is never smoothed (that pitch-bends the signal). When the target
    // changes by more than ~1.5 ms, the old tap and the new tap are
    // crossfaded over 90 ms with both taps held static.
    float preDelayActiveMs = 10.0f;   // current static tap (not fading)
    float preDelayFadeFromMs = 10.0f, preDelayFadeToMs = 10.0f;
    bool preDelayFading = false;
    int preDelayFadePos = 0, preDelayFadeLength = 1;

    // Program-change wet fade (v1.1 fix): when the Program parameter
    // changes, the wet signal dips to zero over 50 ms, the tank
    // tuning is switched at the bottom, then it fades back in over
    // 50 ms. dspProgram is the tuning actually loaded in the reverb.
    int dspProgram = 1, pendingProgram = 1;
    int wetFadePhase = 0; // 0 = idle, 1 = fading out, 2 = fading in
    int wetFadePos = 0, wetFadeLength = 1;
    float wetFadeGain = 1.0f, wetFadeStartGain = 1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedHighDecay, smoothedLowDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDiffusion, smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbRmAudioProcessor)
};
