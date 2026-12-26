// Headless DSP sanity test for ReviVerb RM.
// Renders an impulse through the processor at 48 kHz for each shaped /
// normal program and checks, from 25 ms window RMS values measured
// relative to the impulse:
//  - NonLin: tail holds level into the middle of Decay, then cuts off
//    shortly after Decay.
//  - Reverse: tail is quiet early, rises toward the end of Decay, then
//    cuts off.
//  - Ambience: no prominent tail beyond Decay.
//  - Room (normal): -60 dB tail time follows Decay.
//  - All renders finite and bounded; stereo decorrelated; bypass is
//    dry-only with no tail.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int impulseSample = 5120; // block 10, as in the plate test

void setParam (RetroVerbRmAudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    std::vector<float> left, right; // whole render
    double peak = 0.0;
    bool finite = true;
    double diffRms = 0.0, outRms = 0.0;

    // RMS of the stereo-mean energy between t0 and t1 seconds AFTER the impulse.
    double rmsBetween (double t0, double t1) const
    {
        const int start = impulseSample + (int) (t0 * sampleRate);
        const int end   = impulseSample + (int) (t1 * sampleRate);
        if (start < 0 || end <= start || start >= (int) left.size()) return 0.0;
        double sum = 0.0;
        int count = 0;
        for (int i = start; i < end && i < (int) left.size(); ++i)
        {
            sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                        + (double) right[(size_t) i] * right[(size_t) i]);
            ++count;
        }
        return count > 0 ? std::sqrt (sum / count) : 0.0;
    }
    // -60 dB tail time (seconds after impulse) from 25 ms window RMS.
    double tailMinus60dB() const
    {
        const int win = 1200; // 25 ms
        std::vector<double> wins;
        for (int s = impulseSample; s + win <= (int) left.size(); s += win)
        {
            double sum = 0.0;
            for (int i = s; i < s + win; ++i)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                            + (double) right[(size_t) i] * right[(size_t) i]);
            wins.push_back (std::sqrt (sum / win));
        }
        double peakRms = 0.0; int peakIdx = 0;
        for (int i = 0; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] > peakRms) { peakRms = wins[(size_t) i]; peakIdx = i; }
        const double thr = peakRms * 0.001;
        for (int i = peakIdx + 1; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] < thr) return (i - peakIdx) * 0.025;
        return -1.0;
    }
};

