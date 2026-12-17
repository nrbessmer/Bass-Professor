#!/usr/bin/env python3
"""Bass Professor 2.6 - extra preset bank.

Writes Source/PresetsExtra.h: new presets that are APPENDED after the 312 that
shipped up to 2.5, so every old preset keeps its index (saved projects and the
host's program numbers stay valid) and its sound (Presets.cpp is not touched
except for the line that joins the two lists).

Values are real (un-normalised); out-of-range values are clamped here.
Run:  python3 tools/gen_presets_v26.py
"""
import re, sys, os

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "Source")

RANGES = {
    "oscModel": (0, 2), "oscWaveA": (0, 3), "oscWaveB": (0, 4), "oscBGain": (0, 1), "oscBPitch": (-12, 12),
    "hardSync": (0, 1), "pulseWidth": (0.05, 0.95), "oscOctave": (-3, 3), "oscSemitone": (-12, 12),
    "oscFineCents": (-100, 100), "unisonVoices": (1, 8), "unisonDetune": (0, 50), "unisonSpread": (0, 1),
    "amAmount": (0, 1), "amTarget": (0, 3), "wtPosition": (0, 1), "wtWarp": (0, 1),
    "fmRatio": (0.5, 12), "fmIndex": (0, 12), "fmFeedback": (0, 1),
    "bandsEnable": (0, 1), "crossoverLow": (20, 5000), "crossoverHigh": (100, 20000),
    "bodyModel": (0, 2), "bodyGain": (0, 1), "bodyPan": (-1, 1), "bodyPitch": (-24, 24), "bodyActive": (0, 1),
    "bodyFilterOn": (0, 1), "bodyFilterType": (0, 3), "bodyFilterCut": (20, 20000), "bodyFilterRes": (0.1, 10), "bodyDrive": (0, 1),
    "charModel": (0, 2), "charGain": (0, 1), "charPan": (-1, 1), "charPitch": (-24, 24), "charActive": (0, 1),
    "charFilterOn": (0, 1), "charFilterType": (0, 3), "charFilterCut": (20, 20000), "charFilterRes": (0.1, 10), "charDrive": (0, 1),
    "airModel": (0, 2), "airGain": (0, 1), "airPan": (-1, 1), "airPitch": (-24, 24), "airActive": (0, 1),
    "airFilterOn": (0, 1), "airFilterType": (0, 3), "airFilterCut": (20, 20000), "airFilterRes": (0.1, 10), "airDrive": (0, 1),
    "filterType": (0, 3), "filterCutoff": (20, 20000), "filterResonance": (0.1, 10), "filterDrive": (0, 1),
    "filterEnvAmount": (-1, 1), "filterKeyTrack": (0, 1),
    "ampAttack": (0.001, 5), "ampDecay": (0.001, 5), "ampSustain": (0, 1), "ampRelease": (0.001, 5),
    "modAttack": (0.001, 5), "modDecay": (0.001, 5), "modSustain": (0, 1), "modRelease": (0.001, 5),
    "lfoShape": (0, 4), "lfoRate": (0.01, 20), "lfoDepth": (0, 1), "lfoDestination": (0, 3),
    "masterDrive": (0, 1), "masterGain": (-24, 6),
    "chorusEnable": (0, 1), "chorusRate": (0.05, 5), "chorusDepth": (0, 1), "chorusFeedback": (-0.9, 0.9), "chorusMix": (0, 1),
    "delayEnable": (0, 1), "delayTimeMs": (1, 1000), "delayFeedback": (0, 0.95), "delayMix": (0, 1),
    "reverbEnable": (0, 1), "reverbRoom": (0, 1), "reverbDamp": (0, 1), "reverbWet": (0, 1), "reverbWidth": (0, 1),
    "polyphonyMode": (0, 1), "glideTimeMs": (0, 500), "legato": (0, 1),
}

SAW, SQR, TRI, SINE, NOISE = 0, 1, 2, 3, 4
ANALOG, WT, FM = 0, 1, 2
LP, HP, BP, NOTCH = 0, 1, 2, 3
POLY, MONO = 0, 1
LFO_SINE, LFO_TRI, LFO_SQR, LFO_SAW, LFO_SH = 0, 1, 2, 3, 4
L_PITCH, L_FILT, L_PW = 1, 2, 3

BASE = dict(oscModel=ANALOG, oscWaveA=SAW, oscBGain=0.0, oscOctave=-1, polyphonyMode=MONO, glideTimeMs=0,
            ampAttack=0.003, ampDecay=0.3, ampSustain=0.85, ampRelease=0.15,
            filterType=LP, filterCutoff=900, filterResonance=0.9, filterDrive=0.2, masterDrive=0.15)

out = []   # (name, category, description, params)

# a few presets measured 2-4 dB hotter than the rest of the library in the render check: trimmed here (dB)
TRIM = {"Drill Slide 808": -2, "NY Drill Slide": -2, "Drill Dark Glide": -2, "Drill Distorted 808": -3.5, "Latin Trap 808": -2,
        "UK Drill Sub": -2, "Detroit Square Drive": -2, "Dark Pulse Drive": -2.5, "Miami Bass Boom": -3, "Melodic Growl": -2,
        "Gabber Long Kick Bass": -3.5, "Gabber Rave Stab Bass": -2.5, "Hyper Square Bass": -3, "Darksynth Grind": -2,
        "Hybrid Hop Growl": -2, "Cold Wave Bass": -1.5, "Vinyl Crackle Bass": -1.5, "Booty Bass Boom": -1.5, "Sub Square Deep": -1.5}

def add(cat, name, desc, **kw):
    p = dict(BASE); p.update(kw)
    if name in TRIM: p["masterGain"] = TRIM[name]
    for k, v in p.items():
        if k not in RANGES: sys.exit("unknown parameter " + k)
        lo, hi = RANGES[k]; p[k] = float(max(lo, min(hi, v)))
    out.append((name, cat, desc, p))

# the common "filter snap" pluck: the mod envelope sweeps the filter open and shut
def snap(cut, amt, dec=0.15, res=1.0):
    return dict(filterCutoff=cut, filterEnvAmount=amt, modAttack=0.001, modDecay=dec, modSustain=0.0, filterResonance=res)

# =========================================================================== HOUSE / CLUB / WORLD
C = "Amapiano"
add(C, "Log Drum Classic", "The amapiano log drum: a woody sine hit that drops in pitch, with a short ringing tail.",
    oscWaveA=SINE, oscBGain=0.25, oscWaveB=TRI, oscBPitch=12, ampDecay=0.22, ampSustain=0.0, ampRelease=0.18, glideTimeMs=45,
    **snap(900, 0.35, 0.09, 1.4), masterDrive=0.22)
add(C, "Log Drum Deep", "A deeper, rounder log drum for slow private-school grooves.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.30, ampSustain=0.0, ampRelease=0.25, glideTimeMs=60,
    **snap(600, 0.25, 0.12, 1.1), masterDrive=0.18)
