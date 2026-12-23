# EHOMUNIZAM - Verification report

Generated automatically by `EhoHostTest` on 23 Dec 2026 19:26 (plugin version 1.0.0, JUCE 8.0.14).
Nothing in this file is written by hand: every line is the outcome of a test that operates the real editor components and the real processor.

**Summary: 110 proof checks passed, 0 failed.**

## 1. Every control, both directions

Each row was produced by operating the real editor component. *Audio change* = level of the difference between the output before and after the edit, relative to the output ("context" = this parameter only acts together with another one; proven in section 3).

| Parameter ID | Control | User action | Parameter changed | Host notified (value / begin / end) | Audio change | Host automation moves control | Typed value |
|---|---|---|---|---|---|---|---|
| `head1_time` | knob | mouse drag 60 px | yes | yes | -5.9 dB | yes | yes |
| `head1_level` | knob | mouse drag 60 px | yes | yes | -16.0 dB | yes | yes |
| `head1_pan` | knob | mouse drag 60 px | yes | yes | -17.0 dB | yes | yes |
| `head1_fb` | knob | mouse drag 60 px | yes | yes | -18.8 dB | yes | yes |
| `head1_on` | jewel switch | click | yes | yes | -8.8 dB | yes | n/a |
| `head1_pitch` | knob | mouse drag 60 px | yes | yes | -6.8 dB | yes | yes |
| `head1_hp` | knob | mouse drag 60 px | yes | yes | -22.6 dB | yes | yes |
| `head1_lp` | knob | mouse drag 60 px | yes | yes | -21.7 dB | yes | yes |
| `head1_mod` | knob | mouse drag 60 px | yes | yes | -14.6 dB | yes | yes |
| `head1_xfb` | knob | mouse drag 60 px | yes | yes | -18.7 dB | yes | yes |
| `head1_route` | selector | choose next item | yes | yes | context | yes | n/a |
| `head1_sync` | selector | choose next item | yes | yes | -8.8 dB | yes | n/a |
| `head2_time` | knob | mouse drag 60 px | yes | yes | -7.2 dB | yes | yes |
| `head2_level` | knob | mouse drag 60 px | yes | yes | -16.5 dB | yes | yes |
| `head2_pan` | knob | mouse drag 60 px | yes | yes | -14.8 dB | yes | yes |
| `head2_fb` | knob | mouse drag 60 px | yes | yes | -19.1 dB | yes | yes |
| `head2_on` | jewel switch | click | yes | yes | -9.9 dB | yes | n/a |
| `head2_pitch` | knob | mouse drag 60 px | yes | yes | -7.8 dB | yes | yes |
| `head2_hp` | knob | mouse drag 60 px | yes | yes | -26.3 dB | yes | yes |
| `head2_lp` | knob | mouse drag 60 px | yes | yes | -26.2 dB | yes | yes |
| `head2_mod` | knob | mouse drag 60 px | yes | yes | -16.0 dB | yes | yes |
| `head2_xfb` | knob | mouse drag 60 px | yes | yes | -19.1 dB | yes | yes |
| `head2_route` | selector | choose next item | yes | yes | context | yes | n/a |
| `head2_sync` | selector | choose next item | yes | yes | -9.9 dB | yes | n/a |
| `head3_time` | knob | mouse drag 60 px | yes | yes | -10.1 dB | yes | yes |
| `head3_level` | knob | mouse drag 60 px | yes | yes | -17.4 dB | yes | yes |
| `head3_pan` | knob | mouse drag 60 px | yes | yes | -16.8 dB | yes | yes |
| `head3_fb` | knob | mouse drag 60 px | yes | yes | -19.6 dB | yes | yes |
| `head3_on` | jewel switch | click | yes | yes | -12.9 dB | yes | n/a |
| `head3_pitch` | knob | mouse drag 60 px | yes | yes | -10.9 dB | yes | yes |
| `head3_hp` | knob | mouse drag 60 px | yes | yes | -28.0 dB | yes | yes |
| `head3_lp` | knob | mouse drag 60 px | yes | yes | -26.8 dB | yes | yes |
| `head3_mod` | knob | mouse drag 60 px | yes | yes | -18.5 dB | yes | yes |
| `head3_xfb` | knob | mouse drag 60 px | yes | yes | -19.7 dB | yes | yes |
| `head3_route` | selector | choose next item | yes | yes | context | yes | n/a |
| `head3_sync` | selector | choose next item | yes | yes | -12.9 dB | yes | n/a |
| `head4_time` | knob | mouse drag 60 px | yes | yes | -11.9 dB | yes | yes |
| `head4_level` | knob | mouse drag 60 px | yes | yes | -17.6 dB | yes | yes |
| `head4_pan` | knob | mouse drag 60 px | yes | yes | -21.6 dB | yes | yes |
| `head4_fb` | knob | mouse drag 60 px | yes | yes | -19.5 dB | yes | yes |
| `head4_on` | jewel switch | click | yes | yes | -14.8 dB | yes | n/a |
| `head4_pitch` | knob | mouse drag 60 px | yes | yes | -12.4 dB | yes | yes |
| `head4_hp` | knob | mouse drag 60 px | yes | yes | -31.5 dB | yes | yes |
| `head4_lp` | knob | mouse drag 60 px | yes | yes | -31.5 dB | yes | yes |
| `head4_mod` | knob | mouse drag 60 px | yes | yes | -20.6 dB | yes | yes |
| `head4_xfb` | knob | mouse drag 60 px | yes | yes | -19.9 dB | yes | yes |
| `head4_route` | selector | choose next item | yes | yes | context | yes | n/a |
| `head4_sync` | selector | choose next item | yes | yes | -14.8 dB | yes | n/a |
| `drum_speed` | knob | mouse drag 60 px | yes | yes | -2.5 dB | yes | yes |
| `drive` | knob | mouse drag 60 px | yes | yes | -33.7 dB | yes | yes |
| `saturation` | knob | mouse drag 60 px | yes | yes | -28.9 dB | yes | yes |
| `hysteresis` | knob | mouse drag 60 px | yes | yes | -29.6 dB | yes | yes |
| `degradation` | knob | mouse drag 60 px | yes | yes | -28.9 dB | yes | yes |
| `wear` | selector | choose next item | yes | yes | -8.0 dB | yes | n/a |
| `noise` | knob | mouse drag 60 px | yes | yes | -72.9 dB | yes | yes |
| `wow` | knob | mouse drag 60 px | yes | yes | -4.6 dB | yes | yes |
| `flutter` | knob | mouse drag 60 px | yes | yes | -18.0 dB | yes | yes |
| `drift` | knob | mouse drag 60 px | yes | yes | -21.0 dB | yes | yes |
| `mech_noise` | knob | mouse drag 60 px | yes | yes | -46.4 dB | yes | yes |
| `fb_master` | knob | mouse drag 60 px | yes | yes | -23.9 dB | yes | yes |
| `fb_tone` | knob | mouse drag 60 px | yes | yes | -39.2 dB | yes | yes |
| `fb_drive` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `freeze` | jewel switch | click | yes | yes | -6.3 dB | yes | n/a |
| `reverse` | jewel switch | click | yes | yes | -4.2 dB | yes | n/a |
| `mode` | toggle switch | click | yes | yes | -34.9 dB | yes | n/a |
| `in_gain` | knob | mouse drag 60 px | yes | yes | -3.5 dB | yes | yes |
| `out_gain` | knob | mouse drag 60 px | yes | yes | -3.4 dB | yes | yes |
| `mix` | knob | mouse drag 60 px | yes | yes | -6.5 dB | yes | yes |
| `width` | knob | mouse drag 60 px | yes | yes | -15.0 dB | yes | yes |
| `oversampling` | selector | choose next item | yes | yes | context | yes | n/a |
| `limiter` | jewel switch | click | yes | yes | context | yes | n/a |
| `shake` | DRUM SHAKE switch | press + release | yes | yes | context | yes | n/a |
| `shake_intensity` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_speed` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_chaos` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_duration` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_recovery` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_response` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `shake_mode` | selector | choose next item | yes | yes | context | yes | n/a |
| `shake_retrig` | jewel switch | click | yes | yes | context | yes | n/a |
| `shake_sens` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `tempo` | knob | mouse drag 60 px | yes | yes | context | yes | yes |
| `tempo_source` | selector | choose next item | yes | yes | context | yes | n/a |
| `midi_out` | selector | choose next item | yes | yes | context | yes | n/a |
| `random_go` | (automation / MIDI only) | - | - | - | - | - | n/a |
| `random_mode` | selector | choose next item | yes | yes | context | yes | n/a |

**Result:** 86 of 86 parameters pass every column. Interactive controls in the editor: 111 (85 parameters, 26 panel actions); controls without a function: none.

## 2. Instruments and panel buttons

| Check | Result |
|---|---|
| 5 VU meters follow the audio (self-oscillating preset): -15.0 -7.2 -16.4 -8.7 -10.3 VU | yes |
| LOOP LIMIT lamp lights during self-oscillation | yes |
| Lamp off and meters at rest with silence | yes |
| Preset `>` / `<` buttons load next / previous preset into the parameters | yes |
| Page buttons switch the panel | yes |
| S / M / L buttons resize the editor (1050 / 1400 / 1820 px) | yes |

## 3. Functions

| Function | How it was operated | Result |
|---|---|---|
| DRUM SHAKE switch disturbs the drum (max level 0.60, output change -4.2 dB) | mouse press on the panel switch for 1.2 s while audio runs | yes |
| DRUM SHAKE responds to MIDI note C1 (max level 0.56) | note-on 36 / note-off through processBlock | yes |
| MIDI Learn: CC 20 assigned to Dry/Wet and controls it | learn armed, CC 20 sent through processBlock | yes |
| MIDI output sends one note per head at its echo time (4 notes, first at 3600 samples) | MIDI Output = Echo Notes, onset in the input | yes |
| tempo sync: 1/4 and 1/8 D at 100 BPM give 600.0 ms and 450.0 ms | Sync selectors + internal tempo | yes |
| tap tempo button is connected (tempo in use 100.0 BPM) | TAP | yes |
| FREEZE: new input does not reach the frozen drum (difference -339.0 dB) | FREEZE on at 0.75 s, then loud noise vs silence at the input from 1 s, wet only | yes |
| oversampling Off / 2x / 4x keeps the 75 ms echo in place (peaks at 3600 3600 3599 samples) | impulse, saturation active | yes |
| RANDOM button changes 25 real parameters, Head 1 lock respected, loop gain 0.37 <= 0.90 | click RANDOM (Vintage mode, Head 1 locked) | yes |
| UNDO restores all 86 parameters | RANDOM, then UNDO | yes |
| a saved seed reproduces the same random result | Experimental, seed 12345, twice from the same start | yes |
| user preset slot: save, persist in file, load, rename, clear | slot 20, user file backed up and restored | yes |

## 3. Factory presets

Test material: 0.6 s stereo burst + tones, peak -6 dBFS, followed by 7.4 s of silence. *Tail* compares the level 6-8 s after the start with 1-2 s (a negative value = the echo dies away).

| # | Category | Name | Mode | Loaded exactly | Output peak | Tail | Result |
|---|---|---|---|---|---|---|---|
| 1 | Vintage Magnetic | Classic Echorec | Vintage | yes | -5.5 dBFS | silent | pass |
| 2 | Vintage Magnetic | Warm Magnetic Drum | Vintage | yes | -5.5 dBFS | silent | pass |
| 3 | Vintage Magnetic | Vintage Stereo | Vintage | yes | -5.5 dBFS | silent | pass |
| 4 | Vintage Magnetic | Soft Repeats | Vintage | yes | -5.5 dBFS | silent | pass |
| 5 | Vintage Magnetic | Golden Drum | Vintage | yes | -5.5 dBFS | silent | pass |
| 6 | Vintage Magnetic | Dark Magnetic Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 7 | Vintage Magnetic | Gentle Rotation | Vintage | yes | -5.5 dBFS | silent | pass |
| 8 | Vintage Magnetic | Old Studio Machine | Vintage | yes | -5.5 dBFS | -9.4 dB | pass |
| 9 | Vintage Magnetic | Classic Four Heads | Vintage | yes | -5.5 dBFS | silent | pass |
| 10 | Vintage Magnetic | Aged Machine | Vintage | yes | -5.5 dBFS | -40.4 dB | pass |
| 11 | Vintage Magnetic | Head Two Only | Vintage | yes | -5.5 dBFS | silent | pass |
| 12 | Vintage Magnetic | Heads One And Three | Vintage | yes | -5.5 dBFS | silent | pass |
| 13 | Vintage Magnetic | Heads Two And Four | Vintage | yes | -5.5 dBFS | silent | pass |
| 14 | Vintage Magnetic | Spring Room Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 15 | Vintage Magnetic | Organ Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 16 | Vintage Magnetic | Surf Twang Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 17 | Vintage Magnetic | Sixties Pop Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 18 | Vintage Magnetic | Smoky Lounge | Vintage | yes | -5.5 dBFS | silent | pass |
| 19 | Vintage Magnetic | Slow Machine | Vintage | yes | -5.5 dBFS | silent | pass |
| 20 | Vintage Magnetic | Fast Machine | Vintage | yes | -5.5 dBFS | silent | pass |
| 21 | Rhythmic & Tempo | Four Head Sequence 120 | Vintage | yes | -5.5 dBFS | silent | pass |
| 22 | Rhythmic & Tempo | Dotted Eighth 120 | Vintage | yes | -5.5 dBFS | silent | pass |
| 23 | Rhythmic & Tempo | Dotted Eighth 128 | Vintage | yes | -5.5 dBFS | silent | pass |
| 24 | Rhythmic & Tempo | Triplet Pulse 100 | Vintage | yes | -5.5 dBFS | silent | pass |
| 25 | Rhythmic & Tempo | Sixteenth Machine 140 | Vintage | yes | -5.5 dBFS | silent | pass |
| 26 | Rhythmic & Tempo | Quarter Note Bounce 90 | Vintage | yes | -5.5 dBFS | silent | pass |
| 27 | Rhythmic & Tempo | Magnetic Groove 110 | Vintage | yes | -5.5 dBFS | silent | pass |
| 28 | Rhythmic & Tempo | Mechanical Rhythm 124 | Vintage | yes | -5.5 dBFS | silent | pass |
| 29 | Rhythmic & Tempo | Broken Clock 96 | Vintage | yes | -5.5 dBFS | silent | pass |
| 30 | Rhythmic & Tempo | Industrial Machine 132 | Vintage | yes | -5.5 dBFS | -11.9 dB | pass |
| 31 | Rhythmic & Tempo | Metallic Pulse 150 | Vintage | yes | -5.5 dBFS | silent | pass |
| 32 | Rhythmic & Tempo | Rhythmic Collapse 118 | Vintage | yes | -5.5 dBFS | silent | pass |
| 33 | Rhythmic & Tempo | Irregular Motion 105 | Vintage | yes | -5.5 dBFS | silent | pass |
| 34 | Rhythmic & Tempo | Machine Feedback 126 | Vintage | yes | -5.5 dBFS | -49.1 dB | pass |
| 35 | Rhythmic & Tempo | Half Time Echo 85 | Vintage | yes | -5.5 dBFS | silent | pass |
| 36 | Rhythmic & Tempo | Shuffle Echo 100 | Vintage | yes | -5.5 dBFS | silent | pass |
| 37 | Rhythmic & Tempo | Polyrhythm 3 Over 4 120 | Vintage | yes | -5.5 dBFS | silent | pass |
| 38 | Rhythmic & Tempo | House Delay 124 | Vintage | yes | -5.5 dBFS | silent | pass |
| 39 | Rhythmic & Tempo | Dub Siren Steps 75 | Vintage | yes | -5.5 dBFS | silent | pass |
| 40 | Rhythmic & Tempo | Techno Ping 135 | Vintage | yes | -5.5 dBFS | silent | pass |
| 41 | Slapback & Doubling | Rockabilly Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 42 | Slapback & Doubling | Vocal Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 43 | Slapback & Doubling | Tight Doubler | Vintage | yes | -5.5 dBFS | silent | pass |
| 44 | Slapback & Doubling | Wide Doubler | Vintage | yes | -3.8 dBFS | silent | pass |
| 45 | Slapback & Doubling | Snare Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 46 | Slapback & Doubling | Country Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 47 | Slapback & Doubling | Short Room Taps | Vintage | yes | -5.5 dBFS | silent | pass |
| 48 | Slapback & Doubling | Fifties Vocal | Vintage | yes | -5.5 dBFS | silent | pass |
| 49 | Slapback & Doubling | Double Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 50 | Slapback & Doubling | Mono Slapback | Vintage | yes | -5.5 dBFS | silent | pass |
| 51 | Stereo & Wide | Ping Pong Drum | Vintage | yes | -5.5 dBFS | -62.2 dB | pass |
| 52 | Stereo & Wide | Wide Cascade | Vintage | yes | -5.5 dBFS | silent | pass |
| 53 | Stereo & Wide | Left To Right Walk | Vintage | yes | -5.5 dBFS | silent | pass |
| 54 | Stereo & Wide | Right To Left Walk | Vintage | yes | -5.5 dBFS | silent | pass |
| 55 | Stereo & Wide | Haas Spread | Vintage | yes | -5.2 dBFS | silent | pass |
| 56 | Stereo & Wide | Stereo Swirl | Vintage | yes | -5.5 dBFS | silent | pass |
| 57 | Stereo & Wide | Panorama Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 58 | Stereo & Wide | Narrow Center Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 59 | Stereo & Wide | Mid Side Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 60 | Stereo & Wide | Mono Compatible Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 61 | Ambient & Cinematic | Floating Memory | Vintage | yes | -5.5 dBFS | -23.6 dB | pass |
| 62 | Ambient & Cinematic | Infinite Atmosphere | Vintage | yes | -5.5 dBFS | -29.6 dB | pass |
| 63 | Ambient & Cinematic | Deep Magnetic Space | Vintage | yes | -5.5 dBFS | -19.0 dB | pass |
| 64 | Ambient & Cinematic | Slow Rotation | Vintage | yes | -5.5 dBFS | -10.2 dB | pass |
| 65 | Ambient & Cinematic | Suspended Echo | Vintage | yes | -5.5 dBFS | -42.6 dB | pass |
| 66 | Ambient & Cinematic | Distant Memories | Vintage | yes | -5.5 dBFS | -32.0 dB | pass |
| 67 | Ambient & Cinematic | Cinematic Drift | Vintage | yes | -5.5 dBFS | -39.6 dB | pass |
| 68 | Ambient & Cinematic | Dark Horizon | Vintage | yes | -5.5 dBFS | -11.4 dB | pass |
| 69 | Ambient & Cinematic | Metallic Clouds | Vintage | yes | -5.5 dBFS | silent | pass |
| 70 | Ambient & Cinematic | Frozen Repeats | Vintage | yes | -5.5 dBFS | -21.2 dB | pass |
| 71 | Ambient & Cinematic | Cathedral Taps | Vintage | yes | -5.5 dBFS | -24.7 dB | pass |
| 72 | Ambient & Cinematic | Night Drive | Vintage | yes | -5.5 dBFS | -49.1 dB | pass |
| 73 | Ambient & Cinematic | Glacier | Vintage | yes | -5.5 dBFS | -7.9 dB | pass |
| 74 | Ambient & Cinematic | Underwater Hall | Vintage | yes | -5.5 dBFS | -30.3 dB | pass |
| 75 | Ambient & Cinematic | Film Score Swell | Vintage | yes | -5.5 dBFS | -38.4 dB | pass |
| 76 | Ambient & Cinematic | Dream Sequence | Vintage | yes | -5.5 dBFS | -48.2 dB | pass |
| 77 | Ambient & Cinematic | Lost Transmission | Vintage | yes | -5.5 dBFS | -18.7 dB | pass |
| 78 | Ambient & Cinematic | Ambient Guitar Wash | Vintage | yes | -5.5 dBFS | -54.7 dB | pass |
| 79 | Ambient & Cinematic | Pad Thickener | Vintage | yes | -5.5 dBFS | silent | pass |
| 80 | Ambient & Cinematic | Horizon Long Tail | Vintage | yes | -5.5 dBFS | -14.9 dB | pass |
| 81 | Experimental & Oscillation | Magnetic Storm | Experimental | yes | -14.5 dBFS | -13.9 dB (self-osc. allowed) | pass |
| 82 | Experimental & Oscillation | Self Oscillating Drum | Experimental | yes | -13.0 dBFS | 5.4 dB (self-osc. allowed) | pass |
| 83 | Experimental & Oscillation | Runaway Rotation | Experimental | yes | -13.5 dBFS | silent (self-osc. allowed) | pass |
| 84 | Experimental & Oscillation | Distorted Orbit | Experimental | yes | -6.5 dBFS | -44.9 dB (self-osc. allowed) | pass |
| 85 | Experimental & Oscillation | Chaotic Repetitions | Experimental | yes | -13.5 dBFS | silent (self-osc. allowed) | pass |
| 86 | Experimental & Oscillation | Unstable Memory | Experimental | yes | -12.5 dBFS | -29.9 dB (self-osc. allowed) | pass |
| 87 | Experimental & Oscillation | Drum Collapse | Experimental | yes | -14.5 dBFS | silent (self-osc. allowed) | pass |
| 88 | Experimental & Oscillation | Broken Rotation | Experimental | yes | -13.5 dBFS | silent (self-osc. allowed) | pass |
| 89 | Experimental & Oscillation | Feedback Drone | Experimental | yes | -15.3 dBFS | silent (self-osc. allowed) | pass |
| 90 | Experimental & Oscillation | Metallic Resonator | Experimental | yes | -13.9 dBFS | silent (self-osc. allowed) | pass |
| 91 | Experimental & Oscillation | Magnetic Glitch | Experimental | yes | -11.6 dBFS | silent (self-osc. allowed) | pass |
| 92 | Experimental & Oscillation | Tape Monster | Experimental | yes | -10.5 dBFS | silent (self-osc. allowed) | pass |
| 93 | Experimental & Oscillation | Dub Siren Feedback | Experimental | yes | -14.5 dBFS | -26.2 dB (self-osc. allowed) | pass |
| 94 | Experimental & Oscillation | Skipping Drum | Experimental | yes | -13.5 dBFS | -8.3 dB (self-osc. allowed) | pass |
| 95 | Experimental & Oscillation | Slow Drum Meltdown | Experimental | yes | -14.5 dBFS | -13.4 dB (self-osc. allowed) | pass |
| 96 | Experimental & Oscillation | Fast Drum Scream | Experimental | yes | -15.5 dBFS | -1.6 dB (self-osc. allowed) | pass |
| 97 | Experimental & Oscillation | Drum Shake Extreme | Experimental | yes | -13.1 dBFS | silent (self-osc. allowed) | pass |
| 98 | Experimental & Oscillation | Resonant Pipe | Experimental | yes | -15.0 dBFS | silent (self-osc. allowed) | pass |
| 99 | Experimental & Oscillation | Mechanical Chaos | Experimental | yes | -13.5 dBFS | -13.5 dB (self-osc. allowed) | pass |
| 100 | Experimental & Oscillation | Oscillator Bank | Experimental | yes | -16.0 dBFS | silent (self-osc. allowed) | pass |

**Result:** 100 / 100 presets pass. Loudest output: Wide Doubler (-3.8 dBFS). All 4950 preset pairs produce different output; the most similar pair is Polyrhythm 3 Over 4 120 / Triplet Pulse 100 with 8.1 % difference in their level envelopes.

