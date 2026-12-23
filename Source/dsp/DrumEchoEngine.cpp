// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/DrumEchoEngine.cpp
// =============================================================================
#include "DrumEchoEngine.h"

namespace eho::dsp
{
    // Smoothing time constants. Head time and drum speed are deliberately slow:
    // they model mechanical inertia (a head carriage / motor cannot jump), and
    // the resulting glide produces the natural tape-like pitch bend.
    namespace tau
    {
        constexpr double headTime = 0.060;   // ×2 cascaded stages
        constexpr double speed    = 0.350;
        constexpr double gain     = 0.020;
        constexpr double enable   = 0.010;
        constexpr double tone     = 0.050;
    }

    DrumEchoEngine::ModeTargets DrumEchoEngine::targetsFor (OperatingMode m) noexcept
    {
        // Vintage: darker repeats, loop can never exceed 0.95 total gain.
        // Experimental: brighter repeats, loop gain may exceed unity → the loop
        // protection stage bounds the level, giving controlled self-oscillation.
        if (m == OperatingMode::experimental)
            return { 11000.0f, 35.0f, 1.20f };

        return { 4500.0f, 80.0f, 0.95f };
    }

    void DrumEchoEngine::prepare (double newSampleRate, int numInputChannels, int numOutputChannels)
    {
        sampleRate = newSampleRate;
        numTracks  = std::clamp (numInputChannels, 1, MagneticDrum::kMaxTracks);
        numOutputs = std::clamp (numOutputChannels, 1, 2);

        // Longest delay: 2000 ms head at the slowest drum speed.
        const double maxDelaySeconds = (kMaxHeadTimeMs / 1000.0) / kMinDrumSpeed;
        drum.prepare (numTracks, sampleRate, maxDelaySeconds + 0.01);

        for (int h = 0; h < kNumHeads; ++h)
        {
            timeMs[(size_t) h].setTimeConstant  (sampleRate, tau::headTime);
            timeMs2[(size_t) h].setTimeConstant (sampleRate, tau::headTime);
            level[(size_t) h].setTimeConstant   (sampleRate, tau::gain);
            feedback[(size_t) h].setTimeConstant(sampleRate, tau::gain);
            enable[(size_t) h].setTimeConstant  (sampleRate, tau::enable);
            panL[(size_t) h].setTimeConstant    (sampleRate, tau::gain);
            panR[(size_t) h].setTimeConstant    (sampleRate, tau::gain);
            panSide[(size_t) h].setTimeConstant (sampleRate, tau::gain);
        }

        speed.setTimeConstant       (sampleRate, tau::speed);
        fbMaster.setTimeConstant    (sampleRate, tau::gain);
        inGain.setTimeConstant      (sampleRate, tau::gain);
        outGain.setTimeConstant     (sampleRate, tau::gain);
        dryGain.setTimeConstant     (sampleRate, tau::gain);
        wetGain.setTimeConstant     (sampleRate, tau::gain);
        width.setTimeConstant       (sampleRate, tau::gain);
        loopLpCoeff.setTimeConstant (sampleRate, tau::tone);
        loopHpCoeff.setTimeConstant (sampleRate, tau::tone);
        loopCeiling.setTimeConstant (sampleRate, tau::tone);

        reset();
    }

    void DrumEchoEngine::reset()
    {
        drum.clear();
        for (auto& f : loopLowPass)  f.reset();
        for (auto& f : loopHighPass) f.reset();
        for (auto& p : headPeak)     p.store (0.0f);
        phaseAccumulator = 0.0;
    }

