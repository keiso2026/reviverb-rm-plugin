# Retro Verb RM - progress notes

- 2026-12-02: v1.0.0 project created at ~/workspace/vst-retro-verb-rm/
  - Vendor keiso, manufacturer Keis, plugin code RVRM, bundle ID
    com.keiso.retroverbrm, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb RM" only - no "AMS", no "RMX16", no vendor name in the
    GUI (those words appear only in internal comments, this file, the
    SPEC and the README's descriptive trademark note).
  - Spec confirmed by user the same day (name changed from "Retro Verb
    RMX16" to "Retro Verb RM" at the user's request); spec in SPEC.md.
  - DSP (Source/RmReverb.h, original implementation): shared base of
    tapped early reflections + 4 diffusion allpasses + cross-coupled
    feedback tank with damping (High Decay) and low-band decay scaling
    (Low Decay). 6 programs: Ambience (ER-centred, tank level low and
    internal decay halved - almost no tail), Room, Hall, Plate
    (diffusion boosted), NonLin (transient-triggered gate: tank runs
    with a long internal decay so the output holds, then cuts at Decay),
    Reverse (transient-triggered swell: gain phase^1.8 with compensation
    for the tank's own decay slope, then cuts at Decay). Decay ranges
    are clamped per program per SPEC section 4. Modulation is internal
    and minimal only; there is NO Chorus knob. ON/OFF ~40 ms crossfade,
    DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project())
    and in the workflow configure step; runner macos-15-intel; workflow
    .github/workflows/build-mac.yml with the strict vtool minos check
    (FAILS if a value is empty/unparseable; limits Intel 10.13 /
    arm64 11.0), artifact name RetroVerbRM-macOS. Workflow YAML parses
    (verified with PyYAML).
  - LICENSE: AGPL-3.0 full text, copied from vst-simple-plate and
    verified identical (md5 eb1e647870add0502f8f010b19de32af for both).
    README licence section states Copyright (C) 2026 keiso and JUCE 8
    used under AGPLv3.
- 2026-12-02: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's _deps/juce-src,
    JUCE 8.0.10) because the git clone was very slow; the shipped
    CMakeLists still fetches JUCE 8.0.10 itself on GitHub Actions.
  - `cmake --build build` (Release, tests ON) succeeded with no errors:
    VST3 ("Retro Verb RM.vst3", .so 4.9 MB), Standalone ("Retro Verb RM",
    5.6 MB) and the RetroVerbRMTest harness all built. This is a code
    check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0):
    ALL 17 checks PASSED (final run; measured values below).
    - Room: Decay 0.5 s -> -60 dB tail 1.25 s; Decay 2.0 s -> 2.18 s
      (monotonic with Decay; the 0.5 s value measures long because the
      window-RMS method counts the density build-up - sanity range,
      same behaviour as Simple Plate). Peaks 0.077, finite.
    - Stereo decorrelation: diff RMS / output RMS = 1.41 (the value for
      uncorrelated equal-power channels).
    - NonLin (Decay 0.6 s): early-window RMS 0.0026, mid-Decay
      (0.28-0.48 s) RMS 0.0015 (0.58 x early - holds), after-cut
      (0.80-1.10 s) RMS 0.00000 (< 0.15 x mid - cuts). Peak 0.042.
    - Reverse (Decay 1.2 s): early (0.05-0.30 s) RMS 0.00015, late
      (0.90-1.15 s) RMS 0.0027 (18 x early - rises), after-cut
      (1.45-1.85 s) RMS 0.00000. Peak 0.014.
    - Ambience (Decay 0.4 s): head (0-0.10 s) RMS 0.0046, beyond Decay
      (0.75-1.05 s) RMS 0.00002 (< 0.10 x head). Peak 0.133.
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at unity, no
      reverb tail). All renders finite (no NaN/inf).
  - One real DSP bug was found and fixed during testing (not a test
    calibration error): the first Reverse run peaked at only 0.001
    because the swell gain (phase^1.8) peaks exactly when the tank has
    already decayed (~-20 dB at the end of a 1.2 s swell). RmReverb now
    compensates the tank's decay slope inside the Reverse swell
    (factor 10^(3.6 * phase * Decay / tankDecay), i.e. 1.2x the slope);
    after the fix the swell ends at window RMS 0.0037 in a direct DSP
    probe, comparable to a normal program's initial 0.0048, and the
    processor-level test passes with peak 0.014. No test thresholds
    were changed.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6 +
    row B 98 = 328, y 16..344. Selector row: 64+6+170+12+56+6+190+76
    (toggle) = 580 <= 648. Row A: Decay 200 + gap 12 + 3 x 145 = 647
    <= 648. Row B: 6 x 108 = 648 exactly. The Decay slider's text box
    (90x20, styled as the LED-style numeric seconds display) fits its
    200-wide column; row B text boxes 78 wide fit the 108-wide columns.
    Version label sits at y 364..378, below the content area (ends
    344), so it cannot overlap a knob. No overflow found.
- GitHub upload set for the new repo keiso2026/retro-verb-rm-plugin
  (repo path = local path below; everything else, including build/,
  configure.log, build.log, build2.log and build-test.log, is excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/RmReverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - ready for the parent agent to
  upload via the signed-in browser and run the Mac build. Local
  verification above is complete; do not treat the Mac build as done.
- DAW check by user: not yet.
