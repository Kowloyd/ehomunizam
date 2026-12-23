#!/usr/bin/env python3
# =============================================================================
#  EHOMUNIZAM – Magnetic Drum Echo
#  tools/make_presets.py
#
#  Source of truth for the 100 factory presets. Generates
#  Source/presets/FactoryPresetData.cpp. Run from the project root:
#      python3 tools/make_presets.py
#
#  Units (plain parameter values, as shown in the GUI):
#    time ms (1..2000), level %, pan -100..100, feedback %, on 0/1,
#    speed % (50..200), fb master %, mode 0 = Vintage / 1 = Experimental,
#    in/out dB, mix %, width %.
#
#  Presets only use Phase-1 parameters. Tempo presets are tuned to the BPM in
#  their name (host sync arrives in Phase 5).
# =============================================================================
import sys, itertools

def q(bpm):            # quarter note in ms
    return 60000.0 / bpm

presets = []
def P(cat, name, t, lv, pan, fb, on=(1, 1, 1, 1), speed=100, fbm=70, mode=0,
      inn=0.0, out=0.0, mix=35, width=100):
    presets.append(dict(cat=cat, name=name, t=[round(x, 1) for x in t], lv=list(lv), pan=list(pan),
                        fb=list(fb), on=list(on), speed=speed, fbm=fbm, mode=mode,
                        inn=inn, out=out, mix=mix, width=width))

# -----------------------------------------------------------------------------
V = "Vintage Magnetic"
P(V, "Classic Echorec",        (75, 150, 225, 300),  (70, 55, 45, 35), (-30, 30, -60, 60), (40, 0, 0, 0))
P(V, "Warm Magnetic Drum",     (110, 220, 330, 440), (65, 50, 40, 30), (-20, 20, -45, 45), (45, 0, 0, 0), fbm=65, mix=32)
P(V, "Vintage Stereo",         (90, 180, 270, 360),  (60, 60, 45, 45), (-80, 80, -50, 50), (35, 0, 0, 0), mix=38, width=130)
P(V, "Soft Repeats",           (140, 280, 420, 560), (50, 40, 30, 22), (-15, 15, -30, 30), (35, 0, 0, 0), fbm=60, mix=25)
P(V, "Golden Drum",            (125, 250, 375, 500), (68, 52, 42, 34), (-25, 25, -55, 55), (30, 0, 0, 25), fbm=72, mix=34)
P(V, "Dark Magnetic Echo",     (180, 360, 540, 720), (60, 45, 38, 30), (-35, 35, -20, 20), (50, 0, 0, 0), fbm=70, mix=30, speed=92)
P(V, "Gentle Rotation",        (95, 190, 285, 380),  (55, 45, 35, 30), (-50, 50, -25, 25), (0, 30, 0, 0), fbm=60, mix=28)
P(V, "Old Studio Machine",     (160, 320, 480, 640), (62, 50, 0, 0),   (-20, 20, 0, 0),    (45, 0, 0, 0), on=(1, 1, 0, 0), fbm=70, mix=33)
P(V, "Classic Four Heads",     (80, 160, 240, 320),  (65, 65, 65, 65), (-60, 60, -30, 30), (30, 0, 0, 0), fbm=68, mix=36)
P(V, "Aged Machine",           (130, 260, 390, 520), (60, 48, 36, 28), (-30, 30, -50, 50), (48, 0, 0, 0), fbm=72, mix=30, speed=96)
P(V, "Head Two Only",          (80, 160, 240, 320),  (0, 70, 0, 0),    (0, 0, 0, 0),       (0, 45, 0, 0), on=(0, 1, 0, 0), fbm=70, mix=33)
P(V, "Heads One And Three",    (70, 140, 210, 280),  (65, 0, 55, 0),   (-40, 0, 40, 0),    (40, 0, 0, 0), on=(1, 0, 1, 0), fbm=70, mix=33)
P(V, "Heads Two And Four",     (100, 200, 300, 400), (0, 60, 0, 50),   (0, -35, 0, 35),    (0, 0, 0, 45), on=(0, 1, 0, 1), fbm=70, mix=33)
P(V, "Spring Room Echo",       (35, 70, 105, 140),   (55, 45, 38, 30), (-40, 40, -20, 20), (35, 0, 0, 0), fbm=65, mix=28)
P(V, "Organ Echo",             (150, 300, 450, 600), (55, 45, 40, 35), (-70, 70, -40, 40), (0, 0, 0, 40), fbm=68, mix=30, width=120)
P(V, "Surf Twang Echo",        (60, 120, 180, 240),  (70, 55, 40, 30), (-25, 25, -45, 45), (45, 0, 0, 0), fbm=72, mix=40)
P(V, "Sixties Pop Echo",       (100, 200, 300, 400), (55, 0, 40, 0),   (-30, 0, 30, 0),    (35, 0, 0, 0), on=(1, 0, 1, 0), fbm=65, mix=26)
P(V, "Smoky Lounge",           (210, 420, 630, 840), (45, 35, 28, 22), (-25, 25, -45, 45), (40, 0, 0, 0), fbm=62, mix=24)
P(V, "Slow Machine",           (120, 240, 360, 480), (62, 50, 40, 32), (-30, 30, -55, 55), (42, 0, 0, 0), fbm=70, mix=32, speed=75)
P(V, "Fast Machine",           (120, 240, 360, 480), (62, 50, 40, 32), (-30, 30, -55, 55), (42, 0, 0, 0), fbm=70, mix=32, speed=140)

