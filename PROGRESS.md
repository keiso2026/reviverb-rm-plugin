# ReviVerb RM - progress notes

- 2026-12-02: v1.0.0 project created at ~/workspace/vst-retro-verb-rm/
  - Vendor keiso, manufacturer Keis, plugin code RVRM, bundle ID
    com.keiso.retroverbrm, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb RM" only - no original maker / model name, no
    vendor name in the GUI.
  - Spec confirmed by user the same day (name shortened at the
    user's request - the original quoted the hardware model name
    verbatim); spec in SPEC.md.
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

- 2026-12-03: Product renamed "Retro Verb RM" -> "ReviVerb RM"
  (SOURCE ONLY - GitHub upload / Mac build NOT done; they remain for
  a later, separately instructed build). The user renamed the whole
  series from "Retro Verb" to "ReviVerb" (existing products use
  similar names: Vermona Retroverb Lancet, GFS Retro Verb Classic;
  RE:Verb and RVerb were also considered and rejected). Version
  stays 1.1.0.
  - Changed: CMakeLists PRODUCT_NAME and the test target's
    JucePlugin_Name -> "ReviVerb RM" (plus the test-harness option
    description); GUI header title "RETRO VERB" -> "REVIVERB"
    (white) with "RM" still red - the two title labels were
    repositioned (title 20..170, RM at x 170) because "REVIVERB" is
    shorter than "RETRO VERB"; user preset folder
    userApplicationDataDirectory / keiso / "ReviVerb RM" /
    "User Presets" (ParameterSnapshot.h getUserPresetDirectory);
    SPEC.md and README.md now use the new name throughout (README
    history section records the rename); source comments updated.
  - Deliberately UNCHANGED: plugin code RVRM, manufacturer code
    Keis, bundle ID com.keiso.retroverbrm (DAW recognition
    preserved), parameter IDs, state format (v1.0.0 / v1.1.0 states
    still load), DSP behaviour, CMake project/target names
    (RetroVerbRM / RetroVerbRMTest - internal identifiers only),
    C++ class names (RetroVerbRmAudioProcessor etc.), the
    user-preset file format string "RetroVerbRMUserPreset" (never
    shown to the user; loadUserPreset does not check it, so old and
    new files stay interchangeable), and the GitHub repository name
    retro-verb-rm-plugin. No migration from the old preset folder:
    the user confirmed they have never saved a user preset.
  - Historical entries above keep the old name as the record of
    v1.0.0 / v1.1.0 at the time; this entry is the rename record.
  - Verification: local Linux build succeeded (exit 0; VST3
    "ReviVerb RM.vst3", Standalone "ReviVerb RM", RetroVerbRMTest
    all built; generated JuceHeader.h ProjectInfo::projectName is
    "ReviVerb RM", versionString still "1.1.0"). DSP test harness:
    ALL 28 checks PASSED, thresholds unchanged (the rename does not
    touch DSP; the fresh test binary contains "ReviVerb RM" and no
    "Retro Verb RM"). Grep of the tree (excluding build/ and logs):
    no current/user-visible "Retro Verb" remains - the only hits
    are the historical entries above, the rename records in SPEC.md
    / README.md, and this entry.

