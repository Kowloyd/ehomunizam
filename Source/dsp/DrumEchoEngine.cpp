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
        constexpr double filter   = 0.040;
        constexpr double model    = 0.080;
        constexpr double wear     = 0.300;
        constexpr double freeze   = 0.020;
        constexpr double dip      = 0.002;
    }

    namespace
    {
        constexpr int   kCoefficientInterval = 32;    // samples between filter-coefficient updates
        constexpr float kMaxExtraReadSeconds = 0.80f; // pitch window + shake jumps + modulation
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

    // =========================================================================
    void DrumEchoEngine::prepare (double newSampleRate, int numInputChannels, int numOutputChannels)
    {
        sampleRate = newSampleRate;
        numTracks  = std::clamp (numInputChannels, 1, MagneticDrum::kMaxTracks);
        numOutputs = std::clamp (numOutputChannels, 1, 2);

        // Longest read: 2000 ms head at the slowest speed + pitch window, shake
        // jumps and modulation.
        const double maxDelaySeconds = (kMaxHeadTimeMs / 1000.0) / kMinDrumSpeed + kMaxExtraReadSeconds;
        drum.prepare (numTracks, sampleRate, maxDelaySeconds);

        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
        {
            timeMs[h].setTimeConstant        (sampleRate, tau::headTime);
            timeMs2[h].setTimeConstant       (sampleRate, tau::headTime);
            level[h].setTimeConstant         (sampleRate, tau::gain);
            feedback[h].setTimeConstant      (sampleRate, tau::gain);
            crossFeedback[h].setTimeConstant (sampleRate, tau::gain);
            enable[h].setTimeConstant        (sampleRate, tau::enable);
            panL[h].setTimeConstant          (sampleRate, tau::gain);
            panR[h].setTimeConstant          (sampleRate, tau::gain);
            panSide[h].setTimeConstant       (sampleRate, tau::gain);
            modDepth[h].setTimeConstant      (sampleRate, tau::model);
            highPassHz[h].setTimeConstant    (sampleRate, tau::filter);
            lowPassHz[h].setTimeConstant     (sampleRate, tau::filter);
            dropDip[h].setTimeConstant       (sampleRate, tau::dip);

            readers[h].prepare (sampleRate);
            shakeEvents[h].prepare (sampleRate, 0x1234567u + 7919u * (uint32_t) h);
            dropouts[h].prepare (sampleRate, 0xabcdef1u + 104729u * (uint32_t) h);
        }

        for (auto* s : { &speed })                                                        s->setTimeConstant (sampleRate, tau::speed);
        for (auto* s : { &fbMaster, &inGain, &outGain, &dryGain, &wetGain, &width })      s->setTimeConstant (sampleRate, tau::gain);
        for (auto* s : { &loopLpCoeff, &loopHpCoeff, &loopCeiling, &fbTone, &fbDrive })   s->setTimeConstant (sampleRate, tau::tone);
        for (auto* s : { &drive, &saturation, &hysteresis, &degradation, &noise,
                         &wow, &flutter, &drift, &mechNoiseLevel,
                         &shakeIntensity, &shakeSpeed, &shakeChaos })                       s->setTimeConstant (sampleRate, tau::model);
        wearAmount.setTimeConstant (sampleRate, tau::wear);
        freezeGain.setTimeConstant (sampleRate, tau::freeze);

        for (int t = 0; t < MagneticDrum::kMaxTracks; ++t)
        {
            recordChains[(size_t) t].prepare (sampleRate);
            transport[(size_t) t].prepare (sampleRate, 0x2468aceu + 31u * (uint32_t) t);
        }
        mechanicalNoise.prepare (sampleRate);
        noiseRng.seed (0x13579bdu);
        shakeRng.seed (0x7f4a7c15u);
        shakeEnvelope.prepare (sampleRate);

        emphasisCoeff  = OnePoleLowPass::coefficientFor (3000.0f, sampleRate);
        limiterRelease = 1.0f - std::exp (-1.0f / (0.08f * (float) sampleRate));   // 80 ms release

        reset();
    }

    void DrumEchoEngine::reset()
    {
        drum.clear();
        for (auto& f : loopLowPass)  f.reset();
        for (auto& f : loopHighPass) f.reset();
        for (auto& f : hissShaping)  f.reset();
        for (auto& r : recordChains) r.reset();
        for (auto& t : transport)    t.reset();
        for (auto& r : readers)      r.reset();
        for (auto& e : shakeEvents)  e.reset();
        for (auto& d : dropouts)     d.reset();
        for (auto& head : channels)      for (auto& c : head) c.reset();
        for (auto& head : feedbackPaths) for (auto& c : head) c.reset();
        for (auto& p : headPeak)     p.store (0.0f);
        mechanicalNoise.reset();
        shakeEnvelope.reset();
        shakeNoise.reset();
        shakeLfoPhase = 0.0f;
        limiterGain = 1.0f;
        coefficientCounter = 0;
        phaseAccumulator = 0.0;
    }

    // =========================================================================
    void DrumEchoEngine::setParameters (const EngineParameters& p, bool snap) noexcept
    {
        auto set = [snap] (OnePoleSmoother& s, float v)
        {
            if (snap) s.reset (v); else s.setTarget (v);
        };

        const float spd = std::clamp (p.drumSpeed, kMinDrumSpeed, kMaxDrumSpeed);

        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
        {
            const float t = std::clamp (p.headTimeMs[h], 1.0f, kMaxHeadTimeMs);
            set (timeMs[h], t);
            if (snap && drum.getSize() > 0)
            {
                timeMs2[h].reset (t);
                delaySamples[h] = std::clamp (t * (float) (sampleRate / 1000.0) / spd,
                                              MagneticDrum::kMinReadDelay, drum.getMaxReadDelay());
            }
            set (level[h],         std::clamp (p.headLevel[h], 0.0f, 1.0f));
            set (feedback[h],      std::clamp (p.headFeedback[h], 0.0f, 1.0f));
            set (crossFeedback[h], std::clamp (p.headCrossFeedback[h], 0.0f, 1.0f));
            set (enable[h],        p.headEnabled[h] ? 1.0f : 0.0f);
            set (modDepth[h],      std::clamp (p.headModDepth[h], 0.0f, 2.0f));
            set (highPassHz[h],    std::clamp (p.headHighPassHz[h], 20.0f, 2000.0f));
            set (lowPassHz[h],     std::clamp (p.headLowPassHz[h], 1000.0f, 20000.0f));
            if (snap) dropDip[h].reset (1.0f);

            pitch[h] = std::clamp (p.headPitch[h], -12.0f, 12.0f);
            route[h] = std::clamp (p.headRoute[h], 0, kNumHeads - 1);

            // Constant-power pan for the mid signal, normalised to unity at centre
            // (so a centred head is neither boosted nor cut). The side signal of a
            // stereo head narrows towards the extremes.
            const float pan   = std::clamp (p.headPan[h], -1.0f, 1.0f);
            const float theta = (pan + 1.0f) * 0.25f * kPi;
            set (panL[h],    std::cos (theta) * kSqrt2);
            set (panR[h],    std::sin (theta) * kSqrt2);
            set (panSide[h], 1.0f - std::abs (pan));
        }

        set (speed,    spd);
        set (fbMaster, std::clamp (p.feedbackMaster, 0.0f, 1.0f));
        set (inGain,   dbToGain (std::clamp (p.inputGainDb,  -48.0f, 24.0f)));
        set (outGain,  dbToGain (std::clamp (p.outputGainDb, -48.0f, 24.0f)));

        // Echo-style mix law: dry stays at unity up to 50 %, wet reaches unity at 50 %.
        const float m = std::clamp (p.mix, 0.0f, 1.0f);
        set (dryGain, std::min (1.0f, 2.0f * (1.0f - m)));
        set (wetGain, std::min (1.0f, 2.0f * m));
        set (width,   std::clamp (p.width, 0.0f, 2.0f));

        const auto t = targetsFor (p.mode);
        modeLowPassHz  = t.lowPassHz;
        modeHighPassHz = t.highPassHz;
        set (loopCeiling, t.loopGainCeiling);

        // magnetic model
        set (drive,       dbToGain (std::clamp (p.driveDb, 0.0f, 18.0f)));
        set (saturation,  std::clamp (p.saturation, 0.0f, 1.0f));
        set (hysteresis,  std::clamp (p.hysteresis, 0.0f, 1.0f));
        set (degradation, std::clamp (p.degradation, 0.0f, 1.0f));
        set (noise,       std::clamp (p.noise, 0.0f, 1.0f));
        set (wearAmount,  p.wear == Wear::worn ? 1.0f : (p.wear == Wear::aged ? 0.5f : 0.0f));

        // mechanics
        set (wow,            std::clamp (p.wow, 0.0f, 1.0f));
        set (flutter,        std::clamp (p.flutter, 0.0f, 1.0f));
        set (drift,          std::clamp (p.drift, 0.0f, 1.0f));
        set (mechNoiseLevel, std::clamp (p.mechanicalNoise, 0.0f, 1.0f));

        // loop
        set (fbTone,     std::clamp (p.feedbackTone, -1.0f, 1.0f));
        set (fbDrive,    std::clamp (p.feedbackDrive, 0.0f, 1.0f));
        set (freezeGain, p.freeze ? 0.0f : 1.0f);
        reverseOn = p.reverse;

        // quality
        for (auto& r : recordChains) r.setOversampling (p.oversampling);
        osLatency = recordChains[0].getLatency();
        limiterOn = p.limiter;

        // DRUM SHAKE
        set (shakeIntensity, std::clamp (p.shakeIntensity, 0.0f, 1.0f));
        set (shakeSpeed,     std::clamp (p.shakeSpeed, 0.0f, 1.0f));
        set (shakeChaos,     std::clamp (p.shakeChaos, 0.0f, 1.0f));
        shakeEnvelope.setSettings (p.shake);

        if (snap)
        {
            updateCoefficients (spd);
            // start with the final loop filters, not with a glide from zero
            loopLpCoeff.reset (loopLpCoeff.getTarget());
            loopHpCoeff.reset (loopHpCoeff.getTarget());
        }
    }

    // =========================================================================
    void DrumEchoEngine::updateCoefficients (float drumSpeed) noexcept
    {
        const float sp   = std::clamp (drumSpeed, 0.25f, 2.5f);
        const float deg  = degradation.getCurrent();
        const float wear = wearAmount.getCurrent();
        const float sat  = saturation.getCurrent();

        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
        {
            auto& c = colours[h];

            // playback-head gap loss: lower with degradation and wear, scales with speed
            const float gapHz = lerp (16000.0f, 4500.0f, std::clamp (0.7f * deg + 0.3f * wear, 0.0f, 1.0f)) * sp;
            c.gap       = SvfTpt::make (gapHz, 0.6f, sampleRate);
            c.gapAmount = smoothStep (0.0f, 0.05f, deg + wear);

            // head bump (low-frequency resonance)
            c.bump     = SvfTpt::make (110.0f * sp, 1.2f, sampleRate);
            c.bumpGain = 0.4f * std::clamp (0.5f * deg + 0.3f * wear + 0.2f * sat, 0.0f, 1.0f);

            // user filters, cross-faded to bypass at their end stops
            const float hpHz = highPassHz[h].getCurrent();
            const float lpHz = lowPassHz[h].getCurrent();
            c.hp       = SvfTpt::make (hpHz, 0.707f, sampleRate);
            c.hpAmount = smoothStep (20.0f, 40.0f, hpHz);
            c.lp       = SvfTpt::make (lpHz, 0.707f, sampleRate);
            c.lpAmount = 1.0f - smoothStep (16000.0f, 19900.0f, lpHz);

            readers[h].setPitch (pitch[h], reverseOn, delaySamples[h]);
        }

        // loop tone: mode character × tone tilt × degradation
        const float tone = fbTone.getCurrent();
        const float lpHz = modeLowPassHz * std::pow (2.0f, 1.5f * tone) * lerp (1.0f, 0.35f, deg);
        const float hpHz = modeHighPassHz * std::pow (2.0f, -tone);
        loopLpCoeff.setTarget (OnePoleLowPass::coefficientFor (lpHz, sampleRate));
        loopHpCoeff.setTarget (OnePoleHighPass::coefficientFor (hpHz, sampleRate));

        // magnetic hiss level (−96 … −50 dBFS), more with wear
        const float n = std::clamp (noise.getCurrent() + 0.3f * wear, 0.0f, 1.0f);
        hissAmplitude = n > 1.0e-4f ? dbToGain (-96.0f + 46.0f * n) : 0.0f;
    }

    // =========================================================================
    void DrumEchoEngine::process (const float* const* input, float* const* output, int numSamples) noexcept
    {
        const float sr          = (float) sampleRate;
        const float msToSamples = (float) (sampleRate / 1000.0);
        const float minDelay    = MagneticDrum::kMinReadDelay;
        const float maxDelay    = drum.getMaxReadDelay();
        const bool  stereoDrum  = numTracks == 2;
        const bool  stereoOut   = numOutputs == 2;

        std::array<float, kNumHeads> peaks {};
        float outPeak = 0.0f, shakePeak = 0.0f, minLimiterGain = 1.0f;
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

            // ------------------------------------------------------- DRUM SHAKE
            const float sIntensity = shakeIntensity.next();
            const float sSpeed     = shakeSpeed.next();
            const float sChaos     = shakeChaos.next();
            const float depth      = shakeEnvelope.next() * sIntensity;
            shakePeak = std::max (shakePeak, depth);

            float speedWobble = 0.0f;
            if (depth > 1.0e-5f)
            {
                const float rate = 2.0f + 28.0f * sSpeed * sSpeed;
                shakeLfoPhase += rate / sr;
                shakeLfoPhase -= std::floor (shakeLfoPhase);
                const float sine  = std::sin (kTwoPi * shakeLfoPhase);
                const float rnd   = shakeNoise.next (rate, sr, shakeRng);
                speedWobble = 0.4f * depth * lerp (sine, rnd, sChaos);
            }

            const float spd    = speed.next();
            const float spdEff = std::max (0.25f, spd * (1.0f + speedWobble));
            phaseInc += spdEff;
            const float slew = kMaxDelaySlew + 2.5f * depth;

            if (coefficientCounter-- <= 0)
            {
                coefficientCounter = kCoefficientInterval - 1;
                updateCoefficients (spdEff);
            }

            // ------------------------------------------------- magnetic + mechanics
            const float wearNow = wearAmount.next();
            const float sat     = saturation.next();
            const float hyst    = hysteresis.next();
            const float drv     = drive.next();
            degradation.next();
            noise.next();

            RecordSettings rec;
            rec.driveGain  = drv;
            rec.saturation = sat;
            rec.knee       = lerp (1.2f, 0.35f, sat);
            rec.bias       = 0.1f * sat + 0.08f * wearNow;
            rec.hysteresis = hyst;
            rec.hystWidth  = (0.005f + 0.12f * hyst) * (1.0f + 0.5f * wearNow);
            rec.emphasis   = std::min (1.0f, 2.0f * (sat + hyst));

            const float wowNow  = std::min (1.5f, wow.next()     + 0.25f * wearNow);
            const float flutNow = std::min (1.5f, flutter.next() + 0.30f * wearNow);
            const float drftNow = drift.next();
            float modT[2];
            modT[0] = transport[0].next (spdEff, wowNow, flutNow, drftNow, 1.0f, 0.0f);
            modT[1] = stereoDrum ? transport[1].next (spdEff, wowNow, flutNow, drftNow, -1.0f, 0.5f * drftNow) : modT[0];

            // ------------------------------------------------------ playback heads
            float routed[kNumHeads][2] = {};
            float wet[2]   = { 0.0f, 0.0f };
            float loopGain = 0.0f;

            for (size_t h = 0; h < (size_t) kNumHeads; ++h)
            {
                const float en  = enable[h].next();
                const float lev = level[h].next() * en;
                const float fb  = feedback[h].next() * en;
                const float xfb = crossFeedback[h].next() * en;
                const float pl  = panL[h].next();
                const float pr  = panR[h].next();
                const float ps  = panSide[h].next();
                const float md  = modDepth[h].next();
                highPassHz[h].next();
                lowPassHz[h].next();
                timeMs2[h].setTarget (timeMs[h].next());
                const float tms = timeMs2[h].next();

                // Head position on the drum → delay at the current surface speed,
                // minus the record-chain latency, then the mechanical slew limit.
                const float target = std::clamp (tms * msToSamples / spdEff - osLatency, minDelay, maxDelay);
                float& d = delaySamples[h];
                d += std::clamp (target - d, -slew, slew);

                // DRUM SHAKE events (always advanced, so a stutter can finish)
                if (shakeEvents[h].next (depth, sSpeed, sChaos))
                    readers[h].requestOffset (shakeEvents[h].getOffset());
                const float jitter = depth > 1.0e-5f ? shakeEvents[h].nextJitter (depth, sSpeed, sChaos) : 0.0f;

                // dropouts: worn oxide + shake contact losses
                dropDip[h].setTarget (shakeEvents[h].isDroppingOut() ? 1.0f - 0.85f * depth : 1.0f);
                const float dip  = dropDip[h].next();
                const float drop = dropouts[h].next (0.8f * wearNow + 4.0f * depth * sChaos,
                                                     0.35f + 0.5f * std::max (0.5f * wearNow, depth)) * dip;

                if (en <= 0.0f)       // fully disabled: no read, no CPU
                    continue;

                float hv[2];
                for (int t = 0; t < numTracks; ++t)
                {
                    const float dt = d + md * modT[t] + jitter;
                    const float raw = readers[h].read (drum, t, dt, minDelay, maxDelay) * drop;
                    hv[t] = processHeadChannel (channels[h][(size_t) t], raw, colours[h], rec.emphasis, emphasisCoeff);
                }
                if (! stereoDrum) hv[1] = hv[0];

                // feedback matrix: own track + cross track, through the routed path
                const size_t dest = (size_t) route[h];
                routed[dest][0] += hv[0] * fb + hv[1] * xfb;
                routed[dest][1] += hv[1] * fb + hv[0] * xfb;
                loopGain += fb + xfb;

                peaks[h] = std::max (peaks[h], std::max (std::abs (hv[0]), std::abs (hv[1])) * lev);

                if (stereoOut)
                {
                    if (stereoDrum)
                    {
                        const float mid  = 0.5f * (hv[0] + hv[1]);
                        const float side = 0.5f * (hv[0] - hv[1]) * ps;
                        wet[0] += lev * (mid * pl + side);
                        wet[1] += lev * (mid * pr - side);
                    }
                    else
                    {
                        wet[0] += lev * hv[0] * pl;
                        wet[1] += lev * hv[0] * pr;
                    }
                }
                else
                {
                    wet[0] += lev * 0.5f * (hv[0] + hv[1]);
                }
            }

            for (auto& r : readers) r.advance();

            // ------------------------------------------------------- feedback loop
            // Total loop gain is bounded by the mode ceiling. Σ of the sends is an
            // upper bound of the true loop gain (coherent summation, and every
            // stage in the loop has a small-signal gain ≤ 1), so scaling it below
            // 1 guarantees a decaying loop in Vintage mode.
            const float master  = fbMaster.next();
            const float ceiling = loopCeiling.next();
            const float lpC     = loopLpCoeff.next();
            const float hpC     = loopHpCoeff.next();
            fbTone.next();
            const float loopDrive = fbDrive.next();
            const float knee      = lerp (1.0f, 0.35f, loopDrive);
            const float frz       = freezeGain.next();

            loopGain *= master;
            const bool  atCeiling = loopGain > ceiling;
            const float scale = atCeiling ? master * (ceiling / loopGain) : master;

            for (int t = 0; t < numTracks; ++t)
            {
                float f = 0.0f;
                for (size_t dest = 0; dest < (size_t) kNumHeads; ++dest)
                {
                    // the feedback path of the destination head: its HP / LP
                    auto& path = feedbackPaths[dest][(size_t) t];
                    const auto& c = colours[dest];
                    float lp, bp, hp;
                    float v = routed[dest][t];
                    path.userHp.process (v, c.hp, lp, bp, hp);
                    v += c.hpAmount * (hp - v);
                    path.userLp.process (v, c.lp, lp, bp, hp);
                    v += c.lpAmount * (lp - v);
                    f += v;
                }

                f *= scale;
                f = loopHighPass[(size_t) t].process (f, hpC);
                f = loopLowPass[(size_t) t].process (f, lpC);

                // Lamp: the loop is at/above unity gain (self-oscillation regime) while
                // carrying signal, or the protection stage is engaged.
                limiting = limiting || (std::abs (f) > knee)
                                    || (std::min (loopGain, ceiling) >= 0.999f && std::abs (f) > 1.0e-3f);

                // loop drive / protection: transparent below the knee, asymptote 1.5 × knee
                f = kneeClip (f, knee, 1.5f * knee);

                // record head: record chain + magnetic hiss, gated by FREEZE
                float recorded = recordChains[(size_t) t].process (x[t] + f, rec);
                if (hissAmplitude > 0.0f)
                {
                    const float white = noiseRng.nextBipolar();
                    recorded += hissAmplitude * (white - hissShaping[(size_t) t].process (white, 0.35f));
                }
                const float old = drum.peekAtRecordHead (t);
                drum.write (t, old + frz * (recorded - old));
            }
            drum.advance();

            // ----------------------------------------------------------- wet bus
            const float mech = mechanicalNoise.next (mechNoiseLevel.next(), spdEff);
            wet[0] += mech;
            wet[1] += mech;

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

            float y[2] = { 0.0f, 0.0f };
            for (int c = 0; c < numOutputs; ++c)
            {
                // Wet protection: transparent up to 0 dBFS, asymptote +6 dBFS.
                const float w   = kneeClip (wet[c], 1.0f, 2.0f);
                const float dry = (c == 0 || ! stereoDrum) ? x[0] : x[1];
                y[c] = (dry * gDry + w * gWet) * gOut;
                if (! std::isfinite (y[c])) y[c] = 0.0f;
            }

            // ---- output limiter: instant attack, 80 ms release, ceiling −1 dBFS
            if (limiterOn)
            {
                constexpr float threshold = 0.891f;
                const float peak = std::max (std::abs (y[0]), std::abs (y[1]));
                const float targetGain = peak > threshold ? threshold / peak : 1.0f;
                if (targetGain < limiterGain) limiterGain = targetGain;
                else                          limiterGain += limiterRelease * (targetGain - limiterGain);
                minLimiterGain = std::min (minLimiterGain, limiterGain);
                y[0] = kneeClip (y[0] * limiterGain, 0.95f, 1.0f);
                y[1] = kneeClip (y[1] * limiterGain, 0.95f, 1.0f);
            }
            else
            {
                limiterGain = 1.0f;
            }

            for (int c = 0; c < numOutputs; ++c)
            {
                // Emergency guard: never let > +12 dBFS leave the plugin.
                output[c][n] = std::clamp (y[c], -4.0f, 4.0f);
                outPeak = std::max (outPeak, std::abs (output[c][n]));
            }
        }

        // Denormal hygiene on recursive states (once per block is enough).
        for (auto& f : loopLowPass)  f.flush();
        for (auto& f : loopHighPass) f.flush();
        for (auto& head : channels)      for (auto& c : head) c.flush();
        for (auto& head : feedbackPaths) for (auto& c : head) c.flush();

        // GUI read-outs
        phaseAccumulator += phaseInc / (sampleRate * kNominalRevolutionSeconds);
        phaseAccumulator -= std::floor (phaseAccumulator);
        drumPhase.store ((float) phaseAccumulator, std::memory_order_relaxed);
        currentSpeed.store (speed.getCurrent(), std::memory_order_relaxed);
        outputPeak.store (outPeak, std::memory_order_relaxed);
        loopLimiting.store (limiting, std::memory_order_relaxed);
        shakeLevel.store (shakePeak, std::memory_order_relaxed);
        limiterReduction.store (20.0f * std::log10 (std::max (minLimiterGain, 1.0e-4f)), std::memory_order_relaxed);
        for (size_t h = 0; h < (size_t) kNumHeads; ++h)
            headPeak[h].store (peaks[h], std::memory_order_relaxed);
    }
}
