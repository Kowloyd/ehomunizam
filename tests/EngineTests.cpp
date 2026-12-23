// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  tests/EngineTests.cpp
//
//  JUCE-independent tests for the Phase-1 DSP engine. Built by CMake as the
//  target "EhoEngineTests" and registered with CTest.
//  Exit code 0 = all tests passed.
// =============================================================================
#include "../Source/dsp/DrumEchoEngine.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
#include <string>

using namespace eho::dsp;

namespace
{
    int failures = 0;

    void check (bool ok, const std::string& what)
    {
        std::printf ("  [%s] %s\n", ok ? " OK " : "FAIL", what.c_str());
        if (! ok) ++failures;
    }

    struct Buffers
    {
        std::vector<float> l, r;
        explicit Buffers (size_t n) : l (n, 0.0f), r (n, 0.0f) {}
    };

    /** Runs the engine over whole buffers in host-like blocks, in place. */
    void run (DrumEchoEngine& e, Buffers& b, int blockSize = 256, int channels = 2)
    {
        for (size_t start = 0; start < b.l.size(); start += (size_t) blockSize)
        {
            const int n = (int) std::min ((size_t) blockSize, b.l.size() - start);
            float* ch[2] = { b.l.data() + start, b.r.data() + start };
            const float* in[2] = { ch[0], channels == 2 ? ch[1] : ch[0] };
            e.process (in, ch, n);
        }
    }

    EngineParameters singleHead (float timeMs)
    {
        EngineParameters p;
        p.headEnabled  = { true, false, false, false };
        p.headTimeMs   = { timeMs, 150.0f, 225.0f, 300.0f };
        p.headLevel    = { 1.0f, 0.0f, 0.0f, 0.0f };
        p.headPan      = { 0.0f, 0.0f, 0.0f, 0.0f };
        p.headFeedback = { 0.0f, 0.0f, 0.0f, 0.0f };
        p.feedbackMaster = 0.0f;
        p.mix = 1.0f;   // wet only (dry gain 0)
        return p;
    }

    size_t argMaxAbs (const std::vector<float>& v, size_t from = 0)
    {
        size_t best = from;
        for (size_t i = from; i < v.size(); ++i)
            if (std::abs (v[i]) > std::abs (v[best])) best = i;
        return best;
    }

    float maxAbs (const std::vector<float>& v, size_t from = 0, size_t to = SIZE_MAX)
    {
        float m = 0.0f;
        for (size_t i = from; i < std::min (to, v.size()); ++i) m = std::max (m, std::abs (v[i]));
        return m;
    }

    /** Largest |second difference| – a click/discontinuity detector. */
    float maxSecondDiff (const std::vector<float>& v, size_t from)
    {
        float m = 0.0f;
        for (size_t i = from + 2; i < v.size(); ++i)
            m = std::max (m, std::abs (v[i] - 2.0f * v[i - 1] + v[i - 2]));
        return m;
    }

    bool allFinite (const std::vector<float>& v)
    {
        for (float x : v) if (! std::isfinite (x)) return false;
        return true;
    }
}

// -----------------------------------------------------------------------------
static void testDelayAccuracy()
{
    std::puts ("Delay accuracy");
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        DrumEchoEngine e;
        e.prepare (sr, 2, 2);
        e.setParameters (singleHead (100.0f), true);

        Buffers b ((size_t) (sr * 0.3));
        b.l[0] = b.r[0] = 1.0f;
        run (e, b);

        const size_t expected = (size_t) std::lround (sr * 0.1);
        const size_t got      = argMaxAbs (b.l, 1);
        check (got == expected && std::abs (b.l[got] - 1.0f) < 1e-4f,
               "100 ms head @ " + std::to_string ((int) sr) + " Hz -> sample " + std::to_string (got)
               + " (expected " + std::to_string (expected) + "), amp " + std::to_string (b.l[got]));
    }

    // Maximum delay: 2000 ms at nominal speed, and 4000 ms at the slowest speed.
    {
        DrumEchoEngine e;
        e.prepare (48000.0, 1, 1);
        auto p = singleHead (2000.0f);
        p.drumSpeed = 0.5f;
        e.setParameters (p, true);
        Buffers b (48000 * 5);
        b.l[0] = 1.0f;
        run (e, b, 512, 1);
        check (argMaxAbs (b.l, 1) == 48000u * 4u, "2000 ms head at drum speed 0.5 -> 4000 ms (buffer large enough)");
    }
}

