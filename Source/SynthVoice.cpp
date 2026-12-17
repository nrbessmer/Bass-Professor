#include "SynthVoice.h"

namespace
{
    DualOscillator::Waveform toWaveformA(int index)
    {
        switch (index)
        {
            case 0: return DualOscillator::Waveform::Saw;
            case 1: return DualOscillator::Waveform::Square;
            case 2: return DualOscillator::Waveform::Triangle;
            case 3: default: return DualOscillator::Waveform::Sine;
        }
    }

    DualOscillator::Waveform toWaveformB(int index)
    {
        switch (index)
        {
            case 0: return DualOscillator::Waveform::Saw;
            case 1: return DualOscillator::Waveform::Square;
            case 2: return DualOscillator::Waveform::Triangle;
            case 3: return DualOscillator::Waveform::Sine;
            case 4: default: return DualOscillator::Waveform::Noise;
        }
    }

    MultiModeFilter::Type toFilterType(int index)
    {
        switch (index)
        {
            case 0: return MultiModeFilter::Type::LowPass;
            case 1: return MultiModeFilter::Type::HighPass;
            case 2: return MultiModeFilter::Type::BandPass;
            case 3: default: return MultiModeFilter::Type::Notch;
        }
    }

    ModLFO::Shape toLfoShape(int index)
    {
        switch (index)
        {
            case 0: return ModLFO::Shape::Sine;
            case 1: return ModLFO::Shape::Triangle;
            case 2: return ModLFO::Shape::Square;
            case 3: return ModLFO::Shape::Saw;
            case 4: default: return ModLFO::Shape::SampleHold;
        }
    }

    // 0 = Off, 1 = Pitch, 2 = Filter Cutoff, 3 = Pulse Width
    enum class LfoDest { Off, Pitch, FilterCutoff, PulseWidth };
}

UndertowVoice::UndertowVoice(juce::AudioProcessorValueTreeState& stateToUse)
    : apvts(stateToUse)
{
    pOscModel       = apvts.getRawParameterValue(Params::oscModel);
    pOscWaveA       = apvts.getRawParameterValue(Params::oscWaveA);
    pOscWaveB       = apvts.getRawParameterValue(Params::oscWaveB);
    pOscBGain       = apvts.getRawParameterValue(Params::oscBGain);
    pOscBPitch      = apvts.getRawParameterValue(Params::oscBPitch);
    pHardSync       = apvts.getRawParameterValue(Params::hardSync);
    pPulseWidth     = apvts.getRawParameterValue(Params::pulseWidth);
    pOscOctave      = apvts.getRawParameterValue(Params::oscOctave);
    pOscSemitone    = apvts.getRawParameterValue(Params::oscSemitone);
    pOscFineCents   = apvts.getRawParameterValue(Params::oscFineCents);
    pUnisonVoices   = apvts.getRawParameterValue(Params::unisonVoices);
    pUnisonDetune   = apvts.getRawParameterValue(Params::unisonDetune);
    pUnisonSpread   = apvts.getRawParameterValue(Params::unisonSpread);
    pWtPosition     = apvts.getRawParameterValue(Params::wtPosition);
    pWtWarp         = apvts.getRawParameterValue(Params::wtWarp);
    pFmRatio        = apvts.getRawParameterValue(Params::fmRatio);
    pFmIndex        = apvts.getRawParameterValue(Params::fmIndex);
    pFmFeedback     = apvts.getRawParameterValue(Params::fmFeedback);

    pBandsEnable    = apvts.getRawParameterValue(Params::bandsEnable);
    pAmAmount       = apvts.getRawParameterValue(Params::amAmount);
    pAmTarget       = apvts.getRawParameterValue(Params::amTarget);
    pCrossoverLow   = apvts.getRawParameterValue(Params::crossoverLow);
    pCrossoverHigh  = apvts.getRawParameterValue(Params::crossoverHigh);
    pBodyModel      = apvts.getRawParameterValue(Params::bodyModel);
    pBodyGain       = apvts.getRawParameterValue(Params::bodyGain);
    pBodyPan        = apvts.getRawParameterValue(Params::bodyPan);
    pBodyPitch      = apvts.getRawParameterValue(Params::bodyPitch);
    pBodyActive     = apvts.getRawParameterValue(Params::bodyActive);
    pBodyFilterOn   = apvts.getRawParameterValue(Params::bodyFilterOn);
    pBodyFilterType = apvts.getRawParameterValue(Params::bodyFilterType);
    pBodyFilterCut  = apvts.getRawParameterValue(Params::bodyFilterCut);
    pBodyFilterRes  = apvts.getRawParameterValue(Params::bodyFilterRes);
    pBodyDrive      = apvts.getRawParameterValue(Params::bodyDrive);
    pCharModel      = apvts.getRawParameterValue(Params::charModel);
    pCharGain       = apvts.getRawParameterValue(Params::charGain);
    pCharPan        = apvts.getRawParameterValue(Params::charPan);
    pCharPitch      = apvts.getRawParameterValue(Params::charPitch);
    pCharActive     = apvts.getRawParameterValue(Params::charActive);
    pCharFilterOn   = apvts.getRawParameterValue(Params::charFilterOn);
    pCharFilterType = apvts.getRawParameterValue(Params::charFilterType);
    pCharFilterCut  = apvts.getRawParameterValue(Params::charFilterCut);
    pCharFilterRes  = apvts.getRawParameterValue(Params::charFilterRes);
    pCharDrive      = apvts.getRawParameterValue(Params::charDrive);
    pAirModel       = apvts.getRawParameterValue(Params::airModel);
    pAirGain        = apvts.getRawParameterValue(Params::airGain);
    pAirPan         = apvts.getRawParameterValue(Params::airPan);
    pAirPitch       = apvts.getRawParameterValue(Params::airPitch);
    pAirActive      = apvts.getRawParameterValue(Params::airActive);
    pAirFilterOn    = apvts.getRawParameterValue(Params::airFilterOn);
    pAirFilterType  = apvts.getRawParameterValue(Params::airFilterType);
    pAirFilterCut   = apvts.getRawParameterValue(Params::airFilterCut);
    pAirFilterRes   = apvts.getRawParameterValue(Params::airFilterRes);
    pAirDrive       = apvts.getRawParameterValue(Params::airDrive);

    pFilterType       = apvts.getRawParameterValue(Params::filterType);
    pFilterCutoff     = apvts.getRawParameterValue(Params::filterCutoff);
    pFilterResonance  = apvts.getRawParameterValue(Params::filterResonance);
    pFilterDrive      = apvts.getRawParameterValue(Params::filterDrive);
    pFilterEnvAmount  = apvts.getRawParameterValue(Params::filterEnvAmount);
    pFilterKeyTrack   = apvts.getRawParameterValue(Params::filterKeyTrack);

    pAmpAttack  = apvts.getRawParameterValue(Params::ampAttack);
    pAmpDecay   = apvts.getRawParameterValue(Params::ampDecay);
    pAmpSustain = apvts.getRawParameterValue(Params::ampSustain);
    pAmpRelease = apvts.getRawParameterValue(Params::ampRelease);

    pModAttack  = apvts.getRawParameterValue(Params::modAttack);
    pModDecay   = apvts.getRawParameterValue(Params::modDecay);
    pModSustain = apvts.getRawParameterValue(Params::modSustain);
    pModRelease = apvts.getRawParameterValue(Params::modRelease);

    pLfoShape       = apvts.getRawParameterValue(Params::lfoShape);
    pLfoRate        = apvts.getRawParameterValue(Params::lfoRate);
    pLfoDepth       = apvts.getRawParameterValue(Params::lfoDepth);
    pLfoDestination = apvts.getRawParameterValue(Params::lfoDestination);

    auto rp = [this] (const char* id) { return apvts.getRawParameterValue(id); };
    adv = { rp(Params::subLevel), rp(Params::subWave), rp(Params::subOctave), rp(Params::noiseLevel), rp(Params::noiseColour), rp(Params::noiseDecay),
            rp(Params::foldAmount), rp(Params::foldEnv), rp(Params::pitchDrop), rp(Params::pitchDropTime), rp(Params::drift), rp(Params::fatten),
            rp(Params::filterSlope), rp(Params::filter2Mode), rp(Params::filter2Type), rp(Params::filter2Cutoff), rp(Params::filter2Res), rp(Params::filter2Follow),
            rp(Params::velSens), rp(Params::velToFilter), rp(Params::modWheelFilter), rp(Params::modWheelLfo), rp(Params::ampCurve), rp(Params::lfoSync), rp(Params::lfoFade),
            rp(Params::lfo2Shape), rp(Params::lfo2Rate), rp(Params::lfo2Depth), rp(Params::lfo2Dest), rp(Params::lfo2Sync),
            { rp(Params::mod1Source), rp(Params::mod2Source), rp(Params::mod3Source) },
            { rp(Params::mod1Dest), rp(Params::mod2Dest), rp(Params::mod3Dest) },
            { rp(Params::mod1Amount), rp(Params::mod2Amount), rp(Params::mod3Amount) } };
}

