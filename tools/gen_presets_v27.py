#!/usr/bin/env python3
"""Bass Professor 2.7 - "Pro Engine" preset bank.

Writes Source/PresetsPro.h: presets that use the 2.7 engine (sub oscillator, noise click, wavefolder, pitch drop,
24 dB slope, second filter, LFO 2 with tempo sync, pump, compressor, mono-below ...). They are APPENDED after the 459
presets of 2.6, so no earlier preset index moves.

tools/pro_gain.json (optional) holds a per-preset output trim in dB measured by `BassProfessorCheck --measure`;
tools/level_match.py writes it. Run:  python3 -I tools/gen_presets_v27.py
"""
import re, sys, os, json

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
    # 2.7
    "subLevel": (0, 1), "subWave": (0, 2), "subOctave": (0, 1), "noiseLevel": (0, 1), "noiseColour": (0, 1), "noiseDecay": (0.005, 1),
    "foldAmount": (0, 1), "foldEnv": (-1, 1), "pitchDrop": (0, 24), "pitchDropTime": (5, 500), "drift": (0, 1), "fatten": (0, 1),
    "filterSlope": (0, 1), "filter2Mode": (0, 2), "filter2Type": (0, 3), "filter2Cutoff": (20, 20000), "filter2Res": (0.1, 10), "filter2Follow": (0, 1),
    "velSens": (0, 1), "velToFilter": (0, 1), "modWheelFilter": (0, 1), "modWheelLfo": (0, 1), "ampCurve": (0.4, 2.5),
    "lfoSync": (0, 12), "lfoFade": (0, 3), "lfo2Shape": (0, 4), "lfo2Rate": (0.01, 20), "lfo2Depth": (0, 1), "lfo2Dest": (0, 7), "lfo2Sync": (0, 12),
    "eqLowGain": (-12, 12), "eqLowFreq": (40, 300), "eqMidGain": (-12, 12), "eqMidFreq": (200, 6000), "eqHighGain": (-12, 12), "eqHighFreq": (3000, 16000),
    "warmth": (0, 1), "bassEnhance": (0, 1), "compThreshold": (-40, 0), "compRatio": (1, 20), "compAttack": (0.1, 100), "compRelease": (20, 1000),
    "compMakeup": (0, 18), "compMix": (0, 1), "pumpAmount": (0, 1), "pumpRate": (0, 4), "pumpShape": (0, 1), "monoBelow": (0, 300), "stereoWidth": (0, 2),
    "mod1Source": (0, 8), "mod1Dest": (0, 11), "mod1Amount": (-1, 1), "mod2Source": (0, 8), "mod2Dest": (0, 11), "mod2Amount": (-1, 1),
    "mod3Source": (0, 8), "mod3Dest": (0, 11), "mod3Amount": (-1, 1),
    "distType": (0, 5), "distDrive": (0, 1), "distTone": (0, 1), "distMix": (0, 1), "delaySync": (0, 12),
}

SAW, SQR, TRI, SINE, NOISE = 0, 1, 2, 3, 4
ANALOG, WT, FM = 0, 1, 2
LP, HP, BP, NOTCH = 0, 1, 2, 3
POLY, MONO = 0, 1
LFO_SINE, LFO_TRI, LFO_SQR, LFO_SAW, LFO_SH = 0, 1, 2, 3, 4
L_PITCH, L_FILT, L_PW = 1, 2, 3
SUB_SINE, SUB_TRI, SUB_SQR = 0, 1, 2
S_FREE, S_2BAR, S_1BAR, S_HALF, S_4, S_8, S_16, S_32, S_4D, S_8D, S_4T, S_8T, S_16T = range(13)
# mod matrix sources / destinations
M_OFF, M_LFO1, M_LFO2, M_FENV, M_AENV, M_VEL, M_WHEEL, M_KEY, M_RAND = range(9)
X_OFF, X_CUT, X_RES, X_PITCH, X_PW, X_FOLD, X_DRIVE, X_SUB, X_NOISE, X_LEVEL, X_PAN, X_F2 = range(12)
DT_OFF, DT_TUBE, DT_FOLD, DT_CRUSH, DT_RECT, DT_FUZZ = range(6)
D_OFF, D_PITCH, D_CUT, D_PW, D_TREM, D_FOLD, D_F2, D_PAN = range(8)
P_4, P_8, P_16, P_HALF, P_BAR = range(5)
SER, PAR = 1, 2

BASE = dict(oscModel=ANALOG, oscWaveA=SAW, oscBGain=0.0, oscOctave=-1, polyphonyMode=MONO, glideTimeMs=0,
            ampAttack=0.003, ampDecay=0.3, ampSustain=0.85, ampRelease=0.15,
            filterType=LP, filterCutoff=900, filterResonance=0.9, filterDrive=0.2, masterDrive=0.12)

# the finishing touches most Pro presets share: glue compression and the lows held in the centre
GLUE = dict(compThreshold=-16, compRatio=3.0, compAttack=3, compRelease=130, compMakeup=2.5, compMix=0.9, monoBelow=110)
def glue(**kw):
    d = dict(GLUE); d.update(kw); return d

out = []   # (name, category, description, params)
GAIN = {}
try: GAIN = json.load(open(os.path.join(HERE, "pro_gain.json")))
except Exception: pass

def add(cat, name, desc, **kw):
    p = dict(BASE); p.update(kw)
    if name in GAIN: p["masterGain"] = p.get("masterGain", 0.0) + GAIN[name]
    for k, v in p.items():
        if k not in RANGES: sys.exit("unknown parameter " + k)
        lo, hi = RANGES[k]; p[k] = float(max(lo, min(hi, v)))
    out.append((name, cat, desc, p))