    void DrumEchoEngine::setParameters (const EngineParameters& p, bool snap) noexcept
    {
        auto set = [snap] (OnePoleSmoother& s, float v)
        {
            if (snap) s.reset (v); else s.setTarget (v);
        };

        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
        {
            const float t = std::clamp (p.headTimeMs[h], 1.0f, kMaxHeadTimeMs);
            set (timeMs[h], t);
            if (snap && drum.getSize() > 0)
            {
                timeMs2[h].reset (t);
                delaySamples[h] = std::clamp (t * (float) (sampleRate / 1000.0) / std::clamp (p.drumSpeed, kMinDrumSpeed, kMaxDrumSpeed),
                                              MagneticDrum::kMinReadDelay, drum.getMaxReadDelay());
            }
            set (level[h],    std::clamp (p.headLevel[h], 0.0f, 1.0f));
            set (feedback[h], std::clamp (p.headFeedback[h], 0.0f, 1.0f));
            set (enable[h],   p.headEnabled[h] ? 1.0f : 0.0f);

            // Constant-power pan for the mid signal, normalised to unity at centre
            // (so a centred head is neither boosted nor cut). The side signal of a
            // stereo head narrows towards the extremes.
            const float pan   = std::clamp (p.headPan[h], -1.0f, 1.0f);
            const float theta = (pan + 1.0f) * 0.25f * kPi;
            set (panL[h],    std::cos (theta) * kSqrt2);
            set (panR[h],    std::sin (theta) * kSqrt2);
            set (panSide[h], 1.0f - std::abs (pan));
        }

        set (speed,    std::clamp (p.drumSpeed, kMinDrumSpeed, kMaxDrumSpeed));
        set (fbMaster, std::clamp (p.feedbackMaster, 0.0f, 1.0f));
        set (inGain,   dbToGain (std::clamp (p.inputGainDb,  -48.0f, 24.0f)));
        set (outGain,  dbToGain (std::clamp (p.outputGainDb, -48.0f, 24.0f)));

        // Echo-style mix law: dry stays at unity up to 50 %, wet reaches unity at 50 %.
        const float m = std::clamp (p.mix, 0.0f, 1.0f);
        set (dryGain, std::min (1.0f, 2.0f * (1.0f - m)));
        set (wetGain, std::min (1.0f, 2.0f * m));
        set (width,   std::clamp (p.width, 0.0f, 2.0f));

        const auto t = targetsFor (p.mode);
        set (loopLpCoeff, OnePoleLowPass::coefficientFor  (t.lowPassHz,  sampleRate));
        set (loopHpCoeff, OnePoleHighPass::coefficientFor (t.highPassHz, sampleRate));
        set (loopCeiling, t.loopGainCeiling);
    }