static void testFractionalDelay()
{
    std::puts ("Fractional delay (Hermite)");
    DrumEchoEngine e;
    e.prepare (48000.0, 1, 1);
    // 100.0104167 ms = 4800.5 samples -> energy split between 4800 and 4801
    e.setParameters (singleHead (4800.5f / 48.0f), true);
    Buffers b (6000);
    b.l[0] = 1.0f;
    run (e, b, 64, 1);
    const float a = b.l[4800], c = b.l[4801];
    check (std::abs (a - c) < 1e-4f && a > 0.5f, "half-sample delay splits the impulse symmetrically ("
           + std::to_string (a) + ", " + std::to_string (c) + ")");

    // Sine through fractional delay keeps its amplitude (interpolation loss at 1 kHz)
    Buffers s (48000);
    for (size_t i = 0; i < s.l.size(); ++i) s.l[i] = std::sin (2.0f * kPi * 1000.0f * (float) i / 48000.0f);
    e.reset();
    e.setParameters (singleHead (4800.5f / 48.0f), true);
    run (e, s, 64, 1);
    const float amp = maxAbs (s.l, 10000);
    check (amp > 0.995f && amp < 1.001f, "1 kHz sine amplitude after half-sample delay: " + std::to_string (amp));
}

static void testFourHeadsShareDrum()
{
    std::puts ("Four heads on one drum");
    DrumEchoEngine e;
    e.prepare (48000.0, 2, 2);
    EngineParameters p;
    p.headTimeMs   = { 50.0f, 100.0f, 150.0f, 200.0f };
    p.headLevel    = { 1.0f, 0.75f, 0.5f, 0.25f };
    p.headPan      = { 0.0f, 0.0f, 0.0f, 0.0f };
    p.headFeedback = { 0.0f, 0.0f, 0.0f, 0.0f };
    p.feedbackMaster = 0.0f;
    p.mix = 1.0f;
    e.setParameters (p, true);

    Buffers b (12000);
    b.l[0] = b.r[0] = 1.0f;
    run (e, b);
    bool ok = true;
    for (int h = 0; h < 4; ++h)
    {
        const size_t pos = (size_t) (2400 * (h + 1));
        ok = ok && std::abs (b.l[pos] - p.headLevel[(size_t) h]) < 1e-4f;
    }
    check (ok, "echoes at 50/100/150/200 ms with levels 1.0/0.75/0.5/0.25");

    // Drum speed x2 halves every head delay together
    e.reset();
    p.drumSpeed = 2.0f;
    e.setParameters (p, true);
    Buffers b2 (12000);
    b2.l[0] = b2.r[0] = 1.0f;
    run (e, b2);
    ok = true;
    for (int h = 0; h < 4; ++h)
        ok = ok && std::abs (b2.l[(size_t) (1200 * (h + 1))] - p.headLevel[(size_t) h]) < 1e-4f;
    check (ok, "drum speed 2.0 moves all four echoes to 25/50/75/100 ms");
}

static void testFeedback()
{
    std::puts ("Feedback");
    DrumEchoEngine e;
    e.prepare (48000.0, 1, 1);
    auto p = singleHead (100.0f);
    p.headFeedback[0] = 0.5f;
    p.feedbackMaster  = 1.0f;
    e.setParameters (p, true);

    // 200 Hz burst: inside the loop filters' pass band, so repeat ratio ≈ 0.5
    Buffers b (48000);
    for (size_t i = 0; i < 960; ++i) b.l[i] = 0.5f * std::sin (2.0f * kPi * 200.0f * (float) i / 48000.0f);
    run (e, b, 128, 1);
    const float r1 = maxAbs (b.l, 4800, 9600), r2 = maxAbs (b.l, 9600, 14400), r3 = maxAbs (b.l, 14400, 19200);
    check (r2 / r1 > 0.42f && r2 / r1 < 0.52f && r3 / r2 > 0.42f && r3 / r2 < 0.52f,
           "repeats decay by ~0.5 per pass (" + std::to_string (r1) + ", " + std::to_string (r2) + ", " + std::to_string (r3) + ")");
}

