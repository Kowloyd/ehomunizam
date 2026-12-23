# EHOMUNIZAM – Magnetic Drum Echo
## Technical Architecture (v1.0)

> **Build status of v1.0:** all phases are implemented in source, but this
> version has **not been compiled or tested yet** (it was written without
> running a compiler, on request). v0.2 (Phase 1, GUI, presets) was compiled and
> verified; see `docs/VERIFICATION_REPORT_v0.2.md`. Build v1.0 and run
> `EhoEngineTests` and `EhoHostTest`: the host test regenerates
> `VERIFICATION_REPORT.md` for v1.0.

---

## 0. Status

| Phase | Content | Status |
|---|---|---|
| 1 | Shared drum, record head, 4 playback heads, time/level/pan/feedback, Vintage/Experimental, GUI, automation | v0.2: built & verified · v1.0: unchanged behaviour (neutral defaults reproduce it) |
| 2 | Pre-/de-emphasis, hysteresis, saturation, gap loss, head bump, HF degradation, hiss, wear NEW/AGED/WORN, oversampling 1×/2×/4×, output limiter | implemented, not yet compiled |
| 3 | Wow, flutter, stereo drift, mechanical noise, dropouts, DRUM SHAKE engine + trigger modes, per-head pitch / filters / modulation depth | implemented, not yet compiled |
| 4 | Feedback matrix (own + cross track), head-to-head feedback routes, loop tone / drive, freeze, reverse, controlled self-oscillation | implemented, not yet compiled |
| 5 | Host tempo sync (18 divisions), internal tempo, tap tempo, MIDI clock in, MIDI Learn, Shake/Random MIDI triggers, MIDI output (echo notes / shake notes / clock) | implemented, not yet compiled |
| 6 | 100 factory presets (re-voiced for v1.0), 20 user slots, RANDOM (5 modes, locks, history, undo, seeds) | implemented, not yet compiled |
| 7 | 4-page instrument-panel GUI, DRUM SHAKE switch & animation, MIDI/SYNC indicators, proofs & tests | implemented, not yet compiled; multi-DAW testing pending |

---

## 1. Project structure

```
EHOMUNIZAM/
├── CMakeLists.txt / CMakePresets.json       build (JUCE 8.0.14 pinned)
├── assets/                                   logo
├── docs/                                     this file, verification reports, screenshots
├── Source/
│   ├── PluginProcessor.*                     buses, state, tempo, MIDI routing, sub-block shake triggers
│   ├── dsp/          (JUCE-free, unit-testable)
│   │   ├── DspCommon.h        smoothers, Hermite, SVF, one-poles, RNG, smooth noise
│   │   ├── MagneticDrum.h     the shared medium (circular buffer, double-precision read position)
│   │   ├── MagneticModel.h    record chain (emphasis, hysteresis, saturation) + playback colour
│   │   ├── Oversampler.h      31-tap half-band 2× / 4×
│   │   ├── Mechanics.h        wow / flutter / drift, mechanical noise, dropouts
│   │   ├── DrumShake.h        trigger envelope + per-head skip / stutter / dropout events
│   │   ├── HeadReader.h       direct / pitch-shifted / reversed reading, cross-faded jumps
│   │   └── DrumEchoEngine.*   the complete engine
│   ├── params/        ParameterIDs.h (stable IDs) · ParameterLayout.* · TempoSync.h
│   ├── presets/       FactoryPresets.h · FactoryPresetData.cpp (generated) · PresetManager.* · UserPresetStore.*
│   ├── random/        RandomEngine.*
│   ├── midi/          MidiMapping.* (CC learn, triggers) · MidiOutput.h
│   └── gui/           look-and-feel, controls, instruments, head modules, drum view, editor (4 pages)
├── tests/EngineTests.cpp                     DSP tests (no JUCE)
└── tools/
    ├── HostTest.cpp + ProofTests.h           VST3 host test, GUI snapshots, end-to-end proofs → report
    ├── make_presets.py                       source of truth for the factory presets
    └── RenderDemos.cpp                       audio demos through the real engine
```

---

## 2. Signal flow

