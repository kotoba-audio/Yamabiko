#pragma once

#include "dsp/Util.h"

#include <array>
#include <complex>

/** Chord Purge's ear: a 12-bin chroma (pitch class) profile from the spectral peaks of a ~170 ms
    window, every quarter window. A change is reported once the new harmony has settled, so the
    detection lags the chord change by roughly 0.2 to 0.3 s. No allocation after prepare(). */
namespace kotoba::yamabiko::dsp
{
class ChordDetector
{
public:
    void prepare(double sampleRate)
    {
        sr = sampleRate;
        n = 1024;
        while (n < static_cast<int>(sr * 0.14))
            n <<= 1;
        hop = n / 4;
        ring.assign(static_cast<size_t>(n), 0.0f);
        window.resize(static_cast<size_t>(n));
        fft.resize(static_cast<size_t>(n));
        mag.resize(static_cast<size_t>(n / 2));
        twiddle.resize(static_cast<size_t>(n / 2));
        for (int i = 0; i < n; ++i)
            window[static_cast<size_t>(i)] = static_cast<float>(0.5 - 0.5 * std::cos(2.0 * kPi * i / n));
        for (int i = 0; i < n / 2; ++i)
            twiddle[static_cast<size_t>(i)] = std::polar(1.0f, static_cast<float>(-2.0 * kPi * i / n));
        clear();
    }

    void clear()
    {
        std::fill(ring.begin(), ring.end(), 0.0f);
        w = count = below = 0;
        hasRef = false;
        ref = {};
        prev = {};
    }

    /** sensitivity 0..1. Returns true on the sample where a chord change is confirmed. */
    bool process(float x, float sensitivity)
    {
        ring[static_cast<size_t>(w)] = x;
        w = (w + 1) % n;
        if (++count < hop)
            return false;
        count = 0;
        return analyse(sensitivity);
    }

private:
    using Chroma = std::array<float, 12>;

    static float dot(const Chroma& a, const Chroma& b)
    {
        float s = 0;
        for (size_t i = 0; i < 12; ++i)
            s += a[i] * b[i];
        return s;
    }

    static bool normalise(Chroma& c)
    {
        const float len = std::sqrt(dot(c, c));
        if (len < 1.0e-9f)
            return false;
        for (auto& v : c)
            v /= len;
        return true;
    }

    bool analyse(float sensitivity)
    {
        float energy = 0;
        for (int i = 0; i < n; ++i)
        {
            const float v = ring[static_cast<size_t>((w + i) % n)];
            energy += v * v;
            fft[static_cast<size_t>(i)] = v * window[static_cast<size_t>(i)];
        }
        // Silence keeps the last chord as reference.
        if (energy / static_cast<float>(n) < 1.0e-5f)
        {
            below = 0;
            return false;
        }
        transform();

        const double bin = sr / n;
        const int lo = std::max(2, static_cast<int>(55.0 / bin)), hi = std::min(n / 2 - 2, static_cast<int>(2000.0 / bin));
        float mean = 0;
        for (int k = lo - 1; k <= hi + 1; ++k)
        {
            mag[static_cast<size_t>(k)] = std::abs(fft[static_cast<size_t>(k)]);
            mean += mag[static_cast<size_t>(k)];
        }
        mean /= static_cast<float>(hi - lo + 3);

        Chroma cur{};
        for (int k = lo; k <= hi; ++k)
        {
            const float a = mag[static_cast<size_t>(k - 1)], b = mag[static_cast<size_t>(k)], c = mag[static_cast<size_t>(k + 1)];
            if (b <= a || b < c || b < 6.0f * mean) // peaks only: broadband noise is ignored
                continue;
            const float d = a - 2 * b + c;
            const double offset = std::abs(d) > 1.0e-12f ? 0.5 * (a - c) / d : 0.0;
            const double note = 69.0 + 12.0 * std::log2((k + offset) * bin / 440.0);
            const int pc = ((static_cast<int>(std::lround(note)) % 12) + 12) % 12;
            cur[static_cast<size_t>(pc)] += std::sqrt(b);
        }
        if (!normalise(cur))
            return false;

        const float settled = dot(cur, prev);
        prev = cur;
        if (!hasRef)
        {
            ref = cur;
            hasRef = true;
            return false;
        }
        const float threshold = 0.45f + 0.45f * std::clamp(sensitivity, 0.0f, 1.0f);
        if (dot(cur, ref) >= threshold)
        {
            below = 0;
            for (size_t i = 0; i < 12; ++i)
                ref[i] = 0.85f * ref[i] + 0.15f * cur[i];
            normalise(ref);
            return false;
        }
        if (++below < 2 || settled < 0.93f)
            return false;
        below = 0;
        ref = cur;
        return true;
    }

    void transform()
    {
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; (j & bit) != 0; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(fft[static_cast<size_t>(i)], fft[static_cast<size_t>(j)]);
        }
        for (int len = 2; len <= n; len <<= 1)
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const auto u = fft[static_cast<size_t>(i + k)];
                    const auto v = fft[static_cast<size_t>(i + k + len / 2)] * twiddle[static_cast<size_t>(k * (n / len))];
                    fft[static_cast<size_t>(i + k)] = u + v;
                    fft[static_cast<size_t>(i + k + len / 2)] = u - v;
                }
    }

    double sr = 48000.0;
    int n = 8192, hop = 2048, w = 0, count = 0, below = 0;
    bool hasRef = false;
    Chroma ref{}, prev{};
    std::vector<float> ring, window, mag;
    std::vector<std::complex<float>> fft, twiddle;
};
} // namespace kotoba::yamabiko::dsp
