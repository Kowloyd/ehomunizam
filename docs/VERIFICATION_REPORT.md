# EHOMUNIZAM - Verification report

Generated automatically by `EhoHostTest` on 17 Dec 2026 20:34 (plugin version 0.2.0, JUCE 8.0.14).
Nothing in this file is written by hand: every line is the outcome of a test that operates the real editor components and the real processor.

**Summary: 38 proof checks passed, 0 failed.**

## 1. Every control, both directions

Each row was produced by operating the real editor component. *Audio change* = level of the difference between the output before and after the edit, relative to the output (-inf would mean no effect).

| Parameter ID | Control | User action | Parameter changed | Host notified (value / begin / end) | Audio change | Host automation moves control | Typed value |
|---|---|---|---|---|---|---|---|
| `head1_time` | knob | mouse drag 60 px | yes | yes | -5.5 dB | yes | yes |
| `head1_level` | knob | mouse drag 60 px | yes | yes | -16.0 dB | yes | yes |
| `head1_pan` | knob | mouse drag 60 px | yes | yes | -16.8 dB | yes | yes |
| `head1_fb` | knob | mouse drag 60 px | yes | yes | -17.5 dB | yes | yes |
| `head1_on` | jewel switch | click | yes | yes | -8.1 dB | yes | n/a |
| `head2_time` | knob | mouse drag 60 px | yes | yes | -6.9 dB | yes | yes |
| `head2_level` | knob | mouse drag 60 px | yes | yes | -16.0 dB | yes | yes |
| `head2_pan` | knob | mouse drag 60 px | yes | yes | -14.8 dB | yes | yes |
| `head2_fb` | knob | mouse drag 60 px | yes | yes | -17.9 dB | yes | yes |
| `head2_on` | jewel switch | click | yes | yes | -9.6 dB | yes | n/a |
| `head3_time` | knob | mouse drag 60 px | yes | yes | -10.0 dB | yes | yes |
| `head3_level` | knob | mouse drag 60 px | yes | yes | -17.1 dB | yes | yes |
| `head3_pan` | knob | mouse drag 60 px | yes | yes | -16.0 dB | yes | yes |
| `head3_fb` | knob | mouse drag 60 px | yes | yes | -18.4 dB | yes | yes |
| `head3_on` | jewel switch | click | yes | yes | -12.8 dB | yes | n/a |
| `head4_time` | knob | mouse drag 60 px | yes | yes | -11.5 dB | yes | yes |
| `head4_level` | knob | mouse drag 60 px | yes | yes | -17.1 dB | yes | yes |
| `head4_pan` | knob | mouse drag 60 px | yes | yes | -21.5 dB | yes | yes |
| `head4_fb` | knob | mouse drag 60 px | yes | yes | -18.4 dB | yes | yes |
| `head4_on` | jewel switch | click | yes | yes | -14.3 dB | yes | n/a |
| `drum_speed` | knob | mouse drag 60 px | yes | yes | -2.9 dB | yes | yes |
| `fb_master` | knob | mouse drag 60 px | yes | yes | -22.9 dB | yes | yes |
| `mode` | toggle switch | click | yes | yes | -32.4 dB | yes | n/a |
| `in_gain` | knob | mouse drag 60 px | yes | yes | -2.2 dB | yes | yes |
| `out_gain` | knob | mouse drag 60 px | yes | yes | -2.2 dB | yes | yes |
| `mix` | knob | mouse drag 60 px | yes | yes | -7.2 dB | yes | yes |
| `width` | knob | mouse drag 60 px | yes | yes | -14.8 dB | yes | yes |

**Result:** 27 of 27 parameters pass every column. Interactive controls in the editor: 32 (27 parameters, 2 preset buttons, 3 size buttons); controls without a function: none.

## 2. Instruments and panel buttons

