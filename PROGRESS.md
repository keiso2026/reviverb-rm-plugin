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
- GitHub upload / Mac build: DONE 2026-12-03.
  - Repo keiso2026/retro-verb-rm-plugin (Public) created; all 13 files
    above uploaded in 4 commits (root 14ba417 "Initial Retro Verb RM
    v1.0.0", Source e0cf726, Test 726950c, workflow 77f7e9d) and
    verified on the repo page, LICENSE present.
  - Actions Run #1 succeeded (macos-15-intel, 9m36s, triggered
    2026-12-02 23:56 JST):
    https://github.com/keiso2026/retro-verb-rm-plugin/actions/runs/46908482420
  - vtool minos, all values actually displayed (not blank):
    VST3 Intel 10.13 / arm64 11.0; AU Intel 10.13 / arm64 11.0;
    Standalone the same.
  - Artifact RetroVerbRM-macOS, 12.2 MB, confirmed to contain both
    VST3 ("Retro Verb RM.vst3") and AU ("Retro Verb RM.component").
  - Note: Mix default is 30 % in this v1.0.0 build, per the spec as
    confirmed at build start. Changing the reverb Mix default to
    100 % (user rule, 2026-12-02, send use) is recorded as a pending
    memo in SPEC.md section 10 and will be applied with other fixes
    in a later build; no rebuild for that change alone.
- DAW check by user: not yet.

- 2026-12-03: PENDING common reverb fix (reported on Retro Verb 224,
  user decision: no rebuild for this alone; apply at the next build).
  Moving a parameter quickly (esp. Pre-Delay) produces a brief
  smeared / pitchy artefact. At the next build: (1) Pre-Delay uses a
  dual-tap crossfade (80-100 ms, taps static, fade starts when the
  change exceeds ~1-2 ms) instead of smoothing the delay time;
  (2) other parameters' smoothing lengthened to 100-150 ms;
  (3) Program change gets a short wet fade (50-100 ms).
  Full details in ~/workspace/vst-retro-verb-224/PROGRESS.md.
  STATUS 2026-12-03: APPLIED in the v1.1.0 source below.

