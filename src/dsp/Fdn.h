#pragma once

#include "dsp/Util.h"

/** The reverb itself: early reflections + input diffusion + 16-line feedback delay network
    with a Hadamard mixing matrix and per-band decay in the loop. */
namespace kotoba::yamabiko::dsp
{
enum class Algo { Room = 0, Hall, Plate, Chamber };

struct AlgoSpec
{
    float line[8];     ///< loop delays, ms (at size 50 %); lines 9-16 are longer copies of these
    float diffMs[4];   ///< input all-pass lengths, ms
    float erMs[8];     ///< early reflection taps, ms
    float erGain;      ///< level of the early reflections
    float lateGain;    ///< level of the tail
    float modMs;       ///< delay modulation depth
    float highCross;   ///< crossover of the High decay band, Hz
    float toneHz;      ///< fixed low-pass of the algorithm (its colour)
};

inline const AlgoSpec& algoSpec(Algo a)
{
    static const AlgoSpec specs[4] = {
        // Room: small, strong early reflections, no movement.
        {{11.3f, 13.7f, 16.9f, 19.3f, 23.1f, 27.7f, 31.3f, 36.7f}, {1.3f, 2.1f, 3.4f, 5.0f},
         {3.1f, 5.3f, 7.9f, 11.2f, 14.6f, 18.1f, 23.0f, 29.3f}, 0.9f, 0.7f, 0.0f, 4000.0f, 9000.0f},
        // Hall: long lines, slow build-up, gentle movement.
        {{43.7f, 53.1f, 61.3f, 68.9f, 77.3f, 86.1f, 95.9f, 104.3f}, {8.9f, 13.1f, 19.7f, 27.3f},
         {17.0f, 23.9f, 31.1f, 38.7f, 46.3f, 57.1f, 66.9f, 79.7f}, 0.35f, 1.0f, 0.35f, 4000.0f, 11000.0f},
        // Plate: dense from the first sample, bright, no early reflections.
        {{24.1f, 28.7f, 33.5f, 38.3f, 43.3f, 47.9f, 53.9f, 60.7f}, {1.1f, 1.7f, 2.9f, 4.3f},
         {1, 2, 3, 4, 5, 6, 7, 8}, 0.0f, 1.1f, 0.15f, 7500.0f, 18000.0f},
        // Chamber: medium, dense early reflections, warm.
        {{23.3f, 27.9f, 33.1f, 37.7f, 43.1f, 48.7f, 54.1f, 61.7f}, {3.7f, 5.9f, 8.3f, 11.9f},
         {6.1f, 8.7f, 12.3f, 15.1f, 19.9f, 25.7f, 33.5f, 43.9f}, 0.65f, 0.85f, 0.1f, 2800.0f, 6000.0f},
    };
    return specs[static_cast<int>(a)];
}

struct FdnParams
{
    float size = 0.5f;      ///< 0..1
    float t60 = 2.0f;       ///< seconds, mid band
    float diffusion = 0.6f; ///< 0..1
    float low = 1.0f, mid = 1.0f, high = 1.0f; ///< decay multipliers per band
    int crushBits = 0;      ///< 0 = off, else word length of each bounce
    bool freeze = false;
};

/** Block-floating-point truncation towards zero: the word length is relative to the line's own
    level, so the damage stays audible as the tail fades. It never increases |x| (loop stays stable). */
struct Crusher
{
    float env = 0.0f;
    float process(float x, int bits, float release)
    {
        env = undenorm(std::max(std::abs(x), env * release));
        if (env <= 0.0f)
            return 0.0f;
        const float step = env * std::ldexp(1.0f, 1 - bits);
        return std::trunc(x / step) * step;
    }
};

class Fdn
{
public:
    static constexpr int kLines = 16;

    void prepare(double sampleRate)
    {
        sr = sampleRate;
        for (auto& l : lines)
            l.prepare(static_cast<int>(0.25 * sr));
        for (auto& ch : diff)
            for (auto& d : ch)
                d.prepare(static_cast<int>(0.06 * sr));
        for (auto& d : er)
            d.prepare(static_cast<int>(0.15 * sr));
        lowA = timeCoef(1.0 / (2.0 * kPi * 250.0), sr);
        crushRelease = static_cast<float>(std::exp(-1.0 / (0.02 * sr)));
        snap = true;
        clear();
    }

    void clear()
    {
        for (auto& l : lines)
            l.clear();
        for (auto& ch : diff)
            for (auto& d : ch)
                d.clear();
        for (auto& d : er)
            d.clear();
        for (int i = 0; i < kLines; ++i)
        {
            lowZ[i].clear();
            highZ[i].clear();
            crush[i].env = 0.0f;
        }
        tone[0].clear();
        tone[1].clear();
    }

