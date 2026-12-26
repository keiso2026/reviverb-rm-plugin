#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// RmReverb - digital reverb in the style of the classic early-1980s
// Early-1980s hardware digital reverb (sonic model only; no
// affiliation). Original implementation.
//
// Structure (shared base, program-dependent behaviour per SPEC.md):
//   input -> one-pole bandwidth limit -> tapped early-reflection line
//          + 4 series diffusion allpasses
//          -> cross-coupled feedback tank (two branches, Dattorro-style
//             topology in the public-domain sense of Schroeder/Moorer
//             reverberator design)
//   Stereo outputs are sums of taps on the tank delays plus the stereo
//   early reflections.
//
// Programs:
//   0 Ambience - early reflections centred, tank level low and its decay
//                shortened, so there is almost no tail beyond Decay.
//   1 Room     - natural exponential decay.
//   2 Hall     - natural decay, larger effective size (longer loop gain
//                scaling via Decay up to 12 s).
//   3 Plate    - natural decay, higher density (diffusion boosted).
//   4 NonLin   - envelope-shaped: the tank runs with a much longer
//                internal decay so the output holds roughly level, and
//                a gate (triggered by the input transient) cuts the wet
//                output off at Decay (the gate length).
//   5 Reverse  - envelope-shaped: the gate gain swells as phase^1.8
//                across Decay (the swell length) and then cuts off.
//
// Decay ranges are program-dependent and clamped in effectiveDecay().
// High Decay is a one-pole lowpass in each feedback path (high
// frequencies decay faster). Low Decay scales the -60 dB time of the
// low band (< ~250 Hz) only. Modulation is internal and minimal only
// (a few samples at sub-audio rates); there is no chorus knob.
class RmReverb
{
public:
    enum Program { Ambience = 0, Room, Hall, Plate, NonLin, Reverse, NumPrograms };

    static float decayRangeMin (int program)
    {
        switch (program)
        {
            case Ambience: return 0.10f;
            case Room:     return 0.20f;
            case Hall:     return 0.50f;
            case Plate:    return 0.30f;
            case NonLin:   return 0.05f;
            case Reverse:  return 0.10f;
            default:       return 0.20f;
        }
    }
    static float decayRangeMax (int program)
    {
        switch (program)
        {
            case Ambience: return 1.5f;
            case Room:     return 4.0f;
            case Hall:     return 12.0f;
            case Plate:    return 8.0f;
            case NonLin:   return 1.0f;
            case Reverse:  return 2.5f;
            default:       return 4.0f;
        }
    }

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0.0 ? sampleRate : 44100.0;
        const double scale = fs / 29761.0;
        auto scaled = [scale] (double base)
        {
            return std::max (1, (int) std::lround (base * scale));
        };

        inAP1.prepare (scaled (142));
        inAP2.prepare (scaled (107));
        inAP3.prepare (scaled (379));
        inAP4.prepare (scaled (277));

        modAPA.prepare (scaled (672));
        delayA1.prepare (scaled (4453));
        apA.prepare (scaled (1800));
        delayA2.prepare (scaled (3720));

        modAPB.prepare (scaled (908));
        delayB1.prepare (scaled (4217));
        apB.prepare (scaled (2656));
        delayB2.prepare (scaled (3163));

        loopSamplesA = scaled (672 + 4453 + 1800 + 3720);
        loopSamplesB = scaled (908 + 4217 + 2656 + 3163);

        // Early-reflection line: 1.2 s is far more than the longest tap.
        erLine.prepare ((int) std::ceil (1.2 * fs));