RenderResult renderImpulse (int program, float decaySeconds, bool bypass, double seconds)
{
    RetroVerbRmAudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerbRmAudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerbRmAudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerbRmAudioProcessor::programParameterID, (float) program);
    setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, decaySeconds);
    if (bypass)
        setParam (proc, RetroVerbRmAudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const int numBlocks = (int) (seconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    result.left.reserve ((size_t) numBlocks * blockSize);
    result.right.reserve ((size_t) numBlocks * blockSize);
    double diffSum = 0.0, outSum = 0.0;
    long long total = 0;
    bool impulseDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
            diffSum += (double) (l - r) * (l - r);
            outSum += 0.5 * ((double) l * l + (double) r * r);
            ++total;
        }
    }
    result.diffRms = std::sqrt (diffSum / (double) std::max<long long> (1, total));
    result.outRms  = std::sqrt (outSum  / (double) std::max<long long> (1, total));
    proc.releaseResources();
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    // --- Normal program: Room, tail follows Decay ---
    auto roomShort = renderImpulse (RmReverb::Room, 0.5f, false, 4.0);
    auto roomLong  = renderImpulse (RmReverb::Room, 2.0f, false, 8.0);
    const double roomShortTail = roomShort.tailMinus60dB();
    const double roomLongTail  = roomLong.tailMinus60dB();
    std::printf ("Room 0.5s: peak=%.3f tail-60dB=%.2fs finite=%d\n", roomShort.peak, roomShortTail, (int) roomShort.finite);
    std::printf ("Room 2.0s: peak=%.3f tail-60dB=%.2fs diff/out=%.2f finite=%d\n",
                 roomLong.peak, roomLongTail,
                 roomLong.outRms > 0.0 ? roomLong.diffRms / roomLong.outRms : 0.0, (int) roomLong.finite);
    check (roomShort.finite && roomLong.finite, "Room renders finite (no NaN/inf)");
    check (roomShort.peak > 0.01 && roomShort.peak < 4.0 && roomLong.peak > 0.01 && roomLong.peak < 4.0,
           "Room peaks audible and bounded");
    check (roomShortTail > 0.1 && roomShortTail < 1.5, "Room Decay 0.5 tail roughly 0.5 s");
    check (roomLongTail > 1.0 && roomLongTail < 4.0, "Room Decay 2.0 tail roughly 2 s");
    check (roomShortTail < roomLongTail, "Room tail length follows Decay");
    check (roomLong.outRms > 0.0 && roomLong.diffRms > 0.5 * roomLong.outRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    // --- NonLin: holds, then cuts at Decay (0.6 s) ---
    auto nonlin = renderImpulse (RmReverb::NonLin, 0.6f, false, 3.0);
    const double nlEarly = nonlin.rmsBetween (0.05, 0.20);
    const double nlMid   = nonlin.rmsBetween (0.28, 0.48);
    const double nlAfter = nonlin.rmsBetween (0.80, 1.10);
    std::printf ("NonLin 0.6s: peak=%.3f early=%.4f mid=%.4f after=%.5f finite=%d\n",
                 nonlin.peak, nlEarly, nlMid, nlAfter, (int) nonlin.finite);
    check (nonlin.finite && nonlin.peak > 0.01 && nonlin.peak < 4.0, "NonLin finite, audible, bounded");
    check (nlEarly > 0.0 && nlMid > 0.4 * nlEarly, "NonLin tail holds level into mid-Decay (mid > 0.4 x early)");
    check (nlMid > 0.0 && nlAfter < 0.15 * nlMid, "NonLin tail cuts off after Decay (after < 0.15 x mid)");

    // --- Reverse: rises toward end of Decay (1.2 s), then cuts ---
    auto reverse = renderImpulse (RmReverb::Reverse, 1.2f, false, 4.0);
    const double rvEarly = reverse.rmsBetween (0.05, 0.30);
    const double rvLate  = reverse.rmsBetween (0.90, 1.15);
    const double rvAfter = reverse.rmsBetween (1.45, 1.85);
    std::printf ("Reverse 1.2s: peak=%.3f early=%.5f late=%.4f after=%.5f finite=%d\n",
                 reverse.peak, rvEarly, rvLate, rvAfter, (int) reverse.finite);
    check (reverse.finite && reverse.peak > 0.01 && reverse.peak < 4.0, "Reverse finite, audible, bounded");
    check (rvLate > 2.0 * rvEarly, "Reverse tail rises toward end of Decay (late > 2 x early)");
    check (rvLate > 0.0 && rvAfter < 0.2 * rvLate, "Reverse tail cuts off after Decay (after < 0.2 x late)");

    // --- Ambience: almost no tail beyond Decay (0.4 s) ---
    auto amb = renderImpulse (RmReverb::Ambience, 0.4f, false, 3.0);
    const double ambPeakWin = amb.rmsBetween (0.0, 0.10);
    const double ambAfter   = amb.rmsBetween (0.75, 1.05);
    const double ambTail    = amb.tailMinus60dB();
    std::printf ("Ambience 0.4s: peak=%.3f head=%.4f after=%.5f tail-60dB=%.2fs finite=%d\n",
                 amb.peak, ambPeakWin, ambAfter, ambTail, (int) amb.finite);
    check (amb.finite && amb.peak > 0.01 && amb.peak < 4.0, "Ambience finite, audible, bounded");
    check (ambPeakWin > 0.0 && ambAfter < 0.10 * ambPeakWin,
           "Ambience has no prominent tail beyond Decay (after < 0.10 x head)");

    // --- Bypass: dry only, no tail ---
    auto bypassed = renderImpulse (RmReverb::Room, 2.0f, true, 3.0);
    const double byTail = bypassed.tailMinus60dB();
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs finite=%d\n", bypassed.peak, byTail, (int) bypassed.finite);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (byTail >= 0.0 && byTail < 0.3, "bypass has no reverb tail");

    // --- v1.1: A/B snapshot save / restore ---
    {
        auto rawValue = [] (RetroVerbRmAudioProcessor& p, const char* id)
        {
            return p.getValueTreeState().getRawParameterValue (id)->load();
        };
        RetroVerbRmAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 1.5f);
        setParam (proc, RetroVerbRmAudioProcessor::mixParameterID, 55.0f);
        check (proc.getActiveABSlot() == 0, "A/B starts on slot A");
        proc.setActiveABSlot (1);
        check (proc.getActiveABSlot() == 1 && proc.getABSlot (1).initialised
               && std::abs (proc.getABSlot (1).values.at ("decay") - 1.5f) < 1e-4f
               && std::abs (proc.getABSlot (0).values.at ("decay") - 1.5f) < 1e-4f
               && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 1.5f) < 1e-4f,
               "A/B: uninitialised B starts as a copy of the current settings, A auto-kept");
        setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 3.0f); // edit while on B
        proc.setActiveABSlot (0);
        check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 1.5f) < 1e-4f
               && std::abs (proc.getABSlot (1).values.at ("decay") - 3.0f) < 1e-4f,
               "A/B: switching back restores A, edits on B are auto-kept");
        proc.setActiveABSlot (1);
        check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 3.0f) < 1e-4f,
               "A/B: switching to B restores its snapshot");
        proc.releaseResources();
    }

    // --- v1.2: A -> B copy button semantics ---
    {
        auto rawValue = [] (RetroVerbRmAudioProcessor& p, const char* id)
        {
            return p.getValueTreeState().getRawParameterValue (id)->load();
        };
        RetroVerbRmAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 2.0f);
        // Unused A/B: copy initialises A from the current settings,
        // mirrors it into B, and changes neither side nor sound.
        proc.copyABSlotAtoB();
        check (proc.getActiveABSlot() == 0
               && proc.getABSlot (0).initialised && proc.getABSlot (1).initialised
               && std::abs (proc.getABSlot (0).values.at ("decay") - 2.0f) < 1e-4f
               && std::abs (proc.getABSlot (1).values.at ("decay") - 2.0f) < 1e-4f
               && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 2.0f) < 1e-4f,
               "A->B copy: unused A/B initialises A from current, mirrors to B, sound unchanged");
        // Edit on A, copy again: B follows A's live edits.
        setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 4.0f);
        proc.copyABSlotAtoB();
        check (std::abs (proc.getABSlot (1).values.at ("decay") - 4.0f) < 1e-4f
               && proc.getActiveABSlot() == 0,
               "A->B copy: live edits on A are folded in before copying");
        // On B, copy must NOT fold B's edits into A.
        proc.setActiveABSlot (1); // applies B (decay 4.0)
        setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 0.5f); // edit on B
        proc.copyABSlotAtoB();
        check (std::abs (proc.getABSlot (0).values.at ("decay") - 4.0f) < 1e-4f
               && std::abs (proc.getABSlot (1).values.at ("decay") - 4.0f) < 1e-4f
               && proc.getActiveABSlot() == 1
               && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 0.5f) < 1e-4f,
               "A->B copy: on B, stored A is mirrored without folding B's edits, sound unchanged");
        proc.releaseResources();
    }

    // --- v1.1: state save / load round-trip, including A/B data ---
    {
        auto rawValue = [] (RetroVerbRmAudioProcessor& p, const char* id)
        {
            return p.getValueTreeState().getRawParameterValue (id)->load();
        };
        RetroVerbRmAudioProcessor p1;
        p1.prepareToPlay (sampleRate, 512);
        setParam (p1, RetroVerbRmAudioProcessor::programParameterID, (float) RmReverb::Hall);
        setParam (p1, RetroVerbRmAudioProcessor::decayParameterID, 2.2f);
        p1.setActiveABSlot (1); // A kept at 2.2; B starts as a copy
        setParam (p1, RetroVerbRmAudioProcessor::decayParameterID, 4.0f); // edit on B
        juce::MemoryBlock stateData;
        p1.getStateInformation (stateData);

        RetroVerbRmAudioProcessor p2;
        p2.setStateInformation (stateData.getData(), (int) stateData.getSize());
        check (std::abs (rawValue (p2, RetroVerbRmAudioProcessor::decayParameterID) - 4.0f) < 1e-3f
               && std::abs (rawValue (p2, RetroVerbRmAudioProcessor::programParameterID) - (float) RmReverb::Hall) < 1e-4f,
               "state round-trip restores parameter values");
        check (p2.getActiveABSlot() == 1
               && p2.getABSlot (0).initialised && p2.getABSlot (1).initialised
               && std::abs (p2.getABSlot (0).values.at ("decay") - 2.2f) < 1e-3f
               && std::abs (p2.getABSlot (1).values.at ("decay") - 4.0f) < 1e-3f,
               "state round-trip restores A/B slots and the active side");

        // v1.0.0-style state: plain APVTS XML with no A/B attributes.
        RetroVerbRmAudioProcessor p3;
        setParam (p3, RetroVerbRmAudioProcessor::decayParameterID, 1.1f);
        setParam (p3, RetroVerbRmAudioProcessor::mixParameterID, 33.0f);
        juce::MemoryBlock legacyData;
        {
            auto legacyState = p3.getValueTreeState().copyState();
            std::unique_ptr<juce::XmlElement> xml (legacyState.createXml());
            p3.copyXmlToBinary (*xml, legacyData);
        }
        RetroVerbRmAudioProcessor p4;
        p4.setStateInformation (legacyData.getData(), (int) legacyData.getSize());
        check (std::abs (rawValue (p4, RetroVerbRmAudioProcessor::decayParameterID) - 1.1f) < 1e-3f
               && std::abs (rawValue (p4, RetroVerbRmAudioProcessor::mixParameterID) - 33.0f) < 1e-3f,
               "v1.0.0-style state (no A/B data) loads its parameter values");
        check (p4.getActiveABSlot() == 0 && ! p4.getABSlot (0).initialised && ! p4.getABSlot (1).initialised,
               "v1.0.0-style state defaults A/B gracefully (A active, slots uninitialised)");
    }

    // --- v1.2: factory preset count and application ---
    {
        auto rawValue = [] (RetroVerbRmAudioProcessor& p, const char* id)
        {
            return p.getValueTreeState().getRawParameterValue (id)->load();
        };
        RetroVerbRmAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        auto* presetParam = proc.getValueTreeState().getParameter (
            RetroVerbRmAudioProcessor::presetParameterID);
        check (presetParam != nullptr && presetParam->getAllValueStrings().size() == 12,
               "factory presets: 12 entries");
        juce::AudioBuffer<float> block (2, 512);
        juce::MidiBuffer midi;
        block.clear();
        proc.processBlock (block, midi); // initialises lastPreset
        setParam (proc, RetroVerbRmAudioProcessor::presetParameterID, 9.0f); // Bright Plate
        block.clear();
        proc.processBlock (block, midi);
        check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::programParameterID) - 3.0f) < 1e-4f
               && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 2.5f) < 1e-3f,
               "factory preset Bright Plate applies (Plate, Decay 2.5 s)");
        setParam (proc, RetroVerbRmAudioProcessor::presetParameterID, 11.0f); // Big Gate
        block.clear();
        proc.processBlock (block, midi);
        check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::programParameterID) - 4.0f) < 1e-4f
               && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 0.8f) < 1e-3f,
               "factory preset Big Gate applies (NonLin, Decay 0.8 s)");
        proc.releaseResources();
    }

    // --- v1.1: user preset file save / load round-trip (temp directory) ---
    {
        const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("RetroVerbRMTest-" + juce::String::toHexString (
                juce::Random::getSystemRandom().nextInt64()));
        rvrm::ParameterSnapshot snap;
        snap.initialised = true;
        snap.values["decay"] = 1.75f;
        snap.values["mix"] = 42.0f;
        snap.values["program"] = 2.0f;
        check (rvrm::saveUserPreset ("Test Preset", snap, tempDir)
               && rvrm::userPresetExists ("Test Preset", tempDir),
               "user preset file saves to a temp directory");
        check (rvrm::listUserPresetNames (tempDir).contains ("Test Preset"),
               "user preset appears in the temp directory listing");
        rvrm::ParameterSnapshot loaded;
        check (rvrm::loadUserPreset ("Test Preset", loaded, tempDir) && loaded == snap,
               "user preset file loads back identically");
        check (rvrm::deleteUserPreset ("Test Preset", tempDir)
               && ! rvrm::userPresetExists ("Test Preset", tempDir)
               && ! rvrm::loadUserPreset ("Test Preset", loaded, tempDir),
               "user preset file deletes and no longer loads");
        tempDir.deleteRecursively();
    }

    // --- v1.2: preset menu re-selection (editor sequence) ---
    // Drives the exact menu path headlessly via the presenter
    // hook: select a preset, tweak a knob, re-select the SAME
    // preset and confirm the values come back; the menu must
    // open on every click (no latched popup state), and
    // dismissing it must change nothing.
    {
        auto rawValue = [] (RetroVerbRmAudioProcessor& p, const char* id)
        {
            return p.getValueTreeState().getRawParameterValue (id)->load();
        };
        RetroVerbRmAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        auto* ed = dynamic_cast<RetroVerbRmAudioProcessorEditor*> (editor.get());
        check (ed != nullptr, "editor created for preset-menu sequence");
        if (ed != nullptr)
        {
            std::function<void (int)> pendingResult;
            ed->setPresetMenuPresenter (
                [&pendingResult] (juce::PopupMenu, std::function<void (int)> cb)
                { pendingResult = std::move (cb); });
            juce::AudioBuffer<float> block (2, 512);
            juce::MidiBuffer midi;
            auto runBlock = [&] { block.clear(); proc.processBlock (block, midi); };
            runBlock(); // initialises lastPreset

            // Choose Dark Hall (menu id 9 = preset index 8).
            ed->openPresetMenu();
            check (ed->getPresetMenuOpenCount() == 1 && pendingResult != nullptr,
                   "preset menu opens (1st time)");
            pendingResult (9);
            runBlock();
            check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::programParameterID) - 2.0f) < 1e-4f
                   && std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 3.5f) < 1e-3f,
                   "menu choice applies Dark Hall (Hall, Decay 3.5 s)");

            // Tweak, then re-select the same preset: values return.
            setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 0.7f);
            ed->openPresetMenu();
            check (ed->getPresetMenuOpenCount() == 2 && pendingResult != nullptr,
                   "preset menu opens again (2nd time, no latch)");
            pendingResult (9);
            runBlock();
            check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 3.5f) < 1e-3f,
                   "re-selecting the shown preset re-applies it");

            // Dismiss: nothing changes.
            setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 1.1f);
            ed->openPresetMenu();
            pendingResult (0);
            runBlock();
            check (std::abs (rawValue (proc, RetroVerbRmAudioProcessor::decayParameterID) - 1.1f) < 1e-3f,
                   "dismissing the preset menu changes nothing");

            // A/B edits survive a preset-menu round trip on the
            // other slot (switching still auto-keeps).
            proc.setActiveABSlot (1); // B starts as a copy
            setParam (proc, RetroVerbRmAudioProcessor::decayParameterID, 2.2f);
            proc.setActiveABSlot (0);
            check (std::abs (proc.getABSlot (1).values.at ("decay") - 2.2f) < 1e-3f,
                   "A/B auto-keep still works alongside the preset menu");
        }
        editor.reset();
        proc.releaseResources();
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