```
 in ─► input gain ─┬───────────────────────────────────────────────────────────► dry ─┐
                   │                                                                   │
                   └► (+) ► RECORD CHAIN ► (+ hiss) ► FREEZE gate ► [ shared drum ]    │
                       ▲    pre-emphasis               (record head    │ │ │ │         │
                       │    hysteresis ┐ oversampled    off = keep)    4 heads         │
                       │    saturation ┘                                 │             │
                       │    DC block                                     ▼             │
                       │                 HEAD READER: direct / pitch / reverse,        │
                       │                 shake skips & stutters (4 ms cross-fades)     │
                       │                 ◄ wow · flutter · drift (× head mod depth)    │
                       │                 ◄ shake jitter, drum-speed wobble             │
                       │                 → dropouts → gap loss → head bump             │
                       │                 → de-emphasis → head HP / LP                  │
                       │                                                 │             │
                       │   FEEDBACK MATRIX: send to own track + cross send to the      │
                       │   other track, routed through any head's feedback path       │
                       │   → loop-gain ceiling (Vintage 0.95 / Experimental 1.20)      │
                       │   → loop HP/LP (mode × tone × degradation)                    │
                       └── loop drive / protection (soft knee, knee set by FB DRIVE)   │
                                                                                       │
   heads × level ► pan ► Σ ► + mechanical noise ► width ► wet protection               │
                                                    │                                  │
                                              dry / wet mix ◄──────────────────────────┘
                                                    │
                                   output gain ► limiter (−1 dBFS) ► guard ► out
```

Parameters are read once per block (lock-free) and smoothed per sample. Filter
coefficients are recomputed every 32 samples from the smoothed values. No
allocation, lock or system call happens on the audio thread.

DRUM SHAKE events (button, automation, MIDI note/CC) split the audio block at
their exact sample position, so triggers are sample-accurate.

---

## 3. The drum (Phase 1, unchanged)

One circular buffer per channel; a head's *Time* is its position on the drum;
*Drum Speed* scales all head delays together (pitch bends only while the speed
changes). Head motion: two cascaded one-poles + slew limit 0.75 samples/sample
(DRUM SHAKE loosens it up to 3.25). Read position is computed in double
precision (v1.0 fix: with float it was quantised to ~1/64 sample).
Buffer: next power of two above (2000 ms / 0.5 + 0.8 s) — 262 144 samples at
48 kHz = 5.46 s. **This is the drum circumference and also the length of the
FREEZE loop** (it differs slightly with the sample rate).

---

## 4. Magnetic model (Phase 2) – models and limitations

| Stage | Model | Limitation |
|---|---|---|
| Pre-/de-emphasis | one-pole shelves at 3 kHz, up to +6 dB, amount = 2 × (saturation + hysteresis) | de-emphasis is an approximate inverse |
| Hysteresis | Prandtl–Ishlinskii: three play operators (widths r, r/2, r/4), averaged and blended with the input; 4 ms leak (role of the AC bias) | physically motivated, not a Jiles–Atherton solution |
| Saturation | asymmetric rational sigmoid, knee 1.2 → 0.35, bias → even harmonics, DC removed; small-signal gain ≤ 1 | static curve (memory comes from the hysteresis stage) |
| Oversampling | 2× / 4× windowed-sinc half-band around hysteresis + saturation; latency (15 / 22.5 samples) subtracted from the head delays | switching the factor resets the filters (tiny transient possible) |
| Gap loss | 12 dB/oct LP 16 kHz → 4.5 kHz with degradation and wear, × drum speed | fixed Q |
| Head bump | band-pass at 110 Hz × speed, up to +2.9 dB | – |
| HF loss per pass | loop LP × (1 → 0.35) with degradation | – |
| Hiss | shaped white noise at the record head, −96 … −50 dBFS (+ wear); accumulates in the loop like on tape | – |
| Wear | NEW / AGED / WORN add wow, flutter, hiss, gap loss, bias and dropouts on top of the knobs | – |

At saturation = hysteresis = degradation = noise = 0 and wear NEW the chain is
bit-transparent (except the oversampler), so the Phase-1 tests still measure
the bare drum.

---

## 5. Mechanics and DRUM SHAKE (Phase 3)

* **Wow** 0.6 Hz × speed + slow noise (up to 3.5 ms); **flutter** 7.7 / 12.9 Hz ×
  speed + 22 Hz noise (up to 0.25 ms); **drift** 0.08 Hz random walk, opposite
  sign on L/R (up to 2 ms). Applied as read offsets, scaled per head by *Mod Depth*
  (0–200 %). Limitation: applied directly instead of integrated over the transit time.
* **Mechanical noise**: 50 Hz hum × speed, 60 Hz rumble, one tick per revolution.
* **Dropouts**: per head, rate from wear and shake, 5–55 ms dips with 2 ms edges.
* **DRUM SHAKE** disturbs the transport, never the output:
  surface-speed wobble (sine ↔ random by CHAOS, rate by SPEED) → pitch bends on all
  heads · independent position jitter per head · skips (±20–120 ms) and stutters
  (a grain replayed 2–5 times) with 4 ms cross-fades · contact dropouts.
  Envelope: RESPONSE (attack) → hold → RECOVERY. Trigger modes: Momentary
  (while held), Toggle (press on / press off), One-Shot (DURATION); Retrigger;
  MIDI velocity sensitivity.

## 6. Routing (Phase 4)

* Per head: **feedback** (own track) and **cross feedback** (other track; for a
  mono drum it adds to the same track).