def snap(cut, amt, dec=0.15, res=1.0):
    return dict(filterCutoff=cut, filterEnvAmount=amt, modAttack=0.001, modDecay=dec, modSustain=0.0, filterResonance=res)

# =========================================================================== PRO 808
C = "Pro 808"
add(C, "Kick-Drop 808", "A sine 808 that starts high and drops onto the note like a kick, with a sub underneath and a tiny click.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.75, pitchDrop=7, pitchDropTime=38, ampDecay=1.1, ampSustain=0.5, ampRelease=0.35,
    noiseLevel=0.12, noiseColour=0.6, noiseDecay=0.02, filterCutoff=800, warmth=0.25, **glue(monoBelow=200))
add(C, "Trap Sub 808", "The long trap 808: slow decay, a little glide between notes, warm harmonics so it carries on small speakers.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.8, pitchDrop=3, pitchDropTime=60, ampDecay=2.0, ampSustain=0.6, ampRelease=0.45, glideTimeMs=70,
    filterCutoff=650, warmth=0.35, bassEnhance=0.35, **glue(monoBelow=200))
add(C, "Drill Glide Pro", "Drill slides done properly: long glide, dark top, enhanced harmonics so the slide stays audible on phones.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.15, oscOctave=0, subLevel=0.8, ampDecay=1.6, ampSustain=0.6, ampRelease=0.5, glideTimeMs=170,
    pitchDrop=2, pitchDropTime=50, filterCutoff=520, warmth=0.3, bassEnhance=0.5, masterDrive=0.3, **glue(monoBelow=200))
add(C, "Phonk Fold 808", "A gritty phonk 808: the wavefolder bites on the attack and the pitch zaps down fast.",
    oscWaveA=TRI, oscOctave=0, subLevel=0.7, foldAmount=0.18, foldEnv=0.45, pitchDrop=12, pitchDropTime=22, ampDecay=0.9, ampSustain=0.45, ampRelease=0.3,
    modDecay=0.18, filterCutoff=900, warmth=0.45, masterDrive=0.3, **glue(monoBelow=160))
add(C, "Afro 808 Round", "A rounder, softer 808 for afrobeats and amapiano: slow attack on the drop, a woody click.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.65, pitchDrop=5, pitchDropTime=70, ampAttack=0.004, ampDecay=0.8, ampSustain=0.4, ampRelease=0.3, glideTimeMs=45,
    noiseLevel=0.1, noiseColour=0.35, noiseDecay=0.03, filterCutoff=700, warmth=0.3, **glue(monoBelow=180))
add(C, "Latin 808 Warm", "Warm Latin-trap 808 with gentle saturation and a medium tail.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.15, oscOctave=0, subLevel=0.7, pitchDrop=4, pitchDropTime=55, ampDecay=1.3, ampSustain=0.55, ampRelease=0.4, glideTimeMs=50,
    filterCutoff=620, warmth=0.5, bassEnhance=0.3, **glue(monoBelow=180))
add(C, "Short 808 Punch", "A tight, short 808 that hits hard and gets out of the way of the kick.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.7, pitchDrop=9, pitchDropTime=30, ampDecay=0.32, ampSustain=0.0, ampRelease=0.18,
    noiseLevel=0.15, noiseColour=0.55, noiseDecay=0.015, filterCutoff=900, warmth=0.2, **glue(monoBelow=200, compRatio=4))
add(C, "Long Boom 808", "A long cinematic boom: the tail rings for seconds, dark and heavy.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.85, pitchDrop=6, pitchDropTime=90, ampDecay=3.5, ampSustain=0.7, ampRelease=1.2,
    filterCutoff=450, warmth=0.3, bassEnhance=0.3, reverbEnable=1, reverbRoom=0.45, reverbWet=0.08, **glue(monoBelow=200))
add(C, "Dirty South 808", "A dirty, slightly drifting southern 808 with crunch from the folder and a loose, analogue feel.",
    oscWaveA=SINE, oscWaveB=SQR, oscBGain=0.12, oscOctave=0, subLevel=0.6, foldAmount=0.22, drift=0.45, pitchDrop=5, pitchDropTime=45,
    ampDecay=1.2, ampSustain=0.5, ampRelease=0.35, filterCutoff=800, filterDrive=0.4, warmth=0.5, masterDrive=0.4, **glue(monoBelow=160))
add(C, "Hybrid Kick-Bass", "Half kick, half bass: the pitch fall is big and fast, the body holds a clean sub tone.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.8, pitchDrop=18, pitchDropTime=26, ampDecay=0.5, ampSustain=0.3, ampRelease=0.2,
    noiseLevel=0.2, noiseColour=0.7, noiseDecay=0.012, filterCutoff=1000, warmth=0.2, **glue(monoBelow=220, compRatio=4))

# =========================================================================== PRO SUB
C = "Pro Sub"
add(C, "Mono Sine Foundation", "The cleanest sub there is: a sine with an octave-down sine underneath and enhancer harmonics for small speakers.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.8, ampAttack=0.006, ampDecay=0.3, ampSustain=0.95, ampRelease=0.12, filterCutoff=400,
    bassEnhance=0.55, warmth=0.15, masterDrive=0.05, **glue(monoBelow=250, compRatio=2.2))
add(C, "Warm Triangle Sub", "A triangle sub with a touch of warmth: rounder and more present than a pure sine.",
    oscWaveA=TRI, oscOctave=0, subLevel=0.55, ampAttack=0.006, ampDecay=0.3, ampSustain=0.95, ampRelease=0.14, filterCutoff=500,
    warmth=0.35, bassEnhance=0.3, masterDrive=0.08, **glue(monoBelow=220, compRatio=2.2))
