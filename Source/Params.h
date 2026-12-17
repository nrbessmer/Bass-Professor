#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

#ifndef BP_PRO_DEFAULT
 #define BP_PRO_DEFAULT true      // QA regression builds define it false to prove pre-2.7 presets are untouched
#endif

namespace Params
{
    // Oscillator
    constexpr auto oscModel      = "oscModel"; // 0 = Analog (dual), 1 = Wavetable
    constexpr auto oscWaveA      = "oscWaveA";
    constexpr auto oscWaveB      = "oscWaveB";
    constexpr auto oscBGain      = "oscBGain";
    constexpr auto oscBPitch     = "oscBPitch";
    constexpr auto hardSync      = "hardSync";
    constexpr auto pulseWidth    = "pulseWidth";
    constexpr auto oscOctave     = "oscOctave";
    constexpr auto oscSemitone   = "oscSemitone";
    constexpr auto oscFineCents  = "oscFineCents";
    constexpr auto unisonVoices  = "unisonVoices";
    constexpr auto unisonDetune  = "unisonDetune";
    constexpr auto unisonSpread  = "unisonSpread";

    // --- AM Injector (cross-band amplitude modulation: Body modulates upper bands) ---
    constexpr auto amAmount = "amAmount";
    constexpr auto amTarget = "amTarget"; // 0 = Off, 1 = Character, 2 = Air, 3 = Character+Air

    // Wavetable-specific (only audible when oscModel == Wavetable)
    constexpr auto wtPosition    = "wtPosition";
    constexpr auto wtWarp        = "wtWarp";

    // FM-specific (only audible when oscModel == FM)
    constexpr auto fmRatio       = "fmRatio";
    constexpr auto fmIndex       = "fmIndex";
    constexpr auto fmFeedback    = "fmFeedback";

    // --- 3-Band architecture ---
    constexpr auto bandsEnable     = "bandsEnable";   // off = single-band (legacy) behaviour
    constexpr auto crossoverLow    = "crossoverLow";  // Body/Character split
    constexpr auto crossoverHigh   = "crossoverHigh"; // Character/Air split
    // Body
    constexpr auto bodyModel    = "bodyModel";
    constexpr auto bodyGain     = "bodyGain";
    constexpr auto bodyPan      = "bodyPan";
    constexpr auto bodyPitch    = "bodyPitch";
    constexpr auto bodyActive   = "bodyActive";
    constexpr auto bodyFilterOn   = "bodyFilterOn";
    constexpr auto bodyFilterType = "bodyFilterType";
    constexpr auto bodyFilterCut  = "bodyFilterCut";
    constexpr auto bodyFilterRes  = "bodyFilterRes";
    constexpr auto bodyDrive       = "bodyDrive";
    // Character
    constexpr auto charModel    = "charModel";
    constexpr auto charGain     = "charGain";
    constexpr auto charPan      = "charPan";
    constexpr auto charPitch    = "charPitch";
    constexpr auto charActive   = "charActive";
    constexpr auto charFilterOn   = "charFilterOn";
    constexpr auto charFilterType = "charFilterType";
    constexpr auto charFilterCut  = "charFilterCut";
    constexpr auto charFilterRes  = "charFilterRes";
    constexpr auto charDrive       = "charDrive";
    // Air
    constexpr auto airModel     = "airModel";
    constexpr auto airGain      = "airGain";
    constexpr auto airPan       = "airPan";
    constexpr auto airPitch     = "airPitch";
    constexpr auto airActive    = "airActive";
    constexpr auto airFilterOn   = "airFilterOn";
    constexpr auto airFilterType = "airFilterType";
    constexpr auto airFilterCut  = "airFilterCut";
    constexpr auto airFilterRes  = "airFilterRes";
    constexpr auto airDrive       = "airDrive";

    // Filter
    constexpr auto filterType       = "filterType";
    constexpr auto filterCutoff     = "filterCutoff";
    constexpr auto filterResonance  = "filterResonance";
    constexpr auto filterDrive      = "filterDrive";
    constexpr auto filterEnvAmount  = "filterEnvAmount";
    constexpr auto filterKeyTrack   = "filterKeyTrack";

