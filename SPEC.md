# ReviVerb RM - Specification v1.1

Status: v1.0 confirmed by user on 2026-12-02 ("recommended plan", with
the product name shortened at the user's request, because the
original name quoted the modelled hardware's model name verbatim
and was judged too close). v1.0.0 built and
uploaded 2026-12-03. v1.1.0 (section 10) implemented in source on
2026-12-03 and Mac-built the same day. On 2026-12-03 the user renamed
the whole series from "Retro Verb" to "ReviVerb" (existing products
use similar names), so this product is now "ReviVerb RM"; the rename
is applied in source only (version stays 1.1.0; plugin code, bundle
ID and state format unchanged).
Date: 2026-12-02 (v1.1 additions 2026-12-03)

## 1. Basic Information
- Name: ReviVerb RM
- Series: ReviVerb (reverb series, separate from the Simple series;
  called "Retro Verb" until the 2026-12-03 rename)
  - Other members: ReviVerb 224 (code RV24), ReviVerb 480
    (code RV48), ReviVerb QR (code RVQR)
- Type: Digital reverb effect in the style of an early-1980s
  hardware digital reverb. The original hardware is the sonic
  model only; its maker and model names appear neither in the
  product name / GUI nor in the public documentation.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RVRM
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.retroverbrm
- Repository (proposed): keiso2026/retro-verb-rm-plugin
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 (LICENSE file and README licence section, same as all
  other keiso plugins)

## 2. What is modelled from the original hardware
- The signature trait is reverb with a *shape*: unlike natural reverbs,
  some programs do not decay exponentially.
  - NonLin: the tail holds roughly level and then cuts off abruptly
    (the gated 1980s drum sound).
  - Reverse: the tail swells upward toward a peak and then cuts off.
  - Ambience: early reflections only, adding a sense of space around
    the source with almost no audible tail (for Foley, dialogue,
    percussion).
- Overall character: clearer outline and shorter, more controlled tails
  than ReviVerb 224; the tail sits in the mix with its shape intact
  rather than washing lushly. An acoustically accurate large hall is
  NOT a goal.
- Operation follows the hardware: select a program, then adjust mainly
  Decay plus filters.

Difference from ReviVerb 224: the 224 is darker, its tail moves with
exposed chorus modulation, and every program decays naturally. This
plugin has no chorus knob (modulation is internal and minimal only),
is slightly brighter, and its identity is the envelope-shaped programs
(NonLin / Reverse / Ambience).

Difference from Simple Plate: the plate is dense from the very start
and always decays naturally; this plugin varies density and envelope
shape per program.

## 3. DSP
- Normal programs (Ambience / Room / Hall / Plate): shared base of a
  program-specific early-reflection pattern plus a cross-coupled
  feedback tank; density, sizes and diffusion scaling switch per program.
- NonLin / Reverse: the same tank output passed through a
  program-specific envelope shaper (hold-and-cut for NonLin,
  swell-and-cut for Reverse). Not separate plugins.
- Internal bandwidth is tuned inside the tank, separately from the
  user-facing High Cut control.
- Modulation: internal, minimal only. No user knob (that is the 224's
  signature, kept separate on purpose).
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay
  (for NonLin / Reverse, the shaped length).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).
- Parameter-change behaviour (v1.1, common reverb fix): DSP parameter
  smoothing is 120 ms (Mix / Output / Bypass gain smoothing stays
  short). Pre-Delay never smooths its delay time; a change larger
  than ~1.5 ms crossfades between two static taps over 90 ms.
  A Program change dips the wet signal to zero over 50 ms, switches
  the tank tuning at the bottom, and fades back in over 50 ms.

## 4. Programs (v1.0: 6 programs)
Program changes switch not only the tank tuning but also the meaning
of Decay and the envelope shape of the tail. User parameter values are
kept as set.
- Ambience (Decay 0.1-1.5 s): early reflections centred, almost no tail
- Room (Decay 0.2-4.0 s, default program)
- Hall (Decay 0.5-12.0 s)
- Plate (Decay 0.3-8.0 s): higher density
- NonLin (Decay 0.05-1.0 s = gate length): holds level, then cuts off
- Reverse (Decay 0.1-2.5 s = swell length): rises to a peak, then cuts off