add(C, "Soft Square Sub", "A soft-square sub that fills out the low mids without getting buzzy.",
    oscWaveA=SINE, oscOctave=0, subWave=SUB_SQR, subLevel=0.5, ampDecay=0.3, ampSustain=0.95, ampRelease=0.14, filterCutoff=450,
    warmth=0.3, bassEnhance=0.4, **glue(monoBelow=220, compRatio=2.2))
add(C, "Club Sub Mono-Safe", "A club subwoofer sub: everything under 250 Hz locked to the centre, a clear low-mid layer on top.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.25, oscBPitch=12, oscOctave=0, subLevel=0.7, ampDecay=0.3, ampSustain=0.95, ampRelease=0.13,
    filterCutoff=550, bassEnhance=0.45, chorusEnable=1, chorusRate=0.4, chorusDepth=0.35, chorusMix=0.2, stereoWidth=1.25, **glue(monoBelow=250, compRatio=2.4))
add(C, "Phone Speaker Sub", "Built to be heard on a phone: a lot of bass harmonics on top of a solid fundamental.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.1, oscOctave=0, subLevel=0.5, ampDecay=0.3, ampSustain=0.95, ampRelease=0.12, filterCutoff=700,
    bassEnhance=0.9, warmth=0.45, masterDrive=0.25, **glue(monoBelow=200))
add(C, "Slow Swell Sub", "A sub that swells in slowly: for intros, breakdowns and risers underneath.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.8, ampAttack=0.35, ampDecay=0.8, ampSustain=1.0, ampRelease=0.6, filterCutoff=350,
    warmth=0.2, bassEnhance=0.35, **glue(monoBelow=250, compRatio=2.2))
add(C, "Octave Sub Stack", "Two octaves of sub in one preset: sine, square sub, and a triangle that gives the notes definition.",
    oscWaveA=TRI, oscOctave=0, subLevel=0.65, subWave=SUB_SQR, subOctave=1, ampDecay=0.3, ampSustain=0.95, ampRelease=0.16, filterCutoff=500,
    warmth=0.3, bassEnhance=0.3, **glue(monoBelow=250, compRatio=2.4))
add(C, "Dub Sub Echo", "A deep dub sub with a tempo-feeling echo and a gently drifting pitch.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.7, drift=0.25, ampAttack=0.01, ampDecay=0.5, ampSustain=0.8, ampRelease=0.3, filterCutoff=450,
    delayEnable=1, delayTimeMs=375, delayFeedback=0.42, delayMix=0.18, warmth=0.3, bassEnhance=0.3, **glue(monoBelow=250, compRatio=2.2))

# =========================================================================== PRO PUMP
C = "Pro Pump"
add(C, "Pump Saw Bass", "The classic sidechain-pumped saw bass: sustained notes ducked on every beat in time with the song.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.5, oscBPitch=0.1, oscOctave=-1, filterSlope=1, filterCutoff=700, filterResonance=1.3, ampSustain=1.0,
    pumpAmount=0.7, pumpRate=P_4, pumpShape=0.55, subLevel=0.35, warmth=0.25, **glue())
add(C, "Offbeat Pump Bass", "The house offbeat: quick 1/8 pump so the bass jumps in between the kicks.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, filterSlope=1, filterCutoff=800, filterResonance=1.1, ampSustain=1.0,
    pumpAmount=0.75, pumpRate=P_8, pumpShape=0.4, subLevel=0.3, warmth=0.2, **glue())
add(C, "Trance Gate Pump", "Rolling trance bass chopped on 1/16 notes by the pump, hard and rhythmic.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=900, filterResonance=1.5, ampSustain=1.0, pumpAmount=0.8, pumpRate=P_16, pumpShape=0.3,
    subLevel=0.3, warmth=0.2, **glue())
add(C, "Future Pump Chord Bass", "A wide, poly future-bass bass with the pump breathing on every beat.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.12, polyphonyMode=POLY, oscOctave=-1, unisonVoices=5, unisonDetune=16, unisonSpread=0.8,
    filterSlope=1, filterCutoff=1400, ampSustain=1.0, ampRelease=0.2, pumpAmount=0.65, pumpRate=P_4, pumpShape=0.65, warmth=0.25,
    chorusEnable=1, chorusMix=0.2, stereoWidth=1.3, **glue(compRatio=2.5))
add(C, "Tech House Pump Sub", "A rolling tech-house bassline: mono, tight, with the quick pump that makes the kick hit harder.",
    oscWaveA=SQR, oscWaveB=SAW, oscBGain=0.3, oscOctave=-1, filterSlope=1, filterCutoff=650, filterResonance=1.4, ampSustain=0.9, ampDecay=0.25,
    pumpAmount=0.6, pumpRate=P_8, pumpShape=0.35, subLevel=0.4, **glue())
add(C, "Half-Time Pump Pad Bass", "A slow bass pad that swells back in once per half-note, like a heavy sidechain on a deep pad.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.5, polyphonyMode=POLY, oscOctave=-1, unisonVoices=3, unisonDetune=12, filterCutoff=600, ampAttack=0.05,
    ampSustain=1.0, ampRelease=0.35, pumpAmount=0.8, pumpRate=P_HALF, pumpShape=0.8, subLevel=0.3, warmth=0.3, reverbEnable=1, reverbWet=0.12, **glue())
add(C, "Bar Pump Drone", "A drone that breathes once per bar: dark, heavy, for tension builds and breakdowns.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, filterCutoff=450, filterResonance=1.2, ampAttack=0.08, ampSustain=1.0,
    pumpAmount=0.85, pumpRate=P_BAR, pumpShape=0.9, subLevel=0.5, warmth=0.3, **glue())
add(C, "Deep Pump Sub", "A deep-house sub with a soft, round pump that never pops.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.3, oscOctave=0, subLevel=0.6, ampSustain=1.0, filterCutoff=500, pumpAmount=0.55, pumpRate=P_4, pumpShape=0.7,
    warmth=0.2, bassEnhance=0.3, **glue(monoBelow=220))