void UndertowVoice::resetNoteModulators()
{
    subPhase = 0.0f;
    noiseEnv = 1.0f; noiseLP = 0.0f;
    dropEnv = 1.0f;
    driftValue = 0.0f; driftTarget = 0.0f; driftCounter = 0;
    lfoFadeLevel = adv.lfoFade->load() > 0.0005f ? 0.0f : 1.0f;
    lfo2.resetPhase();
    noiseRandom = noiseRng.nextFloat() * 2.0f - 1.0f;
    filterL2.reset(); filterR2.reset(); filter2L.reset(); filter2R.reset();
}

void UndertowVoice::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    oscillator.prepare(sampleRate);
    wtOscillator.prepare(sampleRate);
    fmOscillator.prepare(sampleRate);
    filterL.prepare(sampleRate);
    filterR.prepare(sampleRate);
    lfo.prepare(sampleRate);
    lfo2.prepare(sampleRate);
    filterL2.prepare(sampleRate); filterR2.prepare(sampleRate);
    filter2L.prepare(sampleRate); filter2R.prepare(sampleRate);
    ampEnv.setSampleRate(sampleRate);
    modEnv.setSampleRate(sampleRate);

    for (auto& b : bands)
        b.prepare(sampleRate);

    xLowL.setType(LinkwitzRiley::Type::LowPass);   xLowL.prepare(sampleRate);
    xLowR.setType(LinkwitzRiley::Type::LowPass);   xLowR.prepare(sampleRate);
    xHighL.setType(LinkwitzRiley::Type::HighPass); xHighL.prepare(sampleRate);
    xHighR.setType(LinkwitzRiley::Type::HighPass); xHighR.prepare(sampleRate);
    midHPL.setType(LinkwitzRiley::Type::HighPass); midHPL.prepare(sampleRate);
    midHPR.setType(LinkwitzRiley::Type::HighPass); midHPR.prepare(sampleRate);
    midLPL.setType(LinkwitzRiley::Type::LowPass);  midLPL.prepare(sampleRate);
    midLPR.setType(LinkwitzRiley::Type::LowPass);  midLPR.prepare(sampleRate);
}