static void testStability()
{
    std::puts ("Loop stability");
    std::mt19937 rng (1234);
    std::uniform_real_distribution<float> noise (-1.0f, 1.0f);

    for (auto mode : { OperatingMode::vintage, OperatingMode::experimental })
    {
        DrumEchoEngine e;
        e.prepare (48000.0, 2, 2);
        EngineParameters p;
        p.headFeedback   = { 1.0f, 1.0f, 1.0f, 1.0f };   // worst case
        p.headLevel      = { 1.0f, 1.0f, 1.0f, 1.0f };
        p.feedbackMaster = 1.0f;
        p.mix            = 1.0f;
        p.inputGainDb    = 12.0f;
        p.mode           = mode;
        e.setParameters (p, true);

        // 5 s of loud noise, then 20 s of silence
        Buffers b (48000 * 25);
        for (size_t i = 0; i < 48000 * 5; ++i) { b.l[i] = noise (rng); b.r[i] = noise (rng); }
        run (e, b, 512);

        const bool finite = allFinite (b.l) && allFinite (b.r);
        const float peak  = std::max (maxAbs (b.l), maxAbs (b.r));
        const float tail  = maxAbs (b.l, 48000 * 24);
        const float early = maxAbs (b.l, 48000 * 7, 48000 * 8);
        const char* name  = mode == OperatingMode::vintage ? "Vintage" : "Experimental";

        check (finite && peak <= 4.0f, std::string (name) + ": all feedback at max stays bounded (peak "
               + std::to_string (peak) + ")");

        if (mode == OperatingMode::vintage)
            check (tail < early * 0.05f, "Vintage: loop keeps decaying after input stops (2 s after: "
                   + std::to_string (early) + ", 19 s after: " + std::to_string (tail) + ")");
        else
            check (tail > 0.05f, "Experimental: controlled self-oscillation persists (level after 19 s: " + std::to_string (tail) + ")");
    }
}

static void testNoClicksUnderAutomation()
{
    std::puts ("Automation without clicks");
    const double sr = 48000.0;
    const size_t len = (size_t) sr * 6;

    auto sine = [&] (Buffers& b)
    {
        for (size_t i = 0; i < len; ++i)
            b.l[i] = b.r[i] = 0.5f * std::sin (2.0f * kPi * 220.0f * (float) i / (float) sr);
    };

    // Reference: steady parameters
    DrumEchoEngine ref;
    ref.prepare (sr, 2, 2);
    EngineParameters p;
    p.mix = 0.5f;
    ref.setParameters (p, true);
    Buffers a (len);
    sine (a);
    run (ref, a);
    const float baseline = maxSecondDiff (a.l, (size_t) sr);

    // Same signal with brutal automation jumps every 50 ms on every parameter
    DrumEchoEngine e;
    e.prepare (sr, 2, 2);
    e.setParameters (p, true);
    Buffers b (len);
    sine (b);

    std::mt19937 rng (99);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    const size_t block = 2400;
    for (size_t start = 0; start < len; start += block)
    {
        if (start >= (size_t) sr)
        {
            for (size_t h = 0; h < 4; ++h)
            {
                p.headTimeMs[h]   = 1.0f + u (rng) * 1999.0f;
                p.headLevel[h]    = u (rng);
                p.headPan[h]      = u (rng) * 2.0f - 1.0f;
                p.headFeedback[h] = u (rng) * 0.5f;   // with master 0.45: loop ≤ 0.9
                p.headEnabled[h]  = u (rng) > 0.3f;
            }
            p.mode       = u (rng) > 0.5f ? OperatingMode::experimental : OperatingMode::vintage;
            p.width      = u (rng) * 2.0f;
            p.mix        = u (rng);
            p.drumSpeed  = 0.5f + u (rng) * 1.5f;
            p.outputGainDb = -6.0f + u (rng) * 6.0f;
            p.feedbackMaster = 0.45f;
            e.setParameters (p);
        }
        float* ch[2] = { b.l.data() + start, b.r.data() + start };
        const float* in[2] = { ch[0], ch[1] };
        e.process (in, ch, (int) std::min (block, len - start));
    }

    const float automated = maxSecondDiff (b.l, (size_t) sr);
    // A click is a step: its 2nd difference is of the order of the signal
    // amplitude (≈0.5). Smooth glides stay in the range of the music itself.
    check (allFinite (b.l) && automated < 0.1f,
           "max 2nd difference with random jumps " + std::to_string (automated)
           + " (steady reference " + std::to_string (baseline) + ", click would be ≈0.5)");
}