# =========================================================================== PRO GROWL
C = "Pro Growl"
add(C, "Fold Growl Mono", "A growling mono bass: the wavefolder opens with every note and a 24 dB filter shapes the growl.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.35, oscOctave=-1, foldAmount=0.25, foldEnv=0.5, filterSlope=1, filterCutoff=900, filterResonance=2.0,
    filterEnvAmount=0.35, modDecay=0.3, modSustain=0.2, subLevel=0.4, warmth=0.3, masterDrive=0.3, **glue(compRatio=3.5))
add(C, "Fold Wobble 1/8", "A wobble locked to the song's 1/8 notes, with the folder adding teeth at the top of each wob.",
    oscWaveA=SAW, oscOctave=-1, foldAmount=0.3, filterSlope=1, filterCutoff=500, filterResonance=2.4, lfoShape=LFO_SINE, lfoSync=S_8, lfoDepth=0.7,
    lfoDestination=L_FILT, ampSustain=1.0, subLevel=0.35, warmth=0.25, **glue(compRatio=3.5))
add(C, "Neuro Fold FM", "An FM neuro bass pushed through the folder and a second filter: metallic, hungry, and tight in the lows.",
    oscModel=FM, fmRatio=2.0, fmIndex=3.2, fmFeedback=0.25, oscOctave=-1, foldAmount=0.35, filter2Mode=SER, filter2Type=BP, filter2Cutoff=1300, filter2Res=2.5,
    filter2Follow=0.4, filterSlope=1, filterCutoff=2500, filterResonance=1.2, lfo2Shape=LFO_TRI, lfo2Sync=S_8T, lfo2Depth=0.55, lfo2Dest=D_F2, ampSustain=1.0,
    subLevel=0.4, **glue(compRatio=4))
add(C, "Vowel Growl", "A talking growl: a band-pass second filter sweeps through vowel positions in time with the music.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.5, oscBPitch=0.08, oscOctave=-1, filterSlope=1, filterCutoff=2200, filterResonance=0.9,
    filter2Mode=SER, filter2Type=BP, filter2Cutoff=900, filter2Res=3.5, lfo2Shape=LFO_SINE, lfo2Sync=S_4, lfo2Depth=0.7, lfo2Dest=D_F2, ampSustain=1.0,
    subLevel=0.35, foldAmount=0.12, **glue(compRatio=3.5))
add(C, "Talking Dub Bass", "Dub-style wah: the second filter opens and closes on triplet 1/8s over a deep sub.",
    oscWaveA=SQR, oscOctave=-1, filterSlope=1, filterCutoff=1800, filter2Mode=SER, filter2Type=BP, filter2Cutoff=700, filter2Res=3.0,
    lfo2Shape=LFO_TRI, lfo2Sync=S_8T, lfo2Depth=0.6, lfo2Dest=D_F2, ampSustain=1.0, subLevel=0.45, **glue())
add(C, "Riddim Fold Bite", "A riddim bass with a bite: hard saw, fold on the attack and a short filter punch each note.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.5, oscOctave=-1, foldAmount=0.15, foldEnv=0.6, filterSlope=1, filterCutoff=600, filterResonance=2.2,
    filterEnvAmount=0.5, modDecay=0.15, modSustain=0.25, subLevel=0.4, warmth=0.3, masterDrive=0.35, **glue(compRatio=4))
add(C, "Screech Fold Lead-Bass", "A screeching mid-heavy bass for brostep drops: high resonance, hot fold, tight lows.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.6, oscBPitch=0.1, oscOctave=-1, foldAmount=0.4, filterSlope=1, filterCutoff=1800, filterResonance=3.5,
    filterEnvAmount=0.3, modDecay=0.4, modSustain=0.3, subLevel=0.3, masterDrive=0.4, **glue(compRatio=4.5, monoBelow=140))
add(C, "Metal Fold Stab", "A short metallic stab bass for industrial and hard techno: noise click, fold, fast decay.",
    oscWaveA=SQR, oscWaveB=SAW, oscBGain=0.4, oscOctave=-1, foldAmount=0.35, foldEnv=0.4, noiseLevel=0.15, noiseColour=0.7, noiseDecay=0.04,
    ampDecay=0.16, ampSustain=0.0, ampRelease=0.08, filterSlope=1, **snap(900, 0.5, 0.1, 1.8), subLevel=0.25, **glue(compRatio=4))
add(C, "Fold Sub Growl", "Deep sub growl: a sine sub holds the bottom while the folded saw growls above it.",
    oscWaveA=SAW, oscOctave=-1, foldAmount=0.2, foldEnv=0.35, filterSlope=1, filterCutoff=700, filterResonance=1.6, filterEnvAmount=0.3, modDecay=0.25,
    modSustain=0.3, subLevel=0.65, warmth=0.3, **glue(compRatio=3.5, monoBelow=180))
add(C, "Bite Pluck Fold", "A plucked bass with a folded bite on the attack that smooths to a round tail.",
    oscWaveA=SAW, oscOctave=-1, foldAmount=0.1, foldEnv=0.7, ampDecay=0.35, ampSustain=0.2, ampRelease=0.14, **snap(900, 0.5, 0.18, 1.6),
    filterSlope=1, subLevel=0.35, warmth=0.25, **glue())

# =========================================================================== PRO PLUCK
C = "Pro Pluck"
add(C, "Click Pluck 24", "A tight pluck with a noise click on the front and a steep 24 dB filter snapping shut.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, oscOctave=-1, noiseLevel=0.2, noiseColour=0.65, noiseDecay=0.02, filterSlope=1, ampDecay=0.28, ampSustain=0.0,
    ampRelease=0.1, **snap(1100, 0.6, 0.13, 1.8), subLevel=0.3, **glue())
