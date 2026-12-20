#include "dsp/Engine.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <new>
#include <random>

using namespace kotoba::yamabiko::dsp;

// Counts every heap allocation of this program, to prove the audio path makes none.
static long allocations = 0;
void* operator new(std::size_t n)
{
    ++allocations;
    if (void* p = std::malloc(n))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

static int failures = 0;
static void check(bool ok, const char* what, double a = 0, double b = 0)
{
    if (!ok)
    {
        std::printf("FAIL: %s (%g / %g)\n", what, a, b);
        ++failures;
    }
}

constexpr double SR = 48000.0;
constexpr int BLOCK = 256;
using Signal = std::function<float(long)>;

struct Stereo
{
    std::vector<float> l, r;
};

static Stereo run(Engine& e, const Params& p, double seconds, const Signal& in)
{
    const auto n = static_cast<size_t>(seconds * SR);
    Stereo out{std::vector<float>(n), std::vector<float>(n)};
    for (size_t i = 0; i < n; ++i)
        out.l[i] = out.r[i] = in(static_cast<long>(i));
    for (size_t pos = 0; pos < n; pos += BLOCK)
        e.process(&out.l[pos], &out.r[pos], static_cast<int>(std::min<size_t>(BLOCK, n - pos)), p);
    return out;
}

static double rms(const std::vector<float>& x, double from, double to)
{
    double s = 0;
    const auto a = static_cast<size_t>(from * SR), b = std::min(x.size(), static_cast<size_t>(to * SR));
    for (size_t i = a; i < b; ++i)
        s += static_cast<double>(x[i]) * x[i];
    return std::sqrt(s / static_cast<double>(std::max<size_t>(1, b - a)));
}

static bool finite(const Stereo& s)
{
    for (size_t i = 0; i < s.l.size(); ++i)
        if (!std::isfinite(s.l[i]) || !std::isfinite(s.r[i]))
            return false;
    return true;
}

static float silence(long) { return 0.0f; }
static Signal impulse(float level = 0.8f) { return [level](long n) { return n == 0 ? level : 0.0f; }; }
static Signal noise(float level, double seconds)
{
    auto rng = std::make_shared<std::mt19937>(1234);
    return [=](long n) {
        std::uniform_real_distribution<float> d(-level, level);
        const float v = d(*rng);
        return static_cast<double>(n) < seconds * SR ? v : 0.0f;
    };
}
static Signal chordSignal(std::vector<int> midi, float level = 0.1f)
{
    return [=](long n) {
        double s = 0;
        for (int m : midi)
            s += std::sin(2.0 * kPi * 440.0 * std::pow(2.0, (m - 69) / 12.0) * static_cast<double>(n) / SR);
        return static_cast<float>(level * s);
    };
}

/** Wet only, flat, no pre-delay: what the reverb itself does. */
static Params wetOnly()
{
    Params p;
    p.mix = 1.0f;
    p.preDelayMs = 0.0f;
    p.lowCutHz = 20.0f;
    p.highCutHz = 20000.0f;
    p.low = p.mid = p.high = 1.0f;
    return p;
}

/** RT60 from the Schroeder integral of the impulse response around 1 kHz (fit -5..-35 dB). */
static double measureRt60(const std::vector<float>& ir)
{
    Biquad a, b;
    a.bandPass(SR, 1000.0, 1.4);
    b.bandPass(SR, 1000.0, 1.4);
    std::vector<double> e(ir.size() + 1, 0.0);
    std::vector<float> f(ir.size());
    for (size_t i = 0; i < ir.size(); ++i)
        f[i] = b.process(a.process(ir[i]));
    for (size_t i = ir.size(); i-- > 0;)
        e[i] = e[i + 1] + static_cast<double>(f[i]) * f[i];
    double sx = 0, sy = 0, sxx = 0, sxy = 0, n = 0;
    for (size_t i = 0; i < ir.size(); ++i)
    {
        const double db = 10.0 * std::log10(e[i] / e[0] + 1e-30);
        if (db > -5.0)
            continue;
        if (db < -35.0)
            break;
        const double t = static_cast<double>(i) / SR;
        sx += t, sy += db, sxx += t * t, sxy += t * db, n += 1;
    }
    return -60.0 / ((n * sxy - sx * sy) / (n * sxx - sx * sx));
}

static const char* algoName(int a)
{
    static const char* names[] = {"Room", "Hall", "Plate", "Chamber"};
    return names[a];
}

static void stability()
{
    for (int a = 0; a < 4; ++a)
        for (float size : {0.0f, 1.0f})
            for (int variant = 0; variant < 3; ++variant)
            {
                Params p = wetOnly();
                p.algo = static_cast<Algo>(a);
                p.size = size;
                p.decay = 12.0f;
                p.diffusion = 1.0f;
                p.width = 1.0f;
                p.low = variant == 2 ? 0.5f : 1.5f;
                p.mid = variant == 1 ? 0.5f : 1.5f;
                p.high = variant == 2 ? 0.5f : 1.5f;
                p.tune = p.crush = p.split = variant == 0;
                p.tuneAmount = p.crushAmount = 1.0f;
                p.outGainDb = -28.0f; // keep the clip cut-out out of this test
                Engine e;
                e.prepare(SR);
                const auto loud = run(e, p, 4.0, noise(1.0f, 4.0));
                const auto tail = run(e, p, 16.0, silence);
                check(!e.isClipped(), "extreme settings stay under 0 dBFS at -28 dB", a, variant);
                check(finite(loud) && finite(tail), "no NaN at extreme settings", a, variant);
                check(rms(tail.l, 14, 16) < 0.5 * rms(tail.l, 0.5, 2.5), "tail falls, no runaway", rms(tail.l, 14, 16), rms(tail.l, 0.5, 2.5));
            }
    // Garbage in the input must not poison the loop.
    Engine e;
    e.prepare(SR);
    const auto out = run(e, wetOnly(), 1.0, [](long n) { return n == 100 ? NAN : n == 200 ? INFINITY : 0.01f; });
    check(finite(out), "NaN / Inf in the input are ignored");
    for (double sr : {22050.0, 96000.0, 192000.0})
    {
        Engine f;
        f.prepare(sr);
        std::vector<float> l(4096, 0.1f), r(4096, 0.1f);
        Params p;
        p.split = p.tune = p.crush = p.purge = p.phraseThrow = true;
        p.preDelayMs = 1500.0f;
        for (int i = 0; i < 100; ++i)
            f.process(l.data(), r.data(), 4096, p), std::fill(l.begin(), l.end(), 0.1f), std::fill(r.begin(), r.end(), 0.1f);
        check(!f.isClipped(), "other sample rates run", sr);
    }
}

static void decayTimes()
{
    std::printf("RT60 (1 kHz), set -> measured:\n");
    for (int a = 0; a < 4; ++a)
        for (float t : {0.5f, 2.0f, 6.0f})
        {
            Params p = wetOnly();
            p.algo = static_cast<Algo>(a);
            p.decay = t;
            Engine e;
            e.prepare(SR);
            const auto ir = run(e, p, t * 1.2 + 0.5, impulse());
            const double m = measureRt60(ir.l);
            std::printf("  %-8s %4.1f s -> %5.2f s\n", algoName(a), t, m);
            check(std::abs(m - t) < 0.2 * t, "measured decay is within 20 % of the setting", m, t);
        }
    // Band multipliers move the decay of their band.
    Params p = wetOnly();
    p.decay = 2.0f;
    p.mid = 1.5f;
    Engine e;
    e.prepare(SR);
    const double m = measureRt60(run(e, p, 4.5, impulse()).l);
    check(m > 2.4, "Mid at 1.5x lengthens the 1 kHz decay", m, 3.0);
}

static void algorithmsDiffer()
{
    double early[4], bright[4];
    for (int a = 0; a < 4; ++a)
    {
        Params p = wetOnly();
        p.algo = static_cast<Algo>(a);
        Engine e;
        e.prepare(SR);
        const auto ir = run(e, p, 2.0, impulse());
        early[a] = rms(ir.l, 0.0, 0.03) / rms(ir.l, 0.1, 0.4);
        double d = 0, s = 0;
        for (size_t i = 1; i < ir.l.size(); ++i)
            d += std::pow(ir.l[i] - ir.l[i - 1], 2), s += std::pow(ir.l[i], 2);
        bright[a] = d / s;
    }
    std::printf("algorithms: early/late, brightness:\n");
    for (int a = 0; a < 4; ++a)
        std::printf("  %-8s %.3f %.3f\n", algoName(a), early[a], bright[a]);
    for (int a = 0; a < 4; ++a)
        for (int b = a + 1; b < 4; ++b)
            check(std::abs(early[a] - early[b]) > 0.15 * std::max(early[a], early[b]) || std::abs(bright[a] - bright[b]) > 0.15 * std::max(bright[a], bright[b]),
                  "algorithms differ in early energy or brightness", a, b);
}

static void freeze()
{
    for (int a = 0; a < 4; ++a)
    {
        Params p = wetOnly();
        p.algo = static_cast<Algo>(a);
        p.crush = true; // must not eat a frozen tail
        Engine e;
        e.prepare(SR);
        run(e, p, 0.5, noise(0.2f, 0.5));
        p.freeze = true;
        const auto held = run(e, p, 60.0, noise(0.2f, 60.0)); // new input is ignored
        const double start = rms(held.l, 1, 6), end = rms(held.l, 54, 59);
        check(start > 1e-4, "frozen tail is audible", start);
        check(std::abs(20 * std::log10(end / start)) < 1.0, "freeze holds its level for a minute", start, end);
    }
}

static void clipCutOut()
{
    Engine e;
    e.prepare(SR);
    Params p;
    p.outGainDb = 12.0f;
    const auto out = run(e, p, 1.0, noise(0.9f, 1.0));
    check(e.isClipped(), "output above 0 dBFS trips the cut-out");
    check(rms(out.l, 0, 1) == 0.0, "nothing above 0 dBFS gets out, output is cut", rms(out.l, 0, 1));
    check(rms(run(e, p, 0.5, noise(0.1f, 0.5)).l, 0, 0.5) == 0.0, "output stays cut until restart");
    e.restart();
    p.outGainDb = 0.0f;
    p.mix = 1.0f;
    const auto after = run(e, p, 0.3, silence);
    check(!e.isClipped() && rms(after.l, 0, 0.3) == 0.0, "after restart the old tail is gone");
    check(rms(run(e, p, 0.5, noise(0.1f, 0.5)).l, 0.2, 0.5) > 0.0, "after restart audio passes again");
}

static void chordPurge()
{
    const std::vector<int> c{48, 60, 64, 67}, fs{54, 66, 70, 73};
    Params p = wetOnly();
    p.purge = true;
    p.decay = 8.0f;
    Engine e;
    e.prepare(SR);
    run(e, p, 3.0, chordSignal(c));
    check(e.purgeCount() == 0, "a held chord does not purge", e.purgeCount());
    run(e, p, 1.5, chordSignal(fs));
    check(e.purgeCount() == 1, "a chord change purges once", e.purgeCount());

    // The old tail is really gone: with silence after a purge, compare with no purge.
    double level[2];
    for (int on = 0; on < 2; ++on)
    {
        Engine f;
        f.prepare(SR);
        Params q = p;
        q.purge = false;
        run(f, q, 1.0, chordSignal(c));
        if (on)
            f.emptyNow();
        level[on] = rms(run(f, q, 1.0, silence).l, 0.2, 1.0);
    }
    check(level[1] < 0.01 * level[0], "Empty now clears the tail", level[1], level[0]);

    Engine g;
    g.prepare(SR);
    run(g, p, 3.0, noise(0.2f, 3.0));
    check(g.purgeCount() == 0, "noise alone does not purge", g.purgeCount());
}

static void phraseThrow()
{
    // Two "words" (0..0.3 s and 0.5..0.8 s), then silence.
    const Signal words = [](long n) {
        const double t = static_cast<double>(n) / SR;
        const bool on = t < 0.3 || (t >= 0.5 && t < 0.8);
        return on ? static_cast<float>(0.3 * std::sin(2 * kPi * 300 * t)) : 0.0f;
    };
    for (bool note : {false, true})
    {
        Params p = wetOnly();
        p.phraseThrow = true;
        p.lastNote = note;
        p.gapMs = 400.0f;
        Engine e;
        e.prepare(SR);
        const auto out = run(e, p, 3.0, words);
        check(e.throwCount() == 1, "one throw per phrase (the 200 ms pause is shorter than the gap)", e.throwCount());
        check(rms(out.l, 0.0, 1.15) < 1e-6, "reverb stays closed until the gap has passed", rms(out.l, 0.0, 1.15));
        check(rms(out.l, 1.25, 1.8) > 1e-3, "then the last word is thrown", rms(out.l, 1.25, 1.8));
    }
}

static void attackBody()
{
    // Balance at 0 keeps only C (attacks), at 1 only D (body): a held tone is almost all body.
    const Signal tone = chordSignal({60}, 0.2f);
    double level[2];
    for (int i = 0; i < 2; ++i)
    {
        Params p = wetOnly();
        p.split = true;
        p.balance = static_cast<float>(i);
        Engine e;
        e.prepare(SR);
        level[i] = rms(run(e, p, 3.0, tone).l, 2.0, 3.0);
    }
    check(level[1] > 5.0 * level[0], "a held note goes to the body reverb (D)", level[0], level[1]);
    // A click is an attack: it reaches C.
    Params p = wetOnly();
    p.split = true;
    p.balance = 0.0f;
    p.algoC = Algo::Plate;
    Engine e;
    e.prepare(SR);
    const auto out = run(e, p, 1.0, [](long n) { return n >= 4800 && n < 4900 ? 0.8f : 0.0f; });
    check(rms(out.l, 0.1, 0.5) > 1e-4, "a transient goes to the attack reverb (C)", rms(out.l, 0.1, 0.5));
}

static double tonePower(const std::vector<float>& x, double f)
{
    double re = 0, im = 0;
    for (size_t i = 0; i < x.size(); ++i)
        re += x[i] * std::cos(2 * kPi * f * static_cast<double>(i) / SR), im += x[i] * std::sin(2 * kPi * f * static_cast<double>(i) / SR);
    return re * re + im * im;
}

static void tunedTail()
{
    double ratio[2];
    for (int on = 0; on < 2; ++on)
    {
        Params p = wetOnly();
        p.tune = on != 0;
        p.tuneAmount = 1.0f;
        p.key = 9; // A minor
        Engine e;
        e.prepare(SR);
        const auto out = run(e, p, 4.0, noise(0.2f, 4.0));
        double in = 0, off = 0;
        for (double f : {220.0, 440.0, 329.63}) // A, A, E
            in += tonePower(out.l, f);
        for (double f : {233.08, 466.16, 311.13}) // A#, A#, D#
            off += tonePower(out.l, f);
        ratio[on] = in / off;
    }
    check(ratio[1] > 5.0 * ratio[0], "tail resonates on the notes of the key", ratio[1], ratio[0]);

    // A held note on a resonance must not get much louder than the plain tail.
    double level[2], peak[2] = {0, 0};
    for (int on = 0; on < 2; ++on)
    {
        Params p = wetOnly();
        p.tune = on != 0;
        p.tuneAmount = 1.0f;
        Engine e;
        e.prepare(SR);
        const auto out = run(e, p, 4.0, chordSignal({69}, 0.1f));
        level[on] = rms(out.l, 2.0, 4.0);
        for (float v : out.l)
            peak[on] = std::max(peak[on], static_cast<double>(std::abs(v)));
    }
    check(level[1] < 2.0 * level[0] && peak[1] < 2.0 * peak[0], "tuning does not boost a note on the key", peak[1], peak[0]);
}

static void bounceDecay()
{
    // Truncation noise: what differs from the clean tail grows with each bounce and with the amount.
    Params p = wetOnly();
    p.algo = Algo::Room;
    Stereo out[3];
    const float amount[3] = {0.0f, 0.4f, 1.0f};
    for (int i = 0; i < 3; ++i)
    {
        p.crush = i > 0;
        p.crushAmount = amount[i];
        Engine e;
        e.prepare(SR);
        out[i] = run(e, p, 2.0, [](long n) { return n < 4800 ? static_cast<float>(0.3 * std::sin(2 * kPi * 440 * static_cast<double>(n) / SR)) : 0.0f; });
    }
    auto error = [&](int i, double from, double to) {
        std::vector<float> d(out[0].l.size());
        for (size_t k = 0; k < d.size(); ++k)
            d[k] = out[i].l[k] - out[0].l[k];
        return rms(d, from, to) / rms(out[0].l, from, to);
    };
    check(error(2, 0.3, 0.6) > 0.1, "6-bit bounces are clearly degraded", error(2, 0.3, 0.6));
    check(error(2, 0.3, 0.6) > 3.0 * error(1, 0.3, 0.6), "more compression, more damage", error(2, 0.3, 0.6), error(1, 0.3, 0.6));
    check(error(2, 0.5, 0.8) > error(2, 0.1, 0.15), "damage accumulates bounce after bounce", error(2, 0.5, 0.8), error(2, 0.1, 0.15));
    check(crushBits(0) == 16 && crushBits(1) == 6, "bit range is 16 to 6");
}

static void dynamicsAndTiming()
{
    Params p = wetOnly();
    Engine a, b;
    a.prepare(SR);
    b.prepare(SR);
    const auto plain = run(a, p, 1.0, noise(0.2f, 1.0));
    p.duck = 1.0f;
    const auto ducked = run(b, p, 1.0, noise(0.2f, 1.0));
    check(rms(ducked.l, 0.5, 1.0) < 0.2 * rms(plain.l, 0.5, 1.0), "ducking lowers the wet signal under the input");
    p = wetOnly();
    p.preDelayMs = 250.0f;
    Engine c;
    c.prepare(SR);
    const auto late = run(c, p, 0.6, impulse());
    check(rms(late.l, 0.0, 0.249) < 1e-7 && rms(late.l, 0.25, 0.6) > 1e-5, "pre-delay delays the reverb");
}

static void noAllocationWhileProcessing()
{
    Engine e;
    e.prepare(SR);
    Params p;
    p.purge = p.tune = p.crush = p.phraseThrow = true;
    std::vector<float> l(512), r(512);
    const long before = allocations;
    for (int i = 0; i < 1000; ++i)
    {
        std::fill(l.begin(), l.end(), i % 100 < 50 ? 0.1f : 0.0f);
        std::fill(r.begin(), r.end(), i % 100 < 50 ? 0.1f : 0.0f);
        p.split = i > 300;
        p.algo = static_cast<Algo>((i / 200) % 4);
        p.outGainDb = i > 900 ? 40.0f : 0.0f; // ends by tripping the cut-out
        if (i == 500)
            e.emptyNow();
        e.process(l.data(), r.data(), 512, p);
    }
    check(e.isClipped(), "the cut-out tripped in the allocation test");
    check(allocations == before, "no allocation in process()", static_cast<double>(allocations - before));
}

int main()
{
    noAllocationWhileProcessing();
    stability();
    decayTimes();
    algorithmsDiffer();
    freeze();
    clipCutOut();
    chordPurge();
    phraseThrow();
    attackBody();
    tunedTail();
    bounceDecay();
    dynamicsAndTiming();
    std::printf(failures ? "%d failure(s)\n" : "ok\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