# -----------------------------------------------------------------------------
R = "Rhythmic & Tempo"
def tempo(name, bpm, mult, lv, pan, fb, **kw):
    P(R, name, [q(bpm) * m for m in mult], lv, pan, fb, **kw)

tempo("Four Head Sequence 120",  120, (0.25, 0.5, 0.75, 1.0),    (60, 55, 50, 45), (-60, 60, -30, 30), (0, 0, 0, 40), fbm=75, mix=35)
tempo("Dotted Eighth 120",       120, (0.75, 1.5, 2.25, 3.0),    (65, 45, 35, 25), (-40, 40, -20, 20), (40, 0, 0, 0), fbm=70, mix=33, on=(1, 1, 0, 0))
tempo("Dotted Eighth 128",       128, (0.75, 0.5, 1.0, 1.5),     (65, 40, 30, 35), (-35, 35, 0, -60), (45, 0, 0, 0), fbm=70, mix=33)
tempo("Triplet Pulse 100",       100, (1/3, 2/3, 1.0, 4/3),      (55, 50, 45, 40), (-50, 50, -25, 25), (0, 0, 35, 0), fbm=72, mix=34)
tempo("Sixteenth Machine 140",   140, (0.25, 0.5, 0.75, 1.0),    (50, 45, 40, 50), (-70, 70, -35, 35), (0, 0, 0, 35), fbm=70, mix=30)
tempo("Quarter Note Bounce 90",   90, (1.0, 1.5, 2.0, 3.0),      (55, 40, 30, 22), (-45, 45, -20, 20), (40, 0, 0, 0), fbm=65, mix=30)
tempo("Magnetic Groove 110",     110, (0.25, 0.75, 1.0, 1.5),    (55, 50, 45, 35), (-40, 40, 0, 60), (0, 30, 0, 20), fbm=70, mix=32)
tempo("Mechanical Rhythm 124",   124, (0.5, 0.75, 1.25, 1.5),    (55, 50, 45, 40), (-60, 60, -20, 20), (0, 0, 30, 0), fbm=72, mix=33)
tempo("Broken Clock 96",          96, (0.33, 0.6, 1.1, 1.7),     (55, 50, 45, 40), (-55, 45, -15, 70), (0, 35, 0, 15), fbm=72, mix=34)
tempo("Industrial Machine 132",  132, (0.25, 0.375, 0.5, 0.75),  (60, 50, 45, 40), (-50, 50, -80, 80), (20, 0, 0, 30), fbm=75, mix=36)
tempo("Metallic Pulse 150",      150, (0.25, 0.5, 0.75, 1.0),    (65, 0, 50, 0),   (-50, 0, 50, 0),   (45, 0, 0, 0), on=(1, 0, 1, 0), fbm=75, mix=34)
tempo("Rhythmic Collapse 118",   118, (0.5, 0.5 * 1.5, 1.0, 1.25),(55, 50, 45, 40), (-70, 70, -35, 35), (0, 0, 0, 55), fbm=80, mix=36)
tempo("Irregular Motion 105",    105, (0.3, 0.7, 1.15, 1.6),     (55, 50, 45, 40), (-30, 65, -65, 30), (20, 0, 20, 0), fbm=72, mix=33)
tempo("Machine Feedback 126",    126, (0.5, 1.0, 1.5, 2.0),      (50, 50, 40, 40), (-50, 50, -25, 25), (0, 45, 0, 25), fbm=78, mix=34)
tempo("Half Time Echo 85",        85, (1.0, 1.5, 2.0, 2.5),      (55, 40, 35, 28), (-30, 30, -50, 50), (45, 0, 0, 0), fbm=68, mix=30)
tempo("Shuffle Echo 100",        100, (2/3, 1.0, 4/3, 2.0),      (55, 45, 40, 35), (-40, 40, -60, 60), (0, 0, 0, 40), fbm=70, mix=32)
tempo("Polyrhythm 3 Over 4 120", 120, (1/3, 2/3, 1.0, 4/3),      (50, 50, 50, 50), (-75, 75, -25, 25), (0, 0, 40, 0), fbm=72, mix=34)
tempo("House Delay 124",         124, (0.75, 1.5, 0.5, 1.0),     (60, 40, 30, 35), (-50, 50, 0, 25), (40, 0, 0, 0), fbm=70, mix=30)
tempo("Dub Siren Steps 75",       75, (0.75, 1.5, 2.0, 2.5),    (65, 50, 40, 30), (-40, 40, -70, 70), (55, 0, 0, 0), fbm=75, mix=40)
tempo("Techno Ping 135",         135, (0.375, 0.75, 1.125, 1.5), (55, 50, 40, 35), (-80, 80, -40, 40), (0, 40, 0, 0), fbm=75, mix=30)