add(C, "Rubber Drop Pluck", "A rubbery plucked bass: the pitch drops a few semitones as the note lands.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.25, oscOctave=-1, pitchDrop=4, pitchDropTime=35, ampDecay=0.3, ampSustain=0.0, ampRelease=0.1,
    filterSlope=1, **snap(900, 0.45, 0.14, 1.4), subLevel=0.3, **glue())
add(C, "Marimba Sub Pluck", "A wooden marimba-like pluck on top of a clean sub, good for minimal and organic grooves.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.2, oscBPitch=12, oscOctave=-1, noiseLevel=0.12, noiseColour=0.4, noiseDecay=0.025, pitchDrop=2, pitchDropTime=40,
    ampDecay=0.32, ampSustain=0.0, ampRelease=0.14, subLevel=0.5, warmth=0.2, **glue(compRatio=2.5))
add(C, "Velocity Funk Pluck", "A funk pluck that answers how hard you play: harder notes are brighter and louder.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, velToFilter=0.7, velSens=1.0, ampDecay=0.22, ampSustain=0.1, ampRelease=0.1, filterSlope=1,
    **snap(700, 0.5, 0.12, 1.5), subLevel=0.25, warmth=0.2, **glue(compRatio=2.2))
add(C, "Slap Click Bass", "A slap-style bass: bright noise transient, quick pitch drop and a punchy body.",
    oscWaveA=SAW, oscWaveB=TRI, oscBGain=0.4, oscOctave=-1, noiseLevel=0.3, noiseColour=0.85, noiseDecay=0.012, pitchDrop=3, pitchDropTime=18,
    ampDecay=0.26, ampSustain=0.25, ampRelease=0.1, filterSlope=1, **snap(1200, 0.5, 0.1, 1.2), subLevel=0.25, **glue())
add(C, "Acid Pluck 24", "A squelchy acid pluck with a steep filter: resonant, snappy and mono.",
    oscWaveA=SAW, oscOctave=-1, ampDecay=0.2, ampSustain=0.0, ampRelease=0.08, filterSlope=1, **snap(600, 0.75, 0.16, 5.0), filterDrive=0.4, subLevel=0.2,
    **glue(compRatio=3.5))
add(C, "Tight Disco Pluck", "A disco bassline pluck: short, round, with a little noise for finger attack.",
    oscWaveA=TRI, oscWaveB=SAW, oscBGain=0.2, oscOctave=-1, noiseLevel=0.1, noiseColour=0.5, noiseDecay=0.02, ampDecay=0.22, ampSustain=0.2, ampRelease=0.1,
    **snap(1000, 0.35, 0.12, 0.9), subLevel=0.3, warmth=0.25, **glue(compRatio=2.5))
add(C, "Bouncy Wood Bass", "A hollow wooden bounce for UK garage and 2-step: a round click and a short sustain.",
    oscWaveA=SQR, pulseWidth=0.35, oscOctave=-1, noiseLevel=0.12, noiseColour=0.45, noiseDecay=0.02, ampDecay=0.26, ampSustain=0.2, ampRelease=0.1,
    filterSlope=1, **snap(850, 0.4, 0.14, 1.2), subLevel=0.35, **glue())

# =========================================================================== PRO REESE
C = "Pro Reese"
add(C, "Drift Reese Wide", "A big wide reese with analogue drift: lows in the middle, the detuned layers spread above.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.12, polyphonyMode=POLY, oscOctave=-1, unisonVoices=3, unisonDetune=14, unisonSpread=0.8, drift=0.5,
    filterSlope=1, filterCutoff=900, filterResonance=1.1, ampSustain=1.0, ampRelease=0.2, subLevel=0.35, chorusEnable=1, chorusMix=0.25, stereoWidth=1.35,
    **glue(compRatio=2.8))
add(C, "Neuro Reese 24", "A neuro reese with a steep filter sweep and a second filter that moves in the opposite direction.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=1.0, oscBPitch=0.15, oscOctave=-1, filterSlope=1, filterCutoff=700, filterResonance=2.0, filterEnvAmount=0.25,
    filter2Mode=PAR, filter2Type=BP, filter2Cutoff=1400, filter2Res=2.0, filter2Follow=0.5, lfo2Shape=LFO_SINE, lfo2Sync=S_4, lfo2Depth=0.5, lfo2Dest=D_CUT,
    ampSustain=1.0, subLevel=0.4, **glue(compRatio=3.5))
add(C, "Dark Reese Mono-Safe", "A dark, heavy reese that stays fully mono-compatible below 200 Hz.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.1, oscOctave=-1, filterSlope=1, filterCutoff=550, filterResonance=1.2, ampSustain=1.0, drift=0.3,
    subLevel=0.5, warmth=0.3, stereoWidth=1.25, **glue(monoBelow=200, compRatio=3))
add(C, "Phase Reese Pan", "The two reese layers drift in pitch while LFO 2 gently pans the whole sound: a living, moving bass.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.13, oscOctave=-1, filterSlope=1, filterCutoff=800, ampSustain=1.0, drift=0.4,
    lfo2Shape=LFO_SINE, lfo2Sync=S_1BAR, lfo2Depth=0.5, lfo2Dest=D_PAN, subLevel=0.4, **glue(monoBelow=180, compRatio=3))
add(C, "Hoover Bass", "A hoover-style detuned buzzing bass with a sliding pitch drop on every note.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.35, polyphonyMode=POLY, oscOctave=-1, unisonVoices=4, unisonDetune=22, unisonSpread=0.7,
    pitchDrop=5, pitchDropTime=140, filterSlope=1, filterCutoff=2200, ampSustain=0.9, ampRelease=0.25, subLevel=0.3, chorusEnable=1, chorusMix=0.3,
    **glue(compRatio=2.8))