* **Route**: a head's feedback can run through the feedback path (HP/LP
  filters) of any head – "head N into head M's feedback path". With a single
  record head this is how a head-to-head matrix becomes audible.
* Loop-gain ceiling counts own + cross sends; **Vintage** stays ≤ 0.95
  (always decays), **Experimental** up to 1.20 (bounded self-oscillation).
* **Loop tone** (−1…+1 tilt), **loop drive** (knee of the loop saturation).
* **Freeze**: the record head stops writing (cross-faded); the drum keeps turning,
  the heads replay what is on it forever.
* **Reverse**: every head reads backwards through a window of its delay
  (80–400 ms) with the dual-pickup reader.

## 7. Tempo and MIDI (Phase 5)

* Tempo in use = host BPM (source *Host*), internal BPM (source *Internal*, or
  Host without a tempo), or measured MIDI clock (source *MIDI Clock*, falls back
  to internal after 0.5 s without clock). **Tap tempo** sets the internal tempo
  and switches the source to Internal.
* Per head **Sync**: Free or 1/1 … 1/32, dotted, triplet; clamped to 2000 ms.
* **MIDI in**: CC → any parameter with MIDI Learn (right-click a knob);
  DRUM SHAKE trigger (default note C1 = 36, or a CC ≥ 64) and RANDOM trigger
  (default C#1 = 37, or a CC) – both learnable. Mapping is saved with the session.
* **MIDI out** (`NEEDS_MIDI_OUTPUT`): Echo Notes (onset in the input → one note
  per head at its delay, C3/D3/E3/G3), Shake Notes (C1 while shaking), MIDI
  Clock (24 ppq + Start/Stop). Host support for MIDI from audio effects varies.
* AU type: MIDI-controlled effect (`aumf`). VST3: 2080 hidden MIDI-CC parameters
  (JUCE) are required for CC in VST3.

## 8. Presets and RANDOM (Phase 6)

* **100 factory presets**, 6 categories, generated by `tools/make_presets.py`
  (category sound + overrides; validated: unique names and settings, Vintage
  loop gain ≤ 0.95, no positive output gain). Tempo presets are synced.
  Loading resets every sound parameter the preset does not mention, so a preset
  always sounds the same. Session settings (oversampling, limiter, tempo, MIDI
  out, MIDI sensitivity, RANDOM mode, the two buttons) are never changed by presets.
* **20 user slots** in one XML file (Windows `%APPDATA%\EHOMUNIZAM\UserPresets.xml`,
  macOS `~/Library/Application Support/EHOMUNIZAM/`), atomic writes, versioned,
  shared by all instances; save (with overwrite confirmation), load, rename, clear.
* **RANDOM**: Full · Vintage · Experimental · Rhythmic (musical sync templates) ·
  Subtle (±8 % around the current values). Section locks (Head 1–4, Drum,
  Mechanics, Feedback, Shake, Master). Never changes session settings, the mode,
  the output gain or freeze; input gain ≤ 0 dB; loop gain ≤ 0.90 (Vintage) /
  1.10 (Experimental). History of 16 results, Previous / Next / Undo, seeds
  reproduce results. RANDOM changes the configuration; DRUM SHAKE disturbs the
  mechanism – separate functions.
* The `random_go` parameter triggers RANDOM from automation (rising edge); the
  panel button calls the generator directly (it must work even when the host is
  not processing audio).

## 9. GUI (Phase 7)

3U panel (1400 × 387 base, 70–200 %, S/M/L), four pages, shared top bar
(preset bar, USER presets, page buttons, MIDI / SYNC lamps, tempo in use, MIDI
Learn status, size) and master strip (input, output, dry/wet, width, RANDOM with
mode / previous / next / undo, the DRUM SHAKE switch). The drum view trembles and
the head indicators light up with the real shake level. A synced head shows its
division instead of TIME. One 30 Hz timer drives the instruments; background
plates are a cached image per page.

## 10. Verification

`EhoEngineTests` (DSP) and `EhoHostTest` (VST3 host, GUI snapshots of all four
pages, connection proof for every parameter, function proofs for DRUM SHAKE,
MIDI Learn, MIDI out, tempo sync, freeze, oversampling latency, RANDOM with
locks/undo/seeds, user presets, and all 100 presets). The report is written to
`VERIFICATION_REPORT.md` in the output folder. **For v1.0 none of this has been
run yet.**

## 11. Open decisions

* Plugin codes `Ehmz` / `Mde1`, company name, bundle ID – before the first release.
* Logo licence (source file name suggests a design template).
* v0.2 sessions open in v1.0 with the new parameters at their defaults, which
  are musical (saturation, wow, …) – so a v0.2 session sounds slightly
  different. Acceptable before the first release; afterwards, new parameters
  must default to neutral values.