# -----------------------------------------------------------------------------
S = "Slapback & Doubling"
P(S, "Rockabilly Slap",        (95, 190, 285, 380),  (70, 0, 0, 0),    (0, 0, 0, 0),       (10, 0, 0, 0), on=(1, 0, 0, 0), fbm=50, mix=35)
P(S, "Vocal Slap",             (110, 220, 330, 440), (60, 0, 0, 0),    (-10, 0, 0, 0),     (0, 0, 0, 0), on=(1, 0, 0, 0), fbm=0, mix=28)
P(S, "Tight Doubler",          (18, 27, 36, 45),     (55, 50, 0, 0),   (-70, 70, 0, 0),    (0, 0, 0, 0), on=(1, 1, 0, 0), fbm=0, mix=35, width=150)
P(S, "Wide Doubler",           (24, 37, 51, 66),     (50, 50, 35, 35), (-90, 90, -60, 60), (0, 0, 0, 0), fbm=0, mix=34, width=170)
P(S, "Snare Slap",             (65, 130, 195, 260),  (60, 35, 0, 0),   (-25, 25, 0, 0),    (15, 0, 0, 0), on=(1, 1, 0, 0), fbm=50, mix=30)
P(S, "Country Slap",           (130, 260, 390, 520), (65, 30, 0, 0),   (-15, 15, 0, 0),    (12, 0, 0, 0), on=(1, 1, 0, 0), fbm=50, mix=30)
P(S, "Short Room Taps",        (12, 23, 31, 47),     (40, 35, 30, 25), (-60, 60, -30, 30), (25, 0, 0, 0), fbm=55, mix=25, width=130)
P(S, "Fifties Vocal",          (120, 240, 360, 480), (55, 30, 0, 0),   (0, 0, 0, 0),       (20, 0, 0, 0), on=(1, 1, 0, 0), fbm=55, mix=27)
P(S, "Double Slap",            (75, 150, 225, 300),  (60, 50, 0, 0),   (-50, 50, 0, 0),    (0, 0, 0, 0), on=(1, 1, 0, 0), fbm=0, mix=33)
P(S, "Mono Slapback",          (100, 200, 300, 400), (75, 0, 0, 0),    (0, 0, 0, 0),       (18, 0, 0, 0), on=(1, 0, 0, 0), fbm=55, mix=36, width=0)