    // Amp envelope
    constexpr auto ampAttack   = "ampAttack";
    constexpr auto ampDecay    = "ampDecay";
    constexpr auto ampSustain  = "ampSustain";
    constexpr auto ampRelease  = "ampRelease";

    // Mod envelope (drives filter cutoff via filterEnvAmount)
    constexpr auto modAttack   = "modAttack";
    constexpr auto modDecay    = "modDecay";
    constexpr auto modSustain  = "modSustain";
    constexpr auto modRelease  = "modRelease";

    // LFO
    constexpr auto lfoShape        = "lfoShape";
    constexpr auto lfoRate         = "lfoRate";
    constexpr auto lfoDepth        = "lfoDepth";
    constexpr auto lfoDestination  = "lfoDestination";

    // Master
    constexpr auto masterDrive = "masterDrive";
    constexpr auto masterGain  = "masterGain";

    // Effects
    constexpr auto chorusEnable   = "chorusEnable";
    constexpr auto chorusRate     = "chorusRate";
    constexpr auto chorusDepth    = "chorusDepth";
    constexpr auto chorusFeedback = "chorusFeedback";
    constexpr auto chorusMix      = "chorusMix";

    constexpr auto delayEnable   = "delayEnable";
    constexpr auto delayTimeMs   = "delayTimeMs";
    constexpr auto delayFeedback = "delayFeedback";
    constexpr auto delayMix      = "delayMix";

    constexpr auto reverbEnable = "reverbEnable";
    constexpr auto reverbRoom   = "reverbRoom";
    constexpr auto reverbDamp   = "reverbDamp";
    constexpr auto reverbWet    = "reverbWet";
    constexpr auto reverbWidth  = "reverbWidth";

    // Voicing
    constexpr auto polyphonyMode = "polyphonyMode"; // 0 = Poly, 1 = Mono
    constexpr auto glideTimeMs   = "glideTimeMs";
    constexpr auto legato        = "legato";


    // ===== 2.7 "Advanced" engine - every one of these defaults to neutral, so presets and projects made before 2.7 sound exactly the same =====
    // Sub oscillator, noise/click layer, wavefolder, pitch drop, drift (per voice, before the filter)
    constexpr auto subLevel      = "subLevel";
    constexpr auto subWave       = "subWave";
    constexpr auto subOctave     = "subOctave";
    constexpr auto noiseLevel    = "noiseLevel";
    constexpr auto noiseColour   = "noiseColour";
    constexpr auto noiseDecay    = "noiseDecay";
    constexpr auto foldAmount    = "foldAmount";
    constexpr auto foldEnv       = "foldEnv";
    constexpr auto pitchDrop     = "pitchDrop";
    constexpr auto pitchDropTime = "pitchDropTime";
    constexpr auto drift         = "drift";
    constexpr auto fatten        = "fatten";
    // Filter: 24 dB slope and a second filter
    constexpr auto filterSlope   = "filterSlope";
    constexpr auto filter2Mode   = "filter2Mode";
    constexpr auto filter2Type   = "filter2Type";
    constexpr auto filter2Cutoff = "filter2Cutoff";
    constexpr auto filter2Res    = "filter2Res";
    constexpr auto filter2Follow = "filter2Follow";
    // Modulation: velocity, mod wheel, envelope curve, LFO sync/fade, second LFO
    constexpr auto velSens       = "velSens";
    constexpr auto velToFilter   = "velToFilter";
    constexpr auto modWheelFilter = "modWheelFilter";
    constexpr auto modWheelLfo   = "modWheelLfo";
    constexpr auto ampCurve      = "ampCurve";
    constexpr auto lfoSync       = "lfoSync";
    constexpr auto lfoFade       = "lfoFade";
    constexpr auto lfo2Shape     = "lfo2Shape";
    constexpr auto lfo2Rate      = "lfo2Rate";
    constexpr auto lfo2Depth     = "lfo2Depth";
    constexpr auto lfo2Dest      = "lfo2Dest";
    constexpr auto lfo2Sync      = "lfo2Sync";
    // Master section: tone, dynamics, pump, stereo
    constexpr auto eqLowGain     = "eqLowGain";
    constexpr auto eqLowFreq     = "eqLowFreq";
    constexpr auto eqMidGain     = "eqMidGain";
    constexpr auto eqMidFreq     = "eqMidFreq";
    constexpr auto eqHighGain    = "eqHighGain";
    constexpr auto eqHighFreq    = "eqHighFreq";
    constexpr auto warmth        = "warmth";
    constexpr auto bassEnhance   = "bassEnhance";
    constexpr auto compThreshold = "compThreshold";
    constexpr auto compRatio     = "compRatio";
    constexpr auto compAttack    = "compAttack";
    constexpr auto compRelease   = "compRelease";
    constexpr auto compMakeup    = "compMakeup";
    constexpr auto compMix       = "compMix";
    constexpr auto pumpAmount    = "pumpAmount";
    constexpr auto pumpRate      = "pumpRate";
    constexpr auto pumpShape     = "pumpShape";
    constexpr auto monoBelow     = "monoBelow";
    constexpr auto stereoWidth   = "stereoWidth";
    // Modulation matrix (3 slots), distortion, tempo-synced delay
    constexpr auto mod1Source = "mod1Source"; constexpr auto mod1Dest = "mod1Dest"; constexpr auto mod1Amount = "mod1Amount";
    constexpr auto mod2Source = "mod2Source"; constexpr auto mod2Dest = "mod2Dest"; constexpr auto mod2Amount = "mod2Amount";
    constexpr auto mod3Source = "mod3Source"; constexpr auto mod3Dest = "mod3Dest"; constexpr auto mod3Amount = "mod3Amount";
    constexpr auto distType   = "distType";
    constexpr auto distDrive  = "distDrive";
    constexpr auto distTone   = "distTone";
    constexpr auto distMix    = "distMix";
    constexpr auto delaySync  = "delaySync";
    // PRO master: a global switch (not part of any preset) that makes every preset fuller, tighter and level-matched
    constexpr auto proMaster     = "proMaster";