| Check | Result |
|---|---|
| 5 VU meters follow the audio (self-oscillating preset): -6.2 -0.6 -8.2 -2.6 -2.2 VU | yes |
| LOOP LIMIT lamp lights during self-oscillation | yes |
| Lamp off and meters at rest with silence | yes |
| Preset `>` / `<` buttons load next / previous preset into the parameters | yes |
| S / M / L buttons resize the editor (1050 / 1400 / 1820 px) | yes |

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
| 8 | Vintage Magnetic | Old Studio Machine | Vintage | yes | -5.5 dBFS | silent | pass |
| 9 | Vintage Magnetic | Classic Four Heads | Vintage | yes | -5.5 dBFS | silent | pass |
| 10 | Vintage Magnetic | Aged Machine | Vintage | yes | -5.5 dBFS | silent | pass |
| 11 | Vintage Magnetic | Head Two Only | Vintage | yes | -5.5 dBFS | silent | pass |
| 12 | Vintage Magnetic | Heads One And Three | Vintage | yes | -5.5 dBFS | silent | pass |
| 13 | Vintage Magnetic | Heads Two And Four | Vintage | yes | -5.5 dBFS | silent | pass |
| 14 | Vintage Magnetic | Spring Room Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 15 | Vintage Magnetic | Organ Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 16 | Vintage Magnetic | Surf Twang Echo | Vintage | yes | -5.3 dBFS | silent | pass |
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
| 30 | Rhythmic & Tempo | Industrial Machine 132 | Vintage | yes | -5.5 dBFS | silent | pass |
| 31 | Rhythmic & Tempo | Metallic Pulse 150 | Vintage | yes | -5.5 dBFS | silent | pass |
| 32 | Rhythmic & Tempo | Rhythmic Collapse 118 | Vintage | yes | -5.5 dBFS | -61.4 dB | pass |
| 33 | Rhythmic & Tempo | Irregular Motion 105 | Vintage | yes | -5.5 dBFS | silent | pass |
| 34 | Rhythmic & Tempo | Machine Feedback 126 | Vintage | yes | -5.5 dBFS | -44.1 dB | pass |
| 35 | Rhythmic & Tempo | Half Time Echo 85 | Vintage | yes | -5.5 dBFS | silent | pass |
| 36 | Rhythmic & Tempo | Shuffle Echo 100 | Vintage | yes | -5.5 dBFS | -48.3 dB | pass |
| 37 | Rhythmic & Tempo | Polyrhythm 3 Over 4 120 | Vintage | yes | -5.5 dBFS | silent | pass |
| 38 | Rhythmic & Tempo | House Delay 124 | Vintage | yes | -5.5 dBFS | silent | pass |
| 39 | Rhythmic & Tempo | Dub Siren Steps 75 | Vintage | yes | -5.5 dBFS | -63.6 dB | pass |
| 40 | Rhythmic & Tempo | Techno Ping 135 | Vintage | yes | -5.5 dBFS | silent | pass |
| 41 | Slapback & Doubling | Rockabilly Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 42 | Slapback & Doubling | Vocal Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 43 | Slapback & Doubling | Tight Doubler | Vintage | yes | -5.0 dBFS | silent | pass |
| 44 | Slapback & Doubling | Wide Doubler | Vintage | yes | -3.4 dBFS | silent | pass |
| 45 | Slapback & Doubling | Snare Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 46 | Slapback & Doubling | Country Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 47 | Slapback & Doubling | Short Room Taps | Vintage | yes | -5.5 dBFS | silent | pass |
| 48 | Slapback & Doubling | Fifties Vocal | Vintage | yes | -5.5 dBFS | silent | pass |
| 49 | Slapback & Doubling | Double Slap | Vintage | yes | -5.5 dBFS | silent | pass |
| 50 | Slapback & Doubling | Mono Slapback | Vintage | yes | -5.5 dBFS | silent | pass |
| 51 | Stereo & Wide | Ping Pong Drum | Vintage | yes | -5.5 dBFS | silent | pass |
| 52 | Stereo & Wide | Wide Cascade | Vintage | yes | -5.5 dBFS | silent | pass |
| 53 | Stereo & Wide | Left To Right Walk | Vintage | yes | -5.5 dBFS | silent | pass |
| 54 | Stereo & Wide | Right To Left Walk | Vintage | yes | -5.5 dBFS | silent | pass |
| 55 | Stereo & Wide | Haas Spread | Vintage | yes | -5.0 dBFS | silent | pass |
| 56 | Stereo & Wide | Stereo Swirl | Vintage | yes | -5.5 dBFS | silent | pass |
| 57 | Stereo & Wide | Panorama Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 58 | Stereo & Wide | Narrow Center Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 59 | Stereo & Wide | Mid Side Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 60 | Stereo & Wide | Mono Compatible Echo | Vintage | yes | -5.5 dBFS | silent | pass |
| 61 | Ambient & Cinematic | Floating Memory | Vintage | yes | -5.5 dBFS | -21.7 dB | pass |
| 62 | Ambient & Cinematic | Infinite Atmosphere | Vintage | yes | -5.5 dBFS | -9.1 dB | pass |
| 63 | Ambient & Cinematic | Deep Magnetic Space | Vintage | yes | -5.5 dBFS | -13.7 dB | pass |
| 64 | Ambient & Cinematic | Slow Rotation | Vintage | yes | -5.5 dBFS | -10.0 dB | pass |
| 65 | Ambient & Cinematic | Suspended Echo | Vintage | yes | -5.5 dBFS | -28.6 dB | pass |
| 66 | Ambient & Cinematic | Distant Memories | Vintage | yes | -5.5 dBFS | -14.8 dB | pass |
| 67 | Ambient & Cinematic | Cinematic Drift | Vintage | yes | -5.5 dBFS | -24.7 dB | pass |
| 68 | Ambient & Cinematic | Dark Horizon | Vintage | yes | -5.5 dBFS | -7.0 dB | pass |
| 69 | Ambient & Cinematic | Metallic Clouds | Vintage | yes | -5.5 dBFS | -39.2 dB | pass |
| 70 | Ambient & Cinematic | Frozen Repeats | Vintage | yes | -5.5 dBFS | -11.2 dB | pass |
| 71 | Ambient & Cinematic | Cathedral Taps | Vintage | yes | -5.5 dBFS | -25.0 dB | pass |
| 72 | Ambient & Cinematic | Night Drive | Vintage | yes | -5.5 dBFS | -25.9 dB | pass |
| 73 | Ambient & Cinematic | Glacier | Vintage | yes | -5.5 dBFS | -3.9 dB | pass |
| 74 | Ambient & Cinematic | Underwater Hall | Vintage | yes | -5.5 dBFS | -12.2 dB | pass |
| 75 | Ambient & Cinematic | Film Score Swell | Vintage | yes | -5.5 dBFS | -10.5 dB | pass |
| 76 | Ambient & Cinematic | Dream Sequence | Vintage | yes | -5.5 dBFS | -16.7 dB | pass |
| 77 | Ambient & Cinematic | Lost Transmission | Vintage | yes | -5.5 dBFS | -9.1 dB | pass |
| 78 | Ambient & Cinematic | Ambient Guitar Wash | Vintage | yes | -5.5 dBFS | -41.3 dB | pass |
| 79 | Ambient & Cinematic | Pad Thickener | Vintage | yes | -5.5 dBFS | -60.2 dB | pass |
| 80 | Ambient & Cinematic | Horizon Long Tail | Vintage | yes | -5.5 dBFS | -9.1 dB | pass |
| 81 | Experimental & Oscillation | Magnetic Storm | Experimental | yes | -3.0 dBFS | 12.1 dB (self-osc. allowed) | pass |
| 82 | Experimental & Oscillation | Self Oscillating Drum | Experimental | yes | -2.9 dBFS | 15.7 dB (self-osc. allowed) | pass |
| 83 | Experimental & Oscillation | Runaway Rotation | Experimental | yes | -13.1 dBFS | silent (self-osc. allowed) | pass |
| 84 | Experimental & Oscillation | Distorted Orbit | Experimental | yes | -6.5 dBFS | -1.4 dB (self-osc. allowed) | pass |
| 85 | Experimental & Oscillation | Chaotic Repetitions | Experimental | yes | -3.9 dBFS | 29.5 dB (self-osc. allowed) | pass |
| 86 | Experimental & Oscillation | Unstable Memory | Experimental | yes | -12.5 dBFS | -4.8 dB (self-osc. allowed) | pass |
| 87 | Experimental & Oscillation | Drum Collapse | Experimental | yes | -4.3 dBFS | 1.8 dB (self-osc. allowed) | pass |
| 88 | Experimental & Oscillation | Broken Rotation | Experimental | yes | -13.5 dBFS | -2.0 dB (self-osc. allowed) | pass |
| 89 | Experimental & Oscillation | Feedback Drone | Experimental | yes | -13.7 dBFS | silent (self-osc. allowed) | pass |
| 90 | Experimental & Oscillation | Metallic Resonator | Experimental | yes | -13.7 dBFS | silent (self-osc. allowed) | pass |
| 91 | Experimental & Oscillation | Comb Filter Machine | Experimental | yes | -8.8 dBFS | silent (self-osc. allowed) | pass |
| 92 | Experimental & Oscillation | Tape Monster | Experimental | yes | -7.9 dBFS | 4.3 dB (self-osc. allowed) | pass |
| 93 | Experimental & Oscillation | Dub Siren Feedback | Experimental | yes | -14.5 dBFS | -0.6 dB (self-osc. allowed) | pass |
| 94 | Experimental & Oscillation | Infinite Loop Machine | Experimental | yes | -12.3 dBFS | 7.2 dB (self-osc. allowed) | pass |
| 95 | Experimental & Oscillation | Slow Drum Meltdown | Experimental | yes | -14.5 dBFS | 1.6 dB (self-osc. allowed) | pass |
| 96 | Experimental & Oscillation | Fast Drum Scream | Experimental | yes | -6.4 dBFS | 9.2 dB (self-osc. allowed) | pass |
| 97 | Experimental & Oscillation | Granular Rattle | Experimental | yes | -11.4 dBFS | silent (self-osc. allowed) | pass |
| 98 | Experimental & Oscillation | Resonant Pipe | Experimental | yes | -14.8 dBFS | silent (self-osc. allowed) | pass |
| 99 | Experimental & Oscillation | Machine Breakdown | Experimental | yes | -13.5 dBFS | 13.5 dB (self-osc. allowed) | pass |
| 100 | Experimental & Oscillation | Oscillator Bank | Experimental | yes | -6.9 dBFS | 0.5 dB (self-osc. allowed) | pass |

**Result:** 100 / 100 presets pass. Loudest output: Self Oscillating Drum (-2.9 dBFS). All 4950 preset pairs produce different output; the most similar pair is Haas Spread / Short Room Taps with 10.0 % difference in their level envelopes.