add(C, "Log Drum Wooden", "FM log drum with a hollow wooden knock on every note.",
    oscModel=FM, fmRatio=3.5, fmIndex=1.6, fmFeedback=0.1, oscOctave=-1, ampDecay=0.20, ampSustain=0.0, ampRelease=0.16,
    glideTimeMs=40, **snap(1400, 0.2, 0.08, 0.9), masterDrive=0.2)
add(C, "Private School Sub", "Smooth sine sub with a slow slide, the sit-under-everything amapiano bass.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.01, ampDecay=0.4, ampSustain=0.9, ampRelease=0.3, glideTimeMs=90, filterCutoff=500,
    masterDrive=0.1)
add(C, "Sgija Grit Bass", "A gritty, buzzy triangle-saw log bass for harder amapiano.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.35, ampDecay=0.2, ampSustain=0.1, ampRelease=0.14, glideTimeMs=35,
    **snap(1100, 0.4, 0.08, 1.8), filterDrive=0.45, masterDrive=0.3)

C = "Drill"
add(C, "Drill Slide 808", "A long sine 808 with a big glide between notes, the signature drill slide.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.002, ampDecay=1.2, ampSustain=0.6, ampRelease=0.45, glideTimeMs=140, filterCutoff=420,
    masterDrive=0.35)
add(C, "UK Drill Sub", "Dark, sliding UK drill sub with light saturation on top.",
    oscWaveA=SINE, oscBGain=0.2, oscWaveB=TRI, ampDecay=1.0, ampSustain=0.55, ampRelease=0.4, glideTimeMs=110, oscOctave=-2,
    filterCutoff=520, masterDrive=0.45)
add(C, "NY Drill Slide", "Heavier, longer slides and a brighter edge for NY-style drill.",
    oscWaveA=SINE, oscWaveB=SAW, oscBGain=0.12, oscOctave=-2, ampDecay=1.4, ampSustain=0.6, ampRelease=0.5, glideTimeMs=170,
    filterCutoff=650, masterDrive=0.5)
