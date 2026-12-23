# Changelog

## v1.0.0 – all phases implemented (not yet compiled)

Written without running a compiler (on request). Build and run the tests before use.

**Phase 2 – magnetic model:** pre/de-emphasis, Prandtl–Ishlinskii hysteresis,
asymmetric saturation, oversampling 1×/2×/4× with latency compensation, gap loss,
head bump, per-pass HF degradation, magnetic hiss, wear NEW/AGED/WORN, output limiter.

**Phase 3 – mechanics:** wow, flutter, stereo drift, mechanical noise, dropouts;
DRUM SHAKE engine (speed wobble, jitter, skips, stutters, contact dropouts) with
Intensity/Speed/Chaos/Duration/Recovery/Response, Momentary/Toggle/One-Shot,
retrigger, velocity sensitivity; per-head pitch ±12 st, low/high cut, mod depth.

**Phase 4 – routing:** cross feedback, head-to-head feedback routes, loop tone and
drive, FREEZE (record head off), REVERSE (dual-pickup reader).

**Phase 5 – tempo & MIDI:** host / internal / MIDI-clock tempo, 18 sync divisions
per head, tap tempo; MIDI Learn for every knob; learnable DRUM SHAKE and RANDOM
triggers; MIDI out (echo notes, shake notes, clock); sample-accurate shake triggers.

**Phase 6 – presets & RANDOM:** 100 factory presets re-voiced with the new
features (tempo presets synced; *Magnetic Glitch*, *Mechanical Chaos*,
*Skipping Drum*, *Drum Shake Extreme* added); 20 user slots in a shared XML file;
RANDOM with 5 modes, section locks, safety limits, history, undo and seeds.

**Phase 7 – GUI & tests:** four-page panel (DRUM, HEADS, MAGNETIC, SHAKE/MIDI),
DRUM SHAKE switch, RANDOM strip, MIDI/SYNC lamps, tempo read-out, MIDI Learn
status, shaking drum view; extended engine tests and end-to-end host proofs.

Fixes: double-precision drum read position; loop filters no longer glide from zero
after prepare.

## v0.2.0 – instrument-panel GUI, 100 presets, verification (built and verified)

## v0.1.0 – Phase 1 engine and GUI (built and verified)
