// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  tools/RenderDemos.cpp
//
//  Renders audio demos through the real DrumEchoEngine (the same code that runs
//  inside the plugin). Source material is synthesised here so the demos are
//  reproducible: plucked string (Karplus-Strong), drum loop, chord stabs.
//  Parameter automation is applied every 64 samples, like a DAW would.
//
//  Build: g++ -std=c++17 -O2 tools/RenderDemos.cpp Source/dsp/DrumEchoEngine.cpp -o RenderDemos
//  Run:   ./RenderDemos <output-dir>
// =============================================================================
#include "../Source/dsp/DrumEchoEngine.h"

#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>

using namespace eho::dsp;

namespace
{
    constexpr double kSR = 48000.0;

    struct Stereo
    {
        std::vector<float> l, r;
        explicit Stereo (double seconds) : l ((size_t) (seconds * kSR), 0.0f), r ((size_t) (seconds * kSR), 0.0f) {}
        size_t size() const { return l.size(); }
        void add (size_t i, float a, float pan = 0.0f)   // pan -1..1
        {
            if (i >= size()) return;
            l[i] += a * std::sqrt (0.5f * (1.0f - pan));
            r[i] += a * std::sqrt (0.5f * (1.0f + pan));
        }
    };

    std::mt19937 rng (2026);
    float noise() { return std::uniform_real_distribution<float> (-1.0f, 1.0f) (rng); }