    // tempo divisions shared by the LFO sync menus: length of one cycle in beats (0 = free running, in Hz)
    inline const juce::StringArray& syncNames()
    {
        static const juce::StringArray n { "Free (Hz)", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4 dotted", "1/8 dotted", "1/4 triplet", "1/8 triplet", "1/16 triplet" };
        return n;
    }
    inline float syncBeats(int i)
    {
        static const float b[] = { 0.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f, 1.5f, 0.75f, 2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f };
        return b[juce::jlimit(0, 12, i)];
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        auto floatParam = [&params](const juce::String& id, const juce::String& name,
                                     juce::NormalisableRange<float> range, float def,
                                     const juce::String& unit = {})
        {
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(id, 1), name, range, def,
                juce::AudioParameterFloatAttributes().withLabel(unit)));
        };

        auto choiceParam = [&params](const juce::String& id, const juce::String& name,
                                      const juce::StringArray& choices, int defIndex)
        {
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID(id, 1), name, choices, defIndex));
        };

        auto boolParam = [&params](const juce::String& id, const juce::String& name, bool def)
        {
            params.push_back(std::make_unique<juce::AudioParameterBool>(
                juce::ParameterID(id, 1), name, def));
        };

        // --- Oscillator ---
        choiceParam(oscModel, "Osc Model", { "Analog", "Wavetable", "FM" }, 0);
        choiceParam(oscWaveA, "Osc A Wave", { "Saw", "Square", "Triangle", "Sine" }, 0);
        choiceParam(oscWaveB, "Osc B Wave", { "Saw", "Square", "Triangle", "Sine", "Noise" }, 1);
        floatParam(oscBGain, "Osc B Gain", { 0.0f, 1.0f, 0.001f }, 0.5f);
        floatParam(oscBPitch, "Osc B Pitch", { -12.0f, 12.0f, 0.01f }, 0.0f, "st");
        boolParam(hardSync, "Hard Sync", false);
        floatParam(pulseWidth, "Pulse Width", { 0.05f, 0.95f, 0.001f }, 0.5f);
        floatParam(oscOctave, "Octave", { -3.0f, 3.0f, 1.0f }, 0.0f);
        floatParam(oscSemitone, "Semitone", { -12.0f, 12.0f, 1.0f }, 0.0f, "st");
        floatParam(oscFineCents, "Fine Tune", { -100.0f, 100.0f, 0.1f }, 0.0f, "ct");
        floatParam(unisonVoices, "Unison Voices", { 1.0f, 8.0f, 1.0f }, 1.0f);
        floatParam(unisonDetune, "Unison Detune", { 0.0f, 50.0f, 0.01f }, 10.0f, "ct");
        floatParam(unisonSpread, "Unison Spread", { 0.0f, 1.0f, 0.001f }, 0.5f);

        floatParam(wtPosition, "WT Position", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(wtWarp, "WT Warp", { 0.0f, 1.0f, 0.001f }, 0.5f);

        // FM: ratio stepped to musically useful values via fine grain; index in
        // a generous 0..12 range; feedback 0..1.
        floatParam(fmRatio, "FM Ratio", juce::NormalisableRange<float>(0.5f, 12.0f, 0.01f), 1.0f);
        floatParam(fmIndex, "FM Index", juce::NormalisableRange<float>(0.0f, 12.0f, 0.001f, 0.5f), 1.0f);
        floatParam(fmFeedback, "FM Feedback", { 0.0f, 1.0f, 0.001f }, 0.0f);

        // --- AM Injector ---
        floatParam(amAmount, "AM Amount", { 0.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(amTarget, "AM Target", { "Off", "Character", "Air", "Character+Air" }, 0);

        // --- 3-Band architecture ---
        boolParam(bandsEnable, "3-Band Mode", false);
        floatParam(crossoverLow, "Crossover Low",
                    juce::NormalisableRange<float>(20.0f, 5000.0f, 0.01f, 0.3f), 200.0f, "Hz");
        floatParam(crossoverHigh, "Crossover High",
                    juce::NormalisableRange<float>(100.0f, 20000.0f, 0.01f, 0.3f), 2500.0f, "Hz");

        const juce::StringArray bandModels { "Analog", "Wavetable", "FM" };
        const juce::StringArray bandFilterTypes { "Low Pass", "High Pass", "Band Pass", "Notch" };
        auto cutRange = []() { return juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.25f); };

        choiceParam(bodyModel, "Body Model", bandModels, 0);
        floatParam(bodyGain, "Body Gain", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(bodyPan, "Body Pan", { -1.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(bodyPitch, "Body Pitch", { -24.0f, 24.0f, 1.0f }, 0.0f, "st");
        boolParam(bodyActive, "Body On", true);
        boolParam(bodyFilterOn, "Body Filter On", false);
        choiceParam(bodyFilterType, "Body Filter Type", bandFilterTypes, 0);
        floatParam(bodyFilterCut, "Body Filter Cutoff", cutRange(), 800.0f, "Hz");
        floatParam(bodyFilterRes, "Body Filter Res", { 0.1f, 10.0f, 0.001f }, 0.7f);
        floatParam(bodyDrive, "Body Drive", { 0.0f, 1.0f, 0.001f }, 0.0f);

        choiceParam(charModel, "Character Model", bandModels, 0);
        floatParam(charGain, "Character Gain", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(charPan, "Character Pan", { -1.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(charPitch, "Character Pitch", { -24.0f, 24.0f, 1.0f }, 0.0f, "st");
        boolParam(charActive, "Character On", true);
        boolParam(charFilterOn, "Character Filter On", false);
        choiceParam(charFilterType, "Character Filter Type", bandFilterTypes, 0);
        floatParam(charFilterCut, "Character Filter Cutoff", cutRange(), 1500.0f, "Hz");
        floatParam(charFilterRes, "Character Filter Res", { 0.1f, 10.0f, 0.001f }, 0.7f);
        floatParam(charDrive, "Character Drive", { 0.0f, 1.0f, 0.001f }, 0.0f);

        choiceParam(airModel, "Air Model", bandModels, 1);
        floatParam(airGain, "Air Gain", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(airPan, "Air Pan", { -1.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(airPitch, "Air Pitch", { -24.0f, 24.0f, 1.0f }, 0.0f, "st");
        boolParam(airActive, "Air On", true);
        boolParam(airFilterOn, "Air Filter On", false);
        choiceParam(airFilterType, "Air Filter Type", bandFilterTypes, 1);
        floatParam(airFilterCut, "Air Filter Cutoff", cutRange(), 5000.0f, "Hz");
        floatParam(airFilterRes, "Air Filter Res", { 0.1f, 10.0f, 0.001f }, 0.7f);
        floatParam(airDrive, "Air Drive", { 0.0f, 1.0f, 0.001f }, 0.0f);

        // --- Filter ---
        choiceParam(filterType, "Filter Type", { "Low Pass", "High Pass", "Band Pass", "Notch" }, 0);
        floatParam(filterCutoff, "Cutoff",
                    juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.25f), 1200.0f, "Hz");
        floatParam(filterResonance, "Resonance", { 0.1f, 10.0f, 0.001f }, 0.7f);
        floatParam(filterDrive, "Filter Drive", { 0.0f, 1.0f, 0.001f }, 0.2f);
        floatParam(filterEnvAmount, "Env Amount", { -1.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(filterKeyTrack, "Key Track", { 0.0f, 1.0f, 0.001f }, 0.0f);

        // --- Amp envelope ---
        floatParam(ampAttack, "Amp Attack", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.01f, "s");
        floatParam(ampDecay, "Amp Decay", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.2f, "s");
        floatParam(ampSustain, "Amp Sustain", { 0.0f, 1.0f, 0.001f }, 0.8f);
        floatParam(ampRelease, "Amp Release", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.3f, "s");

        // --- Mod envelope ---
        floatParam(modAttack, "Mod Attack", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.01f, "s");
        floatParam(modDecay, "Mod Decay", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.25f, "s");
        floatParam(modSustain, "Mod Sustain", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(modRelease, "Mod Release", juce::NormalisableRange<float>(0.001f, 5.0f, 0.0001f, 0.3f), 0.2f, "s");

        // --- LFO ---
        choiceParam(lfoShape, "LFO Shape", { "Sine", "Triangle", "Square", "Saw", "Sample & Hold" }, 0);
        floatParam(lfoRate, juce::String("LFO Rate"), juce::NormalisableRange<float>(0.01f, 20.0f, 0.001f, 0.4f), 2.0f, "Hz");
        floatParam(lfoDepth, "LFO Depth", { 0.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(lfoDestination, "LFO Destination", { "Off", "Pitch", "Filter Cutoff", "Pulse Width" }, 0);

        // --- Master ---
        floatParam(masterDrive, "Drive", { 0.0f, 1.0f, 0.001f }, 0.1f);
        floatParam(masterGain, "Output Gain", { -24.0f, 6.0f, 0.01f }, 0.0f, "dB");

        // --- Effects ---
        boolParam(chorusEnable, "Chorus On", false);
        floatParam(chorusRate, "Chorus Rate", { 0.05f, 5.0f, 0.001f }, 0.8f, "Hz");
        floatParam(chorusDepth, "Chorus Depth", { 0.0f, 1.0f, 0.001f }, 0.3f);
        floatParam(chorusFeedback, "Chorus Feedback", { -0.9f, 0.9f, 0.001f }, 0.0f);
        floatParam(chorusMix, "Chorus Mix", { 0.0f, 1.0f, 0.001f }, 0.3f);

        boolParam(delayEnable, "Delay On", false);
        floatParam(delayTimeMs, "Delay Time", juce::NormalisableRange<float>(1.0f, 1000.0f, 0.1f, 0.4f), 250.0f, "ms");
        floatParam(delayFeedback, "Delay Feedback", { 0.0f, 0.95f, 0.001f }, 0.35f);
        floatParam(delayMix, "Delay Mix", { 0.0f, 1.0f, 0.001f }, 0.25f);

        boolParam(reverbEnable, "Reverb On", false);
        floatParam(reverbRoom,  "Room Size",  { 0.0f, 1.0f, 0.001f }, 0.5f);
        floatParam(reverbDamp,  "Damping",    { 0.0f, 1.0f, 0.001f }, 0.5f);
        floatParam(reverbWet,   "Reverb Wet", { 0.0f, 1.0f, 0.001f }, 0.25f);
        floatParam(reverbWidth, "Width",      { 0.0f, 1.0f, 0.001f }, 1.0f);

        // --- Voicing ---
        choiceParam(polyphonyMode, "Polyphony Mode", { "Poly", "Mono" }, 0);
        floatParam(glideTimeMs, "Glide Time", juce::NormalisableRange<float>(0.0f, 500.0f, 0.01f, 0.5f), 0.0f, "ms");
        boolParam(legato, "Legato", false);

        // --- 2.7 advanced engine (all neutral by default) ---
        const juce::StringArray filterTypes4 { "Low Pass", "High Pass", "Band Pass", "Notch" };
        const juce::StringArray lfoShapes { "Sine", "Triangle", "Square", "Saw", "Sample & Hold" };
        floatParam(subLevel, "Sub Level", { 0.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(subWave, "Sub Wave", { "Sine", "Triangle", "Square" }, 0);
        choiceParam(subOctave, "Sub Octave", { "-1 Oct", "-2 Oct" }, 0);
        floatParam(noiseLevel, "Noise Level", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(noiseColour, "Noise Colour", { 0.0f, 1.0f, 0.001f }, 0.5f);
        floatParam(noiseDecay, "Noise Decay", juce::NormalisableRange<float>(0.005f, 1.0f, 0.0001f, 0.4f), 0.08f, "s");
        floatParam(foldAmount, "Fold", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(foldEnv, "Fold Env", { -1.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(pitchDrop, "Pitch Drop", { 0.0f, 24.0f, 0.01f }, 0.0f, "st");
        floatParam(pitchDropTime, "Drop Time", juce::NormalisableRange<float>(5.0f, 500.0f, 0.1f, 0.5f), 60.0f, "ms");
        floatParam(drift, "Drift", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(fatten, "Fatten", { 0.0f, 1.0f, 0.001f }, 0.0f);

        choiceParam(filterSlope, "Filter Slope", { "12 dB", "24 dB" }, 0);
        choiceParam(filter2Mode, "Filter 2 Mode", { "Off", "Serial", "Parallel" }, 0);
        choiceParam(filter2Type, "Filter 2 Type", filterTypes4, 0);
        floatParam(filter2Cutoff, "Filter 2 Cutoff", cutRange(), 800.0f, "Hz");
        floatParam(filter2Res, "Filter 2 Res", { 0.1f, 10.0f, 0.001f }, 0.7f);
        floatParam(filter2Follow, "Filter 2 Follow", { 0.0f, 1.0f, 0.001f }, 0.0f);

        floatParam(velSens, "Velocity Sens", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(velToFilter, "Velocity > Filter", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(modWheelFilter, "Mod Wheel > Filter", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(modWheelLfo, "Mod Wheel > LFO", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(ampCurve, "Env Curve", { 0.4f, 2.5f, 0.001f }, 1.0f);
        choiceParam(lfoSync, "LFO Sync", syncNames(), 0);
        floatParam(lfoFade, "LFO Fade In", juce::NormalisableRange<float>(0.0f, 3.0f, 0.001f, 0.5f), 0.0f, "s");
        choiceParam(lfo2Shape, "LFO 2 Shape", lfoShapes, 0);
        floatParam(lfo2Rate, "LFO 2 Rate", juce::NormalisableRange<float>(0.01f, 20.0f, 0.001f, 0.4f), 2.0f, "Hz");
        floatParam(lfo2Depth, "LFO 2 Depth", { 0.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(lfo2Dest, "LFO 2 Destination", { "Off", "Pitch", "Cutoff", "Pulse W", "Tremolo", "Fold", "Filter 2", "Pan" }, 0);
        choiceParam(lfo2Sync, "LFO 2 Sync", syncNames(), 0);

        floatParam(eqLowGain, "EQ Low Gain", { -12.0f, 12.0f, 0.01f }, 0.0f, "dB");
        floatParam(eqLowFreq, "EQ Low Freq", juce::NormalisableRange<float>(40.0f, 300.0f, 0.1f, 0.5f), 100.0f, "Hz");
        floatParam(eqMidGain, "EQ Mid Gain", { -12.0f, 12.0f, 0.01f }, 0.0f, "dB");
        floatParam(eqMidFreq, "EQ Mid Freq", juce::NormalisableRange<float>(200.0f, 6000.0f, 1.0f, 0.4f), 1000.0f, "Hz");
        floatParam(eqHighGain, "EQ High Gain", { -12.0f, 12.0f, 0.01f }, 0.0f, "dB");
        floatParam(eqHighFreq, "EQ High Freq", juce::NormalisableRange<float>(3000.0f, 16000.0f, 1.0f, 0.5f), 8000.0f, "Hz");
        floatParam(warmth, "Warmth", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(bassEnhance, "Bass Enhance", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(compThreshold, "Comp Threshold", { -40.0f, 0.0f, 0.01f }, 0.0f, "dB");
        floatParam(compRatio, "Comp Ratio", juce::NormalisableRange<float>(1.0f, 20.0f, 0.01f, 0.5f), 1.0f);
        floatParam(compAttack, "Comp Attack", juce::NormalisableRange<float>(0.1f, 100.0f, 0.01f, 0.4f), 10.0f, "ms");
        floatParam(compRelease, "Comp Release", juce::NormalisableRange<float>(20.0f, 1000.0f, 0.1f, 0.5f), 150.0f, "ms");
        floatParam(compMakeup, "Comp Makeup", { 0.0f, 18.0f, 0.01f }, 0.0f, "dB");
        floatParam(compMix, "Comp Mix", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(pumpAmount, "Pump Amount", { 0.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(pumpRate, "Pump Rate", { "1/4", "1/8", "1/16", "1/2", "1 bar" }, 0);
        floatParam(pumpShape, "Pump Shape", { 0.0f, 1.0f, 0.001f }, 0.5f);
        floatParam(monoBelow, "Mono Below", { 0.0f, 300.0f, 1.0f }, 0.0f, "Hz");
        floatParam(stereoWidth, "Stereo Width", { 0.0f, 2.0f, 0.001f }, 1.0f);
        const juce::StringArray modSources { "Off", "LFO 1", "LFO 2", "Filter Env", "Amp Env", "Velocity", "Mod Wheel", "Key Track", "Random" };
        const juce::StringArray modDests { "Off", "Cutoff", "Resonance", "Pitch", "Pulse Width", "Fold", "Filter Drive", "Sub Level", "Noise Level", "Level", "Pan", "Filter 2" };
        choiceParam(mod1Source, "Mod 1 Source", modSources, 0); choiceParam(mod1Dest, "Mod 1 Dest", modDests, 0); floatParam(mod1Amount, "Mod 1 Amount", { -1.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(mod2Source, "Mod 2 Source", modSources, 0); choiceParam(mod2Dest, "Mod 2 Dest", modDests, 0); floatParam(mod2Amount, "Mod 2 Amount", { -1.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(mod3Source, "Mod 3 Source", modSources, 0); choiceParam(mod3Dest, "Mod 3 Dest", modDests, 0); floatParam(mod3Amount, "Mod 3 Amount", { -1.0f, 1.0f, 0.001f }, 0.0f);
        choiceParam(distType, "Dist Type", { "Off", "Tube", "Fold", "Crush", "Rectify", "Fuzz" }, 0);
        floatParam(distDrive, "Dist Drive", { 0.0f, 1.0f, 0.001f }, 0.0f);
        floatParam(distTone, "Dist Tone", { 0.0f, 1.0f, 0.001f }, 1.0f);
        floatParam(distMix, "Dist Mix", { 0.0f, 1.0f, 0.001f }, 1.0f);
        choiceParam(delaySync, "Delay Sync", syncNames(), 0);
        boolParam(proMaster, "Pro Master", BP_PRO_DEFAULT);   // on in a new instance; projects saved before 2.7 load with it off

        return { params.begin(), params.end() };
    }
}