add(C, "Reese Sub Sandwich", "A reese sandwiched between two subs: super heavy, with a clear mid growl in the centre.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.1, oscOctave=-1, filterSlope=1, filterCutoff=650, ampSustain=1.0, subLevel=0.7, subWave=SUB_SINE,
    warmth=0.35, **glue(monoBelow=220, compRatio=3))
add(C, "Atmos Reese Fade", "A reese that fades in slowly with the LFO: a slow evolving bass for atmospheric DnB.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.8, oscBPitch=0.11, oscOctave=-1, filterSlope=1, filterCutoff=700, lfoShape=LFO_SINE, lfoRate=0.3, lfoDepth=0.5,
    lfoDestination=L_FILT, lfoFade=1.2, ampSustain=1.0, drift=0.35, subLevel=0.4, reverbEnable=1, reverbWet=0.1, **glue(compRatio=2.8))
add(C, "DnB Reese Compressed", "A modern DnB reese, heavily glued: constant loudness, solid mono lows, bright top.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=1.0, oscBPitch=0.14, oscOctave=-1, filterSlope=1, filterCutoff=1100, filterResonance=1.4, ampSustain=1.0,
    subLevel=0.45, warmth=0.3, **glue(compThreshold=-20, compRatio=4.5, compMakeup=4, monoBelow=170))

# =========================================================================== PRO WOBBLE
C = "Pro Wobble"
add(C, "Wobble 1/4 Sync", "A slow wobble on every quarter note, locked to the song tempo: the dubstep classic.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, filterSlope=1, filterCutoff=450, filterResonance=2.6, lfoShape=LFO_SINE, lfoSync=S_4, lfoDepth=0.8,
    lfoDestination=L_FILT, ampSustain=1.0, subLevel=0.45, warmth=0.25, **glue(compRatio=3.5))
add(C, "Wobble 1/8 Triplet", "A rolling wobble on triplet 1/8 notes: loose and rhythmic.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=500, filterResonance=2.4, lfoShape=LFO_TRI, lfoSync=S_8T, lfoDepth=0.75, lfoDestination=L_FILT,
    ampSustain=1.0, subLevel=0.4, **glue(compRatio=3.5))
add(C, "Half-Bar Wobble", "A slow, heavy half-note wobble for halftime dubstep and trap drops.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.5, oscOctave=-1, filterSlope=1, filterCutoff=400, filterResonance=2.8, lfoShape=LFO_SINE, lfoSync=S_HALF, lfoDepth=0.85,
    lfoDestination=L_FILT, ampSustain=1.0, foldAmount=0.12, subLevel=0.5, **glue(compRatio=3.5))
add(C, "Dual Wobble", "Two wobbles at once: LFO 1 sweeps the filter on 1/4 notes while LFO 2 moves the second filter on 1/8 notes.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.5, oscBPitch=0.1, oscOctave=-1, filterSlope=1, filterCutoff=450, filterResonance=2.2, lfoShape=LFO_SINE, lfoSync=S_4,
    lfoDepth=0.7, lfoDestination=L_FILT, filter2Mode=SER, filter2Type=BP, filter2Cutoff=1000, filter2Res=2.2, lfo2Shape=LFO_SINE, lfo2Sync=S_8, lfo2Depth=0.5,
    lfo2Dest=D_F2, ampSustain=1.0, subLevel=0.4, **glue(compRatio=4))
add(C, "Tremolo Sub 1/16", "A tremolo sub that pulses on 1/16 notes: a rolling gated low end.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.6, filterCutoff=500, lfo2Shape=LFO_SQR, lfo2Sync=S_16, lfo2Depth=0.6, lfo2Dest=D_TREM, ampSustain=1.0,
    warmth=0.2, bassEnhance=0.4, **glue(monoBelow=220))
add(C, "Auto-Pan Bass", "A bass that sweeps from side to side in time with the music, with the lows held in the centre.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, filterSlope=1, filterCutoff=1100, lfo2Shape=LFO_SINE, lfo2Sync=S_8, lfo2Depth=0.7, lfo2Dest=D_PAN,
    ampSustain=1.0, subLevel=0.4, stereoWidth=1.2, **glue(monoBelow=180))
add(C, "Wobble Fold Combo", "A wobble with the folder on the LFO: each wob gets brighter and more aggressive.",
    oscWaveA=SAW, oscOctave=-1, foldAmount=0.15, filterSlope=1, filterCutoff=500, filterResonance=2.4, lfoShape=LFO_SINE, lfoSync=S_4, lfoDepth=0.7,
    lfoDestination=L_FILT, lfo2Shape=LFO_SINE, lfo2Sync=S_4, lfo2Depth=0.7, lfo2Dest=D_FOLD, ampSustain=1.0, subLevel=0.4, **glue(compRatio=4))
add(C, "Slow Evolving Wobble", "A wobble that fades in over a second and a half and slowly gets wider: for builds and intros.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.6, oscBPitch=0.1, oscOctave=-1, filterSlope=1, filterCutoff=450, filterResonance=2.0, lfoShape=LFO_TRI, lfoSync=S_2BAR,
    lfoDepth=0.8, lfoDestination=L_FILT, lfoFade=1.5, ampAttack=0.12, ampSustain=1.0, drift=0.3, subLevel=0.4, **glue())

# =========================================================================== PRO ACID
C = "Pro Acid"
add(C, "Acid 24 Classic", "A classic acid line: 24 dB filter, high resonance, a snappy envelope and a bit of slide.",
    oscWaveA=SAW, oscOctave=-1, glideTimeMs=55, filterSlope=1, **snap(550, 0.8, 0.2, 5.5), filterDrive=0.45, ampDecay=0.22, ampSustain=0.6, ampRelease=0.1,
    velToFilter=0.45, **glue(compRatio=3.5, monoBelow=120))