float UndertowVoice::computeNoteValue(int midiNoteNumber) const
{
    return (float) midiNoteNumber;
}

void UndertowVoice::setGlideTarget(float newTargetNoteValue, float glideTimeSeconds)
{
    targetNoteValue = newTargetNoteValue;

    if (glideTimeSeconds <= 0.0005f)
    {
        currentNoteValue = newTargetNoteValue;
        noteValueIncrement = 0.0f;
        glideSamplesRemaining = 0;
    }
    else
    {
        const int totalSamples = juce::jmax(1, (int) (glideTimeSeconds * sampleRate));
        noteValueIncrement = (targetNoteValue - currentNoteValue) / (float) totalSamples;
        glideSamplesRemaining = totalSamples;
    }
}

void UndertowVoice::startNote(int midiNoteNumber, float velocity,
                               juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    // If the voice is currently audible (deClickGain > 0 means it's producing
    // output) we must NOT zero deClickGain immediately — that hard-cuts the
    // signal mid-sample and creates an audible click. Instead, store the
    // incoming note parameters and let the declick ramp fade to silence first.
    // renderNextBlock()'s retrigger handler will apply everything once quiet.
    if (deClickGain > 0.0f && currentMidiNote >= 0)
    {
        pendingMidiNote   = midiNoteNumber;
        pendingVelocity   = velocity;
        pendingPitchWheel = currentPitchWheelPosition;
        deClickTarget     = 0.0f;
        deClickPendingClear = false;
        deClickRetrigger  = true;
        return;
    }

    // Voice is already silent — start immediately.
    currentMidiNote = midiNoteNumber;
    currentVelocity = velocity;
    pitchWheelSemitones = ((float) currentPitchWheelPosition - 8192.0f) / 8192.0f * 2.0f;

    updateParametersFromState();

    // Fresh note: no glide, full retrigger.
    const float noteValue = computeNoteValue(midiNoteNumber);
    currentNoteValue = noteValue;
    setGlideTarget(noteValue, 0.0f);

    oscillator.resetPhases();
    wtOscillator.resetPhases();
    fmOscillator.resetPhases();
    for (auto& b : bands)
        b.resetPhases();
    xLowL.reset(); xLowR.reset(); xHighL.reset(); xHighR.reset();
    midHPL.reset(); midHPR.reset(); midLPL.reset(); midLPR.reset();
    lfo.resetPhase();
    filterL.reset();
    filterR.reset();
    resetNoteModulators();

    // Ramp from silence to prevent onset click regardless of attack time.
    deClickGain = 0.0f;
    deClickTarget = 1.0f;
    deClickPendingClear = false;
    deClickRetrigger = false;
    pendingMidiNote = -1;

    // Reset output smoother so it doesn't carry over state from a previous note.
    outSmoothL = 0.0f;
    outSmoothR = 0.0f;

    ampEnv.reset();
    ampEnv.noteOn();
    modEnv.reset();
    modEnv.noteOn();
}

void UndertowVoice::glideToNote(int midiNoteNumber, float velocity, float glideTimeSeconds, bool retriggerEnvelope)
{
    currentMidiNote = midiNoteNumber;
    currentVelocity = velocity;

    updateParametersFromState();

    const float noteValue = computeNoteValue(midiNoteNumber);
    setGlideTarget(noteValue, glideTimeSeconds);

    // Oscillator phase and filter state are left running — that's what
    // makes this sound like a slide rather than a re-pluck.
    if (retriggerEnvelope)
    {
        // Fade out first so ampEnv.noteOn() restarts from 0 without a
        // mid-envelope discontinuity click. renderNextBlock() completes
        // the retrigger once the ramp reaches silence.
        deClickTarget    = 0.0f;
        deClickRetrigger = true;
        pendingNoteOff   = false;
        // A previous startNote() may have stored a pending note while the
        // voice was still audible. That pending note is now superseded by
        // this glide; clear it so the retrigger handler doesn't re-apply it.
        pendingMidiNote  = -1;
    }
}

void UndertowVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        if (deClickRetrigger)
        {
            // A retrigger fade is in progress — the pending noteOn hasn't fired yet.
            // Flag the note-off so the retrigger handler can issue it immediately
            // after noteOn(), giving the note its proper attack+release shape rather
            // than leaving the voice stuck open indefinitely.
            pendingNoteOff = true;
            return;
        }

        // Normal note-off: trigger ADSR release.
        ampEnv.noteOff();
        modEnv.noteOff();

        // If the onset declick ramp hasn't finished yet (very quick/light keypress),
        // reverse it back toward 0. Without this, deClickGain keeps climbing while
        // the ADSR is releasing — the filter accumulates signal into a dying note
        // and cuts off abruptly when the voice clears, causing an audible click.
        if (deClickGain < 1.0f)
            deClickTarget = 0.0f;
    }
    else
    {
        // Hard stop (e.g. voice steal). DO NOT reset the envelope here — that
        // immediately zeros ampLevel, making the de-click ramp multiply by 0
        // and do nothing. Instead, leave the envelope running at its current
        // level and ramp *output* gain to 0 via deClickGain. The envelope
        // reset happens in renderNextBlock once the ramp completes.
        deClickTarget = 0.0f;
        deClickPendingClear = true;
    }
}

void UndertowVoice::pitchWheelMoved(int newPitchWheelValue)
{
    pitchWheelSemitones = ((float) newPitchWheelValue - 8192.0f) / 8192.0f * 2.0f;
}

void UndertowVoice::controllerMoved(int, int) {}

