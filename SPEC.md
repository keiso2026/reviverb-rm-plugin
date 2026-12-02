# Retro Verb RM - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-02 ("recommended plan", with the
product name changed from "Retro Verb RMX16" to "Retro Verb RM" at the
user's request, because using "RMX16" verbatim in the title was judged
too close to the original product name). Not yet built.
Date: 2026-12-02

## 1. Basic Information
- Name: Retro Verb RM
- Series: Retro Verb (reverb series, separate from the Simple series)
  - Other members: Retro Verb 224 (code RV24, confirmed 2026-12-02,
    build scheduled 2026-12-03), Retro Verb 480 (code RV48, planned),
    Retro Verb QRS (code RVQR, planned)
- Type: Digital reverb effect (AMS RMX16 type). The product name and
  GUI do not use "AMS" or "RMX16" (trademark); AMS RMX16 is the sonic
  model only, mentioned only in this internal specification.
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

## 2. What is modelled from the AMS RMX16
- The signature trait is reverb with a *shape*: unlike natural reverbs,
  some programs do not decay exponentially.
  - NonLin: the tail holds roughly level and then cuts off abruptly
    (the gated 1980s drum sound).
  - Reverse: the tail swells upward toward a peak and then cuts off.
  - Ambience: early reflections only, adding a sense of space around
    the source with almost no audible tail (for Foley, dialogue,
    percussion).
- Overall character: clearer outline and shorter, more controlled tails
  than Retro Verb 224; the tail sits in the mix with its shape intact
  rather than washing lushly. An acoustically accurate large hall is
  NOT a goal.
- Operation follows the hardware: select a program, then adjust mainly
  Decay plus filters.

Difference from Retro Verb 224: the 224 is darker, its tail moves with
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
| Mix          | 0-100 %            | 30 %    | 100 % assumed for send use |
| Output       | -24 to +12 dB      | 0 dB    | |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

## 6. Presets (applied only on selection, program included)
- Init: Room, the defaults above
- 80s Drum NonLin: NonLin / Decay 0.35 s / Pre-Delay 0 ms
- Ambience Foley: Ambience / Decay 0.4 s / Mix 40 %
- Reverse Swell: Reverse / Decay 1.2 s
- Big Hall 84: Hall / Decay 5.0 s / Low Decay 1.3 x

## 7. GUI
- Title: "Retro Verb RM" only (no developer name, no "AMS", no "RMX16")
- Layout (series-consistent with Retro Verb 224): Program selector and
  a large Decay knob on the upper row, with an LED-style numeric
  seconds display for Decay; High Decay / Low Decay / Diffusion /
  Pre-Delay on the lower row; Mix / Output / Width and ON/OFF on the right
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 680 x 380 px (same as Retro Verb 224).
  Verify before delivery that no knob row or label overflows the window.

## 8. Confirmed decisions (2026-12-02)
1. Name is Retro Verb RM, code RVRM. The user changed the name from
   "Retro Verb RMX16" because using "RMX16" verbatim in the title was
   judged too close; "AMS" is also not used in the product name / GUI.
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