- 2026-12-03: Knob wiring audit + two GUI adjustments (SOURCE ONLY;
  version stays 1.1.0; GitHub upload / Mac build NOT done).
  Trigger: the user tried the built v1.1.0 and reported the reverb
  was audible but knob changes felt unclear, and asked whether the
  UI knobs are correctly connected to the internal parameters.
  - Audit method: static trace of all 10 SliderAttachments ->
    parameter IDs -> processBlock smoother reads -> RmReverb, plus
    an empirical measurement program (not shipped; built against
    the test target's objects) rendering fixed inputs at 48 kHz
    (impulse / white-noise burst / 100 Hz sine burst) at two
    contrasting settings per parameter, parameters set through the
    same setValueNotifyingHost path the attachments use.
  - Result: NO wiring bug. Every knob is connected correctly and
    moves the output in the correct direction:
    Decay tail-60dB 1.25 s (0.5 s) -> 3.03 s (3.0 s); Pre-Delay
    wet onset 0.005 s (0 ms) -> 0.205 s (200 ms); Low Decay
    ("filter lo") low-band (<250 Hz) late tail x1.32 (0.3-1.2 s
    window) to x2.95 (1.0-2.5 s) across x0.5 -> x2.0 with the high
    band essentially unchanged; High Decay ("filter hi") HF
    late/early ratio 0.019 (2 kHz) -> 0.079 (16 kHz); Diffusion
    echo-peak count 216 -> 267 (0 -> 100) with identical early
    RMS; Low Cut output RMS ratio 0.041 at 500 Hz vs 20 Hz on a
    100 Hz input; High Cut HF RMS x3.33 (4 kHz -> 20 kHz); Width
    diff/out ratio 0.000 (0, wet exactly mono) -> 1.415 (100);
    Mix tail RMS 0 -> 0.00031 -> 0.00062 (0/50/100, linear);
    Output total RMS ratio 0.251 at -12 dB (exact). A live Decay
    turn mid-render (0.5 -> 3.0 while running) moved the next
    impulse's tail from 1.48 s to 2.98 s, so live knob moves reach
    the DSP through the 120 ms smoothing as designed.
  - Why the changes can feel unclear (design, not a defect):
    Decay is clamped per program - in Room, settings of 4.0 s and
    12.0 s measured identical tails (3.83 s), i.e. roughly the top
    40% of the knob's log-scale travel is dead in Room (Ambience /
    NonLin / Reverse clamp even earlier). Low Decay, Diffusion,
    Width and Low Cut are band- or texture-limited by design and
    stay subtle on material that does not exercise them.
  - GUI change (a): Mix / Output mini readouts. SevenSegmentDisplay
    generalised (runtime column count, digit-height cap, lit
    colour); the main display keeps 8 columns, the two new
    readouts use 1 column with a dimmer lit colour (#c23315) and
    ~12.4 px digits. Mix shows an integer %, Output dB with one
    decimal (with a -0.0 guard), updated in updateDisplayValues()
    at the existing 10 Hz timer. Placement preserves both knob
    alignments exactly: mix readout (88 x 20, centred x 914)
    y 142..162 above the mix knob (centre still 202 = display
    centre); output readout y 350..370 below the output label
    (the band between the groups holds the mix label, so no
    readout fits there); output knob still y 258..322 on the knob
    row, labels unchanged. Window stays 1000 x 420; strip content
    now y 142..370 inside y 100..376. No overflow.
  - GUI change (b): main display digits at 80% - the digit height
    cap in SevenSegmentDisplay for the main display drops from
    46 px to 36.8 px (setMaxDigitHeight). Panel, column edges and
    knob centres unchanged; the longest values (e.g. "14.0") still
    fit their 101 px columns at full 80% size (~77 px wide).
  - Files changed: Source/PluginEditor.h (SevenSegmentDisplay
    generalisation + two readout members), Source/PluginEditor.cpp
    (readout setup, updateDisplayValues, resized, layout comment),
    SPEC.md (section 7 + new section 11), README.md (screen
    section + history entry), PROGRESS.md (this entry). DSP and
    processor sources untouched.
  - Verification: local Linux build succeeded (VST3 / Standalone /
    RetroVerbRMTest all built; the build ran slowly because three
    sibling plugin builds shared the VM). DSP test harness:
    ALL 28 checks PASSED, thresholds unchanged. The audit
    measurements above were re-run against the rebuilt objects
    and reproduced identically.

## 2026-12-03 - v1.2.0 source: 12 factory presets + A->B copy button
- User asked which plugins are below the 10+ preset rule and to
  top up RM. Factory presets 5 -> 12: Vocal Plate, Snare Room,
  Tight Ambience, Dark Hall, Bright Plate, Long Reverse, Big
  Gate (partial-application style, same as the existing five;
  every Decay value respects its program's clamp range).
- A->B copy button added per the 480 chat's relayed instruction
  (480 v1.2 design): arrow button between A and B in the header;
  copyABSlotAtoB() in the processor; preset box narrowed to fit,
  header arithmetic re-verified, no overflow.
- Version bumped to 1.2.0 (v1.1.0 is already released, so new
  features cannot ship under it). Local Linux build OK (note:
  /tmp is a 512 MB tmpfs and filled up during LTO; builds now run
  in ~/workspace/.build-tmp). Test harness: ALL 34 checks PASSED
  (28 + 3 copy semantics + 3 preset checks), thresholds unchanged.
- NOT pushed to GitHub, NOT Mac-built - awaiting instruction.

## 2026-12-10 - Pending for next update: preset re-selection fix

- User decision (2026-12-10): port the preset re-selection fix
  (corrected pattern in ReviDrum V v1.2.2) into this plugin as part of its
  NEXT update. Do NOT rebuild or release for this fix alone.
- Defect: re-selecting the currently displayed preset does
  nothing - the ComboBox suppresses the change notification
  when the selected id is unchanged, and the processor's
  preset-apply poll skips unchanged selector values - so after
  tweaking knobs there is no way to re-apply the shown preset.
- Fix pattern (CORRECTED 2026-12-10): editor-side plain
  button trigger (PresetMenuButton -> openPresetMenu() showing
  the editor's own PopupMenu) plus processor-side
  requestPresetReapply() honoured by the apply poll, as
  implemented in ReviDrum V v1.2.2 and now in the shared
  template (~/workspace/vst-template/, see TEMPLATE-NOTES.md).
  Do NOT use the earlier v1.2.1 PresetComboBox showPopup()
  override: it latches JUCE ComboBox's private menuActive
  flag, so the menu opens only once (user-reported in DAW).
- Registration only: no source changes, no version bump.

## Pending for next update (recorded 2026-12-11, user request)
- README install section: Automator folder-action explanation added
  locally (auto-remove quarantine on copy into VST3/Components).
  Include README.md in the next GitHub upload/build; no standalone
  rebuild or upload for this alone.


## 元ネタ固有名詞のぼかし（保留・2026-12-13）

- 次回のソース修正・ビルド・GitHub反映のタイミングで、README.md / SPEC.md / PROGRESS.md / ソース・テスト内コメントに残る元ネタ実機の固有名詞を、一般的な表現へぼかすか削除する（ユーザー指示 2026-12-13）。この作業だけのための単独アップロード・単独ビルドはしない。→ 2026-12-26 の v1.2.0 ビルドで実施済み（grep 0件を確認）。
- 型番だけの表記（オペアンプ型番、テープ型番など）はそのままでよい。ハース効果・Dattorro型のような学術・一般用語も残す。
- 免責文でメーカー名を挙げる形も対象。製品名・プラグインコード・バンドルID・パラメーターID・保存形式は変えない。

## Pending - at next build (noted 2026-12-14)
- Rename the build artifact RetroVerbRM-macOS -> ReviVerbRM-macOS (user rule 2026-12-14:
  renamed plugins' artifact names follow the new product name, past
  and future; fold into the next build, no standalone rebuild).
  Edit .github/workflows/build-mac.yml: the ditto zip name, the
  upload-artifact name, and the artifact path. Also update
  README/PROGRESS artifact-name mentions if any. Plugin contents
  unchanged.

## 2026-12-26 - v1.2.0 build: pending items folded in
- User instructed the Mac build. Folded in all registered
  pending items: preset re-selection fix (template pattern -
  PresetMenuButton + editor PopupMenu + requestPresetReapply;
  factory names now read from the preset parameter, which also
  fixes presets 6-12 being unselectable and the display clamp
  at 5 left over from the 5-preset era), public-text trademark
  scrub (README/SPEC/PROGRESS/source comments, grep 0 hits),
  artifact rename RetroVerbRM-macOS -> ReviVerbRM-macOS
  (workflow), README Automator explanation (already local).
- Local Linux build OK; test harness ALL 41 checks PASSED
  (34 previous + 7 editor-sequence: menu opens repeatedly,
  re-select restores values, dismiss is a no-op, A/B auto-keep
  unaffected), thresholds unchanged. UI capture checked: preset
  box shows "Init" with chevron, A / > / B row intact, no
  overflow / overlap / clipped labels, v1.2.0 bottom-right.
- GitHub: 13 files uploaded via browser in 4 folder commits
  (ddcd082 root / 5abc1df Source / f7a9271 Test / 5b38ad7
  workflow; LICENSE identical so no diff). Actions Run #14
  SUCCESS (11m 3s total, build job 8m 26s):
  https://github.com/keiso2026/reviverb-rm-plugin/actions/runs/51885669089
  Artifact ReviVerbRM-macOS 12.6 MB. vtool minos displayed for
  VST3 / AU / Standalone: Intel 10.13 / Apple Silicon 11.0 -
  verified. DAW check pending.

## v1.2.1 source (2026-12-26, unbuilt)
- User asked for units on the numeric display (bare numbers did not
  say what they measure) and picked mockup A: small grey unit at
  the bottom-right of each display column (s / ms / x / kHz / % /
  Hz / kHz / %), % in the mix readout, dB in the output readout.
  SevenSegmentDisplay gained setColumnUnit / setUnitStyle; unit is
  drawn last so it stays readable over the drag underline.
- Knob labels "filter lo / filter hi" renamed to
  "lo decay ratio / hi decay freq" (user pointed out they read as
  cut filters; ratio = low-band decay-time multiplier, freq =
  high-band decay frequency). Parameter IDs/names unchanged.
- Version 1.2.1 (CMakeLists + test/capture version strings).
  SPEC/README updated. Local Linux build OK, tests ALL PASSED
  (41 checks), UI capture checked (units/labels/version, no
  overflow or overlap). Note: the capture tool does not truncate
  an existing ui-capture.png - delete it before re-running or the
  old image survives. Mac build not yet instructed.