add(C, "Acid Square 24", "A hollow square-wave acid: rounder and more vocal than the saw version.",
    oscWaveA=SQR, oscOctave=-1, glideTimeMs=45, filterSlope=1, **snap(600, 0.7, 0.18, 4.8), filterDrive=0.4, ampDecay=0.2, ampSustain=0.6, ampRelease=0.1,
    velToFilter=0.4, **glue(compRatio=3.5, monoBelow=120))
add(C, "Acid Fold Squeal", "An acid line pushed through the folder: the squeal gets harmonically complex.",
    oscWaveA=SAW, oscOctave=-1, glideTimeMs=50, foldAmount=0.25, foldEnv=0.4, filterSlope=1, **snap(650, 0.7, 0.2, 5.0), ampDecay=0.22, ampSustain=0.6,
    **glue(compRatio=4, monoBelow=120))
add(C, "Parallel Acid", "An acid bass whose second filter works in parallel: the sound splits into low body and a resonant high band.",
    oscWaveA=SAW, oscOctave=-1, glideTimeMs=40, filterSlope=1, **snap(500, 0.7, 0.2, 3.5), filter2Mode=PAR, filter2Type=BP, filter2Cutoff=1500, filter2Res=4.0,
    filter2Follow=0.7, ampDecay=0.22, ampSustain=0.6, **glue(compRatio=3.5, monoBelow=120))
add(C, "303 Slide Sub", "An acid bassline with a sub underneath, so it carries on a big system.",
    oscWaveA=SAW, oscOctave=-1, glideTimeMs=60, filterSlope=1, **snap(500, 0.65, 0.2, 4.0), ampDecay=0.25, ampSustain=0.65, subLevel=0.55, warmth=0.2,
    **glue(compRatio=3.5, monoBelow=150))
add(C, "Acid Accent", "Accents you play: hard notes open the filter and ring louder, soft notes stay dark.",
    oscWaveA=SAW, oscOctave=-1, glideTimeMs=45, velToFilter=0.9, velSens=1.0, filterSlope=1, **snap(450, 0.6, 0.2, 4.5), ampDecay=0.22, ampSustain=0.6,
    **glue(compRatio=2.5, monoBelow=120))

# =========================================================================== PRO WHEEL
C = "Pro Wheel"
add(C, "Wheel Filter Bass", "Ride the mod wheel to open the filter: closed and dark at rest, bright and open at the top.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.4, oscOctave=-1, filterSlope=1, filterCutoff=300, filterResonance=1.8, modWheelFilter=0.8, ampSustain=1.0,
    subLevel=0.4, warmth=0.25, **glue(compRatio=3))
add(C, "Wheel Wobble Rise", "At rest it sits still. Push the wheel and the wobble comes in and the filter opens.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=350, filterResonance=2.0, lfoShape=LFO_SINE, lfoSync=S_8, lfoDepth=0.0, modWheelLfo=0.9,
    modWheelFilter=0.4, lfoDestination=L_FILT, ampSustain=1.0, subLevel=0.4, **glue(compRatio=3.5))
add(C, "Wheel Vibrato Sub", "A clean sub whose pitch vibrato comes in with the mod wheel, delayed by a fade-in.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.6, lfoShape=LFO_SINE, lfoRate=5.0, lfoDepth=0.0, lfoDestination=L_PITCH, modWheelLfo=0.1, lfoFade=0.4,
    ampSustain=1.0, filterCutoff=500, bassEnhance=0.35, **glue(monoBelow=220, compRatio=2.2))
add(C, "Expressive Reese Wheel", "A playable reese: velocity brightens it and the wheel pushes the filter wide open.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.9, oscBPitch=0.12, oscOctave=-1, filterSlope=1, filterCutoff=450, velToFilter=0.5, modWheelFilter=0.7, ampSustain=1.0,
    drift=0.3, subLevel=0.4, **glue(compRatio=3))

# =========================================================================== PRO DIRT (distortion) and MATRIX
C = "Pro Dirt"
add(C, "Tube Grit Sub", "A clean sub with warm tube grit on top: the harmonics make it audible without losing the weight.",
    oscWaveA=SINE, oscWaveB=TRI, oscBGain=0.2, oscOctave=0, subLevel=0.6, ampSustain=0.95, ampRelease=0.14, filterCutoff=600, distType=DT_TUBE, distDrive=0.45,
    distMix=0.6, distTone=0.55, **glue(monoBelow=200, compRatio=2.5))
add(C, "Fuzz Bass Rock", "A big fuzz bass: hard clipping with the tone rolled back so it stays thick, not fizzy.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, oscOctave=-1, distType=DT_FUZZ, distDrive=0.55, distTone=0.5, distMix=0.85, ampSustain=0.9, filterCutoff=1400,
    subLevel=0.3, **glue(compRatio=3.5, monoBelow=130))
add(C, "Crush Bass 8-Bit", "Digital crunch: the bass is bit-reduced and sample-rate reduced for a game-console edge.",
    oscWaveA=SQR, oscOctave=-1, distType=DT_CRUSH, distDrive=0.5, distTone=0.8, distMix=0.8, ampDecay=0.3, ampSustain=0.6, filterCutoff=1500, subLevel=0.35,
    **glue(monoBelow=130))
add(C, "Rectify Octave Bite", "Rectifier distortion: the bass gains an upper octave that grows with the drive, great for cutting through.",
    oscWaveA=TRI, oscOctave=-1, distType=DT_RECT, distDrive=0.6, distTone=0.7, distMix=0.7, ampSustain=0.9, filterCutoff=1000, subLevel=0.45,
    **glue(monoBelow=130))