    void DrumEchoEngine::process (const float* const* input, float* const* output, int numSamples) noexcept
    {
        const float msToSamples = (float) (sampleRate / 1000.0);
        const float minDelay    = MagneticDrum::kMinReadDelay;
        const float maxDelay    = drum.getMaxReadDelay();
        const bool  stereoDrum  = numTracks == 2;
        const bool  stereoOut   = numOutputs == 2;

        std::array<float, kNumHeads> peaks {};
        float outPeak = 0.0f;
        bool  limiting = false;
        double phaseInc = 0.0;

        for (int n = 0; n < numSamples; ++n)
        {
            // ---------------------------------------------------------------- input
            const float gIn = inGain.next();
            float x[2];
            x[0] = input[0][n] * gIn;
            x[1] = stereoDrum ? input[1][n] * gIn : x[0];
            // A single NaN/Inf from the host must never be recorded onto the drum,
            // otherwise it would circulate in the feedback loop forever.
            if (! std::isfinite (x[0])) x[0] = 0.0f;
            if (! std::isfinite (x[1])) x[1] = 0.0f;

            const float spd = speed.next();
            phaseInc += spd;

            // ------------------------------------------------------ playback heads
            float fbSum[2]   = { 0.0f, 0.0f };
            float wet[2]     = { 0.0f, 0.0f };
            float loopGain   = 0.0f;

            for (size_t h = 0; h < (size_t) kNumHeads; ++h)
            {
                const float en  = enable[h].next();
                const float lev = level[h].next() * en;
                const float fb  = feedback[h].next() * en;
                const float pl  = panL[h].next();
                const float pr  = panR[h].next();
                const float ps  = panSide[h].next();
                timeMs2[h].setTarget (timeMs[h].next());
                const float tms = timeMs2[h].next();

                // Head position on the drum → delay at the current surface speed,
                // then the mechanical slew limit.
                const float target = std::clamp (tms * msToSamples / spd, minDelay, maxDelay);
                float& d = delaySamples[h];
                d += std::clamp (target - d, -kMaxDelaySlew, kMaxDelaySlew);

                if (en <= 0.0f)       // fully disabled: no read, no CPU
                    continue;

                const float l = drum.read (0, d);
                const float r = stereoDrum ? drum.read (1, d) : l;

                fbSum[0] += l * fb;
                fbSum[1] += r * fb;
                loopGain += fb;

                peaks[h] = std::max (peaks[h], std::max (std::abs (l), std::abs (r)) * lev);

                if (stereoOut)
                {
                    if (stereoDrum)
                    {
                        const float mid  = 0.5f * (l + r);
                        const float side = 0.5f * (l - r) * ps;
                        wet[0] += lev * (mid * pl + side);
                        wet[1] += lev * (mid * pr - side);
                    }
                    else
                    {
                        wet[0] += lev * l * pl;
                        wet[1] += lev * l * pr;
                    }
                }
                else
                {
                    wet[0] += lev * (stereoDrum ? 0.5f * (l + r) : l);
                }
            }

            // ------------------------------------------------------- feedback loop
            // Total loop gain is bounded by the mode ceiling. Σ of the sends is an
            // upper bound of the true loop gain (coherent summation), so scaling
            // it below 1 guarantees a decaying loop in Vintage mode.
            const float master  = fbMaster.next();
            const float ceiling = loopCeiling.next();
            const float lpC     = loopLpCoeff.next();
            const float hpC     = loopHpCoeff.next();

            loopGain *= master;
            const bool  atCeiling = loopGain > ceiling;
            const float scale = atCeiling ? master * (ceiling / loopGain) : master;

            for (int t = 0; t < numTracks; ++t)
            {
                float f = fbSum[t] * scale;
                f = loopHighPass[(size_t) t].process (f, hpC);
                f = loopLowPass[(size_t) t].process (f, lpC);
                // Loop protection: transparent below 1.0, asymptote 1.5.
                // Lamp: the loop is at/above unity gain (self-oscillation regime) while
                // carrying signal, or the protection stage is engaged.
                limiting = limiting || (std::abs (f) > 1.0f)
                                    || (std::min (loopGain, ceiling) >= 0.999f && std::abs (f) > 1.0e-3f);
                f = kneeClip (f, 1.0f, 1.5f);
                drum.write (t, x[t] + f);
            }
            drum.advance();

            // ----------------------------------------------------------- wet bus
            if (stereoOut)
            {
                const float w    = width.next();
                const float mid  = 0.5f * (wet[0] + wet[1]);
                const float side = 0.5f * (wet[0] - wet[1]) * w;
                wet[0] = mid + side;
                wet[1] = mid - side;
            }

            const float gDry = dryGain.next();
            const float gWet = wetGain.next();
            const float gOut = outGain.next();

            for (int c = 0; c < numOutputs; ++c)
            {
                // Wet protection: transparent up to 0 dBFS, asymptote +6 dBFS.
                const float w   = kneeClip (wet[c], 1.0f, 2.0f);
                const float dry = (c == 0 || ! stereoDrum) ? x[0] : x[1];
                float y = (dry * gDry + w * gWet) * gOut;

                // Emergency guard: never let NaN/Inf or > +12 dBFS leave the plugin.
                if (! std::isfinite (y)) y = 0.0f;
                output[c][n] = std::clamp (y, -4.0f, 4.0f);
                outPeak = std::max (outPeak, std::abs (output[c][n]));
            }
        }

        // Denormal hygiene on recursive states (once per block is enough).
        for (auto& f : loopLowPass)  f.flush();
        for (auto& f : loopHighPass) f.flush();

        // GUI read-outs
        phaseAccumulator += phaseInc / (sampleRate * kNominalRevolutionSeconds);
        phaseAccumulator -= std::floor (phaseAccumulator);
        drumPhase.store ((float) phaseAccumulator, std::memory_order_relaxed);
        currentSpeed.store (speed.getCurrent(), std::memory_order_relaxed);
        outputPeak.store (outPeak, std::memory_order_relaxed);
        loopLimiting.store (limiting, std::memory_order_relaxed);
        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
            headPeak[h].store (peaks[h], std::memory_order_relaxed);
    }
}