        modDepthSamples = (float) (2.0 * scale); // minimal internal modulation
        reset();
        updateParameters (program, decaySeconds, dampingHz, bassDecay, diffusionPercent);
    }

    void reset()
    {
        inAP1.reset(); inAP2.reset(); inAP3.reset(); inAP4.reset();
        modAPA.reset(); delayA1.reset(); apA.reset(); delayA2.reset();
        modAPB.reset(); delayB1.reset(); apB.reset(); delayB2.reset();
        erLine.reset();
        inputLpState = 0.0f;
        dampStateA = dampStateB = 0.0f;
        bassStateA = bassStateB = 0.0f;
        feedbackA = feedbackB = 0.0f;
        lfoPhaseA = 0.0f;
        lfoPhaseB = 0.25f;
        shapeActive = false;
        shapeCounter = 0;
        shapeGain = 0.0f;
        triggerCooldown = 0;
    }

    float effectiveDecay() const
    {
        return std::clamp (decaySeconds, decayRangeMin (program), decayRangeMax (program));
    }

    // Called once per block from the processor (values already smoothed).
    void updateParameters (int newProgram, float newDecaySeconds, float newDampingHz,
                           float newBassDecay, float newDiffusionPercent)
    {
        const bool programChanged = newProgram != program;
        program      = std::clamp (newProgram, 0, NumPrograms - 1);
        decaySeconds = newDecaySeconds;
        dampingHz    = std::clamp (newDampingHz, 2000.0f, 16000.0f);
        bassDecay    = std::clamp (newBassDecay, 0.5f, 2.0f);
        diffusionPercent = std::clamp (newDiffusionPercent, 0.0f, 100.0f);
        if (programChanged) { shapeActive = false; shapeGain = 0.0f; }

        const float dec = effectiveDecay();
        // Internal tank decay: shaped programs run long so the envelope,
        // not the natural decay, defines the shape. Ambience runs short.
        float tankDecay = dec;
        if (program == Ambience) tankDecay = dec * 0.5f;
        if (program == NonLin)   tankDecay = std::max (dec * 4.0f, 2.0f);
        if (program == Reverse)  tankDecay = std::max (dec * 3.0f, 2.0f);
        tankDecay = std::max (tankDecay, 0.05f);
        tankDecaySeconds = tankDecay;

        const double loopTimeA = loopSamplesA / fs;
        const double loopTimeB = loopSamplesB / fs;
        gainA     = loopGain (loopTimeA, tankDecay);
        gainB     = loopGain (loopTimeB, tankDecay);
        gainBassA = loopGain (loopTimeA, tankDecay * bassDecay);
        gainBassB = loopGain (loopTimeB, tankDecay * bassDecay);

        dampCoeff = 1.0f - std::exp (-2.0f * pi * dampingHz / (float) fs);
        bassCoeff = 1.0f - std::exp (-2.0f * pi * 250.0f / (float) fs);
        inputLpCoeff = 1.0f - std::exp (-2.0f * pi * 12000.0f / (float) fs);

        const float diff = diffusionPercent / 100.0f;
        const float plateBoost = program == Plate ? 0.08f : 0.0f;
        inGain1 = 0.30f + 0.45f * diff + plateBoost;
        inGain2 = 0.30f + 0.40f * diff + plateBoost;
        tankApGain = 0.35f + 0.30f * diff;

        erLevel   = program == Ambience ? 1.00f : program == Room ? 0.50f
                  : program == Reverse  ? 0.15f : program == NonLin ? 0.30f : 0.40f;
        tankLevel = program == Ambience ? 0.30f : program == Plate ? 1.05f : 1.0f;

        shapeLengthSamples = std::max (1, (int) std::lround (dec * fs));
    }

    // One sample of the (mono-summed, pre-delayed) input in, stereo wet out.
    inline void process (float input, float& outL, float& outR)
    {
        inputLpState += inputLpCoeff * (input - inputLpState);
        const float in = inputLpState;

        // --- Envelope shaper trigger (NonLin / Reverse only) ---
        const bool shaped = program == NonLin || program == Reverse;
        if (triggerCooldown > 0) --triggerCooldown;
        if (shaped && ! shapeActive && triggerCooldown == 0 && std::abs (in) > 0.01f)
        {
            shapeActive = true;
            shapeCounter = 0;
        }

        // --- Early reflections ---
        erLine.push (in);
        float erL = 0.0f, erR = 0.0f;
        earlyReflections (erL, erR);

        // --- Diffusion ---
        float diffused = in;
        diffused = inAP1.process (diffused, inGain1);
        diffused = inAP2.process (diffused, inGain1);
        diffused = inAP3.process (diffused, inGain2);
        diffused = inAP4.process (diffused, inGain2);

        // --- Tank (outputs read before this sample's feedback update) ---
        float tankL = tapsLeft();
        float tankR = tapsRight();

        lfoPhaseA += 0.11f / (float) fs; if (lfoPhaseA >= 1.0f) lfoPhaseA -= 1.0f;
        lfoPhaseB += 0.17f / (float) fs; if (lfoPhaseB >= 1.0f) lfoPhaseB -= 1.0f;
        const float modA = modDepthSamples * std::sin (2.0f * pi * lfoPhaseA);
        const float modB = modDepthSamples * std::sin (2.0f * pi * lfoPhaseB);

        float a = modAPA.processModulated (diffused + feedbackB, 0.7f, modA);
        a = delayA1.process (a);
        a = apA.process (a, tankApGain);
        a = delayA2.process (a);
        feedbackA = feedbackFilter (a, dampStateA, bassStateA, gainA, gainBassA);

        float b = modAPB.processModulated (diffused + feedbackA, 0.7f, modB);
        b = delayB1.process (b);
        b = apB.process (b, tankApGain);
        b = delayB2.process (b);
        feedbackB = feedbackFilter (b, dampStateB, bassStateB, gainB, gainBassB);

        float wetL = erL * erLevel + tankL * tankLevel;
        float wetR = erR * erLevel + tankR * tankLevel;

        // --- Envelope shaping ---
        if (shaped)
        {
            float target = 0.0f;
            if (shapeActive)
            {
                const float phase = (float) shapeCounter / (float) shapeLengthSamples;
                if (program == NonLin)
                    target = phase < 0.90f ? 1.0f : 1.0f - (phase - 0.90f) / 0.10f;
                else // Reverse: swell toward the peak at the end of Decay.
                     // The tank itself has already decayed by the time the
                     // swell peaks, so compensate its -60 dB slope (full
                     // compensation is at most 10x, at phase == 1): like a
                     // reversed tape tail, the swell must end at a level
                     // comparable to a normal reverb hit, not far below it.
                    target = std::pow (phase, 1.8f)
                           * std::pow (10.0f, 3.6f * phase * effectiveDecay() / tankDecaySeconds);
                ++shapeCounter;
                if (shapeCounter >= shapeLengthSamples)
                {
                    shapeActive = false;
                    target = 0.0f;
                    triggerCooldown = (int) (0.02 * fs); // 20 ms retrigger guard
                }
            }
            // Smooth the gain a little (the designed cut is ~10% of Decay
            // for NonLin and instantaneous-by-design for Reverse, smoothed
            // over ~1 ms here to avoid a click).
            const float coeff = target < shapeGain ? 0.35f : 0.08f;
            shapeGain += coeff * (target - shapeGain);
            if (! shapeActive && shapeGain < 0.001f) shapeGain = 0.0f;
            wetL *= shapeGain;
            wetR *= shapeGain;
        }

        outL = wetL;
        outR = wetR;
    }