add(C, "Drill Dark Glide", "Very dark 808 glide that holds long notes for sparse drill beats.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=2.2, ampSustain=0.7, ampRelease=0.6, glideTimeMs=200, filterCutoff=320, masterDrive=0.3)
add(C, "Drill Distorted 808", "Hard-driven 808 with crunch; cuts through a drill mix on small speakers.",
    oscWaveA=SINE, oscWaveB=SQR, oscBGain=0.1, oscOctave=-2, ampDecay=1.1, ampSustain=0.5, ampRelease=0.35, glideTimeMs=120,
    filterCutoff=900, filterDrive=0.5, masterDrive=0.75)

C = "Reggaeton"
add(C, "Dembow Sub", "Round sine sub with a short decay, built for the dembow rhythm.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.35, ampSustain=0.3, ampRelease=0.18, filterCutoff=500, masterDrive=0.2)
add(C, "Perreo Bass", "Punchy triangle bass with a quick filter snap for perreo and club reggaeton.",
    oscWaveA=TRI, oscBGain=0.3, oscWaveB=SINE, ampDecay=0.28, ampSustain=0.2, ampRelease=0.14, **snap(800, 0.3, 0.1, 1.2), masterDrive=0.25)
add(C, "Latin Trap 808", "A long Latin-trap 808 with a gentle slide and warm saturation.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=1.0, ampSustain=0.55, ampRelease=0.4, glideTimeMs=60, filterCutoff=550, masterDrive=0.4)
add(C, "Reggaeton Pluck Bass", "Short bouncy pluck bass that locks to the 3-3-2 pattern.",
    oscWaveA=SAW, oscBGain=0.4, oscWaveB=TRI, oscBPitch=-12, ampDecay=0.18, ampSustain=0.0, ampRelease=0.1, **snap(700, 0.5, 0.12, 1.4),
    masterDrive=0.25)
add(C, "Dembow Fat", "Thick two-oscillator bass, loud and wide in the low mids.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.45, oscBPitch=-0.12, ampDecay=0.3, ampSustain=0.5, ampRelease=0.16, filterCutoff=700,
    filterDrive=0.35, masterDrive=0.35)

C = "Dancehall"
add(C, "Dancehall Sub", "Deep sine boom with a rounded tail for dancehall riddims.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.5, ampSustain=0.5, ampRelease=0.25, filterCutoff=500, masterDrive=0.25)
add(C, "Riddim Boom", "Bigger, boomier sine and triangle blend with a slow release.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.3, ampDecay=0.6, ampSustain=0.6, ampRelease=0.3, filterCutoff=600, masterDrive=0.3)
add(C, "Dancehall Square", "Hollow square bass with a quick pluck, a classic digital dancehall sound.",
    oscWaveA=SQR, ampDecay=0.25, ampSustain=0.3, ampRelease=0.12, pulseWidth=0.45, **snap(700, 0.3, 0.1, 1.0), masterDrive=0.2)
add(C, "Bashment Bass", "Dirty, driven saw bass for harder bashment tunes.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, ampDecay=0.35, ampSustain=0.45, ampRelease=0.15, filterCutoff=800, filterDrive=0.5, masterDrive=0.55)
add(C, "Dancehall Pluck", "Short, bright pluck bass for the skippy dancehall rhythm.",
    oscWaveA=TRI, oscBGain=0.3, oscWaveB=SAW, ampDecay=0.16, ampSustain=0.0, ampRelease=0.1, **snap(900, 0.4, 0.09, 1.1), masterDrive=0.2)

C = "Jersey Club"
add(C, "Jersey Bounce Sub", "Tight sine sub, short and snappy for bouncing club patterns.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.16, ampSustain=0.0, ampRelease=0.08, filterCutoff=600, masterDrive=0.2)
add(C, "Jersey Stab Bass", "A saw stab with a fast filter snap that sits between the kick chops.",
    oscWaveA=SAW, ampDecay=0.14, ampSustain=0.0, ampRelease=0.06, **snap(700, 0.55, 0.08, 1.5), masterDrive=0.3)
add(C, "Club Squeak Bass", "Squeaky resonant bass for the bed-squeak style leads and basslines.",
    oscWaveA=SQR, ampDecay=0.18, ampSustain=0.0, ampRelease=0.08, **snap(1000, 0.6, 0.07, 4.0), masterDrive=0.25)
add(C, "Jersey Sine Hit", "Clean sine hit with a tiny click, good under vocal chops.",
    oscWaveA=SINE, oscBGain=0.18, oscWaveB=TRI, oscBPitch=12, ampDecay=0.22, ampSustain=0.0, ampRelease=0.1, glideTimeMs=15, filterCutoff=800)

C = "Organic House"
add(C, "Organic Sub Pulse", "Warm, soft sub that breathes with the groove, no hard edges.",
    oscWaveA=TRI, oscBGain=0.25, oscWaveB=SINE, ampAttack=0.01, ampDecay=0.4, ampSustain=0.75, ampRelease=0.3, filterCutoff=420,
    glideTimeMs=30, masterDrive=0.1)
add(C, "Desert Warm Bass", "Woody FM bass with a gentle slide; a drifting caravan feel.",
    oscModel=FM, fmRatio=2.0, fmIndex=0.9, oscOctave=-1, ampAttack=0.008, ampDecay=0.35, ampSustain=0.7, ampRelease=0.25, glideTimeMs=40,
    filterCutoff=900, masterDrive=0.12)
add(C, "Wooden Pulse Bass", "Round pulse wave plucked like a hand-drum.",
    oscWaveA=SQR, pulseWidth=0.38, ampDecay=0.28, ampSustain=0.25, ampRelease=0.2, **snap(600, 0.35, 0.14, 0.9), masterDrive=0.12)
add(C, "Tribal Roots Bass", "Deep, rolling bass with a light chorus for tribal and world-house grooves.",
    oscWaveA=TRI, ampDecay=0.35, ampSustain=0.6, ampRelease=0.25, filterCutoff=520, chorusEnable=1, chorusRate=0.4, chorusDepth=0.25,
    chorusMix=0.2, masterDrive=0.12)
add(C, "Sunrise Round Bass", "Gentle, long sine and triangle bass for sunrise sets and melodic lines.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.4, ampAttack=0.015, ampDecay=0.5, ampSustain=0.8, ampRelease=0.4, filterCutoff=600,
    glideTimeMs=50)

C = "Breakbeat"
add(C, "Breaks Reese", "Detuned saw reese that moves under chopped breaks.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.18, ampDecay=0.4, ampSustain=0.85, ampRelease=0.2, filterCutoff=500,
    filterResonance=1.6, lfoShape=LFO_SINE, lfoRate=0.4, lfoDepth=0.15, lfoDestination=L_FILT, masterDrive=0.3)
add(C, "Big Beat Bass", "Fat, driven, slightly out-of-tune bass in the big-beat tradition.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.5, oscBPitch=-0.1, ampDecay=0.3, ampSustain=0.65, ampRelease=0.14, filterCutoff=700,
    filterDrive=0.55, masterDrive=0.55)
add(C, "Funky Breaks Bass", "Bouncy, short square bass with a funky filter snap.",
    oscWaveA=SQR, ampDecay=0.2, ampSustain=0.25, ampRelease=0.1, pulseWidth=0.4, **snap(650, 0.5, 0.11, 1.8), masterDrive=0.25)
add(C, "Rave Breaks Stab", "Hoover-like detuned stab for rave breakbeat.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=7.02, oscOctave=-1, unisonVoices=3, unisonDetune=18, unisonSpread=0.6,
    ampDecay=0.25, ampSustain=0.35, ampRelease=0.18, filterCutoff=900, masterDrive=0.35)
add(C, "Amen Sub", "Clean, very low sub with a short tail to leave room for the break.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.35, ampSustain=0.5, ampRelease=0.14, filterCutoff=450, masterDrive=0.1)

C = "Disco"
add(C, "Disco Octave Pump", "Bright octave-jumping bass for four-on-the-floor disco.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscBPitch=12, ampDecay=0.16, ampSustain=0.15, ampRelease=0.08, **snap(900, 0.4, 0.08, 1.0),
    masterDrive=0.2)
add(C, "Studio Disco Round", "Round, warm bass like a played studio session.",
    oscWaveA=TRI, oscBGain=0.3, oscWaveB=SAW, ampDecay=0.22, ampSustain=0.3, ampRelease=0.12, filterCutoff=900, masterDrive=0.15)
add(C, "Philly Pluck Bass", "Smooth pluck bass for Philly-style strings-and-bass arrangements.",
    oscWaveA=TRI, ampDecay=0.3, ampSustain=0.2, ampRelease=0.16, **snap(1000, 0.3, 0.14, 0.9), chorusEnable=1, chorusMix=0.15,
    chorusDepth=0.2, chorusRate=0.5)
add(C, "Euro Disco Pulse", "A driving 16th-note synth pulse, tight and hypnotic.",
    oscWaveA=SQR, pulseWidth=0.45, ampDecay=0.1, ampSustain=0.1, ampRelease=0.05, **snap(800, 0.45, 0.06, 1.3), masterDrive=0.25)
add(C, "Disco Funk Finger", "Warm fingered-bass tone with a little pick attack.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, ampDecay=0.25, ampSustain=0.35, ampRelease=0.14, **snap(700, 0.3, 0.1, 0.8), masterDrive=0.15)

C = "Moombahton"
add(C, "Moombah Wobble", "Slow, heavy filter wobble over a sine and saw layer for moombahton drops.",
    oscWaveA=SAW, oscWaveB=SINE, oscBGain=0.5, ampSustain=0.9, filterCutoff=550, filterResonance=2.4, lfoShape=LFO_TRI, lfoRate=3.0,
    lfoDepth=0.55, lfoDestination=L_FILT, masterDrive=0.35)
add(C, "Moombah Sub", "Dembow-ready sub with moderate length and a slight slide.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.45, ampSustain=0.5, ampRelease=0.2, glideTimeMs=25, filterCutoff=520, masterDrive=0.2)
add(C, "Moombah Stab", "Buzzy saw stab with a short filter punch.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, ampDecay=0.15, ampSustain=0.0, ampRelease=0.08, **snap(900, 0.6, 0.09, 2.0), masterDrive=0.4)
add(C, "Dutch Latin Bass", "Layered square bass and a sine sub with a Latin bounce.",
    oscWaveA=SQR, oscWaveB=SINE, oscBGain=0.7, oscBPitch=-12, pulseWidth=0.4, ampDecay=0.28, ampSustain=0.45, ampRelease=0.14,
    filterCutoff=700, masterDrive=0.3)

C = "Afrobeats"
add(C, "Afrobeats Sub", "Soft, round sub that rolls under the afrobeats groove.",
    oscWaveA=SINE, oscBGain=0.2, oscWaveB=TRI, oscOctave=-2, ampDecay=0.4, ampSustain=0.6, ampRelease=0.2, glideTimeMs=20, filterCutoff=520)
add(C, "Afro Pop Pluck", "A bright pop-leaning pluck bass with just enough bite.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, ampDecay=0.22, ampSustain=0.2, ampRelease=0.12, **snap(800, 0.45, 0.1, 1.2), masterDrive=0.2)
add(C, "Lagos Bounce", "Bouncing mid-heavy bass with a springy attack.",
    oscWaveA=TRI, oscBGain=0.3, oscWaveB=SQR, ampDecay=0.2, ampSustain=0.3, ampRelease=0.1, glideTimeMs=22, **snap(850, 0.35, 0.1, 1.0), masterDrive=0.22)
add(C, "Afro Fusion Bass", "Warm FM-flavoured bass that blends with guitars and keys.",
    oscModel=FM, fmRatio=1.0, fmIndex=1.2, fmFeedback=0.05, ampDecay=0.3, ampSustain=0.5, ampRelease=0.18, filterCutoff=1100)
add(C, "Highlife Round Bass", "Mellow triangle bass with the classic rounded highlife tone.",
    oscWaveA=TRI, ampDecay=0.32, ampSustain=0.4, ampRelease=0.18, filterCutoff=800)

C = "Latin & Salsa"
add(C, "Tumbao Bass", "Round, short bass for tumbao and salsa figures that leave air between the notes.",
    oscWaveA=TRI, oscBGain=0.25, oscWaveB=SINE, ampDecay=0.2, ampSustain=0.15, ampRelease=0.1, filterCutoff=750)
add(C, "Salsa Round Bass", "Warmer, slightly longer version with a gentle filter pop.",
    oscWaveA=TRI, ampDecay=0.28, ampSustain=0.3, ampRelease=0.14, **snap(700, 0.25, 0.12, 0.9))
add(C, "Bossa Bass", "Soft, woody tone for bossa nova lines.",
    oscWaveA=SINE, oscBGain=0.3, oscWaveB=TRI, ampDecay=0.35, ampSustain=0.35, ampRelease=0.2, filterCutoff=600)
add(C, "Mambo Pluck", "Brighter pluck with a metallic edge for mambo and timba.",
    oscModel=FM, fmRatio=3.0, fmIndex=1.0, ampDecay=0.18, ampSustain=0.1, ampRelease=0.1, **snap(1500, 0.3, 0.08, 0.8))

C = "Chicago House"
add(C, "Chicago Warehouse Bass", "Raw, simple square bass in the early-house drum-machine mould.",
    oscWaveA=SQR, pulseWidth=0.5, ampDecay=0.25, ampSustain=0.4, ampRelease=0.1, **snap(650, 0.4, 0.12, 1.2), masterDrive=0.3)
add(C, "Jackin Bass", "Short, jacking bass with a hint of resonance.",
    oscWaveA=SAW, ampDecay=0.16, ampSustain=0.1, ampRelease=0.08, **snap(600, 0.55, 0.09, 2.2), masterDrive=0.3)
add(C, "Garage House Bass", "Soulful, warm bass for garage-house piano and vocal tracks.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.25, ampDecay=0.3, ampSustain=0.45, ampRelease=0.16, filterCutoff=800, masterDrive=0.15)
add(C, "Piano House Sub", "Clean sub that sits under bright house piano.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.4, ampSustain=0.6, ampRelease=0.14, filterCutoff=500)
add(C, "Acid House Squelch", "Resonant sweeping bass with the unmistakable acid squelch.",
    oscWaveA=SAW, glideTimeMs=45, ampDecay=0.2, ampSustain=0.3, ampRelease=0.08, **snap(400, 0.75, 0.2, 6.0), filterDrive=0.5, masterDrive=0.35)

C = "Detroit Techno"
add(C, "Detroit Pulse", "A hypnotic, steady pulse with a soft filter movement.",
    oscWaveA=SQR, pulseWidth=0.42, ampDecay=0.16, ampSustain=0.15, ampRelease=0.08, **snap(700, 0.4, 0.1, 1.5), masterDrive=0.25)
add(C, "Motor City Bass", "Warm, dubby analog bass, deep and slightly dirty.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, ampDecay=0.3, ampSustain=0.5, ampRelease=0.14, filterCutoff=550, filterResonance=1.3, masterDrive=0.3)
add(C, "Techno Stab Bass", "Short, chord-friendly stab with square character.",
    oscWaveA=SQR, polyphonyMode=POLY, oscOctave=-1, ampDecay=0.15, ampSustain=0.1, ampRelease=0.1, **snap(900, 0.45, 0.1, 1.2), masterDrive=0.2)
add(C, "Detroit Square Drive", "Driven square bass for driving, mechanical grooves.",
    oscWaveA=SQR, ampDecay=0.2, ampSustain=0.5, ampRelease=0.08, filterCutoff=800, filterDrive=0.45, masterDrive=0.45)
add(C, "Belleville Deep Bass", "Long, deep tone with a floating filter for dubby minimal-techno.",
    oscWaveA=SAW, ampDecay=0.5, ampSustain=0.7, ampRelease=0.25, filterCutoff=400, filterResonance=1.4, lfoShape=LFO_SINE, lfoRate=0.2, lfoDepth=0.2,
    lfoDestination=L_FILT, masterDrive=0.2)

C = "Italo & EBM"
add(C, "Italo Pulse Bass", "A driving 16th-note octave bass for italo and space disco.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, oscBPitch=12, ampDecay=0.1, ampSustain=0.2, ampRelease=0.05, **snap(900, 0.4, 0.06, 1.2), masterDrive=0.25)
add(C, "EBM Sequence Bass", "Hard, relentless saw sequence tone for body music.",
    oscWaveA=SAW, ampDecay=0.12, ampSustain=0.35, ampRelease=0.05, filterCutoff=700, filterResonance=1.6, filterDrive=0.5, masterDrive=0.5)
add(C, "Cold Wave Bass", "Cold, hollow pulse bass for dark wave and post-punk electronics.",
    oscWaveA=SQR, pulseWidth=0.3, ampDecay=0.25, ampSustain=0.5, ampRelease=0.1, filterCutoff=900, masterDrive=0.3)
add(C, "Italo Bounce", "Bouncy, bright octave bass with a springy filter.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, oscBPitch=12, ampDecay=0.14, ampSustain=0.0, ampRelease=0.06, **snap(800, 0.5, 0.08, 1.4))
add(C, "Body Music Drive", "Industrial-tinged driven bass with grit for body-music and EBM.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.5, oscBPitch=-0.2, ampDecay=0.15, ampSustain=0.4, ampRelease=0.05, filterCutoff=600, filterResonance=2.0,
    filterDrive=0.65, masterDrive=0.6)

# =========================================================================== SYNTH / POP
C = "Darksynth"
add(C, "Darksynth Grind", "Dirty, detuned saw grind for dark retro-future leads and bass.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.25, ampDecay=0.15, ampSustain=0.8, ampRelease=0.1, filterCutoff=700, filterResonance=1.8,
    filterDrive=0.5, masterDrive=0.55)
add(C, "Outrun Night Bass", "Fast, pulsing night-drive bass with a little shimmer.",
    oscWaveA=SAW, ampDecay=0.12, ampSustain=0.3, ampRelease=0.06, **snap(800, 0.45, 0.07, 1.4), chorusEnable=1, chorusMix=0.18, chorusDepth=0.2, masterDrive=0.3)
add(C, "Horror Saw Bass", "Ominous bass with a slowly creeping filter.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscBPitch=-0.15, ampAttack=0.02, ampDecay=0.5, ampSustain=0.85, ampRelease=0.2,
    filterCutoff=450, filterResonance=2.2, lfoShape=LFO_SINE, lfoRate=0.15, lfoDepth=0.3, lfoDestination=L_FILT, masterDrive=0.4)
add(C, "Dark Pulse Drive", "Driven pulse-wave bass that stays tight and aggressive.",
    oscWaveA=SQR, pulseWidth=0.35, ampDecay=0.2, ampSustain=0.55, ampRelease=0.08, filterCutoff=900, filterDrive=0.55, masterDrive=0.5)
add(C, "Cyber Chase Bass", "Fast 16th-note chase bass with a resonant filter snap.",
    oscWaveA=SAW, ampDecay=0.1, ampSustain=0.1, ampRelease=0.05, **snap(600, 0.6, 0.08, 3.0), masterDrive=0.35)

C = "Vintage Synth"
add(C, "Vintage Mono Fat", "Thick two-oscillator mono bass, a classic analog sound with a resonant low-pass.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.7, oscBPitch=-12, ampDecay=0.35, ampSustain=0.8, ampRelease=0.12,
    **snap(500, 0.45, 0.25, 2.0), filterDrive=0.35, masterDrive=0.3)
add(C, "Vintage Funk Mono", "Snappy, bouncy funk synth bass with a short filter sweep.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.35, oscBPitch=-12, ampDecay=0.2, ampSustain=0.35, ampRelease=0.08,
    **snap(350, 0.7, 0.14, 2.8), masterDrive=0.25)
add(C, "Vintage Pulse Sub", "Pulse-wave bass with a chorus and a sine sub underneath.",
    oscWaveA=SQR, oscWaveB=SINE, oscBGain=0.7, oscBPitch=-12, pulseWidth=0.38, ampDecay=0.4, ampSustain=0.7, ampRelease=0.15, filterCutoff=1100,
    chorusEnable=1, chorusRate=0.5, chorusDepth=0.3, chorusMix=0.3, masterDrive=0.12)
add(C, "Vintage PWM Bass", "Pulse width sweeping on an LFO for that slow, swirling analog movement.",
    oscWaveA=SQR, pulseWidth=0.5, ampDecay=0.4, ampSustain=0.8, ampRelease=0.15, filterCutoff=900, lfoShape=LFO_TRI, lfoRate=0.6, lfoDepth=0.45,
    lfoDestination=L_PW, masterDrive=0.15)
add(C, "Vintage Poly Bass", "A polyphonic analog bass that handles low chords and octave stacks.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.35, polyphonyMode=POLY, oscOctave=-1, ampAttack=0.01, ampDecay=0.4, ampSustain=0.7, ampRelease=0.3,
    filterCutoff=700, filterResonance=1.0, masterDrive=0.2)
add(C, "Vintage Sync Bass", "Hard-synced tearing bass with a sweeping edge.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.5, oscBPitch=5.0, hardSync=1, ampDecay=0.25, ampSustain=0.6, ampRelease=0.1,
    **snap(700, 0.3, 0.2, 1.4), masterDrive=0.3)
add(C, "Rubber Pluck Bass", "Elastic rubbery pluck bass with a plucked-string decay.",
    oscWaveA=SAW, ampDecay=0.22, ampSustain=0.0, ampRelease=0.12, glideTimeMs=15, **snap(350, 0.8, 0.14, 3.2), masterDrive=0.25)
add(C, "Analog Brass Bass", "Slow-attack saw bass that swells like a vintage brass pad.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.1, polyphonyMode=POLY, ampAttack=0.06, ampDecay=0.4, ampSustain=0.85, ampRelease=0.2,
    filterCutoff=700, filterEnvAmount=0.4, modAttack=0.12, modDecay=0.4, modSustain=0.35, filterResonance=1.0, masterDrive=0.2)
add(C, "FM Electric Bass", "A glassy FM electric bass with a snappy attack.",
    oscModel=FM, fmRatio=1.0, fmIndex=2.0, fmFeedback=0.1, ampDecay=0.35, ampSustain=0.25, ampRelease=0.15, filterCutoff=3000, masterDrive=0.12)
add(C, "FM Fretless Bass", "Smooth FM fretless tone with a tiny glide.",
    oscModel=FM, fmRatio=2.0, fmIndex=1.1, glideTimeMs=35, ampAttack=0.006, ampDecay=0.4, ampSustain=0.6, ampRelease=0.2, filterCutoff=2500)
add(C, "FM Slap Bass", "Percussive FM slap with a bright, short pop.",
    oscModel=FM, fmRatio=3.0, fmIndex=3.2, fmFeedback=0.15, ampDecay=0.22, ampSustain=0.15, ampRelease=0.1, **snap(2800, 0.35, 0.05, 0.9), masterDrive=0.2)
add(C, "FM Marimba Bass", "Hollow, mallet-like FM bass for quirky and jazzy lines.",
    oscModel=FM, fmRatio=4.0, fmIndex=1.4, ampDecay=0.25, ampSustain=0.0, ampRelease=0.18, filterCutoff=2500)

C = "Electric Bass"
add(C, "Finger Bass Warm", "A warm, round fingerstyle electric bass tone.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.5, ampDecay=0.4, ampSustain=0.35, ampRelease=0.18, **snap(450, 0.3, 0.18, 0.8), masterDrive=0.15)
add(C, "Finger Bass Bright", "Brighter fingered bass with more string snap.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.25, ampDecay=0.35, ampSustain=0.35, ampRelease=0.15, **snap(650, 0.4, 0.14, 0.9), masterDrive=0.18)
add(C, "Pick Bass Rock", "Punchy picked bass with a bit of grit for rock and pop-rock.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, ampDecay=0.3, ampSustain=0.5, ampRelease=0.1, **snap(700, 0.45, 0.08, 1.0), filterDrive=0.4, masterDrive=0.4)
add(C, "Pick Bass Punk", "Fast, driven, trebly pick attack for punk and garage rock.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.35, ampDecay=0.2, ampSustain=0.6, ampRelease=0.06, filterCutoff=1200, filterDrive=0.6, masterDrive=0.6)
add(C, "Slap Pop Bass", "Slapped-and-popped tone: a thumb thump with a sharp, bright pop.",
    oscModel=FM, fmRatio=2.0, fmIndex=3.0, fmFeedback=0.2, ampDecay=0.18, ampSustain=0.1, ampRelease=0.08, **snap(2500, 0.4, 0.04, 1.0), masterDrive=0.25)
add(C, "Slap Thumb Bass", "Deep thumb-slap tone with a body-heavy punch.",
    oscWaveA=SQR, oscWaveB=SAW, oscBGain=0.3, pulseWidth=0.4, ampDecay=0.2, ampSustain=0.1, ampRelease=0.09, **snap(400, 0.8, 0.1, 1.6), masterDrive=0.3)
add(C, "Fretless Smooth", "Singing, sliding fretless bass, legato glide between notes.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.3, ampAttack=0.008, ampDecay=0.5, ampSustain=0.7, ampRelease=0.2, glideTimeMs=60, legato=1,
    **snap(900, 0.2, 0.3, 1.0), masterDrive=0.15)
add(C, "Motown Round Bass", "Round flatwound-style tone with a soft click, the Motown sound.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.4, ampDecay=0.35, ampSustain=0.4, ampRelease=0.16, filterCutoff=550, masterDrive=0.18)
add(C, "Flatwound Dub Bass", "Dull, deep flatwound bass with the mids rolled off, made for dub.",
    oscWaveA=TRI, ampDecay=0.45, ampSustain=0.5, ampRelease=0.25, filterCutoff=330, masterDrive=0.12)
add(C, "Session Bass Clean", "A clean, even studio bass for pop and singer-songwriter mixes.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.5, ampDecay=0.4, ampSustain=0.5, ampRelease=0.18, filterCutoff=800, masterDrive=0.1)
add(C, "Chorus Fusion Bass", "Chorused fusion bass with a glassy, singing top end.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, ampDecay=0.4, ampSustain=0.55, ampRelease=0.2, **snap(1000, 0.25, 0.2, 0.9),
    chorusEnable=1, chorusRate=0.6, chorusDepth=0.35, chorusMix=0.35, masterDrive=0.12)

C = "Pop RnB"
add(C, "Pop Bounce Bass", "Short, bouncy pop bass with sine weight and a little saw edge.",
    oscWaveA=SINE, oscWaveB=SAW, oscBGain=0.2, ampDecay=0.25, ampSustain=0.3, ampRelease=0.12, filterCutoff=900, masterDrive=0.2)
add(C, "Slow Jam Sub", "Long, silky sub for slow jams and late-night R&B.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.01, ampDecay=0.6, ampSustain=0.8, ampRelease=0.3, glideTimeMs=30, filterCutoff=480, masterDrive=0.1)
add(C, "Neo Soul Round", "A warm, round, slightly behind-the-beat bass for neo-soul.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.4, ampAttack=0.006, ampDecay=0.4, ampSustain=0.5, ampRelease=0.2, glideTimeMs=22, filterCutoff=650)

C = "Boom Bap & Lo-Fi"
add(C, "Boom Bap Sub", "A short, punchy sine sub for classic boom-bap drums.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.3, ampSustain=0.35, ampRelease=0.15, filterCutoff=450, masterDrive=0.25)
add(C, "Dusty Sampler Bass", "A dull triangle with a pinch of noise, like a bass sampled off vinyl.",
    oscWaveA=TRI, oscWaveB=NOISE, oscBGain=0.06, ampDecay=0.35, ampSustain=0.4, ampRelease=0.18, filterCutoff=420, masterDrive=0.3)
add(C, "Lo-Fi Tape Bass", "Soft, wobbly tape-style bass with a gentle pitch drift.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.4, ampDecay=0.4, ampSustain=0.5, ampRelease=0.22, filterCutoff=500, lfoShape=LFO_SINE, lfoRate=0.7,
    lfoDepth=0.06, lfoDestination=L_PITCH, masterDrive=0.25)
add(C, "Jazzy Hop Bass", "Mellow upright-ish bass sound for jazzy hip-hop.",
    oscWaveA=TRI, ampDecay=0.4, ampSustain=0.3, ampRelease=0.2, **snap(500, 0.25, 0.2, 0.8), masterDrive=0.18)
add(C, "Mellow Hop Sub", "Smooth, rounded sub for mellow hip-hop beats.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.008, ampDecay=0.5, ampSustain=0.7, ampRelease=0.25, filterCutoff=420, masterDrive=0.15)
add(C, "Vinyl Crackle Bass", "Gritty, low-fi bass with a little noise floor in the tone.",
    oscWaveA=SQR, oscWaveB=NOISE, oscBGain=0.08, pulseWidth=0.45, ampDecay=0.3, ampSustain=0.4, ampRelease=0.14, filterCutoff=550, masterDrive=0.35)
add(C, "Sleepy Lo-Fi Bass", "Slow, blurry bass for sleepy chillhop and study beats.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.5, ampAttack=0.012, ampDecay=0.5, ampSustain=0.65, ampRelease=0.35, glideTimeMs=45, filterCutoff=380,
    chorusEnable=1, chorusRate=0.3, chorusDepth=0.3, chorusMix=0.2)
add(C, "Boom Bap Thump", "Heavy, thumping bass with a short snap and a lot of low-end energy.",
    oscWaveA=SINE, oscWaveB=SQR, oscBGain=0.12, oscOctave=-2, ampDecay=0.32, ampSustain=0.3, ampRelease=0.12, **snap(500, 0.3, 0.08, 0.9), masterDrive=0.4)

C = "G-Funk & Miami"
add(C, "G-Funk Bounce", "Smooth sliding mono bass with a laid-back West Coast bounce.",
    oscWaveA=SAW, oscWaveB=SINE, oscBGain=0.5, glideTimeMs=70, legato=1, ampDecay=0.4, ampSustain=0.7, ampRelease=0.2, filterCutoff=700, masterDrive=0.2)
add(C, "West Coast Slide", "A silky slide-and-sustain synth bass with a touch of chorus.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.3, glideTimeMs=90, legato=1, ampDecay=0.5, ampSustain=0.8, ampRelease=0.25, filterCutoff=800,
    chorusEnable=1, chorusRate=0.4, chorusDepth=0.25, chorusMix=0.2)
add(C, "Miami Bass Boom", "A long, booming 808-style sine with a pitched thump for Miami bass and car-audio systems.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=1.5, ampSustain=0.5, ampRelease=0.5, glideTimeMs=30, filterCutoff=350, masterDrive=0.5)
add(C, "Booty Bass Boom", "Mid-forward, driven booty-bass tone for bouncing party tracks.",
    oscWaveA=SQR, oscWaveB=SINE, oscBGain=0.6, oscBPitch=-12, ampDecay=0.5, ampSustain=0.5, ampRelease=0.2, filterCutoff=700, filterDrive=0.4, masterDrive=0.5)
add(C, "Low Rider Funk", "Warm, bouncy low-rider groove bass.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.5, ampDecay=0.35, ampSustain=0.45, ampRelease=0.16, glideTimeMs=25, **snap(500, 0.35, 0.15, 1.0), masterDrive=0.2)

C = "Melodic Bass"
add(C, "Melodic Drop Bass", "Big, emotional detuned-saw bass for melodic drops.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.15, unisonVoices=3, unisonDetune=14, unisonSpread=0.6, ampDecay=0.4, ampSustain=0.8,
    ampRelease=0.2, filterCutoff=900, filterResonance=1.2, masterDrive=0.25)
add(C, "Emotional Sub", "A soft sub with a light saw shimmer, for tender, cinematic drops.",
    oscWaveA=SINE, oscWaveB=SAW, oscBGain=0.18, oscOctave=-2, ampAttack=0.01, ampDecay=0.5, ampSustain=0.85, ampRelease=0.3, filterCutoff=550)
add(C, "Future Rave Bass", "A huge, bright reese-meets-supersaw sound for future rave.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.3, unisonVoices=5, unisonDetune=20, unisonSpread=0.8, ampDecay=0.3, ampSustain=0.85, ampRelease=0.18,
    filterCutoff=1400, filterResonance=1.5, filterDrive=0.4, masterDrive=0.4)
add(C, "Melodic Growl", "A moving, vowel-like growl bass with a slow wobble.",
    oscModel=WT, wtPosition=0.55, wtWarp=0.5, oscOctave=-1, ampSustain=0.9, filterCutoff=1100, filterResonance=2.0, lfoShape=LFO_SINE, lfoRate=1.5, lfoDepth=0.35,
    lfoDestination=L_FILT, masterDrive=0.35)
add(C, "Sunset Drop Sub", "Warm, rounded sub with a slow slide, for sunset drops.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.3, oscOctave=-2, glideTimeMs=80, ampAttack=0.01, ampDecay=0.6, ampSustain=0.8, ampRelease=0.35, filterCutoff=500)
add(C, "Cloud Bass Chords", "Poly bass with a wide, soft chorus for lush low chords.",
    oscWaveA=SAW, polyphonyMode=POLY, oscOctave=-1, unisonVoices=3, unisonDetune=10, unisonSpread=0.7, ampAttack=0.02, ampDecay=0.5, ampSustain=0.8,
    ampRelease=0.4, filterCutoff=800, chorusEnable=1, chorusRate=0.4, chorusDepth=0.35, chorusMix=0.35, masterDrive=0.15)

C = "Glitch Hop"
add(C, "Glitch Wonk Bass", "Wonky, off-kilter bass with a short filter snap and a touch of FM.",
    oscModel=FM, fmRatio=1.5, fmIndex=2.0, fmFeedback=0.25, ampDecay=0.2, ampSustain=0.3, ampRelease=0.1, **snap(1500, 0.5, 0.08, 1.4), masterDrive=0.35)
add(C, "Hybrid Hop Growl", "Aggressive mid-growl for hybrid-trap and glitch-hop drops.",
    oscModel=WT, wtPosition=0.7, wtWarp=0.6, oscOctave=-1, ampSustain=0.9, filterCutoff=1300, filterResonance=2.4, lfoShape=LFO_SAW, lfoRate=5.0, lfoDepth=0.4,
    lfoDestination=L_FILT, masterDrive=0.5)
add(C, "Stutter Bass", "Choppy square stutter bass; pair it with a gate for rhythmic stutter.",
    oscWaveA=SQR, ampDecay=0.12, ampSustain=0.5, ampRelease=0.04, lfoShape=LFO_SQR, lfoRate=8.0, lfoDepth=0.3, lfoDestination=L_FILT,
    filterCutoff=800, filterResonance=1.4, masterDrive=0.3)
add(C, "Wonky Square Bass", "Squelchy square bass with bounce and character.",
    oscWaveA=SQR, pulseWidth=0.3, ampDecay=0.2, ampSustain=0.3, ampRelease=0.08, **snap(500, 0.65, 0.1, 3.0), masterDrive=0.3)
add(C, "Bit Bounce Bass", "Crunchy, lo-bit style bass with a hard edge.",
    oscWaveA=SQR, oscWaveB=NOISE, oscBGain=0.05, pulseWidth=0.5, ampDecay=0.14, ampSustain=0.2, ampRelease=0.06, **snap(1200, 0.4, 0.07, 1.2), filterDrive=0.6, masterDrive=0.55)

C = "Tropical & Chill"
add(C, "Tropical Sub Pluck", "Soft, plucky sub for tropical house and sunny chill-out.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.3, ampDecay=0.28, ampSustain=0.2, ampRelease=0.16, filterCutoff=700)
add(C, "Sunset Chill Bass", "A relaxed, round bass that never gets in the way.",
    oscWaveA=TRI, ampAttack=0.01, ampDecay=0.4, ampSustain=0.6, ampRelease=0.3, filterCutoff=550, glideTimeMs=30)
add(C, "Beach Pulse Bass", "Gentle pulsing bass with a hint of chorus for beach lounge.",
    oscWaveA=SQR, pulseWidth=0.4, ampDecay=0.22, ampSustain=0.3, ampRelease=0.14, filterCutoff=700, chorusEnable=1, chorusRate=0.5, chorusDepth=0.25, chorusMix=0.25)
add(C, "Palm Round Bass", "Warm, rounded low end with a long, relaxed release.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.35, ampAttack=0.012, ampDecay=0.4, ampSustain=0.65, ampRelease=0.35, filterCutoff=480)

# =========================================================================== EXTENSIONS OF EXISTING CATEGORIES
add("Sub Bass", "Sub 808 Clean", "Clean sine 808 with a long, smooth tail.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=1.2, ampSustain=0.7, ampRelease=0.35, filterCutoff=400, masterDrive=0.12)
add("Sub Bass", "Sub Square Deep", "A deep, hollow square sub with the top rolled off.",
    oscWaveA=SQR, oscOctave=-2, ampDecay=0.4, ampSustain=0.9, ampRelease=0.15, filterCutoff=260, masterDrive=0.1)
add("Sub Bass", "Sub Sine Long", "A long-sustaining pure sine for held notes and drones.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.01, ampDecay=0.4, ampSustain=1.0, ampRelease=0.4, filterCutoff=300, masterDrive=0.05)
add("Sub Bass", "Sub Triangle Punch", "Triangle sub with a fast attack and a gentle punch.",
    oscWaveA=TRI, oscOctave=-1, ampDecay=0.2, ampSustain=0.8, ampRelease=0.1, **snap(500, 0.25, 0.08, 0.7), masterDrive=0.12)

add("Gabber", "Gabber Long Kick Bass", "Long, distorted pitched kick-bass for hard and happy gabber.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.8, ampSustain=0.4, ampRelease=0.2, glideTimeMs=30, filterCutoff=700, filterDrive=0.6, masterDrive=0.85)
add("Gabber", "Gabber Rave Stab Bass", "Hard saw stab with a bit of detune for rave-style gabber.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.7, oscBPitch=0.2, ampDecay=0.25, ampSustain=0.4, ampRelease=0.1, filterCutoff=1500, filterDrive=0.6, masterDrive=0.8)

add("Minimal", "Minimal Click Bass", "A tiny click and a very short sub, designed to leave space.",
    oscWaveA=SINE, oscOctave=-1, ampDecay=0.12, ampSustain=0.0, ampRelease=0.06, **snap(900, 0.25, 0.04, 0.7), masterDrive=0.1)
add("Minimal", "Minimal Dry Sub", "Dry, short and deep, no tail at all.",
    oscWaveA=SINE, oscOctave=-2, ampDecay=0.18, ampSustain=0.0, ampRelease=0.05, filterCutoff=450)

add("Jazz", "Jazz Walking Warm", "Warm, round walking bass that leaves a little air between the notes.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.4, ampDecay=0.45, ampSustain=0.3, ampRelease=0.22, **snap(550, 0.3, 0.2, 0.8), masterDrive=0.12)
add("Jazz", "Jazz Fusion Round", "Smooth fusion bass with a gentle chorus.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, ampDecay=0.4, ampSustain=0.5, ampRelease=0.2, filterCutoff=1000, chorusEnable=1, chorusRate=0.5, chorusDepth=0.3, chorusMix=0.3)

add("Hyperpop", "Hyper Square Bass", "Overdriven square bass, crunchy and in-your-face.",
    oscWaveA=SQR, ampDecay=0.2, ampSustain=0.6, ampRelease=0.08, filterCutoff=1500, filterDrive=0.7, masterDrive=0.8)
add("Hyperpop", "Glitter Bass", "Bright, sparkly FM bass with a short pitch-y pluck.",
    oscModel=FM, fmRatio=3.0, fmIndex=2.5, fmFeedback=0.2, ampDecay=0.22, ampSustain=0.2, ampRelease=0.1, filterCutoff=5000, masterDrive=0.5)

add("Goa", "Goa Acid Roll", "Goa-style rolling acid bass with a resonant sweep.",
    oscWaveA=SAW, ampDecay=0.12, ampSustain=0.0, ampRelease=0.04, **snap(380, 0.75, 0.1, 5.0), filterDrive=0.5, masterDrive=0.4)
add("Goa", "Goa Classic Pluck", "A short bubbling pluck bass for classic goa trance.",
    oscWaveA=SQR, pulseWidth=0.4, ampDecay=0.13, ampSustain=0.0, ampRelease=0.05, **snap(450, 0.65, 0.09, 2.5), masterDrive=0.3)

add("Reggae Dub", "Roots Round Bass", "Round, deep roots-reggae bass with a rolled-off top.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.5, ampDecay=0.5, ampSustain=0.5, ampRelease=0.25, filterCutoff=380, masterDrive=0.15)
add("Reggae Dub", "Dub Siren Sub", "A pulsing sub with a slow, siren-like pitch sweep.",
    oscWaveA=SINE, oscOctave=-2, ampSustain=0.9, lfoShape=LFO_SINE, lfoRate=0.5, lfoDepth=0.12, lfoDestination=L_PITCH, filterCutoff=450,
    delayEnable=1, delayTimeMs=375, delayFeedback=0.4, delayMix=0.2, masterDrive=0.2)

add("Cinematic", "Trailer Braam Bass", "A huge, brassy braam for trailers: poly, wide and heavy.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.12, polyphonyMode=POLY, oscOctave=-2, unisonVoices=4, unisonDetune=15, unisonSpread=0.7,
    ampAttack=0.05, ampDecay=0.8, ampSustain=0.8, ampRelease=0.8, filterCutoff=800, filterEnvAmount=0.35, modAttack=0.08, modDecay=0.6, modSustain=0.3,
    reverbEnable=1, reverbRoom=0.7, reverbWet=0.2, masterDrive=0.35)
add("Cinematic", "Dread Drone Sub", "A dark, sustained sub drone with a slow filter breath.",
    oscWaveA=SAW, oscWaveB=SINE, oscBGain=0.6, oscOctave=-2, ampAttack=0.3, ampDecay=1.0, ampSustain=1.0, ampRelease=1.2, filterCutoff=300,
    lfoShape=LFO_SINE, lfoRate=0.08, lfoDepth=0.35, lfoDestination=L_FILT, masterDrive=0.2)
add("Cinematic", "Impact Sub Hit", "A deep pitched impact: sine sub that falls with a heavy tail.",
    oscWaveA=SINE, oscOctave=-2, ampAttack=0.002, ampDecay=1.4, ampSustain=0.0, ampRelease=0.8, filterCutoff=350, masterDrive=0.3,
    reverbEnable=1, reverbRoom=0.6, reverbWet=0.15)

add("Ambient", "Drift Sub Pad Bass", "A slow, drifting sub with a soft attack, for ambient pads and drones.",
    oscWaveA=TRI, oscWaveB=SINE, oscBGain=0.5, polyphonyMode=POLY, ampAttack=0.4, ampDecay=1.0, ampSustain=0.9, ampRelease=1.5, filterCutoff=500,
    chorusEnable=1, chorusRate=0.2, chorusDepth=0.4, chorusMix=0.4, reverbEnable=1, reverbRoom=0.8, reverbWet=0.3, masterDrive=0.05)
add("Ambient", "Dark Pad Bass", "A low, dark pad-bass for slow drones and evolving ambient beds.",
    oscWaveA=SAW, polyphonyMode=POLY, ampAttack=0.5, ampDecay=1.0, ampSustain=0.9, ampRelease=1.8, filterCutoff=350, filterResonance=1.2,
    lfoShape=LFO_SINE, lfoRate=0.1, lfoDepth=0.3, lfoDestination=L_FILT, reverbEnable=1, reverbRoom=0.85, reverbWet=0.3, masterDrive=0.1)

# =========================================================================== write

def cpp_str(s): return s.replace("\\", "\\\\").replace('"', '\\"')

# names must be unique across old + new
old = open(os.path.join(SRC, "Presets.cpp"), encoding="utf-8").read()
old_names = set(re.findall(r'^\s*\{ "([^"]*)", "[^"]*",', old, re.M))
seen = set()
for n, c, d, p in out:
    if n in old_names or n in seen: sys.exit("duplicate preset name: " + n)
    seen.add(n)

lines = []
for n, c, d, p in out:
    kv = ", ".join('{"%s", %.4ff}' % (k, v) for k, v in p.items())
    lines.append('        { "%s", "%s", "%s", {%s} },' % (cpp_str(n), cpp_str(c), cpp_str(d), kv))

with open(os.path.join(SRC, "PresetsExtra.h"), "w", encoding="utf-8") as f:
    f.write("#pragma once\n#include \"Presets.h\"\n\n"
            "// AUTO-GENERATED by tools/gen_presets_v26.py - do not edit by hand.\n"
            "// %d presets added in Bass Professor 2.6. They come AFTER the 312 earlier presets, so old indexes never move.\n\n"
            "namespace BPPresets {\n\ninline std::vector<Preset> extraPresets()\n{\n    return {\n" % len(out))
    f.write("\n".join(lines))
    f.write("\n    };\n}\n\n} // namespace BPPresets\n")
print("wrote %d presets, %d categories" % (len(out), len({c for _, c, _, _ in out})))