- 2026-12-03: v1.1.0 (SOURCE ONLY - GitHub upload / Mac build NOT
  done, per instruction; they remain for a later, separately
  instructed build).
  - User presets + A/B comparison, mirroring the Retro Verb 480 v1.1
    design (its ParameterSnapshot.h, adapted: namespace rvrm, format
    string "RetroVerbRMUserPreset", preset folder "Retro Verb RM";
    one deliberate addition vs 480: directory-taking overloads of the
    file functions so the test harness can use a temp directory).
    Note: in the 480 tree the processor-side snapshot / A/B methods
    and the header exist, but its editor UI, its A/B state
    persistence and its processBlock dual-tap code were not yet
    implemented there; RM implements those parts per the v1.1
    requirements, following the field names/comments already present
    in 480's PluginProcessor.h.
    - New file Source/ParameterSnapshot.h: ParameterSnapshot (all
      parameters except the preset selector), JSON serialisation,
      user preset files under userApplicationDataDirectory / keiso /
      "Retro Verb RM" / "User Presets" (one JSON per preset, name
      sanitised as in 480).
    - Processor: captureParameterSnapshot / applyParameterSnapshot,
      saveUserPreset / loadUserPreset / deleteUserPreset /
      getUserPresetNames / userPresetExists (message thread only; no
      file IO on the audio thread). A/B: abSlotA / abSlotB /
      activeABSlot with 480's setActiveABSlot semantics (auto-keep
      outgoing edits; uninitialised incoming slot starts as a copy).
    - State: getStateInformation auto-keeps the current settings
      into the active slot, then stores abActiveSlot / abSlotA /
      abSlotB (JSON) as attributes on the APVTS state XML.
      setStateInformation restores them when present; v1.0.0 state
      (no attributes) loads with uninitialised slots, A active.
    - Editor: the preset ComboBox is no longer APVTS-attached; it is
      one menu holding factory presets (IDs 1-5), a separator, user
      presets as "User: <name>" (IDs 1000+), a separator, and
      "Save as User Preset..." / "Delete User Preset..." (IDs
      9001/9002). Save asks for a name in an AlertWindow; an existing
      name asks for overwrite confirmation; Delete picks a name from
      a popup menu, then asks for confirmation. A/B toggle TextButton
      ("A/B: A" / "A/B: B") in the selector row; its label also
      follows state loads via the editor timer.
  - Mix default 30 % -> 100 % (parameter default and the Init preset
    only; Ambience Foley's Mix 40 % and all other factory preset
    values unchanged).
  - Pending common reverb fix applied: Pre-Delay dual-tap crossfade
    (90 ms, both taps static, fade starts when the target differs
    from the tap in use by > 1.5 ms; a mid-fade target change
    restarts the fade from the tap position reached); DSP parameter
    smoothing lengthened to 120 ms (Decay / High Decay / Low Decay /
    Diffusion / Low Cut / High Cut / Width; Mix / Output stay 20 ms
    and Bypass 40 ms, as in 480); Program change wet fade 50 ms out
    + 50 ms in, tank tuning switched at the bottom (dspProgram /
    pendingProgram as in 480's header design).
  - Version 1.0.0 -> 1.1.0 in CMakeLists (project VERSION, test app
    VERSION, test JucePlugin_VersionString). Verified the GUI label
    chain: generated JuceHeader.h has ProjectInfo::versionString
    "1.1.0", and the editor label reads ProjectInfo::versionString.
  - Local Linux build: configure + build succeeded (exit 0; VST3
    .so 5.2 MB, Standalone 5.9 MB, RetroVerbRMTest all built; only
    warnings are the lto-wrapper serial-compilation notes). Build
    environment notes: the local JUCE source is reused via
    FETCHCONTENT_SOURCE_DIR_JUCE as before; the missing X11 RandR /
    Xinerama dev headers come from ~/workspace/x11-headers via
    CPLUS_INCLUDE_PATH (environment only, CMakeLists unchanged);
    parallel builds were OOM-killed on this 6 GB VM, the successful
    run used -j1.
  - DSP sanity test: ALL 28 checks PASSED, thresholds unchanged.
    The 16 pre-existing DSP checks pass with values essentially
    identical to v1.0.0: Room 0.5 s tail 1.25 s / 2.0 s tail 2.18 s,
    peaks 0.067 / 0.077, diff/out 1.41; NonLin early 0.0026 / mid
    0.0015 / after 0.00000; Reverse early 0.00015 / late 0.0027 /
    after 0.00000, peak 0.014; Ambience head 0.0045 / after 0.00002,
    peak 0.119 (v1.0.0: 0.133 - slightly lower because a program set
    after prepareToPlay now goes through the new wet fade; well
    inside the unchanged thresholds); Bypass peak 1.000, tail
    0.03 s. (PROGRESS for v1.0.0 said "17 checks"; the harness in
    fact has 16 DSP check() calls - 6 Room + 3 NonLin + 3 Reverse +
    2 Ambience + 2 Bypass. All of them pass.)
    New v1.1 checks (12, all PASS): A/B starts on A; uninitialised B
    starts as a copy and A is auto-kept; switching back restores A
    and B's edits are auto-kept; switching to B restores its
    snapshot; state round-trip restores parameters; state round-trip
    restores A/B slots + active side; v1.0.0-style state (plain APVTS
    XML, no A/B attributes) loads its values; v1.0.0-style state
    defaults A/B gracefully; user preset file save / listing / load
    (identical snapshot) / delete round-trip in a temp directory.
  - GUI layout re-verified arithmetically (window 680x380, padding
    16 -> content 648x348, y 16..344): vertical unchanged - title 30
    + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6 + row B
    98 = 328, y 16..344; version label y 364..378 below the content.
    Selector row now: ON toggle 76 from the right; remaining 572 =
    Program label 64 + gap 6 + combo 170 + gap 12 + Preset label 56
    + gap 6 + preset combo 182 (was 190) + gap 8 + A/B button 64 =
    568 <= 572. Row A: Decay 200 + gap 12 + 3 x 145 = 647 <= 648.
    Row B: 6 x 108 = 648 exactly. No overflow.
  - SPEC.md updated (v1.1 status, section 3 DSP notes, Mix default
    100 %, section 7 selector-row budget, pending memo marked
    applied, new section 10). README.md updated (Mix default,
    user preset / A/B usage sections, project layout, v1.1.0
    history entry).
  - GitHub upload set gains one file vs v1.0.0: Source/
    ParameterSnapshot.h (14 files total when the upload happens).
  - 2026-12-03 (later): hardware-style GUI redesign implemented in
    the v1.1.0 source (user-approved mockup v7 + all three advice
    items). Editor / look-and-feel only; no DSP changes. GitHub
    upload / Mac build still NOT done.
    - Window 680x380 -> 1000x420. Flat near-black (#101011 bg,
      #19191b panel, #131315 right strip), no decoration.
    - Header: "RETRO VERB" (white) + "RM" (red #e53224), subtitle
      "DIGITAL REVERBERATION SYSTEM" small letterspaced grey;
      right cluster: preset ComboBox (unchanged v1.1 hand-managed
      menu incl. user presets + Save/Delete), separate A and B
      buttons (active side styled, follows getActiveABSlot via the
      timer), on/off TextButton + red LED dot (bypass parameter
      remains the source of truth).
    - Program ComboBox replaced by 6 square push-buttons above the
      display (ambience/room/hall/plate/nonlin/reverse), custom
      LookAndFeel drawing: LED bar near the top; selected = red LED
      + one-shade-brighter background (advice 1). Buttons set the
      program parameter through begin/endChangeGesture, so the
      50 ms + 50 ms wet fade triggers exactly as before; toggle
      states are re-synced from the parameter in the timer (preset /
      A/B driven program changes show up too).
    - Display: new SevenSegmentDisplay component (in PluginEditor.h)
      drawing real 7-segment digits from segment patterns, unlit
      segments at 7 % alpha (advice 3), red-orange #ff421f with a
      glow pass. 8 columns (Decay, Pre-Delay, filter lo = Low
      Decay, filter hi = High Decay, Diffusion, Low Cut, High Cut,
      Width) formatted from the raw parameters (s / ms / x / kHz /
      % / Hz / kHz / %) and refreshed by the existing 10 Hz timer.
      Dragging a knob highlights its column (brighter digits +
      underline) via onDragStart/onDragEnd (advice 2).
    - Knobs: all 10 attachments unchanged; sliders are now NoTextBox
      with labels only underneath. Custom HardwareLookAndFeel
      drawRotarySlider: silver radial-gradient body, dark rim and
      pointer. 8 uniform 64 px knobs under the display (decay,
      pre-delay, filter lo, filter hi, diffusion, lo cut, hi cut,
      width); mix (centred on the display) and output (on the knob
      row) in the right strip, same style.
    - Layout verified arithmetically (see SPEC.md section 7 for
      the full budget): header cluster 418 of 960; buttons
      6 x 127 + 5 x 10 = 812 = main width; display and knob
      columns share edges i * 812 / 8 so centres align exactly;
      knob clearance >= 37 px; vertical buttons 100..150 /
      display 164..240 / knobs 258..322 / labels 328..346 inside
      panel content ending 376; version label y 398..412,
      bottom-right, still from ProjectInfo::versionString.
    - Local Linux build succeeded (exit 0; only pre-existing
      warnings). DSP test harness: ALL 28 checks PASSED,
      thresholds unchanged (the redesign does not touch DSP).