Not in v1.0: Echo / Delay programs, Freeze, the full 18 programs of
later hardware revisions, Vintage degradation (bit reduction / noise),
MIDI Learn.

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | 6 programs         | Room    | See section 4 |
| Decay        | Program-dependent (log) | 0.8 s | Main control; numeric seconds shown in GUI. For NonLin = gate length, for Reverse = swell length |
| Pre-Delay    | 0-250 ms           | 10 ms   | For Reverse, acts as the wait before the swell starts |
| High Decay   | 2-16 kHz equiv.    | 8 kHz   | High-frequency decay / darkness of the tail |
| Low Decay    | 0.5-2.0 x          | 1.0 x   | Low-frequency tail length multiplier |
| Diffusion    | 0-100 %            | 75 %    | Lower values sound grainier |
| Low Cut      | 20-500 Hz          | 60 Hz   | Input side |
| High Cut     | 4-20 kHz           | 14 kHz  | Slightly brighter than the 224 by design |
| Width        | 0-100 %            | 100 %   | |
| Mix          | 0-100 %            | 100 %   | Send use assumed (v1.1: was 30 % in v1.0.0) |
| Output       | -24 to +12 dB      | 0 dB    | |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

## 6. Presets (applied only on selection, program included)
- Init: Room, the defaults above
- 80s Drum NonLin: NonLin / Decay 0.35 s / Pre-Delay 0 ms
- Ambience Foley: Ambience / Decay 0.4 s / Mix 40 %
- Reverse Swell: Reverse / Decay 1.2 s
- Big Hall 84: Hall / Decay 5.0 s / Low Decay 1.3 x
- Added in v1.2 (12 factory presets in total): Vocal Plate
  (Plate / 1.8 s / Pre-Delay 40 ms / Low Cut 150 Hz / High Cut
  12 kHz), Snare Room (Room / 0.9 s / Pre-Delay 5 ms / Diffusion
  60 %), Tight Ambience (Ambience / 0.2 s / Width 70 %), Dark Hall
  (Hall / 3.5 s / High Decay 3 kHz / Low Decay 1.5 x / High Cut
  8 kHz), Bright Plate (Plate / 2.5 s / High Decay 14 kHz /
  Low Cut 100 Hz), Long Reverse (Reverse / 2.2 s / Pre-Delay
  20 ms), Big Gate (NonLin / 0.8 s / Diffusion 90 %)