static void testDrumSpeedSweepIsClean()
{
    std::puts ("Drum speed sweep (user report: crackle on Drum Speed)");
    // A pure tone through a long feedback tail while the drum speed sweeps
    // 1.0 -> 0.55 -> 1.7 -> 1.0. Any crackle/click would appear as energy far
    // above the tone and its pitch-bent copies.
    const double sr = 48000.0;
    const size_t len = (size_t) sr * 12;
    std::vector<float> highBand[2];

    for (int sweep = 0; sweep < 2; ++sweep)
    {
        DrumEchoEngine e;
        e.prepare (sr, 1, 1);
        EngineParameters p;
        p.headTimeMs   = { 120.0f, 240.0f, 360.0f, 480.0f };
        p.headFeedback = { 0.0f, 0.65f, 0.0f, 0.3f };
        p.feedbackMaster = 1.0f;
        p.mix = 1.0f;
        e.setParameters (p, true);

        Buffers b (len);
        for (size_t i = 0; i < len; ++i) b.l[i] = 0.3f * std::sin (2.0f * kPi * 440.0f * (float) i / (float) sr);

        for (size_t start = 0; start < len; start += 64)
        {
            const double t = (double) start / sr;
            float spd = 1.0f;
            if (sweep == 1)
            {
                if      (t < 2.0)  spd = 1.0f;
                else if (t < 4.5)  spd = 1.0f - 0.45f * (float) ((t - 2.0) / 2.5);
                else if (t < 6.5)  spd = 0.55f;
                else if (t < 9.0)  spd = 0.55f + 1.15f * (float) ((t - 6.5) / 2.5);
                else               spd = 1.7f - 0.7f * (float) std::min (1.0, (t - 9.0) / 2.0);
            }
            p.drumSpeed = spd;
            e.setParameters (p);
            float* ch[2] = { b.l.data() + start, b.r.data() + start };
            const float* in[2] = { ch[0], ch[0] };
            e.process (in, ch, (int) std::min<size_t> (64, len - start));
        }

        // 4th-order high-pass around 6 kHz, peak absolute value after the first second
        float h[4] {}, x1[4] {}, peak = 0.0f;
        for (size_t i = 0; i < len; ++i)
        {
            float y = b.l[i];
            for (int k = 0; k < 4; ++k) { const float o = 0.45f * (h[k] + y - x1[k]); x1[k] = y; h[k] = o; y = o; }
            if (i > (size_t) sr) peak = std::max (peak, std::abs (y));
        }
        highBand[sweep].push_back (peak);
    }

    const float steady = highBand[0][0], swept = highBand[1][0];
    check (swept < 1.0e-3f && swept < steady * 4.0f + 1.0e-4f,
           "energy above 6 kHz during sweep " + std::to_string (20.0 * std::log10 (swept + 1e-12))
           + " dBFS (steady speed " + std::to_string (20.0 * std::log10 (steady + 1e-12)) + " dBFS) – no crackle");
}

static void testPanningAndLayouts()
{
    std::puts ("Pan and channel layouts");
    // Mono in -> stereo out, hard-left head
    DrumEchoEngine e;
    e.prepare (48000.0, 1, 2);
    auto p = singleHead (10.0f);
    p.headPan[0] = -1.0f;
    p.headLevel[0] = 0.5f;
    e.setParameters (p, true);
    Buffers b (2000);
    b.l[0] = 1.0f;
    float* ch[2] = { b.l.data(), b.r.data() };
    const float* in[2] = { b.l.data(), b.l.data() };
    e.process (in, ch, 2000);
    check (maxAbs (b.r) < 1e-6f && std::abs (maxAbs (b.l) - 0.5f * kSqrt2) < 1e-3f,
           "mono->stereo, pan -100: right silent, left +3 dB (constant power)");

    // Stereo, centred head keeps L/R image intact
    DrumEchoEngine s;
    s.prepare (48000.0, 2, 2);
    s.setParameters (singleHead (10.0f), true);
    Buffers c (2000);
    c.l[0] = 1.0f;          // impulse only on the left channel
    run (s, c);
    check (std::abs (c.l[480] - 1.0f) < 1e-4f && std::abs (c.r[480]) < 1e-4f,
           "stereo drum, pan 0: left-only input stays left-only");

    // NaN from the host is not recorded
    DrumEchoEngine n;
    n.prepare (48000.0, 1, 1);
    auto pn = singleHead (10.0f);
    pn.headFeedback[0] = 0.5f; pn.feedbackMaster = 1.0f;
    n.setParameters (pn, true);
    Buffers d (4800);
    d.l[0] = std::nanf ("");
    d.l[1] = 1.0f;
    run (n, d, 256, 1);
    check (allFinite (d.l) && maxAbs (d.l, 400) > 0.5f, "NaN input sample is rejected, engine keeps running");
}