# -----------------------------------------------------------------------------
W = "Stereo & Wide"
P(W, "Ping Pong Drum",         (150, 300, 450, 600), (60, 55, 50, 45), (-100, 100, -100, 100), (0, 0, 0, 45), fbm=72, mix=35)
P(W, "Wide Cascade",           (90, 170, 260, 370),  (55, 50, 45, 40), (-100, 100, -60, 60), (30, 0, 0, 0), fbm=70, mix=33, width=160)
P(W, "Left To Right Walk",     (100, 200, 300, 400), (55, 50, 45, 40), (-100, -35, 35, 100), (0, 0, 0, 40), fbm=70, mix=33)
P(W, "Right To Left Walk",     (100, 200, 300, 400), (55, 50, 45, 40), (100, 35, -35, -100), (0, 0, 0, 40), fbm=70, mix=33)
P(W, "Haas Spread",            (8, 14, 21, 29),      (45, 45, 35, 35), (-100, 100, -80, 80), (0, 0, 0, 0), fbm=0, mix=30, width=180)
P(W, "Stereo Swirl",           (130, 210, 290, 370), (50, 50, 45, 45), (-90, 90, 90, -90), (20, 20, 0, 0), fbm=70, mix=35, width=150)
P(W, "Panorama Echo",          (220, 440, 660, 880), (55, 45, 38, 30), (-100, 100, -50, 50), (0, 0, 0, 40), fbm=72, mix=30, width=140)
P(W, "Narrow Center Echo",     (140, 280, 420, 560), (60, 45, 35, 28), (-10, 10, -5, 5),  (45, 0, 0, 0), fbm=70, mix=30, width=40)
P(W, "Mid Side Echo",          (115, 230, 345, 460), (55, 55, 45, 45), (-100, 100, -100, 100), (35, 0, 0, 0), fbm=68, mix=33, width=200)
P(W, "Mono Compatible Echo",   (125, 250, 375, 500), (62, 48, 38, 30), (-20, 20, -35, 35), (40, 0, 0, 0), fbm=70, mix=30, width=70)

# -----------------------------------------------------------------------------
A = "Ambient & Cinematic"
P(A, "Floating Memory",        (420, 840, 1260, 1680), (45, 40, 35, 30), (-60, 60, -30, 30), (0, 0, 0, 55), fbm=88, mix=40, width=130)
P(A, "Infinite Atmosphere",    (600, 1150, 1500, 1950), (40, 38, 35, 32), (-70, 70, -40, 40), (30, 25, 20, 20), fbm=95, mix=45, width=140)
P(A, "Deep Magnetic Space",    (700, 1100, 1450, 1900), (42, 38, 34, 30), (-50, 50, -80, 80), (0, 40, 0, 45), fbm=90, mix=42, speed=85)
P(A, "Slow Rotation",          (500, 1000, 1500, 2000), (45, 40, 35, 30), (-40, 40, -70, 70), (0, 0, 0, 60), fbm=90, mix=40, speed=60)
P(A, "Suspended Echo",         (380, 760, 1140, 1520), (40, 38, 36, 34), (-80, 80, -40, 40), (25, 25, 25, 0), fbm=85, mix=40, width=130)
P(A, "Distant Memories",       (650, 980, 1310, 1640), (35, 32, 30, 28), (-60, 60, -30, 30), (0, 45, 0, 40), fbm=88, mix=38, speed=90)
P(A, "Cinematic Drift",        (540, 910, 1370, 1830), (45, 40, 35, 30), (-90, 90, -45, 45), (35, 0, 35, 0), fbm=90, mix=42, width=150)
P(A, "Dark Horizon",           (800, 1200, 1600, 2000), (45, 40, 35, 30), (-50, 50, -25, 25), (0, 0, 50, 40), fbm=90, mix=42, speed=70)
P(A, "Metallic Clouds",        (230, 470, 710, 950),  (40, 38, 35, 32), (-100, 100, -50, 50), (30, 30, 20, 0), fbm=90, mix=40, width=150)
P(A, "Frozen Repeats",         (1000, 1333, 1666, 2000), (45, 40, 35, 30), (-30, 30, -60, 60), (40, 30, 15, 10), fbm=96, mix=45)
P(A, "Cathedral Taps",         (310, 620, 930, 1240), (45, 40, 35, 30), (-70, 70, -35, 35), (0, 30, 0, 40), fbm=88, mix=38, width=140)
P(A, "Night Drive",            (460, 690, 920, 1380), (50, 40, 35, 30), (-40, 40, -70, 70), (45, 0, 0, 30), fbm=85, mix=36)
P(A, "Glacier",                (900, 1350, 1800, 2000), (40, 36, 32, 28), (-60, 60, -30, 30), (35, 0, 30, 25), fbm=93, mix=45, speed=55)
P(A, "Underwater Hall",        (350, 700, 1050, 1400), (45, 40, 35, 30), (-50, 50, -25, 25), (0, 45, 0, 40), fbm=88, mix=40, speed=80, width=120)
P(A, "Film Score Swell",       (480, 960, 1440, 1920), (45, 42, 38, 34), (-80, 80, -40, 40), (30, 30, 30, 0), fbm=92, mix=44, width=140)
P(A, "Dream Sequence",         (333, 666, 999, 1332), (45, 40, 35, 30), (-90, 90, -45, 45), (0, 0, 40, 40), fbm=88, mix=40, width=160)
P(A, "Lost Transmission",      (720, 1080, 1440, 1800), (40, 36, 32, 28), (-100, 100, -20, 20), (40, 0, 0, 40), fbm=90, mix=40, speed=65)
P(A, "Ambient Guitar Wash",    (380, 570, 760, 1140), (45, 40, 35, 30), (-60, 60, -30, 30), (35, 0, 35, 0), fbm=88, mix=38, width=140)
P(A, "Pad Thickener",          (250, 375, 500, 750),  (40, 36, 32, 28), (-80, 80, -40, 40), (30, 0, 0, 30), fbm=85, mix=35, width=150)
P(A, "Horizon Long Tail",      (1200, 1500, 1800, 2000), (45, 40, 35, 30), (-40, 40, -70, 70), (0, 40, 0, 55), fbm=95, mix=42)