## 7. GUI
- Title: "ReviVerb RM" only (no developer name, no original
  maker / model name). Header shows "REVIVERB" in white with "RM" in red
  (#e53224); subtitle "DIGITAL REVERBERATION
  SYSTEM" in small letterspaced grey under the title.
- v1.0 layout (superseded, see below): 680 x 380, Program ComboBox,
  knob rows, LED-styled Decay text box.
- v1.1 additions in the selector row: the A/B toggle and the preset
  menu described in section 10.
- Hardware-style redesign (user-approved mockup v7, implemented in
  the v1.1.0 source on 2026-12-03; DSP untouched):
  - Size: 1000 x 420 px. Flat near-black panel (#101011 background,
    #19191b inner panel), no extra decoration.
  - Header: title + subtitle left; right cluster = preset ComboBox
    (the v1.1 hand-managed menu), separate A and B buttons for the
    A/B comparison, on/off button with a red LED dot.
  - Program: 6 square black push-buttons ABOVE the display
    (ambience / room / hall / plate / nonlin / reverse, lowercase),
    each with a small LED bar near its top. The selected program's
    LED lights red AND its button background is one shade brighter
    (advice 1). Buttons drive the program parameter (the ComboBox is
    gone), so the Program wet fade applies as before.
  - Display: dark red-black inset panel, 8 value columns drawn as
    real 7-segment LED digits (custom component; unlit segments
    faintly visible - advice 3), red-orange with a subtle glow.
    Columns: Decay, Pre-Delay, Low Decay (lo decay ratio), High
    Decay (hi decay freq), Diffusion, Low Cut, High Cut, Width -
    each centred exactly over its knob. While a knob is dragged,
    its column is brighter and underlined (advice 2, via drag
    start/end). v1.2.1: each column also shows its unit in small
    grey text at the column's bottom-right (s / ms / x / kHz / % /
    Hz / kHz / %; the user found the bare numbers unclear), and
    the knob labels "filter lo / filter hi" were renamed to
    "lo decay ratio / hi decay freq" (they are not cut filters).
    Digit height is capped at 36.8 px (80% of the original 46 px
    cap; the user found the original digits too large - section 11).
    Panel size and column alignment are unchanged.
  - Knobs: 8 uniform small (64 px) silver knobs (custom LookAndFeel
    radial-gradient body, dark pointer), labels ONLY under the
    knobs (decay, pre-delay, lo decay ratio, hi decay freq,
    diffusion, lo cut, hi cut, width); no text boxes, no display
    labels beyond the unit marks above.
  - Right strip (#131315): mix knob centred on the display height,
    output knob aligned with the knob row; same silver style,
    labels under (mix, output). Each also has a mini 7-segment
    readout (same component, one column, ~12 px digits in a dimmer
    red #c23315; Mix as an integer %, Output in dB with one
    decimal; v1.2.1 adds the % / dB unit at each readout's
    bottom-right): above the mix knob (y 142..162) and below the output
    label (y 350..370) - the band between the two groups holds the
    mix label, so no readout fits there (section 11).
  - Version label: small grey, bottom-right, from the project
    version definition, as before.
  - Layout budget (verified arithmetically): outer padding 20 ->
    content 960 wide. Header right cluster 418 (LED 14 + power 52 +
    gap 12 + B 36 + gap 6 + A 36 + gap 14 + preset box 196 + gap 6
    + preset label 46), title area 542. (v1.2: the preset box is
    170 wide and an A->B copy button sits between A and B - A 34 +
    gap 4 + copy 26 + gap 4 + B 34; the cluster still ends at the
    power button, nothing overflows.) Panel x 20..980, y 82..394;
    content x 38..962 (924) = main 812 + gap 16 + strip 96. Buttons
    6 x 127 + 5 x 10 = 812. Display columns and knob columns share
    the edges i * 812 / 8, so centres align exactly; knob-to-knob
    clearance >= 37 px. Vertical: buttons 100..150, display
    164..240, knobs 258..322, labels 328..346, panel content ends
    376. Right strip content y 142..370 (mix readout 142..162,
    output readout 350..370) inside the strip's y 100..376, all
    centred on x 914. Version label y 398..412. No overflow.

## 8. Confirmed decisions (2026-12-02)
1. Name is ReviVerb RM, code RVRM. History: the user first
   shortened the name because the original quoted the modelled
   hardware's model name verbatim and was judged too close; on
   2026-12-03 the series name changed from "Retro Verb" to
   "ReviVerb" (existing products use similar names), giving
   "ReviVerb RM". The original maker / model names are not used
   in the product name / GUI or the public documentation.
2. Programs are the 6 listed in section 4 (not the full 18).
3. No Chorus knob; modulation is internal and minimal only.
4. No Echo / Delay / Freeze in v1.0.

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks with impulse input, including: NonLin tail holds
  and cuts within its Decay length, Reverse tail rises toward the end
  of its Decay length, Ambience has almost no tail beyond its Decay,
  bypass is dry-only with no tail, no divergence / NaN.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, NonLin / Reverse shape behaviour,
  ON/OFF click check) is still required after delivery; do not call the
  plugin finished before that confirmation.

## Pending change (recorded 2026-12-02, build in progress)
- Mix default is 30 % in the v1.0.0 build now in progress; do not interrupt
  the build for this. Per the user's standing preference (reverbs are used
  on sends, not inserts), the Mix default will be changed to 100 % in a
  later revision, together with other fixes.
- STATUS 2026-12-03: APPLIED in the v1.1.0 source (see section 10).
  Only the Init/default Mix changed; factory preset Mix values are
  unchanged (e.g. Ambience Foley stays 40 %).

## 10. v1.1.0 (source implemented 2026-12-03; Mac build done 2026-12-03)
Series-standard features, mirroring ReviVerb 480 v1.1
(ParameterSnapshot.h design, namespace rvrm):
- User presets: the current settings can be saved under a user-given
  name (all parameters except the preset selector itself). They appear
  in the same preset menu as the factory presets, below a separator,
  labelled "User: <name>". The menu also holds "Save as User
  Preset..." (asks for a name; an existing name asks for overwrite
  confirmation) and "Delete User Preset...". Storage: one JSON file
  per preset in the user's application data folder under
  keiso/ReviVerb RM/User Presets, so they persist across DAW
  restarts. No file IO on the audio thread.
- A/B comparison: two snapshots A and B. Edits are automatically kept
  in the currently selected side; one button toggles to the other side
  and restores its snapshot; an uninitialised side starts as a copy of
  the current settings. The A/B contents and the selected side are
  stored in the plugin state, so they survive DAW project save/load.
  State saved by v1.0.0 (without A/B data) loads with default
  (uninitialised) A/B slots.