private:
    static constexpr float pi = 3.14159265358979323846f;

    static float loopGain (double loopTimeSeconds, double decaySeconds)
    {
        return (float) std::pow (10.0, -3.0 * loopTimeSeconds / decaySeconds);
    }

    float feedbackFilter (float x, float& dampState, float& bassState,
                          float gain, float gainBass) const
    {
        dampState += dampCoeff * (x - dampState);
        const float damped = dampState;
        bassState += bassCoeff * (damped - bassState);
        const float low  = bassState;
        const float high = damped - low;
        return low * gainBass + high * gain;
    }

    struct DelayLine
    {
        void prepare (int lengthSamples)
        {
            len = std::max (1, lengthSamples);
            buffer.assign ((size_t) len + 4, 0.0f);
            writePos = 0;
        }
        void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        int length() const { return len; }
        inline void push (float x)
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % len;
        }
        inline float read (float d) const
        {
            const int d0 = (int) std::floor (d);
            const float frac = d - (float) d0;
            const float s0 = readInt (d0);
            if (frac <= 0.0f) return s0;
            return s0 + frac * (readInt (d0 + 1) - s0);
        }
        inline float readInt (int d) const
        {
            int idx = (writePos - 1 - d) % len;
            if (idx < 0) idx += len;
            return buffer[(size_t) idx];
        }
        inline float tap (float fraction) const
        {
            return readInt ((int) ((float) len * fraction));
        }
        inline float process (float x)
        {
            const float out = readInt (len - 1);
            push (x);
            return out;
        }
        std::vector<float> buffer;
        int len = 1;
        int writePos = 0;
    };

    struct Allpass
    {
        void prepare (int lengthSamples) { line.prepare (lengthSamples); }
        void reset() { line.reset(); }
        inline float process (float x, float g)
        {
            const float delayed = line.readInt (line.length() - 1);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        inline float processModulated (float x, float g, float modSamples)
        {
            const float d = std::clamp ((float) line.length() - 1.0f + modSamples,
                                        1.0f, (float) line.length() - 1.0f);
            const float delayed = line.read (d);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        DelayLine line;
    };

    void earlyReflections (float& erL, float& erR) const
    {
        // Tap times (ms) spread across the program's Decay, gains falling.
        static constexpr float tapMsL[] = { 7.0f, 13.0f, 21.0f, 31.0f, 43.0f, 59.0f, 79.0f, 103.0f };
        static constexpr float tapMsR[] = { 9.0f, 17.0f, 25.0f, 37.0f, 51.0f, 67.0f, 89.0f, 113.0f };
        static constexpr float tapGain[] = { 0.55f, 0.48f, 0.42f, 0.36f, 0.30f, 0.25f, 0.20f, 0.16f };
        const float spread = std::clamp (effectiveDecay(), 0.1f, 1.0f); // taps scale up to 1 s Decay
        erL = 0.0f; erR = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            erL += tapGain[i] * erLine.read ((float) (tapMsL[i] * spread / 1000.0 * fs));
            erR += tapGain[i] * erLine.read ((float) (tapMsR[i] * spread / 1000.0 * fs));
        }
        erL *= 0.5f;
        erR *= 0.5f;
    }

    float tapsLeft() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayA1.tap (0.06f);
        acc += 0.6f * delayA1.tap (0.62f);
        acc -= 0.6f * delayA2.tap (0.28f);
        acc += 0.6f * delayB1.tap (0.34f);
        acc -= 0.6f * delayB1.tap (0.86f);
        acc += 0.6f * delayB2.tap (0.52f);
        return acc * 0.30f;
    }
    float tapsRight() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayB1.tap (0.06f);
        acc += 0.6f * delayB1.tap (0.62f);
        acc -= 0.6f * delayB2.tap (0.28f);
        acc += 0.6f * delayA1.tap (0.34f);
        acc -= 0.6f * delayA1.tap (0.86f);
        acc += 0.6f * delayA2.tap (0.52f);
        return acc * 0.30f;
    }

    double fs = 44100.0;
    int program = Room;
    float decaySeconds = 0.8f, dampingHz = 8000.0f, bassDecay = 1.0f, diffusionPercent = 75.0f;
    float tankDecaySeconds = 2.0f;
    float gainA = 0.5f, gainB = 0.5f, gainBassA = 0.5f, gainBassB = 0.5f;
    float dampCoeff = 0.5f, bassCoeff = 0.03f, inputLpCoeff = 0.8f;
    float inGain1 = 0.7f, inGain2 = 0.65f, tankApGain = 0.55f;
    float erLevel = 0.5f, tankLevel = 1.0f;
    int loopSamplesA = 10645, loopSamplesB = 10944;
    float modDepthSamples = 2.0f;

    Allpass inAP1, inAP2, inAP3, inAP4;
    Allpass modAPA, apA, modAPB, apB;
    DelayLine delayA1, delayA2, delayB1, delayB2;
    DelayLine erLine;

    float inputLpState = 0.0f;
    float dampStateA = 0.0f, dampStateB = 0.0f;
    float bassStateA = 0.0f, bassStateB = 0.0f;
    float feedbackA = 0.0f, feedbackB = 0.0f;
    float lfoPhaseA = 0.0f, lfoPhaseB = 0.25f;

    bool shapeActive = false;
    int shapeCounter = 0;
    int shapeLengthSamples = 38400;
    int triggerCooldown = 0;
    float shapeGain = 0.0f;
};
