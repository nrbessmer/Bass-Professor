#pragma once
#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Utils.h"

// Bass Professor 2.7 master section: tone (3-band EQ), harmonics (bass enhancer, warmth), dynamics (compressor),
// tempo-synced pump, and stereo-safe width. Every stage steps aside completely while its controls sit at their
// neutral positions, so a patch that does not use them comes out bit-identical to the 2.6 signal path.
namespace BPFx
{
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1[2] = { 0, 0 }, z2[2] = { 0, 0 };

        void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0f; }
        float process(int ch, float x)
        {
            const float y = b0 * x + z1[ch];
            z1[ch] = b1 * x - a1 * y + z2[ch];
            z2[ch] = b2 * x - a2 * y;
            return y;
        }
        void set(float nb0, float nb1, float nb2, float na0, float na1, float na2)
        {
            b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
        }
        static float clampF(double sr, float f) { return juce::jlimit(10.0f, (float) (sr * 0.45), f); }

        void lowPass(double sr, float f, float q = 0.70710678f)
        {
            const float w = juce::MathConstants<float>::twoPi * clampF(sr, f) / (float) sr, c = std::cos(w), al = std::sin(w) / (2 * q);
            set((1 - c) * 0.5f, 1 - c, (1 - c) * 0.5f, 1 + al, -2 * c, 1 - al);
        }
        void highPass(double sr, float f, float q = 0.70710678f)
        {
            const float w = juce::MathConstants<float>::twoPi * clampF(sr, f) / (float) sr, c = std::cos(w), al = std::sin(w) / (2 * q);
            set((1 + c) * 0.5f, -(1 + c), (1 + c) * 0.5f, 1 + al, -2 * c, 1 - al);
        }
        void peak(double sr, float f, float q, float gainDb)
        {
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w = juce::MathConstants<float>::twoPi * clampF(sr, f) / (float) sr, c = std::cos(w), al = std::sin(w) / (2 * q);
            set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }
        void lowShelf(double sr, float f, float gainDb)
        {
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w = juce::MathConstants<float>::twoPi * clampF(sr, f) / (float) sr, c = std::cos(w), s = std::sin(w);
            const float al = s / 2.0f * std::sqrt(2.0f), sA = 2.0f * std::sqrt(A) * al;
            set(A * ((A + 1) - (A - 1) * c + sA), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sA),
                (A + 1) + (A - 1) * c + sA, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sA);
        }
        void highShelf(double sr, float f, float gainDb)
        {
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w = juce::MathConstants<float>::twoPi * clampF(sr, f) / (float) sr, c = std::cos(w), s = std::sin(w);
            const float al = s / 2.0f * std::sqrt(2.0f), sA = 2.0f * std::sqrt(A) * al;
            set(A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
                (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
        }
    };

    struct PreParams
    {
        int distType = 0; float distDrive = 0, distTone = 1, distMix = 1;
        float eqLow = 0, eqLowF = 100, eqMid = 0, eqMidF = 1000, eqHigh = 0, eqHighF = 8000;
        float warmth = 0, enhance = 0;
        float compThresh = 0, compRatio = 1, compAttackMs = 10, compReleaseMs = 150, compMakeupDb = 0, compMix = 1;
        float pumpAmount = 0, pumpShape = 0.5f; int pumpRate = 0;
    };
    struct PostParams { float monoBelow = 0, width = 1; };

    class MasterFx
    {
    public:
        void prepare(double sr)
        {
            sampleRate = sr;
            reset();
        }

        void reset()
        {
            distLP[0] = distLP[1] = 0.0f; crushHold[0] = crushHold[1] = 0.0f; crushCount = 0;
            for (auto* b : { &eqLo, &eqMid, &eqHi, &enhLP1, &enhLP2, &enhHP, &dcHP, &distDC, &sideHP1, &sideHP2 }) b->reset();
            env = 0.0f; gainDb = 0.0f; pumpGain = 1.0f; freePhaseBeats = 0.0;
        }

        // before the chorus / delay / reverb. ppq < 0 = the host gave no position (free-run from the tempo)
        void processPre(juce::AudioBuffer<float>& buf, const PreParams& p, double bpm, double ppq, bool hostPlaying)
        {
            const int n = buf.getNumSamples(), nch = juce::jmin(2, buf.getNumChannels());
            if (n == 0 || nch == 0) return;
            float* d[2] = { buf.getWritePointer(0), nch > 1 ? buf.getWritePointer(1) : buf.getWritePointer(0) };

            // ---- distortion: Tube / Fold / Crush / Rectify / Fuzz, a tone control after it and a dry/wet mix
            if (p.distType > 0 && p.distDrive > 0.0005f && p.distMix > 0.0005f)
            {
                const float dr = p.distDrive, g = 1.0f + dr * 14.0f;
                const float toneA = 1.0f - std::exp(-juce::MathConstants<float>::twoPi * (500.0f * std::pow(32.0f, p.distTone)) / (float) sampleRate);
                const int holdN = 1 + (int) (dr * dr * 15.0f);                              // Crush: sample-rate reduction
                const float levels = std::pow(2.0f, 12.0f - dr * 9.0f);                      // Crush: 12 bits down to 3
                for (int ch = 0; ch < nch; ++ch)
                    for (int i = 0; i < n; ++i)
                    {
                        const float x = d[ch][i];
                        float y = x;
                        switch (p.distType)
                        {
                            case 1: y = std::tanh(g * x + 0.15f * dr) - std::tanh(0.15f * dr); y /= (g * 0.55f + 0.45f); y *= 1.6f; break;       // Tube: asymmetric, even + odd harmonics
                            case 2: y = std::sin(g * 0.5f * x * 1.2f) * 0.8f; break;                                                           // Fold
                            case 3:                                                                                                              // Crush
                            {
                                if (ch == 0 && ++crushCount >= holdN) crushCount = 0;
                                if (crushCount == 0) crushHold[ch] = std::round(x * levels) / levels;
                                y = crushHold[ch]; break;
                            }
                            case 4: y = (1.0f - dr * 0.8f) * x + dr * 0.8f * (2.0f * std::abs(x) - 0.25f); break;                              // Rectify: octave-up blend
                            case 5: y = juce::jlimit(-0.9f, 0.9f, g * x * 1.4f + 0.2f * dr) - juce::jlimit(-0.9f, 0.9f, 0.2f * dr); break;        // Fuzz: hard asymmetric clip
                            default: break;
                        }
                        distLP[ch] += toneA * (y - distLP[ch]);
                        y = p.distTone >= 0.999f ? y : distLP[ch];
                        d[ch][i] = x + p.distMix * (y - x);
                    }
                if (p.distType == 4)                                                      // Rectify leaves DC behind: block it
                {
                    distDC.highPass(sampleRate, 20.0f);
                    for (int ch = 0; ch < nch; ++ch) for (int i = 0; i < n; ++i) d[ch][i] = distDC.process(ch, d[ch][i]);
                }
            }

            // ---- bass enhancer: harmonics of the lows so the bass still reads on small speakers (mono, added to both sides)
            if (p.enhance > 0.0005f)
            {
                enhLP1.lowPass(sampleRate, 110.0f); enhLP2.lowPass(sampleRate, 110.0f); enhHP.highPass(sampleRate, 150.0f);
                for (int i = 0; i < n; ++i)
                {
                    const float m = nch > 1 ? 0.5f * (d[0][i] + d[1][i]) : d[0][i];
                    float low = enhLP2.process(0, enhLP1.process(0, m));
                    float h = enhHP.process(0, std::tanh(4.0f * low) * 0.45f);
                    h *= p.enhance;
                    d[0][i] += h;
                    if (nch > 1) d[1][i] += h;
                }
            }

            // ---- warmth: asymmetric saturation (even + odd harmonics), unity at small signal, then DC-blocked
            if (p.warmth > 0.0005f)
            {
                const float w = p.warmth, g = 1.0f + 3.0f * w, bias = 0.35f * w;
                const float norm = 1.0f / (g * (1.0f - std::tanh(bias) * std::tanh(bias)));
                const float tb = std::tanh(bias);
                dcHP.highPass(sampleRate, 14.0f);
                for (int ch = 0; ch < nch; ++ch)
                    for (int i = 0; i < n; ++i)
                    {
                        const float x = d[ch][i];
                        const float sat = (std::tanh(g * x + bias) - tb) * norm;
                        d[ch][i] = dcHP.process(ch, x + w * (sat - x));
                    }
            }

            // ---- EQ
            if (std::abs(p.eqLow) > 0.01f)  { eqLo.lowShelf(sampleRate, p.eqLowF, p.eqLow);        for (int ch = 0; ch < nch; ++ch) for (int i = 0; i < n; ++i) d[ch][i] = eqLo.process(ch, d[ch][i]); }
            if (std::abs(p.eqMid) > 0.01f)  { eqMid.peak(sampleRate, p.eqMidF, 0.9f, p.eqMid);     for (int ch = 0; ch < nch; ++ch) for (int i = 0; i < n; ++i) d[ch][i] = eqMid.process(ch, d[ch][i]); }
            if (std::abs(p.eqHigh) > 0.01f) { eqHi.highShelf(sampleRate, p.eqHighF, p.eqHigh);     for (int ch = 0; ch < nch; ++ch) for (int i = 0; i < n; ++i) d[ch][i] = eqHi.process(ch, d[ch][i]); }

            // ---- compressor: stereo-linked, soft knee, smoothed in dB; makeup and a parallel mix
            if (p.compRatio > 1.001f)
            {
                const float aC = std::exp(-1.0f / (0.001f * juce::jmax(0.1f, p.compAttackMs) * (float) sampleRate));
                const float rC = std::exp(-1.0f / (0.001f * juce::jmax(5.0f, p.compReleaseMs) * (float) sampleRate));
                const float slope = 1.0f - 1.0f / p.compRatio, knee = 6.0f, makeup = DspUtils::dbToGain(p.compMakeupDb);
                for (int i = 0; i < n; ++i)
                {
                    float peak = std::abs(d[0][i]);
                    if (nch > 1) peak = juce::jmax(peak, std::abs(d[1][i]));
                    const float lvDb = 20.0f * std::log10(juce::jmax(1.0e-6f, peak));
                    const float over = lvDb - p.compThresh;
                    float target;                          // gain reduction wanted, in dB (>= 0)
                    if (over <= -knee * 0.5f) target = 0.0f;
                    else if (over >= knee * 0.5f) target = over * slope;
                    else { const float t = over + knee * 0.5f; target = slope * t * t / (2.0f * knee); }
                    env = target > env ? aC * env + (1 - aC) * target : rC * env + (1 - rC) * target;
                    const float g = DspUtils::dbToGain(-env) * makeup;
                    for (int ch = 0; ch < nch; ++ch)
                        d[ch][i] = d[ch][i] * (1.0f - p.compMix) + d[ch][i] * g * p.compMix;
                }
            }
            else env = 0.0f;

            // ---- pump: sidechain-style ducking locked to the tempo (host position if it gives one, else free-running)
            if (p.pumpAmount > 0.0005f)
            {
                static const double beats[] = { 1.0, 0.5, 0.25, 2.0, 4.0 };
                const double cyc = beats[juce::jlimit(0, 4, p.pumpRate)];
                const double beatsPerSample = juce::jmax(20.0, bpm) / 60.0 / sampleRate;
                const bool useHost = hostPlaying && ppq >= 0.0;
                double pos = useHost ? ppq : freePhaseBeats;
                const float curve = 0.5f + 3.0f * p.pumpShape;
                const float smooth = std::exp(-1.0f / (0.0015f * (float) sampleRate));
                for (int i = 0; i < n; ++i)
                {
                    const double ph = std::fmod(pos / cyc, 1.0);
                    const float c = std::pow((float) (ph < 0.0 ? ph + 1.0 : ph), curve);          // 0 at the hit, back to 1
                    const float target = 1.0f - p.pumpAmount * (1.0f - c);
                    pumpGain = smooth * pumpGain + (1.0f - smooth) * target;
                    for (int ch = 0; ch < nch; ++ch) d[ch][i] *= pumpGain;
                    pos += beatsPerSample;
                }
                freePhaseBeats = useHost ? std::fmod(pos, 64.0) : std::fmod(pos, 64.0);
            }
            else { pumpGain = 1.0f; if (hostPlaying && ppq >= 0.0) freePhaseBeats = std::fmod(ppq, 64.0); }
        }

        // after the effects, before the output gain
        void processPost(juce::AudioBuffer<float>& buf, const PostParams& p)
        {
            if (buf.getNumChannels() < 2) return;
            const int n = buf.getNumSamples();
            const bool mono = p.monoBelow > 19.5f, wide = std::abs(p.width - 1.0f) > 0.002f;
            if (! mono && ! wide) return;
            float* L = buf.getWritePointer(0);
            float* R = buf.getWritePointer(1);
            if (mono) { sideHP1.highPass(sampleRate, p.monoBelow); sideHP2.highPass(sampleRate, p.monoBelow); }
            for (int i = 0; i < n; ++i)
            {
                const float m = 0.5f * (L[i] + R[i]);
                float s = 0.5f * (L[i] - R[i]);
                if (mono) s = sideHP2.process(0, sideHP1.process(0, s));   // everything under the corner is centred
                s *= p.width;
                L[i] = m + s;
                R[i] = m - s;
            }
        }

    private:
        double sampleRate = 44100.0;
        Biquad eqLo, eqMid, eqHi, enhLP1, enhLP2, enhHP, dcHP, distDC, sideHP1, sideHP2;
        float env = 0.0f, gainDb = 0.0f, pumpGain = 1.0f;
        double freePhaseBeats = 0.0;
        float distLP[2] = { 0, 0 }, crushHold[2] = { 0, 0 };
        int crushCount = 0;
    };
}