void UndertowVoice::configureBandsFromState()
{
    // Each band inherits the shared waveform/unison/morph settings, then
    // applies its own model selection, gain, pan, pitch offset, and on/off.
    const auto waveA = toWaveformA((int) pOscWaveA->load());
    const auto waveB = toWaveformB((int) pOscWaveB->load());
    const float oscBGain = pOscBGain->load();
    const float oscBPitch = pOscBPitch->load();
    const bool hardSync = pHardSync->load() > 0.5f;
    const float pulseWidth = pPulseWidth->load();
    const int uVoices = (int) pUnisonVoices->load();
    const float uDetune = pUnisonDetune->load();
    const float uSpread = pUnisonSpread->load();
    const float wtPos = pWtPosition->load();
    const float wtWarp = pWtWarp->load();
    const float fmRatio = pFmRatio->load();
    const float fmIndex = pFmIndex->load();
    const float fmFeedback = pFmFeedback->load();

    struct BandParams {
        std::atomic<float>*model; std::atomic<float>*gain; std::atomic<float>*pan;
        std::atomic<float>*pitch; std::atomic<float>*active;
        std::atomic<float>*filterOn; std::atomic<float>*filterType;
        std::atomic<float>*filterCut; std::atomic<float>*filterRes;
        std::atomic<float>*drive;
    };
    const BandParams bp[3] = {
        { pBodyModel, pBodyGain, pBodyPan, pBodyPitch, pBodyActive,
          pBodyFilterOn, pBodyFilterType, pBodyFilterCut, pBodyFilterRes, pBodyDrive },
        { pCharModel, pCharGain, pCharPan, pCharPitch, pCharActive,
          pCharFilterOn, pCharFilterType, pCharFilterCut, pCharFilterRes, pCharDrive },
        { pAirModel,  pAirGain,  pAirPan,  pAirPitch,  pAirActive,
          pAirFilterOn, pAirFilterType, pAirFilterCut, pAirFilterRes, pAirDrive },
    };

    for (int i = 0; i < 3; ++i)
    {
        auto& band = bands[i];
        band.analogOsc().setWaveforms(waveA, waveB);
        band.analogOsc().setOscBParams(oscBGain, oscBPitch);
        band.analogOsc().setHardSync(hardSync);
        band.analogOsc().setPulseWidth(pulseWidth);
        band.analogOsc().setUnison(uVoices, uDetune, uSpread);
        band.wavetableOsc().setMorph(wtPos, wtWarp);
        band.wavetableOsc().setUnison(uVoices, uDetune, uSpread);
        band.fmOsc().setFmParams(fmRatio, fmIndex, fmFeedback);
        band.fmOsc().setUnison(uVoices, uDetune, uSpread);

        band.setModel((int) bp[i].model->load());
        band.setGain(bp[i].gain->load());
        band.setPan(bp[i].pan->load());
        band.setPitchOffsetSemitones(bp[i].pitch->load());
        band.setActive(bp[i].active->load() > 0.5f);
        band.setDrive(bp[i].drive->load());

        band.setFilterEnabled(bp[i].filterOn->load() > 0.5f);
        band.setFilterParams(toFilterType((int) bp[i].filterType->load()),
                             bp[i].filterCut->load(),
                             bp[i].filterRes->load(),
                             0.0f);
    }
}

void UndertowVoice::updateParametersFromState()
{
    oscillator.setWaveforms(toWaveformA((int) pOscWaveA->load()),
                             toWaveformB((int) pOscWaveB->load()));
    oscillator.setOscBParams(pOscBGain->load(), pOscBPitch->load());
    oscillator.setHardSync(pHardSync->load() > 0.5f);
    oscillator.setPulseWidth(pPulseWidth->load());
    oscillator.setUnison((int) pUnisonVoices->load(), pUnisonDetune->load(), pUnisonSpread->load());

    wtOscillator.setMorph(pWtPosition->load(), pWtWarp->load());
    wtOscillator.setUnison((int) pUnisonVoices->load(), pUnisonDetune->load(), pUnisonSpread->load());

    fmOscillator.setFmParams(pFmRatio->load(), pFmIndex->load(), pFmFeedback->load());
    fmOscillator.setUnison((int) pUnisonVoices->load(), pUnisonDetune->load(), pUnisonSpread->load());

    filterL.setType(toFilterType((int) pFilterType->load()));
    filterR.setType(toFilterType((int) pFilterType->load()));
    filterL.setDrive(pFilterDrive->load());
    filterR.setDrive(pFilterDrive->load());

    lfo.setShape(toLfoShape((int) pLfoShape->load()));
    lfo.setRate(pLfoRate->load());

    juce::ADSR::Parameters ampParams;
    ampParams.attack  = pAmpAttack->load();
    ampParams.decay   = pAmpDecay->load();
    ampParams.sustain = pAmpSustain->load();
    // Enforce a 5 ms minimum release — prevents zero-release clicks when a key
    // is released during the attack phase before the de-click ramp completes.
    ampParams.release = juce::jmax(0.005f, pAmpRelease->load());
    ampEnv.setParameters(ampParams);

    juce::ADSR::Parameters modParams;
    modParams.attack  = pModAttack->load();
    modParams.decay   = pModDecay->load();
    modParams.sustain = pModSustain->load();
    modParams.release = pModRelease->load();
    modEnv.setParameters(modParams);
}

void UndertowVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                     int startSample, int numSamples)
{
    if (currentMidiNote < 0)
        return;

    updateParametersFromState();

    const auto lfoDest = (LfoDest) (int) pLfoDestination->load();
    const float lfoDepth = pLfoDepth->load();
    const float baseCutoff = pFilterCutoff->load();
    const float resonance = pFilterResonance->load();
    const float envAmount = pFilterEnvAmount->load();
    const float keyTrack = pFilterKeyTrack->load();

    // Tuning offset is read once per block (not sample-accurate) so octave/
    // semitone/fine stay live-automatable without interfering with the
    // per-sample glide ramp, which operates in raw-MIDI-note space.
    const float tuningOffset = pOscOctave->load() * 12.0f + pOscSemitone->load() + pOscFineCents->load() / 100.0f;
    const int oscModel = (int) pOscModel->load(); // 0 Analog, 1 Wavetable, 2 FM

    // ---- 2.7 advanced engine: block-rate settings (all neutral by default) ----
    const float bpm = shared != nullptr ? shared->bpm.load() : 120.0f;
    const float modWheel = shared != nullptr ? shared->modWheel.load() : 0.0f;
    const float fat = adv.fatten->load();
    const float subLevel = juce::jmin(1.0f, adv.subLevel->load() + fat * 0.30f);
    const int   subWaveI = (int) adv.subWave->load();
    const float subRatio = adv.subOctave->load() > 0.5f ? 0.25f : 0.5f;
    const float noiseLevel = adv.noiseLevel->load();
    const float noiseColour = adv.noiseColour->load();
    const float noiseA = 0.015f + 0.985f * noiseColour * noiseColour;
    const float noiseGain = noiseLevel * 0.5f * std::sqrt((2.0f - noiseA) / noiseA);
    const float noiseCoef = std::exp(-1.0f / (juce::jmax(0.002f, adv.noiseDecay->load()) * (float) sampleRate));
    const float foldBase = adv.foldAmount->load(), foldEnvAmt = adv.foldEnv->load();
    const float dropSemis = adv.pitchDrop->load();
    const float dropCoef = std::exp(-1.0f / (0.001f * juce::jmax(5.0f, adv.pitchDropTime->load()) * (float) sampleRate));
    const float driftAmt = adv.drift->load();
    const bool  slope24 = adv.filterSlope->load() > 0.5f;
    const int   f2Mode = (int) adv.filter2Mode->load();          // 0 off, 1 serial, 2 parallel
    const float f2Cut = adv.filter2Cutoff->load(), f2Res = adv.filter2Res->load(), f2Follow = adv.filter2Follow->load();
    const float velSens = adv.velSens->load(), velToFilter = adv.velToFilter->load();
    const float mwFilter = adv.modWheelFilter->load(), mwLfo = adv.modWheelLfo->load();
    const float ampCurve = adv.ampCurve->load();
    const float lfoFadeStep = adv.lfoFade->load() > 0.0005f ? 1.0f / (adv.lfoFade->load() * (float) sampleRate) : 1.0f;
    const auto lfo2Dest = (int) adv.lfo2Dest->load();            // 0 off,1 pitch,2 cutoff,3 pw,4 tremolo,5 fold,6 filter2,7 pan
    const float lfo2Depth = adv.lfo2Depth->load();
    {
        auto syncRate = [bpm] (int sync, float freeHz) { const float b = Params::syncBeats(sync); return b > 0.0f ? (juce::jmax(20.0f, bpm) / 60.0f) / b : freeHz; };
        lfo.setRate(syncRate((int) adv.lfoSync->load(), pLfoRate->load()));
        lfo2.setShape(toLfoShape((int) adv.lfo2Shape->load()));
        lfo2.setRate(syncRate((int) adv.lfo2Sync->load(), adv.lfo2Rate->load()));
        filterL2.setType(toFilterType((int) pFilterType->load())); filterR2.setType(toFilterType((int) pFilterType->load()));
        filter2L.setType(toFilterType((int) adv.filter2Type->load())); filter2R.setType(toFilterType((int) adv.filter2Type->load()));
    }
    const float lfoDepthEff = juce::jlimit(0.0f, 1.0f, lfoDepth + mwLfo * modWheel);

    // modulation matrix: three slots (source -> destination x amount), read once per block
    int mSrc[3], mDst[3]; float mAmt[3]; bool matrixOn = false, matrixLfo2 = false;
    for (int k = 0; k < 3; ++k)
    {
        mSrc[k] = (int) adv.modSrc[k]->load(); mDst[k] = (int) adv.modDst[k]->load(); mAmt[k] = adv.modAmt[k]->load();
        if (mSrc[k] != 0 && mDst[k] != 0 && mAmt[k] != 0.0f) { matrixOn = true; if (mSrc[k] == 2) matrixLfo2 = true; }
        else mSrc[k] = 0;
    }
    bool mUsesSub = false, mUsesNoise = false;
    for (int k = 0; k < 3; ++k) { if (mSrc[k] != 0 && mDst[k] == 7) mUsesSub = true; if (mSrc[k] != 0 && mDst[k] == 8) mUsesNoise = true; }
    const float filterDriveBase = pFilterDrive->load();

    const bool threeBand = pBandsEnable->load() > 0.5f;
    const float amAmount = pAmAmount->load();
    const int amTarget = (int) pAmTarget->load(); // 0 Off,1 Char,2 Air,3 Both
    if (threeBand)
    {
        configureBandsFromState();

        // Enforce the spec's minimum 1-octave separation between crossovers.
        float fLow = pCrossoverLow->load();
        float fHigh = pCrossoverHigh->load();
        if (fHigh < fLow * 2.0f) fHigh = fLow * 2.0f;

        xLowL.setCutoff(fLow);   xLowR.setCutoff(fLow);
        xHighL.setCutoff(fHigh); xHighR.setCutoff(fHigh);
        midHPL.setCutoff(fLow);  midHPR.setCutoff(fLow);
        midLPL.setCutoff(fHigh); midLPR.setCutoff(fHigh);
    }

    auto* left = outputBuffer.getWritePointer(0, startSample);
    auto* right = outputBuffer.getNumChannels() > 1
                      ? outputBuffer.getWritePointer(1, startSample)
                      : nullptr;

    for (int s = 0; s < numSamples; ++s)
    {
        if (glideSamplesRemaining > 0)
        {
            currentNoteValue += noteValueIncrement;
            if (--glideSamplesRemaining == 0)
                currentNoteValue = targetNoteValue;
        }

        float dropSt = 0.0f, driftSt = 0.0f;
        if (dropSemis > 0.0f) { dropSt = dropSemis * dropEnv; dropEnv *= dropCoef; }
        if (driftAmt > 0.0f)
        {
            if (--driftCounter <= 0) { driftCounter = (int) (0.15 * sampleRate); driftTarget = noiseRng.nextFloat() * 2.0f - 1.0f; }
            driftValue += (driftTarget - driftValue) * (1.0f / (0.3f * (float) sampleRate));
            driftSt = driftAmt * 0.15f * driftValue;
        }
        const float fullNoteValue = currentNoteValue + tuningOffset + pitchWheelSemitones + dropSt + driftSt;
        const float baseHz = DspUtils::midiToHz(fullNoteValue);
        oscillator.setBaseFrequency(baseHz);
        wtOscillator.setBaseFrequency(baseHz);
        fmOscillator.setBaseFrequency(baseHz);

        const float lfoRaw = lfo.renderSample();
        if (lfoFadeLevel < 1.0f) lfoFadeLevel = juce::jmin(1.0f, lfoFadeLevel + lfoFadeStep);
        const float lfoValue = lfoRaw * lfoDepthEff * lfoFadeLevel;
        const float lfo2Raw = (lfo2Depth > 0.0f || matrixLfo2) ? lfo2.renderSample() : 0.0f;
        const float lfo2Value = lfo2Depth > 0.0f ? lfo2Raw * lfo2Depth * lfoFadeLevel : 0.0f;

        // envelopes advance exactly once per sample (moved ahead of the oscillators so the fold can follow the filter envelope)
        const float ampLevel = ampEnv.getNextSample();
        const float modLevel = modEnv.getNextSample();

        // matrix destinations for this sample (all zero unless a slot is in use)
        float mCut = 0.0f, mRes = 0.0f, mPitch = 0.0f, mPw = 0.0f, mFold = 0.0f, mDrive = 0.0f, mSub = 0.0f, mNoise = 0.0f, mLevel = 0.0f, mPan = 0.0f, mF2 = 0.0f;
        if (matrixOn)
        {
            const float srcVal[9] = { 0.0f, lfoRaw * lfoFadeLevel, lfo2Raw * lfoFadeLevel, modLevel, ampLevel, currentVelocity, modWheel,
                                      juce::jlimit(-1.0f, 1.0f, (currentNoteValue - 60.0f) / 24.0f), noiseRandom };
            for (int k = 0; k < 3; ++k)
            {
                if (mSrc[k] == 0) continue;
                const float v = srcVal[mSrc[k]] * mAmt[k];
                switch (mDst[k])
                {
                    case 1: mCut += v * 4.0f; break;      case 2: mRes += v * 4.0f; break;      case 3: mPitch += v * 12.0f; break;
                    case 4: mPw += v * 0.4f; break;       case 5: mFold += v; break;            case 6: mDrive += v; break;
                    case 7: mSub += v; break;             case 8: mNoise += v; break;           case 9: mLevel += v; break;
                    case 10: mPan += v; break;            case 11: mF2 += v * 4.0f; break;      default: break;
                }
            }
        }

        const float pitchModSemis = ((lfoDest == LfoDest::Pitch) ? lfoValue * 12.0f : 0.0f) + (lfo2Dest == 1 ? lfo2Value * 12.0f : 0.0f) + mPitch;
        const float pwModOffset = ((lfoDest == LfoDest::PulseWidth) ? lfoValue * 0.4f : 0.0f) + (lfo2Dest == 3 ? lfo2Value * 0.4f : 0.0f) + mPw;

        float oscL = 0.0f, oscR = 0.0f;
        if (threeBand)
        {
            // Each band generates its own signal, gets band-limited to its
            // spectral region by the crossover, then all three merge.
            for (auto& b : bands)
                b.setBaseFrequency(baseHz);

            float bL = 0.0f, bR = 0.0f;   // Body
            float cL = 0.0f, cR = 0.0f;   // Character
            float aL = 0.0f, aR = 0.0f;   // Air
            bands[0].renderSample(pitchModSemis, pwModOffset, bL, bR);
            bands[1].renderSample(pitchModSemis, pwModOffset, cL, cR);
            bands[2].renderSample(pitchModSemis, pwModOffset, aL, aR);

            // Body  = low-passed at fLow
            float bodyL = xLowL.processSample(bL);
            float bodyR = xLowR.processSample(bR);
            // Character = high-passed at fLow then low-passed at fHigh (bandpass)
            float charL = midLPL.processSample(midHPL.processSample(cL));
            float charR = midLPR.processSample(midHPR.processSample(cR));
            // Air = high-passed at fHigh
            float airL = xHighL.processSample(aL);
            float airR = xHighR.processSample(aR);

            // Optional per-band filter, applied to each band's isolated signal.
            bands[0].applyFilter(bodyL, bodyR);
            bands[1].applyFilter(charL, charR);
            bands[2].applyFilter(airL, airR);

            // AM Injector: the Body band amplitude-modulates the upper band(s),
            // creating sidebands locked to the low-band content. True AM form
            // carrier * (1 + depth * modulator), so amount=0 is the dry carrier.
            if (amAmount > 0.0f && amTarget != 0)
            {
                const float modL = bodyL;
                const float modR = bodyR;
                if (amTarget == 1 || amTarget == 3) // Character
                {
                    charL *= (1.0f + amAmount * modL);
                    charR *= (1.0f + amAmount * modR);
                }
                if (amTarget == 2 || amTarget == 3) // Air
                {
                    airL *= (1.0f + amAmount * modL);
                    airR *= (1.0f + amAmount * modR);
                }
            }

            oscL = bodyL + charL + airL;
            oscR = bodyR + charR + airR;
        }
        else if (oscModel == 1)
        {
            wtOscillator.renderSample(pitchModSemis, pwModOffset, oscL, oscR);
        }
        else if (oscModel == 2)
        {
            fmOscillator.renderSample(pitchModSemis, pwModOffset, oscL, oscR);
        }
        else
        {
            oscillator.renderSample(pitchModSemis, pwModOffset, oscL, oscR);
        }

        // sub oscillator: one or two octaves down, a sine, triangle or soft square, in the centre
        const float subEff = mUsesSub ? juce::jlimit(0.0f, 1.5f, subLevel + mSub) : subLevel;
        if (subEff > 0.0f)
        {
            subPhase += baseHz * subRatio / (float) sampleRate;
            if (subPhase >= 1.0f) subPhase -= 1.0f;
            const float sn = std::sin(juce::MathConstants<float>::twoPi * subPhase);
            const float sv = subWaveI == 1 ? (subPhase < 0.5f ? 4.0f * subPhase - 1.0f : 3.0f - 4.0f * subPhase)
                                           : subWaveI == 2 ? std::tanh(6.0f * sn) * 0.85f : sn;
            oscL += sv * subEff;
            oscR += sv * subEff;
        }

        // noise / click layer: a short filtered burst at the start of each note
        if (noiseLevel > 0.0f || mUsesNoise)
        {
            noiseLP += noiseA * ((noiseRng.nextFloat() * 2.0f - 1.0f) - noiseLP);
            const float nz = noiseLP * noiseEnv * (mUsesNoise ? juce::jlimit(0.0f, 1.0f, noiseLevel + mNoise) * 0.5f * std::sqrt((2.0f - noiseA) / noiseA) : noiseGain);
            noiseEnv *= noiseCoef;
            oscL += nz;
            oscR += nz;
        }

        // wavefolder (amount from the knob, the filter envelope and LFO 2)
        {
            const float amt = juce::jlimit(0.0f, 1.0f, foldBase + foldEnvAmt * modLevel + (lfo2Dest == 5 ? lfo2Value * 0.5f : 0.0f) + mFold);
            if (amt > 0.0005f)
            {
                const float k = 1.0f + amt * 5.0f;
                oscL += amt * (std::sin(k * oscL * 1.2f) * 0.85f - oscL);
                oscR += amt * (std::sin(k * oscR * 1.2f) * 0.85f - oscR);
            }
        }

        const float keyTrackOctaves = keyTrack * (currentNoteValue - 60.0f) / 12.0f;
        const float lfoCutoffOctaves = ((lfoDest == LfoDest::FilterCutoff) ? lfoValue * 2.0f : 0.0f) + (lfo2Dest == 2 ? lfo2Value * 2.0f : 0.0f);
        const float velOctaves = velToFilter * currentVelocity * 3.0f, mwOctaves = mwFilter * modWheel * 3.0f;
        const float totalOctaveShift = envAmount * modLevel * 4.0f + keyTrackOctaves + lfoCutoffOctaves + velOctaves + mwOctaves + mCut;
        const float cutoffHz = juce::jlimit(20.0f, 20000.0f,
                                             baseCutoff * std::pow(2.0f, totalOctaveShift));

        const float resEff = matrixOn ? juce::jlimit(0.1f, 10.0f, resonance + mRes) : resonance;
        filterL.setCutoffAndResonance(cutoffHz, resEff);
        filterR.setCutoffAndResonance(cutoffHz, resEff);
        if (matrixOn) { const float dv = juce::jlimit(0.0f, 1.0f, filterDriveBase + mDrive); filterL.setDrive(dv); filterR.setDrive(dv); }

        // Advance the de-click ramp BEFORE feeding the filter.
        // If we advanced it after, the filter would accumulate full-amplitude
        // oscillator signal while deClickGain was still 0, then release that
        // stored energy as a burst/click once the ramp completed.
        if (deClickGain < deClickTarget)
            deClickGain = juce::jmin(deClickTarget, deClickGain + kDeClickRate);
        else if (deClickGain > deClickTarget)
            deClickGain = juce::jmax(deClickTarget, deClickGain - kDeClickRate);

        // Gate the oscillator INTO the filter so filter state builds/decays
        // with the ramp rather than accumulating at full amplitude.
        float filteredL = filterL.processSample(oscL * deClickGain);
        float filteredR = filterR.processSample(oscR * deClickGain);

        if (slope24)
        {
            filterL2.setCutoffAndResonance(cutoffHz, 0.707f);
            filterR2.setCutoffAndResonance(cutoffHz, 0.707f);
            filteredL = filterL2.processSample(filteredL);
            filteredR = filterR2.processSample(filteredR);
        }

        if (f2Mode != 0)
        {
            const float f2Oct = f2Follow * totalOctaveShift + (lfo2Dest == 6 ? lfo2Value * 3.0f : 0.0f) + mF2;
            const float f2Hz = juce::jlimit(20.0f, 20000.0f, f2Cut * std::pow(2.0f, f2Oct));
            filter2L.setCutoffAndResonance(f2Hz, f2Res);
            filter2R.setCutoffAndResonance(f2Hz, f2Res);
            if (f2Mode == 1)
            {
                filteredL = filter2L.processSample(filteredL);
                filteredR = filter2R.processSample(filteredR);
            }
            else
            {
                filteredL = 0.7071f * (filteredL + filter2L.processSample(oscL * deClickGain));
                filteredR = 0.7071f * (filteredR + filter2R.processSample(oscR * deClickGain));
            }
        }

        // Also apply deClickGain to the OUTPUT. A resonant filter continues to
        // ring (output signal) even when its input is 0 — without this second
        // gate that ringing plays at full volume = audible crackle on note changes.
        const float ampShaped = ampCurve == 1.0f ? ampLevel : std::pow(juce::jmax(0.0f, ampLevel), ampCurve);
        const float velGain = (1.0f - velSens) + velSens * currentVelocity;       // velSens 1 = the original: gain follows velocity
        float gain = ampShaped * velGain * deClickGain;
        if (matrixOn) gain *= juce::jmax(0.0f, 1.0f + mLevel);
        if (lfo2Dest == 4) gain *= 1.0f - 0.5f * (lfo2Depth * lfoFadeLevel + lfo2Value);   // tremolo: depth 1 ducks to silence once per cycle

        // One-pole output smoother: spreads any remaining amplitude discontinuity
        // over ~2 samples. Bass content (<2kHz) is unaffected; ultra-fast clicks are caught.
        float rawL = filteredL * gain;
        float rawR = filteredR * gain;
        {
            const float pan = juce::jlimit(-1.0f, 1.0f, (lfo2Dest == 7 ? lfo2Value : 0.0f) + mPan);                          // auto-pan (LFO 2) and the matrix
            if (pan != 0.0f) { rawL *= 1.0f - juce::jmax(0.0f, pan); rawR *= 1.0f + juce::jmin(0.0f, pan); }
        }
        outSmoothL += kOutSmoothAlpha * (rawL - outSmoothL);
        outSmoothR += kOutSmoothAlpha * (rawR - outSmoothR);

        if (left != nullptr)  left[s]  += outSmoothL;
        if (right != nullptr) right[s] += outSmoothR;

        // Normal ADSR voice-done check. Skip if a retrigger is pending — the
        // retrigger handler will reactivate the envelope; clearing here would
        // swallow the incoming note.
        if (!deClickRetrigger && !ampEnv.isActive() && ampLevel <= 0.0001f)
        {
            clearCurrentNote();
            currentMidiNote = -1;
            break;
        }

        // De-click action when gain reaches 0.
        if (deClickGain <= 0.0f)
        {
            if (deClickRetrigger)
            {
                // If this retrigger was initiated by startNote() while the voice
                // was audible, pendingMidiNote holds the new note's params.
                // Apply them now that we're at silence (safe to reset everything).
                if (pendingMidiNote >= 0)
                {
                    currentMidiNote = pendingMidiNote;
                    currentVelocity = pendingVelocity;
                    pitchWheelSemitones = ((float) pendingPitchWheel - 8192.0f) / 8192.0f * 2.0f;

                    const float noteValue = computeNoteValue(pendingMidiNote);
                    currentNoteValue = noteValue;
                    setGlideTarget(noteValue, 0.0f);

                    // Fresh-start reset: oscillator phases, LFO, envelopes.
                    oscillator.resetPhases();
                    wtOscillator.resetPhases();
                    fmOscillator.resetPhases();
                    for (auto& b : bands)
                        b.resetPhases();
                    lfo.resetPhase();

                    pendingMidiNote = -1;
                }

                // Reset filter state — the resonant filter stores energy from
                // the previous note and would ring into the new note as gain
                // ramps back up, causing the audible crackle. Safe to reset
                // here because output is already 0 (deClickGain == 0).
                filterL.reset();
                filterR.reset();
                resetNoteModulators();
                xLowL.reset();  xLowR.reset();
                xHighL.reset(); xHighR.reset();
                midHPL.reset(); midHPR.reset();
                midLPL.reset(); midLPR.reset();

                // Always reset envelopes before noteOn so the attack shape is
                // clean regardless of which envelope state the previous note
                // left behind. (Legato never sets deClickRetrigger, so this
                // path only runs for non-legato retriggering.)
                // Also reset the output smoother — deClickGain is 0 here so
                // output is already 0; starting the smoother at 0 prevents
                // any leftover state from decaying into the new note's attack.
                outSmoothL = 0.0f;
                outSmoothR = 0.0f;
                ampEnv.reset();
                modEnv.reset();
                ampEnv.noteOn();
                modEnv.noteOn();

                // If the key was released while the retrigger fade was in
                // progress the noteOff was deferred. Apply it now so the note
                // follows its proper attack → release shape rather than
                // sustaining indefinitely.
                if (pendingNoteOff)
                {
                    ampEnv.noteOff();
                    modEnv.noteOff();
                    pendingNoteOff = false;
                }

                deClickTarget = 1.0f;
                deClickRetrigger = false;
            }
            else if (deClickPendingClear)
            {
                // Hard-stop: envelopes were kept running during the fade;
                // reset them now that gain is at zero.
                ampEnv.reset();
                modEnv.reset();
                clearCurrentNote();
                currentMidiNote = -1;
                deClickPendingClear = false;
                break;
            }
        }
    }
}
