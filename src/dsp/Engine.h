#pragma once

#include "dsp/ChordDetector.h"
#include "dsp/Fdn.h"
#include "dsp/PhraseThrow.h"
#include "dsp/TunedTail.h"

/** The whole effect: throw gate, pre-delay, attack/body split, reverbs, tuned tail, cuts, width,
    ducking, mix, output gain and the clip cut-out. Everything is allocated in prepare(). */
namespace kotoba::yamabiko::dsp
{
struct Params
{
    Algo algo = Algo::Hall;
    float preDelayMs = 70.0f, size = 0.62f, decay = 3.767f, diffusion = 0.7f, width = 0.8f;
    float lowCutHz = 46.0f, highCutHz = 4400.0f, mix = 0.42f;
    float low = 1.1f, mid = 1.0f, high = 0.85f;
    float duck = 0.0f;
    bool freeze = false;
    bool purge = false;
    float sensitivity = 0.55f;
    bool phraseThrow = false, lastNote = false;
    float gapMs = 460.0f;
    bool split = false;
    Algo algoC = Algo::Room, algoD = Algo::Hall;
    float balance = 0.6f; ///< share of D (body), 0..1
    bool tune = false, major = false;
    int key = 9;
    float tuneAmount = 0.45f;
    bool crush = false;
    float crushAmount = 0.4f;
    float outGainDb = 0.0f;
};

/** Word length of each bounce for a compression amount 0..1 (16 to 6 bits). */
inline int crushBits(float amount) { return 16 - static_cast<int>(std::lround(std::clamp(amount, 0.0f, 1.0f) * 10.0f)); }

class Engine
{
public:
    void prepare(double sampleRate)
    {
        sr = sampleRate;
        for (auto& f : fdn)
            f.prepare(sr);
        for (auto& d : pre)
            d.prepare(static_cast<int>(1.6 * sr)); // 1/8 note at 20 bpm
        thrower.prepare(sr);
        chord.prepare(sr);
        tuned.prepare(sr);
        duckEnv.set(0.005, 0.25, sr);
        attackFast.set(0.0005, 0.02, sr);
        attackSlow.set(0.025, 0.1, sr);
        smoothA = timeCoef(0.02, sr);
        splitA = timeCoef(0.001, sr);
        fadeStep = static_cast<float>(1.0 / (0.015 * sr));
        lastLowCut = lastHighCut = -1.0f;
        clipped = false;
        reset();
    }

    void reset()
    {
        clearTail();
        thrower.clear();
        chord.clear();
        duckEnv.clear();
        attackFast.clear();
        attackSlow.clear();
        attackShare = 0;
        fade = 1.0f;
        emptying = false;
        first = true;
    }

    /** "Empty now": fades the tail out, clears it and lets it start again. */
    void emptyNow()
    {
        emptying = true;
        ++purges;
    }

    void restart() { clipped = false; }
    bool isClipped() const { return clipped; }
    int purgeCount() const { return purges; }
    int throwCount() const { return thrower.throwCount(); }
    bool waitingForPhraseEnd() const { return thrower.waiting(); }
    bool isEmptying() const { return emptying || fade < 1.0f; }