add(C, "Fold Dist Screamer", "Fold distortion on top of the wavefolder: harmonics stacked on harmonics, for aggressive lead-bass.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.5, oscBPitch=0.1, oscOctave=-1, foldAmount=0.2, distType=DT_FOLD, distDrive=0.4, distTone=0.65, distMix=0.7,
    filterSlope=1, filterCutoff=1600, filterResonance=1.8, ampSustain=0.95, subLevel=0.3, **glue(compRatio=4, monoBelow=140))
add(C, "Dirty Sub 808 Tube", "An 808 with tube warmth built in: saturated body, clean sub, controlled low end.",
    oscWaveA=SINE, oscOctave=0, subLevel=0.75, pitchDrop=6, pitchDropTime=40, ampDecay=1.2, ampSustain=0.5, ampRelease=0.35, distType=DT_TUBE, distDrive=0.5,
    distMix=0.5, distTone=0.5, filterCutoff=800, **glue(monoBelow=200))

C = "Pro Matrix"
add(C, "Random Pluck Matrix", "Every note is a little different: a random value per note moves the filter and the pitch drop a bit.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, oscOctave=-1, filterSlope=1, ampDecay=0.25, ampSustain=0.0, ampRelease=0.1, **snap(800, 0.5, 0.14, 1.5),
    mod1Source=M_RAND, mod1Dest=X_CUT, mod1Amount=0.4, mod2Source=M_RAND, mod2Dest=X_PITCH, mod2Amount=0.05, subLevel=0.3, **glue())
add(C, "Velocity Fold Bass", "Play harder and it folds more: velocity drives the wavefolder and opens the filter.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=600, filterResonance=1.8, mod1Source=M_VEL, mod1Dest=X_FOLD, mod1Amount=0.7,
    mod2Source=M_VEL, mod2Dest=X_CUT, mod2Amount=0.5, ampSustain=1.0, subLevel=0.35, **glue(compRatio=3.5))
add(C, "Key-Track Tone Bass", "A bass that stays the same colour all over the keyboard: the filter follows the key, the sub fades out up high.",
    oscWaveA=SAW, oscWaveB=SQR, oscBGain=0.3, oscOctave=-1, filterSlope=1, filterCutoff=700, mod1Source=M_KEY, mod1Dest=X_CUT, mod1Amount=0.5,
    mod2Source=M_KEY, mod2Dest=X_SUB, mod2Amount=-0.5, subLevel=0.55, ampSustain=1.0, **glue())
add(C, "Envelope Pan Bass", "The filter envelope sweeps the stereo image on each note: the attack jumps to one side and settles in the middle.",
    oscWaveA=SAW, oscWaveB=SAW, oscBGain=0.4, oscBPitch=0.1, oscOctave=-1, filterSlope=1, ampDecay=0.4, ampSustain=0.5, **snap(900, 0.3, 0.25, 1.2),
    mod1Source=M_FENV, mod1Dest=X_PAN, mod1Amount=0.7, subLevel=0.35, stereoWidth=1.2, **glue(monoBelow=180))
add(C, "LFO Resonance Squeal", "LFO 1 sweeps the resonance while LFO 2 moves the pitch a touch: a liquid, moving squeal.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=800, filterResonance=2.0, lfoShape=LFO_SINE, lfoSync=S_4, lfoDepth=0.0,
    lfo2Shape=LFO_TRI, lfo2Sync=S_8, lfo2Depth=0.0, mod1Source=M_LFO1, mod1Dest=X_RES, mod1Amount=0.5, mod2Source=M_LFO2, mod2Dest=X_PITCH, mod2Amount=0.04,
    mod3Source=M_LFO1, mod3Dest=X_CUT, mod3Amount=0.3, ampSustain=1.0, subLevel=0.35, **glue(compRatio=3.5))
add(C, "Wheel Noise Sweep", "The mod wheel fades in noise and opens the filter: a riser you play by hand.",
    oscWaveA=SAW, oscOctave=-1, filterSlope=1, filterCutoff=400, noiseLevel=0.0, noiseColour=0.6, noiseDecay=1.0, mod1Source=M_WHEEL, mod1Dest=X_NOISE, mod1Amount=0.6,
    mod2Source=M_WHEEL, mod2Dest=X_CUT, mod2Amount=0.7, ampSustain=1.0, subLevel=0.4, **glue())

# =========================================================================== write
def cpp_str(s): return s.replace("\\", "\\\\").replace('"', '\\"')

old = open(os.path.join(SRC, "Presets.cpp"), encoding="utf-8").read() + open(os.path.join(SRC, "PresetsExtra.h"), encoding="utf-8").read()
old_names = set(re.findall(r'^\s*\{ "([^"]*)", "[^"]*",', old, re.M))
seen = set()
for n, c, d, p in out:
    if n in old_names or n in seen: sys.exit("duplicate preset name: " + n)
    seen.add(n)

lines = []
for n, c, d, p in out:
    kv = ", ".join('{"%s", %.4ff}' % (k, v) for k, v in p.items())
    lines.append('        { "%s", "%s", "%s", {%s} },' % (cpp_str(n), cpp_str(c), cpp_str(d), kv))

with open(os.path.join(SRC, "PresetsPro.h"), "w", encoding="utf-8") as f:
    f.write("#pragma once\n#include \"Presets.h\"\n\n"
            "// AUTO-GENERATED by tools/gen_presets_v27.py - do not edit by hand.\n"
            "// %d presets added in Bass Professor 2.7 (the Pro Engine bank). They come AFTER the 459 earlier presets, so no index moves.\n\n"
            "namespace BPPresets {\n\ninline std::vector<Preset> proPresets()\n{\n    return {\n" % len(out))
    f.write("\n".join(lines))
    f.write("\n    };\n}\n\n} // namespace BPPresets\n")
print("wrote %d presets, %d categories" % (len(out), len({c for _, c, _, _ in out})))