- Mix default 100 % (Init/default only; see the pending memo above).
- Common reverb pending fix (recorded in PROGRESS.md 2026-12-03):
  Pre-Delay dual-tap crossfade (90 ms, taps static, fade starts when
  the change exceeds ~1.5 ms) instead of smoothed delay-time changes;
  other DSP parameters' smoothing lengthened to 120 ms; Program
  changes get a 50 ms + 50 ms wet fade.
- Project version bumped to 1.1.0; the GUI version label follows the
  project definition as before.
- Hardware-style GUI redesign implemented (see section 7): program
  push-buttons with LED bars, real 7-segment display with
  faint unlit segments and drag highlighting, uniform silver knobs,
  1000 x 420 window. Editor / look-and-feel only; DSP unchanged
  (all 28 tests still pass, thresholds untouched).

## 11. Post-v1.1.0 source fixes (2026-12-03, version stays 1.1.0)
Applied in source after the user tried the built v1.1.0; not yet
Mac-built (build happens on a separate instruction).

- Knob -> parameter -> DSP wiring audit: the user reported the
  reverb was audible but knob changes felt unclear. All 10 knobs
  were traced (SliderAttachment -> parameter ID -> processBlock ->
  RmReverb) and measured empirically at 48 kHz (contrasting
  settings, fixed impulse / noise / sine inputs). Result: NO wiring
  bug - every knob reaches the DSP and moves the output in the
  correct direction, including a live Decay turn mid-render
  (tail 1.48 s at 0.5 s -> 2.98 s after turning to 3.0 s). The
  unclear feel is explained by design, not by a defect:
  - Decay is clamped per program (section 4): in Room the knob's
    travel above 4.0 s (roughly the top 40% of the log-scale
    rotation) changes nothing - measured identical tails
    (3.83 s) at 4.0 s and 12.0 s. Ambience / NonLin / Reverse
    clamp even earlier.
  - Low Decay only moves the < 250 Hz band's decay (late low-band
    tail x1.3-x3.0 across the full range, high band unchanged),
    Diffusion only changes echo density (peak count +24%, no
    level/length change), Width only the stereo difference of the
    wet signal, Low Cut only energy near/below its cutoff. All
    four are subtle on material that does not exercise them.
- Mix / Output numeric readouts added in the right strip (see
  section 7): small, dim 7-segment values (Mix %, Output dB),
  live from the parameters.
- Main display digits reduced to 80% (height cap 46 -> 36.8 px);
  panel, columns and knob alignment unchanged.

## 12. v1.2.0 (source implemented 2026-12-03, not yet Mac-built)
- Factory presets 5 -> 12 (see section 6). The user's standing
  rule is 10+ presets per plugin; RM was below it. Plate, which
  had no preset at all, gained two.
- A -> B copy button (480 design, requested via the 480 chat for
  every plugin with A/B): a small arrow button between A and B.
  copyABSlotAtoB() folds the live edits into A when A is active
  (or initialises A from the current settings when unused), then
  mirrors A into B. The active side and the current sound never
  change; the copied B persists in the plugin state like any A/B
  content. Header layout: preset box narrowed 196 -> 170, A/B
  buttons 34 wide, copy button 26 wide between them; verified
  arithmetically, no overflow (window stays 1000 x 420).
- Local Linux build OK; test harness ALL 34 checks PASSED
  (28 previous + 3 A->B copy semantics + preset count and two
  preset-application checks), thresholds unchanged.
- Preset re-selection fix (folded in 2026-12-26, template
  pattern): the preset trigger is now a plain PresetMenuButton
  opening the editor's own PopupMenu (factory names read from
  the preset parameter, so the menu cannot drift - this also
  fixes presets 6-12 being unselectable and the display clamp
  at 5, leftovers from the 5-preset era), plus processor-side
  requestPresetReapply(). Re-selecting the shown preset now
  re-applies it; dismissing the menu changes nothing; the menu
  opens on every click. Editor-sequence checks added to the
  test harness (menu opens repeatedly, re-select restores
  values, dismiss is a no-op, A/B auto-keep unaffected).
- Public-text trademark scrub (2026-12-26): README / SPEC /
  PROGRESS / source comments no longer name the original
  hardware's maker or model (grep 0 hits); described
  generically as an early-1980s hardware digital reverb.
- Build artifact renamed RetroVerbRM-macOS -> ReviVerbRM-macOS
  (workflow zip name, upload name and path; contents unchanged).