// ---------------------------------------------------------------- v1.0 features
static void testAllFeaturesStable()
{
    std::puts ("v1.0: every feature at its maximum");
    std::mt19937 rng (77);
    std::uniform_real_distribution<float> noiseDist (-1.0f, 1.0f);

    for (int os : { 1, 2, 4 })
    {
        DrumEchoEngine e;
        e.prepare (48000.0, 2, 2);
        EngineParameters p;
        p.mode = OperatingMode::experimental;
        p.headFeedback = { 1.0f, 1.0f, 1.0f, 1.0f };
        p.headCrossFeedback = { 1.0f, 1.0f, 1.0f, 1.0f };
        p.headPitch = { 12.0f, -12.0f, 7.0f, -5.0f };
        p.headRoute = { 1, 2, 3, 0 };
        p.feedbackMaster = 1.0f;
        p.driveDb = 18.0f; p.saturation = 1.0f; p.hysteresis = 1.0f; p.degradation = 1.0f; p.noise = 1.0f;
        p.wear = Wear::worn;
        p.wow = 1.0f; p.flutter = 1.0f; p.drift = 1.0f; p.mechanicalNoise = 1.0f;
        p.feedbackDrive = 1.0f; p.feedbackTone = 1.0f; p.reverse = true;
        p.oversampling = os;
        p.limiter = true;
        p.shakeIntensity = 1.0f; p.shakeChaos = 1.0f; p.shakeSpeed = 1.0f;
        p.inputGainDb = 12.0f; p.mix = 1.0f;
        e.setParameters (p, true);

        Buffers b (48000 * 6);
        for (size_t i = 0; i < 48000 * 2; ++i) { b.l[i] = noiseDist (rng); b.r[i] = noiseDist (rng); }
        e.pressShake (1.0f);
        run (e, b, 128);
        e.releaseShake();

        const float peak = std::max (maxAbs (b.l), maxAbs (b.r));
        check (allFinite (b.l) && allFinite (b.r) && peak <= 1.0f,
               "oversampling " + std::to_string (os) + "x, all features max + shake + limiter: finite, peak "
               + std::to_string (peak) + " (<= 0 dBFS)");
    }
}

static void testFreezeHoldsTheDrum()
{
    std::puts ("v1.0: freeze");
    DrumEchoEngine e;
    e.prepare (48000.0, 1, 1);
    auto p = singleHead (100.0f);
    e.setParameters (p, true);

    Buffers b (48000 * 7);                           // longer than one drum revolution (≈5.5 s at 48 kHz)
    b.l[0] = 1.0f;                                   // impulse recorded before the freeze
    for (size_t start = 0; start < b.l.size(); start += 256)
    {
        if (start == 4096) { p.freeze = true; e.setParameters (p); }
        if (start >= 48000)                           // new loud input while frozen
            for (size_t i = start; i < std::min (start + 256, b.l.size()); ++i) b.l[i] = 0.9f;
        float* ch[2] = { b.l.data() + start, b.r.data() + start };
        const float* in[2] = { ch[0], ch[0] };
        e.process (in, ch, (int) std::min<size_t> (256, b.l.size() - start));
    }
    // the impulse comes round again once per drum revolution; the new input never appears
    const double circumference = e.getDrumCircumferenceSeconds();
    const size_t again = (size_t) std::lround (circumference * 48000.0) + 4800;
    check (again < b.l.size() && std::abs (b.l[again]) > 0.5f,
           "frozen impulse returns after one drum revolution (" + std::to_string (circumference) + " s)");
}