# -----------------------------------------------------------------------------
X = "Experimental & Oscillation"
def exp(name, t, lv, pan, fb, fbm, out, **kw):
    P(X, name, t, lv, pan, fb, fbm=fbm, mode=1, out=out, **kw)

exp("Magnetic Storm",          (90, 210, 330, 470),   (45, 45, 45, 45), (-80, 80, -40, 40), (35, 35, 30, 30), 100, -8.0, mix=55)
exp("Self Oscillating Drum",   (120, 240, 360, 480),  (45, 45, 40, 40), (-50, 50, -25, 25), (0, 60, 0, 60), 100, -8.0, mix=50)
exp("Runaway Rotation",        (60, 125, 190, 255),   (45, 45, 45, 45), (-60, 60, -30, 30), (40, 40, 0, 0), 100, -8.0, mix=50, speed=130)
exp("Distorted Orbit",         (150, 300, 450, 600),  (50, 45, 40, 35), (-70, 70, -35, 35), (50, 0, 0, 50), 100, -7.0, mix=50, inn=6.0)
exp("Chaotic Repetitions",     (37, 91, 163, 277),    (45, 45, 45, 45), (-90, 90, -45, 45), (30, 30, 30, 30), 95, -8.0, mix=50)
exp("Unstable Memory",         (410, 620, 830, 1240), (45, 40, 35, 30), (-60, 60, -30, 30), (40, 0, 40, 30), 100, -7.0, mix=50, speed=70)
exp("Drum Collapse",           (25, 50, 75, 100),     (45, 45, 45, 45), (-70, 70, -35, 35), (40, 30, 20, 20), 100, -9.0, mix=48)
exp("Broken Rotation",         (55, 140, 255, 410),   (45, 45, 45, 45), (-100, 100, -50, 50), (35, 0, 35, 35), 98, -8.0, mix=50, speed=160)
exp("Feedback Drone",          (14, 28, 42, 56),      (40, 40, 40, 40), (-50, 50, -25, 25), (40, 40, 0, 0), 100, -10.0, mix=50)
exp("Metallic Resonator",      (5, 7.5, 10, 12.5),    (40, 40, 40, 40), (-60, 60, -30, 30), (35, 35, 0, 0), 98, -10.0, mix=45)
exp("Comb Filter Machine",     (3, 6, 9, 12),         (40, 40, 40, 40), (-40, 40, -20, 20), (45, 0, 0, 0), 95, -8.0, mix=45)
exp("Tape Monster",            (200, 400, 600, 800),  (50, 45, 40, 35), (-70, 70, -35, 35), (45, 30, 0, 30), 100, -8.0, mix=55, inn=4.0)
exp("Dub Siren Feedback",      (300, 450, 600, 900),  (50, 45, 40, 35), (-80, 80, -40, 40), (55, 0, 0, 45), 100, -8.0, mix=55)
exp("Infinite Loop Machine",   (500, 1000, 1500, 2000), (45, 40, 35, 30), (-60, 60, -30, 30), (30, 30, 30, 30), 100, -8.0, mix=50)
exp("Slow Drum Meltdown",      (300, 600, 900, 1200), (45, 40, 35, 30), (-50, 50, -25, 25), (0, 55, 0, 55), 100, -8.0, mix=55, speed=52)
exp("Fast Drum Scream",        (300, 600, 900, 1200), (45, 40, 35, 30), (-50, 50, -25, 25), (0, 55, 0, 55), 100, -9.0, mix=55, speed=200)
exp("Granular Rattle",         (11, 17, 23, 31),      (45, 45, 45, 45), (-100, 100, -50, 50), (30, 30, 30, 0), 95, -9.0, mix=45, width=180)
exp("Resonant Pipe",           (2.5, 5, 7.5, 10),     (40, 40, 0, 0),   (-50, 50, 0, 0),    (55, 0, 0, 0), 98, -10.0, mix=40, on=(1, 1, 0, 0))
exp("Machine Breakdown",       (70, 175, 290, 530),   (45, 45, 45, 45), (-90, 70, -60, 90), (40, 20, 30, 20), 100, -8.0, mix=50, speed=115)
exp("Oscillator Bank",         (8, 12, 16, 24),       (40, 40, 40, 40), (-80, 80, -40, 40), (30, 30, 30, 30), 100, -11.0, mix=45)