    void process(float* left, float* right, int numSamples, const Params& p)
    {
        if (clipped)
        {
            std::fill(left, left + numSamples, 0.0f);
            std::fill(right, right + numSamples, 0.0f);
            return;
        }

        // Changing the routing or an algorithm goes through the same short fade as a purge.
        const bool routingChanged = first ? false : (p.split != split || (p.split ? (p.algoC != algo[0] || p.algoD != algo[1]) : p.algo != algo[0]));
        if (first)
            applyRouting(p);
        else if (routingChanged)
            emptying = true;

        configure(p);
        const float gain = std::pow(10.0f, p.outGainDb / 20.0f);
        if (first)
        {
            mix = p.mix;
            outGain = gain;
            width = p.width;
            preSamples = preTarget;
            first = false;
        }

        float peak = 0.0f;
        bool finite = true;
        for (int i = 0; i < numSamples; ++i)
        {
            const float dryL = std::isfinite(left[i]) ? left[i] : 0.0f;
            const float dryR = std::isfinite(right[i]) ? right[i] : 0.0f;
            const float mono = 0.5f * (dryL + dryR);

            // Always listening, so switching a function on works at once.
            const bool changed = chord.process(mono, p.sensitivity);
            if (changed && p.purge && !p.freeze)
                emptyNow();

            float sendL = 0, sendR = 0;
            thrower.process(dryL, dryR, static_cast<int>(p.gapMs * 0.001 * sr), p.lastNote, sendL, sendR);
            if (!p.phraseThrow)
                sendL = dryL, sendR = dryR;

            preSamples += 0.0005f * (preTarget - preSamples);
            pre[0].push(sendL);
            pre[1].push(sendR);
            const float inL = pre[0].readFrac(preSamples + 1.0f), inR = pre[1].readFrac(preSamples + 1.0f);

            float wetL = 0, wetR = 0;
            if (split)
            {
                const float m = 0.5f * (inL + inR);
                const float f = attackFast.process(m), s = attackSlow.process(m);
                const float share = std::clamp(1.6f * (f - s) / (f + 1.0e-9f), 0.0f, 1.0f);
                attackShare += splitA * (share - attackShare);
                const float gC = std::min(1.0f, 2.0f * (1.0f - p.balance)), gD = std::min(1.0f, 2.0f * p.balance);
                float cl, cr, dl, dr;
                fdn[0].process(inL * attackShare, inR * attackShare, cl, cr);
                fdn[1].process(inL * (1.0f - attackShare), inR * (1.0f - attackShare), dl, dr);
                wetL = gC * cl + gD * dl;
                wetR = gC * cr + gD * dr;
            }
            else
                fdn[0].process(inL, inR, wetL, wetR);

            if (p.tune)
                tuned.process(wetL, wetR, p.tuneAmount);
            wetL = highCut[0].process(lowCut[0].process(wetL));
            wetR = highCut[1].process(lowCut[1].process(wetR));

            width += smoothA * (p.width - width);
            const float mid = 0.5f * (wetL + wetR), side = 0.5f * (wetL - wetR) * width * 1.4f;
            wetL = mid + side;
            wetR = mid - side;

            if (emptying)
            {
                fade -= fadeStep;
                if (fade <= 0.0f)
                {
                    fade = 0.0f;
                    emptying = false;
                    clearTail();
                    applyRouting(p);
                    configure(p);
                }
            }
            else if (fade < 1.0f)
                fade = std::min(1.0f, fade + fadeStep);

            const float env = duckEnv.process(mono);
            const float wetGain = fade * (1.0f - p.duck * std::min(1.0f, env * 8.0f));

            mix += smoothA * (p.mix - mix);
            outGain += smoothA * (gain - outGain);
            const float l = (dryL * (1.0f - mix) + wetL * wetGain * mix) * outGain;
            const float r = (dryR * (1.0f - mix) + wetR * wetGain * mix) * outGain;
            left[i] = l;
            right[i] = r;
            finite = finite && std::isfinite(l) && std::isfinite(r);
            peak = std::max({peak, std::abs(l), std::abs(r)});
        }

        // Above 0 dBFS: nothing of this block gets out, and the tail is gone.
        if (!finite || peak > 1.0f)
        {
            clipped = true;
            std::fill(left, left + numSamples, 0.0f);
            std::fill(right, right + numSamples, 0.0f);
            reset();
        }
    }

private:
    void clearTail()
    {
        for (auto& f : fdn)
            f.clear();
        for (auto& d : pre)
            d.clear();
        tuned.clear();
        for (int c = 0; c < 2; ++c)
        {
            lowCut[c].clear();
            highCut[c].clear();
        }
    }

    void applyRouting(const Params& p)
    {
        split = p.split;
        algo[0] = p.split ? p.algoC : p.algo;
        algo[1] = p.algoD;
    }

    void configure(const Params& p)
    {
        FdnParams f;
        f.size = p.size;
        f.t60 = p.decay;
        f.diffusion = p.diffusion;
        f.low = p.low;
        f.mid = p.mid;
        f.high = p.high;
        f.crushBits = p.crush ? crushBits(p.crushAmount) : 0;
        f.freeze = p.freeze;
        fdn[0].set(algo[0], f);
        if (split)
            fdn[1].set(algo[1], f);
        tuned.set(p.key, p.major);
        preTarget = std::clamp(static_cast<float>(p.preDelayMs * 0.001 * sr), 0.0f, static_cast<float>(1.55 * sr));
        if (p.lowCutHz != lastLowCut || p.highCutHz != lastHighCut)
        {
            lastLowCut = p.lowCutHz;
            lastHighCut = p.highCutHz;
            for (int c = 0; c < 2; ++c)
            {
                lowCut[c].highPass(sr, p.lowCutHz);
                highCut[c].lowPass(sr, p.highCutHz);
            }
        }
    }

    double sr = 48000.0;
    Fdn fdn[2];
    Delay pre[2];
    PhraseThrow thrower;
    ChordDetector chord;
    TunedTail tuned;
    Biquad lowCut[2], highCut[2];
    Envelope duckEnv, attackFast, attackSlow;
    Algo algo[2] = {Algo::Hall, Algo::Hall};
    float preSamples = 0, preTarget = 0, mix = 0, outGain = 1, width = 1, attackShare = 0, fade = 1;
    float smoothA = 0.001f, splitA = 0.02f, fadeStep = 0.001f, lastLowCut = -1, lastHighCut = -1;
    bool split = false, emptying = false, clipped = false, first = true;
    int purges = 0;
};
} // namespace kotoba::yamabiko::dsp