    float midiToHz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }

    // ---- sources -------------------------------------------------------------
    void pluck (Stereo& s, double t, float note, float amp, float pan = 0.0f, float /*unused*/ = 0.0f)
    {
        // Noise-free plucked string: additive harmonics with a slight string
        // inharmonicity; higher partials decay faster (like a real string).
        // 3 ms raised-cosine attack. Contains no noise component at all.
        const double f0 = midiToHz (note);
        const size_t start = (size_t) (t * kSR), len = (size_t) (kSR * 2.5);
        const size_t attack = (size_t) (0.003 * kSR);
        constexpr int kPartials = 14;
        double phase[kPartials] {};
        for (size_t n = 0; n < len; ++n)
        {
            const double tt = (double) n / kSR;
            float y = 0.0f;
            for (int k = 1; k <= kPartials; ++k)
            {
                const double fk = f0 * k * std::sqrt (1.0 + 0.0004 * k * k);
                if (fk > 16000.0) break;
                phase[k - 1] += fk / kSR;
                const double a = (1.0 / k) * std::exp (-tt * (1.6 + 0.9 * k));
                y += (float) (a * std::sin (2.0 * kPi * phase[k - 1]));
            }
            const float env = n < attack ? 0.5f - 0.5f * std::cos (kPi * (float) n / (float) attack) : 1.0f;
            s.add (start + n, amp * 0.28f * y * env, pan);
        }
    }

    void kick (Stereo& s, double t, float amp)
    {
        double phase = 0.0;
        const size_t start = (size_t) (t * kSR);
        for (size_t n = 0; n < (size_t) (0.45 * kSR); ++n)
        {
            const double tt = (double) n / kSR;
            const double f = 45.0 + 110.0 * std::exp (-tt * 28.0);
            phase += 2.0 * kPi * f / kSR;
            const float env = (float) std::exp (-tt * 7.0);
            const float click = n < 96 ? 0.4f * noise() * (1.0f - (float) n / 96.0f) : 0.0f;
            s.add (start + n, amp * (env * (float) std::sin (phase) + click));
        }
    }

    void snare (Stereo& s, double t, float amp)
    {
        const size_t start = (size_t) (t * kSR);
        float bp1 = 0.0f, bp2 = 0.0f;
        for (size_t n = 0; n < (size_t) (0.3 * kSR); ++n)
        {
            const double tt = (double) n / kSR;
            // crude band-passed noise
            const float x = noise();
            bp1 += 0.35f * (x - bp1);
            bp2 += 0.08f * (bp1 - bp2);
            const float body = 0.5f * (float) (std::sin (2.0 * kPi * 190.0 * tt) * std::exp (-tt * 30.0));
            s.add (start + n, amp * ((bp1 - bp2) * 1.8f * (float) std::exp (-tt * 16.0) + body), 0.05f);
        }
    }

    void hat (Stereo& s, double t, float amp, float pan)
    {
        const size_t start = (size_t) (t * kSR);
        float prev = 0.0f;
        for (size_t n = 0; n < (size_t) (0.06 * kSR); ++n)
        {
            const float x = noise();
            const float hp = x - prev;    // simple high-pass
            prev = x;
            s.add (start + n, amp * 0.5f * hp * (float) std::exp (-(double) n / kSR * 70.0), pan);
        }
    }

    void chordStab (Stereo& s, double t, std::initializer_list<float> notes, float amp, double length = 0.35)
    {
        const size_t start = (size_t) (t * kSR);
        const size_t len = (size_t) (length * kSR);
        float lp = 0.0f;
        std::vector<double> ph (notes.size(), 0.0);
        for (size_t n = 0; n < len + 2400; ++n)
        {
            float x = 0.0f;
            size_t k = 0;
            for (float note : notes)
            {
                ph[k] += midiToHz (note) * (1.0 + 0.002 * (double) k) / kSR;
                ph[k] -= std::floor (ph[k]);
                x += (float) (2.0 * ph[k] - 1.0);   // saw
                ++k;
            }
            x /= (float) notes.size();
            const double tt = (double) n / kSR;
            const float cutoff = 0.04f + 0.25f * (float) std::exp (-tt * 9.0);
            lp += cutoff * (x - lp);
            const float env = n < len ? 1.0f : 1.0f - (float) (n - len) / 2400.0f;
            s.add (start + n, amp * lp * env * (n < 240 ? (float) n / 240.0f : 1.0f));
        }
    }

    // ---- rendering -----------------------------------------------------------
    using Automation = std::function<void (EngineParameters&, double seconds)>;

    Stereo render (const Stereo& in, EngineParameters p, const Automation& automate)
    {
        DrumEchoEngine e;
        e.prepare (kSR, 2, 2);
        if (automate) automate (p, 0.0);
        e.setParameters (p, true);

        Stereo out = in;
        const size_t block = 64;
        for (size_t start = 0; start < out.size(); start += block)
        {
            if (automate)
            {
                automate (p, (double) start / kSR);
                e.setParameters (p);
            }
            const int n = (int) std::min (block, out.size() - start);
            float* ch[2] = { out.l.data() + start, out.r.data() + start };
            const float* inp[2] = { ch[0], ch[1] };
            e.process (inp, ch, n);
        }
        return out;
    }

    float lerpCurve (double t, std::initializer_list<std::pair<double, float>> points)
    {
        auto it = points.begin();
        if (t <= it->first) return it->second;
        for (auto a = points.begin(), b = a + 1; b != points.end(); ++a, ++b)
            if (t <= b->first)
            {
                const double u = (t - a->first) / (b->first - a->first);
                const double s = 0.5 - 0.5 * std::cos (u * kPi);   // smooth knob movement
                return a->second + (float) s * (b->second - a->second);
            }
        return (points.end() - 1)->second;
    }

    void writeWav (const std::string& path, const Stereo& s)
    {
        FILE* f = std::fopen (path.c_str(), "wb");
        if (! f) { std::printf ("cannot write %s\n", path.c_str()); return; }

        const uint32_t frames = (uint32_t) s.size(), bytes = frames * 2 * 3;
        auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
        auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
        std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
        u32 (16); u16 (1); u16 (2); u32 ((uint32_t) kSR); u32 ((uint32_t) kSR * 6); u16 (6); u16 (24);
        std::fwrite ("data", 1, 4, f); u32 (bytes);

        float peak = 0.0f;
        for (size_t i = 0; i < s.size(); ++i)
            for (float v : { s.l[i], s.r[i] })
            {
                peak = std::max (peak, std::abs (v));
                const int32_t q = (int32_t) std::lround (std::clamp (v, -1.0f, 1.0f) * 8388607.0f);
                const uint8_t b[3] = { (uint8_t) (q & 0xff), (uint8_t) ((q >> 8) & 0xff), (uint8_t) ((q >> 16) & 0xff) };
                std::fwrite (b, 1, 3, f);
            }
        std::fclose (f);
        std::printf ("  %-44s %5.1f s  peak %+5.1f dBFS\n", path.substr (path.find_last_of ('/') + 1).c_str(),
                     (double) s.size() / kSR, 20.0 * std::log10 (std::max (peak, 1.0e-9f)));
    }

    /** One file per demo: the dry source first, a short pause, then the same
        source through EHOMUNIZAM – so the effect is easy to judge. */
    void writeDemo (const std::string& dir, const std::string& name, const Stereo& dry, const Stereo& wet)
    {
        size_t lastDry = 0;
        for (size_t i = 0; i < dry.size(); ++i)
            if (std::max (std::abs (dry.l[i]), std::abs (dry.r[i])) > 0.001f) lastDry = i;

        const size_t dryLen = std::min (dry.size(), lastDry + (size_t) (0.4 * kSR));
        const size_t gap    = (size_t) (1.0 * kSR);
        Stereo ab ((double) (dryLen + gap + wet.size()) / kSR);
        for (size_t i = 0; i < dryLen; ++i)     { ab.l[i] = dry.l[i]; ab.r[i] = dry.r[i]; }
        for (size_t i = 0; i < wet.size(); ++i) { ab.l[dryLen + gap + i] = wet.l[i]; ab.r[dryLen + gap + i] = wet.r[i]; }
        writeWav (dir + "/" + name + ".wav", ab);
    }
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";

    // ---------------------------------------------------------------- 1
    {   // Classic four-head echo on a plucked phrase (Vintage, factory defaults
        // with a little more mix) – the "Echorec" picture.
        Stereo dry (12.0);
        const float phrase[] = { 57, 60, 64, 67, 69, 67, 64, 72 };
        for (int i = 0; i < 8; ++i)
            pluck (dry, 0.2 + i * 0.3, phrase[i], 0.45f, 0.0f);
        pluck (dry, 3.0, 45, 0.5f);

        EngineParameters p;               // factory defaults: 75/150/225/300 ms, L30/R30/L60/R60
        p.mix = 0.45f;
        p.headFeedback = { 0.45f, 0.0f, 0.0f, 0.0f };
        writeDemo (dir, "01_Classic_Four_Heads_Vintage", dry, render (dry, p, {}));
    }

    // ---------------------------------------------------------------- 2
    {   // Rhythmic heads at 100 BPM: dotted 1/16, 1/8, dotted 1/8, 1/4 – drum loop.
        const double beat = 60.0 / 100.0;
        Stereo dry (14.0);
        for (int bar = 0; bar < 4; ++bar)
        {
            const double b0 = 0.1 + bar * 4 * beat;
            kick (dry, b0, 0.5f);  kick (dry, b0 + 2.5 * beat, 0.38f);
            snare (dry, b0 + beat, 0.35f); snare (dry, b0 + 3 * beat, 0.35f);
            for (int e = 0; e < 8; ++e) hat (dry, b0 + e * beat / 2, e % 2 ? 0.16f : 0.26f, 0.3f);
        }
        snare (dry, 0.1 + 16 * beat, 0.38f);   // final hit, let the heads play it out

        EngineParameters p;
        const float q = (float) (beat * 1000.0);
        p.headTimeMs   = { q * 0.375f, q * 0.5f, q * 0.75f, q };
        p.headLevel    = { 0.55f, 0.6f, 0.5f, 0.45f };
        p.headPan      = { -0.7f, 0.7f, -0.35f, 0.35f };
        p.headFeedback = { 0.0f, 0.0f, 0.15f, 0.4f };
        p.feedbackMaster = 0.85f;
        p.mix = 0.4f;
        writeDemo (dir, "02_Rhythmic_Four_Heads_100BPM", dry, render (dry, p, {}));
    }

    // ---------------------------------------------------------------- 3
    {   // Drum speed sweep during a long feedback tail: all heads move together,
        // pitch bends while the drum accelerates/decelerates.
        Stereo dry (16.0);
        const float phrase[] = { 62, 65, 69, 72 };
        for (int i = 0; i < 4; ++i) pluck (dry, 0.2 + i * 0.25, phrase[i], 0.5f);
        for (int i = 0; i < 4; ++i) pluck (dry, 6.0 + i * 0.25, phrase[3 - i] - 5.0f, 0.45f);

        EngineParameters p;
        p.headTimeMs   = { 120.0f, 240.0f, 360.0f, 480.0f };
        p.headFeedback = { 0.0f, 0.65f, 0.0f, 0.3f };
        p.feedbackMaster = 1.0f;
        p.mix = 0.55f;
        auto speed = [] (EngineParameters& q, double t)
        {
            q.drumSpeed = lerpCurve (t, { { 1.8, 1.0f }, { 4.3, 0.55f }, { 6.5, 0.55f }, { 9.0, 1.7f }, { 11.0, 1.0f } });
        };
        writeDemo (dir, "03_Drum_Speed_Sweep", dry, render (dry, p, speed));
    }

    // ---------------------------------------------------------------- 4
    {   // Turning the TIME knobs while chords play: tape-style glides, no clicks.
        Stereo dry (14.0);
        for (int i = 0; i < 10; ++i)
            chordStab (dry, 0.2 + i * 1.2, i % 2 ? std::initializer_list<float> { 53, 57, 60, 64 }
                                                 : std::initializer_list<float> { 50, 57, 62, 65 }, 0.5f, 0.18);

        EngineParameters p;
        p.headEnabled  = { true, true, false, false };
        p.headLevel    = { 0.75f, 0.6f, 0.0f, 0.0f };
        p.headPan      = { -0.6f, 0.6f, 0.0f, 0.0f };
        p.headFeedback = { 0.5f, 0.3f, 0.0f, 0.0f };
        p.feedbackMaster = 0.8f;
        p.mix = 0.5f;
        auto knobs = [] (EngineParameters& q, double t)
        {
            q.headTimeMs[0] = lerpCurve (t, { { 2.0, 400.0f }, { 4.0, 90.0f }, { 7.0, 90.0f }, { 9.5, 650.0f } });
            q.headTimeMs[1] = lerpCurve (t, { { 3.0, 600.0f }, { 6.0, 300.0f }, { 10.0, 300.0f }, { 12.0, 900.0f } });
        };
        writeDemo (dir, "04_Time_Knob_Glides", dry, render (dry, p, knobs));
    }

    // ---------------------------------------------------------------- 5
    {   // Experimental mode: loop gain above unity → controlled self-oscillation,
        // then Feedback Master is pulled down and the drum calms.
        Stereo dry (16.0);
        snare (dry, 0.2, 0.6f);
        pluck (dry, 0.6, 52, 0.5f);
        chordStab (dry, 1.4, { 40, 47, 52 }, 0.45f, 0.25);

        EngineParameters p;
        p.mode = OperatingMode::experimental;
        p.headTimeMs   = { 90.0f, 210.0f, 330.0f, 470.0f };
        p.headLevel    = { 0.45f, 0.45f, 0.45f, 0.45f };
        p.headPan      = { -0.8f, 0.8f, -0.4f, 0.4f };
        p.headFeedback = { 0.35f, 0.35f, 0.3f, 0.3f };
        p.mix = 0.6f;
        p.outputGainDb = -7.0f;   // self-oscillation is loud – trimmed like a user would
        auto fb = [] (EngineParameters& q, double t)
        {
            q.feedbackMaster = lerpCurve (t, { { 0.0, 0.85f }, { 3.0, 0.85f }, { 6.0, 1.0f }, { 11.0, 1.0f }, { 13.0, 0.35f } });
            q.drumSpeed      = lerpCurve (t, { { 7.0, 1.0f }, { 9.0, 0.8f }, { 11.0, 1.0f } });
        };
        writeDemo (dir, "05_Experimental_Self_Oscillation", dry, render (dry, p, fb));
    }

    return 0;
}