static void testLimiterCeiling()
{
    std::puts ("v1.0: output limiter");
    DrumEchoEngine e;
    e.prepare (48000.0, 2, 2);
    EngineParameters p;
    p.limiter = true;
    p.inputGainDb = 24.0f;
    p.outputGainDb = 12.0f;
    e.setParameters (p, true);
    Buffers b (48000);
    for (size_t i = 0; i < b.l.size(); ++i) b.l[i] = b.r[i] = 0.8f * std::sin (2.0f * kPi * 200.0f * (float) i / 48000.0f);
    run (e, b);
    const float peak = std::max (maxAbs (b.l), maxAbs (b.r));
    check (peak <= 1.0f && e.getLimiterReductionDb() < -1.0f,
           "+36 dB of gain stays below 0 dBFS with the limiter (peak " + std::to_string (peak) + ")");
}

static void testOversamplingLatencyCompensated()
{
    std::puts ("v1.0: oversampling latency compensation");
    for (int os : { 1, 2, 4 })
    {
        DrumEchoEngine e;
        e.prepare (48000.0, 1, 1);
        auto p = singleHead (100.0f);
        p.oversampling = os;
        p.saturation = 0.5f;
        e.setParameters (p, true);
        Buffers b (6000);
        b.l[0] = 0.5f;
        run (e, b, 64, 1);
        const size_t pos = argMaxAbs (b.l, 1);
        check (pos >= 4798 && pos <= 4802, std::to_string (os) + "x: echo peak at sample " + std::to_string (pos) + " (expected 4800)");
    }
}

static void testShakeTriggerModes()
{
    std::puts ("v1.0: DRUM SHAKE trigger modes");
    ShakeEnvelope env;
    env.prepare (48000.0);
    ShakeSettings s;

    s.mode = ShakeMode::momentary; env.setSettings (s); env.reset();
    env.press (1.0f);
    for (int i = 0; i < 4800; ++i) env.next();
    const bool heldOn = env.isActive();
    env.release();
    for (int i = 0; i < 48000 * 3; ++i) env.next();
    check (heldOn && ! env.isActive(), "momentary: active while held, recovers after release");

    s.mode = ShakeMode::toggle; env.setSettings (s); env.reset();
    env.press (1.0f); env.release();
    for (int i = 0; i < 48000; ++i) env.next();
    const bool stillOn = env.isActive();
    env.press (1.0f);
    for (int i = 0; i < 48000 * 3; ++i) env.next();
    check (stillOn && ! env.isActive(), "toggle: first press on, second press off");

    s.mode = ShakeMode::oneShot; s.durationS = 0.5f; s.recoveryS = 0.2f; env.setSettings (s); env.reset();
    env.press (1.0f); env.release();
    for (int i = 0; i < 48000 * 2; ++i) env.next();
    check (! env.isActive(), "one-shot: ends by itself after DURATION + RECOVERY");
}

static void testPerformance()
{
    std::puts ("Performance");
    DrumEchoEngine e;
    e.prepare (48000.0, 2, 2);
    EngineParameters p;
    e.setParameters (p, true);
    const size_t len = 48000 * 20;
    Buffers b (len);
    std::mt19937 rng (5);
    std::uniform_real_distribution<float> noise (-0.5f, 0.5f);
    for (size_t i = 0; i < len; ++i) { b.l[i] = noise (rng); b.r[i] = noise (rng); }

    const auto t0 = std::chrono::steady_clock::now();
    run (e, b, 128);
    const auto t1 = std::chrono::steady_clock::now();
    const double secs = std::chrono::duration<double> (t1 - t0).count();
    const double cpu  = 100.0 * secs / 20.0;
    std::printf ("  20 s stereo @48 kHz, 4 heads: %.3f s -> %.2f %% of one core\n", secs, cpu);
    check (cpu < 5.0, "real-time CPU load below 5 % of one core");
}

int main()
{
    testDelayAccuracy();
    testFractionalDelay();
    testFourHeadsShareDrum();
    testFeedback();
    testStability();
    testNoClicksUnderAutomation();
    testDrumSpeedSweepIsClean();
    testPanningAndLayouts();
    testAllFeaturesStable();
    testFreezeHoldsTheDrum();
    testLimiterCeiling();
    testOversamplingLatencyCompensated();
    testShakeTriggerModes();
    testPerformance();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
                 failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