# =============================================================================
# Validation
# =============================================================================
assert len(presets) == 100, len(presets)
names = [p["name"] for p in presets]
assert len(set(names)) == 100, [n for n in names if names.count(n) > 1]

def key(p): return tuple((k, tuple(v) if isinstance(v, list) else v) for k, v in sorted(p.items()) if k not in ("cat", "name"))
keys = [key(p) for p in presets]
dups = [names[i] for i in range(100) for j in range(i) if keys[i] == keys[j]]
assert not dups, dups

for p in presets:
    for t in p["t"]: assert 1 <= t <= 2000, (p["name"], t)
    loop = sum(fb * on for fb, on in zip(p["fb"], p["on"])) / 100.0 * p["fbm"] / 100.0
    if p["mode"] == 0:
        assert loop <= 0.95 + 1e-9, (p["name"], loop)   # Vintage presets never rely on the ceiling
    assert 50 <= p["speed"] <= 200 and 0 <= p["mix"] <= 100 and 0 <= p["width"] <= 200
    assert -24 <= p["inn"] <= 24 and -24 <= p["out"] <= 0, p["name"]   # never a positive output gain

# =============================================================================
# Code generation
# =============================================================================
def f(v):
    t = f"{float(v):.6g}"
    if "." not in t and "e" not in t:
        t += ".0"
    return t + "f"
def arr(a): return "{ " + ", ".join(f(x) for x in a) + " }"
def iarr(a): return "{ " + ", ".join(str(int(x)) for x in a) + " }"

lines = []
lines.append("// =============================================================================")
lines.append("//  EHOMUNIZAM – Magnetic Drum Echo")
lines.append("//  Source/presets/FactoryPresetData.cpp")
lines.append("//")
lines.append("//  GENERATED by tools/make_presets.py – do not edit by hand.")
lines.append("// =============================================================================")
lines.append('#include "FactoryPresets.h"')
lines.append("")
lines.append("namespace eho::presets")
lines.append("{")
lines.append("    const std::array<FactoryPreset, kNumFactoryPresets>& getFactoryPresets()")
lines.append("    {")
lines.append("        static const std::array<FactoryPreset, kNumFactoryPresets> presets {{")
for i, p in enumerate(presets):
    lines.append(f'            {{ "{p["cat"]}", "{p["name"]}",')
    lines.append(f'              {arr(p["t"])}, {arr(p["lv"])}, {arr(p["pan"])}, {arr(p["fb"])}, {iarr(p["on"])},')
    lines.append(f'              {f(p["speed"])}, {f(p["fbm"])}, {p["mode"]}, {f(p["inn"])}, {f(p["out"])}, {f(p["mix"])}, {f(p["width"])} }}{"," if i < 99 else ""}')
lines.append("        }};")
lines.append("        return presets;")
lines.append("    }")
lines.append("}")
open("Source/presets/FactoryPresetData.cpp", "w").write("\n".join(lines) + "\n")

from collections import Counter
print("OK: 100 presets, all names unique, all settings unique, loop gains safe")
for c, n in Counter(p["cat"] for p in presets).items():
    print(f"  {n:3d}  {c}")