    /** Call once per block. */
    void set(Algo a, const FdnParams& p)
    {
        if (a != algo)
            snap = true;
        algo = a;
        params = p;
        const auto& s = algoSpec(a);
        const float scale = 0.4f + 1.2f * std::clamp(p.size, 0.0f, 1.0f);
        const auto ms = static_cast<float>(sr / 1000.0);
        float meanSq = 0.0f;
        for (int i = 0; i < kLines; ++i)
        {
            // Twice the lines, twice the modes: fewer notes ring out from the others.
            const float base = i < 8 ? s.line[i] : s.line[i - 8] * 1.27f + 1.7f;
            target[i] = std::max(8.0f, base * scale * ms);
            const float t = snap ? target[i] : len[i];
            const float secs = t / static_cast<float>(sr);
            auto gain = [&](float mult) { return std::pow(10.0f, -3.0f * secs / (p.t60 * mult)); };
            gMid[i] = gain(p.mid);
            kLow[i] = gain(p.low) / gMid[i];
            kHigh[i] = gain(p.high) / gMid[i];
            meanSq += gMid[i] * gMid[i] / kLines;
        }
        for (int i = 0; i < 4; ++i)
        {
            diffLen[i] = std::max(1, static_cast<int>(s.diffMs[i] * (0.6f + 0.8f * p.size) * ms));
            // Keep the all-passes' own ringing well below the requested decay time.
            const float cap = std::pow(10.0f, -3.0f * (static_cast<float>(diffLen[i]) / static_cast<float>(sr)) / (0.4f * p.t60));
            diffG[i] = std::min(0.75f * std::clamp(p.diffusion, 0.0f, 1.0f), cap);
        }
        for (int i = 0; i < 8; ++i)
            erLen[i] = std::max(1, static_cast<int>(s.erMs[i] * scale * ms));
        // Longer tails hold more energy: partly compensate so the loudness stays usable.
        inGain = 0.35f * std::sqrt(std::max(1.0f - meanSq, 0.04f));
        highA = timeCoef(1.0 / (2.0 * kPi * s.highCross), sr);
        toneA = timeCoef(1.0 / (2.0 * kPi * s.toneHz), sr);
        if (snap)
        {
            std::copy(target, target + kLines, len);
            snap = false;
        }
    }

    void process(float inL, float inR, float& outL, float& outR)
    {
        const auto& s = algoSpec(algo);
        const bool freeze = params.freeze;
        float in[2] = {freeze ? 0.0f : inL, freeze ? 0.0f : inR};

        float early[2] = {0.0f, 0.0f};
        for (int c = 0; c < 2; ++c)
        {
            er[c].push(in[c]);
            if (s.erGain > 0.0f && !freeze)
                for (int i = 0; i < 8; ++i)
                {
                    // Left and right use alternating taps so the reflections are not mono.
                    const float g = 0.5f * std::pow(0.82f, static_cast<float>(i)) * (((i + c) & 2) != 0 ? -1.0f : 1.0f);
                    early[c] += g * er[c].read(erLen[(i + c * 3) % 8] + 1 + c * 7);
                }
            for (int i = 0; i < 4; ++i)
            {
                const float delayed = diff[c][i].read(diffLen[i] + c * 5);
                const float v = in[c] - diffG[i] * delayed;
                diff[c][i].push(undenorm(v));
                in[c] = delayed + diffG[i] * v;
            }
        }

        phase += 0.6 / sr;
        if (phase >= 1.0)
            phase -= 1.0;
        const float modDepth = s.modMs * static_cast<float>(sr / 1000.0);
        float y[kLines], z[kLines];
        for (int i = 0; i < kLines; ++i)
        {
            if (!freeze)
                len[i] += 0.0004f * (target[i] - len[i]);
            // Frozen: whole-sample, unmodulated reads so the loop is exactly lossless.
            if (freeze)
                y[i] = lines[i].read(static_cast<int>(len[i] + 0.5f));
            else
            {
                const float m = modDepth > 0.0f
                                    ? modDepth * static_cast<float>(std::sin(2.0 * kPi * (phase + i * 5.0 / kLines)))
                                    : 0.0f;
                y[i] = lines[i].readFrac(std::max(2.0f, len[i] + m));
            }
            z[i] = y[i];
            if (!freeze)
            {
                z[i] += (kLow[i] - 1.0f) * lowZ[i].lp(z[i], lowA);
                z[i] += (kHigh[i] - 1.0f) * (z[i] - highZ[i].lp(z[i], highA));
                z[i] *= gMid[i];
                if (params.crushBits > 0)
                    z[i] = crush[i].process(z[i], params.crushBits, crushRelease);
            }
        }

        // Fast Hadamard transform (orthogonal once scaled by 1/sqrt(16)).
        for (int h = 1; h < kLines; h *= 2)
            for (int i = 0; i < kLines; i += 2 * h)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = z[j], b = z[j + h];
                    z[j] = a + b;
                    z[j + h] = a - b;
                }
        float lateL = 0.0f, lateR = 0.0f;
        for (int i = 0; i < kLines; ++i)
        {
            lines[i].push(undenorm(z[i] * 0.25f + in[i & 1] * inGain * ((i & 2) != 0 ? -1.0f : 1.0f)));
            // Two different sign patterns so that left and right are decorrelated.
            lateL += (((i >> 1) ^ (i >> 3)) & 1) != 0 ? -y[i] : y[i];
            lateR += (((i >> 2) ^ i) & 1) != 0 ? -y[i] : y[i];
        }
        lateL *= s.lateGain * 0.42f;
        lateR *= s.lateGain * 0.42f;
        const float l = lateL + early[0] * s.erGain, r = lateR + early[1] * s.erGain;
        // The colour filter sits outside the loop, so it does not change the decay time.
        outL = tone[0].lp(l, toneA);
        outR = tone[1].lp(r, toneA);
    }

private:
    double sr = 48000.0, phase = 0.0;
    Algo algo = Algo::Hall;
    FdnParams params;
    Delay lines[kLines], diff[2][4], er[2];
    OnePole lowZ[kLines], highZ[kLines], tone[2];
    Crusher crush[kLines];
    float len[kLines] = {}, target[kLines] = {}, gMid[kLines] = {}, kLow[kLines] = {}, kHigh[kLines] = {};
    float diffG[4] = {}, lowA = 0, highA = 0, toneA = 1, inGain = 0.2f, crushRelease = 0.999f;
    int diffLen[4] = {1, 1, 1, 1}, erLen[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    bool snap = true;
};
} // namespace kotoba::yamabiko::dsp
