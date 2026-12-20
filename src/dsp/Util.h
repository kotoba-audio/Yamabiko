#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

/** Small building blocks. Plain C++ (no JUCE) so the whole engine can be tested on its own. */
namespace kotoba::yamabiko::dsp
{
inline constexpr double kPi = 3.14159265358979323846;

/** One-pole smoothing coefficient for a time constant in seconds. */
inline float timeCoef(double seconds, double sr) { return static_cast<float>(1.0 - std::exp(-1.0 / (seconds * sr))); }

/** Denormal / tiny-value guard for recursive states. */
inline float undenorm(float x) { return std::abs(x) < 1.0e-20f ? 0.0f : x; }

/** Ring buffer delay. push() then read(d) returns the sample pushed d pushes ago (d >= 1). */
class Delay
{
public:
    void prepare(int maxSamples)
    {
        int size = 16;
        while (size < maxSamples + 4)
            size <<= 1;
        buf.assign(static_cast<size_t>(size), 0.0f);
        mask = size - 1;
        w = 0;
    }
    void clear() { std::fill(buf.begin(), buf.end(), 0.0f); }
    void push(float x)
    {
        buf[static_cast<size_t>(w)] = x;
        w = (w + 1) & mask;
    }
    float read(int d) const { return buf[static_cast<size_t>((w - d) & mask)]; }
    float readFrac(float d) const
    {
        const int i = static_cast<int>(d);
        const float f = d - static_cast<float>(i);
        const float a = read(i);
        return a + (read(i + 1) - a) * f;
    }
    int maxDelay() const { return mask - 2; }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

struct OnePole
{
    float z = 0.0f;
    float lp(float x, float a) { return z = undenorm(z + a * (x - z)); }
    void clear() { z = 0.0f; }
};

/** Peak envelope follower with separate attack and release. */
struct Envelope
{
    float value = 0.0f, attack = 1.0f, release = 1.0f;
    void set(double attackSec, double releaseSec, double sr)
    {
        attack = timeCoef(attackSec, sr);
        release = timeCoef(releaseSec, sr);
    }
    float process(float x)
    {
        const float a = std::abs(x);
        return value = undenorm(value + (a > value ? attack : release) * (a - value));
    }
    void clear() { value = 0.0f; }
};

/** RBJ biquad, transposed direct form II. */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    float process(float x)
    {
        const float y = b0 * x + z1;
        z1 = undenorm(b1 * x - a1 * y + z2);
        z2 = undenorm(b2 * x - a2 * y);
        return y;
    }
    void clear() { z1 = z2 = 0.0f; }

    void lowPass(double sr, double f, double q = 0.7071) { design(sr, f, q, 0); }
    void highPass(double sr, double f, double q = 0.7071) { design(sr, f, q, 1); }
    void bandPass(double sr, double f, double q) { design(sr, f, q, 2); } ///< 0 dB at the centre

private:
    void design(double sr, double f, double q, int type)
    {
        const double w = 2.0 * kPi * std::clamp(f, 10.0, sr * 0.45) / sr, c = std::cos(w), al = std::sin(w) / (2.0 * q);
        double n0, n1, n2;
        if (type == 0)
            n0 = n2 = (1 - c) / 2, n1 = 1 - c;
        else if (type == 1)
            n0 = n2 = (1 + c) / 2, n1 = -(1 + c);
        else
            n0 = al, n1 = 0, n2 = -al;
        const double a0 = 1 + al;
        b0 = static_cast<float>(n0 / a0);
        b1 = static_cast<float>(n1 / a0);
        b2 = static_cast<float>(n2 / a0);
        a1 = static_cast<float>(-2 * c / a0);
        a2 = static_cast<float>((1 - al) / a0);
    }
};
} // namespace kotoba::yamabiko::dsp
