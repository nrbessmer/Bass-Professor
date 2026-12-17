#include <map>
#include "PluginProcessor.h"
#include "TullyLicence.h"
#include "PluginEditor.h"
#include "DSP/Utils.h"
#include "Presets.h"
#include "PresetLevels.h"

UndertowAudioProcessor::UndertowAudioProcessor()
    : AudioProcessor(BusesProperties()
                          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", Params::createParameterLayout()),
      monoVoice(apvts)
{
    tully::licence ("Bass Professor");   // purchase activation (TullyLicence.h)

    monoVoice.setShared(&shared);
    for (int i = 0; i < numVoices; ++i)
    {
        auto* v = new UndertowVoice(apvts);
        v->setShared(&shared);
        synth.addVoice(v);
    }

    synth.addSound(new UndertowSound());
}

void UndertowAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<UndertowVoice*>(synth.getVoice(i)))
            voice->prepare(sampleRate);

    monoVoice.prepare(sampleRate);
    heldNotes.clear();

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    chorusMaxBlock = juce::jmax (1, samplesPerBlock);
    chorus.prepare(spec);
    delay.prepare(sampleRate, samplesPerBlock);
    reverb.prepare(spec);
    reverb.reset();
    masterFx.prepare(sampleRate);
    monoWork.setSize(2, juce::jmax(samplesPerBlock, 4096), false, true, true);
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool UndertowAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}
#endif

void UndertowAudioProcessor::applyMonoMidiEvent(const juce::MidiMessage& msg)
{
    const float glideTimeSeconds = apvts.getRawParameterValue(Params::glideTimeMs)->load() / 1000.0f;
    const bool legatoOn = apvts.getRawParameterValue(Params::legato)->load() > 0.5f;

    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();
        const float vel = msg.getFloatVelocity();
        const bool wasEmpty = heldNotes.empty();

        // Re-pressing an already-held note (e.g. retrigger) just moves
        // it to the top of the priority stack.
        heldNotes.erase(std::remove_if(heldNotes.begin(), heldNotes.end(),
                                        [note](const auto& n) { return n.first == note; }),
                         heldNotes.end());
        heldNotes.emplace_back(note, vel);

        if (wasEmpty)
            monoVoice.startNote(note, vel, nullptr, 8192);
        else
            monoVoice.glideToNote(note, vel, glideTimeSeconds, !legatoOn);
    }
    else if (msg.isNoteOff())
    {
        const int note = msg.getNoteNumber();
        heldNotes.erase(std::remove_if(heldNotes.begin(), heldNotes.end(),
                                        [note](const auto& n) { return n.first == note; }),
                         heldNotes.end());

        if (heldNotes.empty())
        {
            monoVoice.stopNote(0.0f, true);
        }
        else
        {
            // Last-note priority: fall back to whichever held note was
            // most recently pressed.
            const auto& fallback = heldNotes.back();
            monoVoice.glideToNote(fallback.first, fallback.second, glideTimeSeconds, !legatoOn);
        }
    }
    else if (msg.isPitchWheel())
    {
        monoVoice.pitchWheelMoved(msg.getPitchWheelValue());
    }
    else if (msg.isController())
    {
        monoVoice.controllerMoved(msg.getControllerNumber(), msg.getControllerValue());
    }
}

void UndertowAudioProcessor::renderMonoBlock(juce::AudioBuffer<float>& buffer,
                                              const juce::MidiBuffer& midiMessages,
                                              int startSample, int numSamples)
{
    // Process MIDI events at their sample-accurate positions within the block,
    // splitting the render into sub-blocks between events — the same approach
    // the JUCE Synthesiser uses for poly voices. Without this, a NoteOn and
    // NoteOff that land in the same audio buffer both get processed before any
    // rendering happens, causing the voice to start in release mode and skip
    // the sustain phase entirely (sounds "very short").
    int blockStart = startSample;

    for (const auto metadata : midiMessages)
    {
        const int eventPos = juce::jlimit(startSample, startSample + numSamples - 1,
                                           metadata.samplePosition);

        // Render the sub-block leading up to this event.
        if (eventPos > blockStart)
        {
            monoVoice.renderNextBlock(buffer, blockStart, eventPos - blockStart);
            blockStart = eventPos;
        }

        applyMonoMidiEvent(metadata.getMessage());
    }

    // Render the remainder of the block after the last event.
    const int remaining = (startSample + numSamples) - blockStart;
    if (remaining > 0)
        monoVoice.renderNextBlock(buffer, blockStart, remaining);
}

void UndertowAudioProcessor::processBlock(juce::AudioBuffer<float>& host, juce::MidiBuffer& midiMessages)
{
    if (host.getNumChannels() != 1) { processStereo(host, midiMessages); return; }

    // Mono output: the stereo delay, reverb, width and the voices' pan all make a stereo image, so render exactly the
    // stereo signal into a scratch buffer and fold it to (L+R)/2 (a centred source keeps the level of each stereo channel).
    const int n = host.getNumSamples();
    if (n == 0) return;
    if (monoWork.getNumSamples() < n) monoWork.setSize(2, n, false, false, true);   // only if a host sends more than it announced
    juce::AudioBuffer<float> work(monoWork.getArrayOfWritePointers(), 2, n);
    work.clear();
    processStereo(work, midiMessages);
    float* o = host.getWritePointer(0);
    const float* l = work.getReadPointer(0);
    const float* r = work.getReadPointer(1);
    for (int i = 0; i < n; ++i) o[i] = 0.5f * (l[i] + r[i]);
}

void UndertowAudioProcessor::processStereo(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    if (! tully::licence().ok()) { buffer.clear(); midiMessages.clear(); return; }   // not activated yet: silent

    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // tempo and mod wheel for the voices, host position for the pump
    double hostBpm = 120.0, hostPpq = -1.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
            hostPlaying = pos->getIsPlaying();
        }
    shared.bpm.store((float) hostBpm);
    for (const auto m : midiMessages)
    {
        const auto msg = m.getMessage();
        if (msg.isController() && msg.getControllerNumber() == 1)
            shared.modWheel.store((float) msg.getControllerValue() / 127.0f);
    }

    const bool monoMode = (int) apvts.getRawParameterValue(Params::polyphonyMode)->load() == 1;

    if (monoMode)
    {
        renderMonoBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    }
    else
    {
        synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
        // If the user switches mode mid-note, let any still-sounding mono
        // voice finish its release naturally rather than leaving it stuck.
        monoVoice.renderNextBlock(buffer, 0, buffer.getNumSamples());
    }

    const float drive = apvts.getRawParameterValue(Params::masterDrive)->load();
    const float gainDb = apvts.getRawParameterValue(Params::masterGain)->load();
    float gain = DspUtils::dbToGain(gainDb);
    if (apvts.getRawParameterValue(Params::proMaster)->load() > 0.5f && currentPreset >= 0)
        gain *= DspUtils::dbToGain(BPLevels::trimDb(currentPreset));   // PRO master: every preset lands at the same loudness (measured per preset)

    // Pre-effects drive/saturation stage.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        for (int s = 0; s < buffer.getNumSamples(); ++s)
        {
            float x = data[s];
            if (drive > 0.0f)
            {
                const float amount = 1.0f + drive * 4.0f;
                x = DspUtils::softClip(x * amount) / std::tanh(amount);
            }
            data[s] = x;
        }
    }

    const bool proOn = apvts.getRawParameterValue(Params::proMaster)->load() > 0.5f;

    // 2.7 master section, before the effects: bass enhancer, warmth, EQ, compressor, pump (each is bypassed at its neutral setting)
    {
        auto P = [this] (const char* id) { return apvts.getRawParameterValue(id)->load(); };
        BPFx::PreParams pp;
        const float fat = P(Params::fatten);
        pp.distType = (int) P(Params::distType); pp.distDrive = P(Params::distDrive); pp.distTone = P(Params::distTone); pp.distMix = P(Params::distMix);
        pp.eqLow = P(Params::eqLowGain);   pp.eqLowF = P(Params::eqLowFreq);
        pp.eqMid = P(Params::eqMidGain);   pp.eqMidF = P(Params::eqMidFreq);
        pp.eqHigh = P(Params::eqHighGain); pp.eqHighF = P(Params::eqHighFreq);
        pp.warmth = juce::jmin(1.0f, P(Params::warmth) + fat * 0.35f);
        pp.enhance = juce::jmin(1.0f, P(Params::bassEnhance) + fat * 0.30f);
        pp.compThresh = P(Params::compThreshold); pp.compRatio = P(Params::compRatio);
        pp.compAttackMs = P(Params::compAttack);  pp.compReleaseMs = P(Params::compRelease);
        pp.compMakeupDb = P(Params::compMakeup);  pp.compMix = P(Params::compMix);
        if (proOn)   // PRO master: a little warmth and bass harmonics, glue compression, wherever the preset does not already set its own
        {
            pp.warmth = juce::jmax(pp.warmth, 0.22f);
            pp.enhance = juce::jmax(pp.enhance, 0.30f);
            if (pp.compRatio <= 1.001f) { pp.compThresh = -16.0f; pp.compRatio = 3.0f; pp.compAttackMs = 2.0f; pp.compReleaseMs = 150.0f; pp.compMakeupDb = 3.0f; pp.compMix = 1.0f; }
        }
        pp.pumpAmount = P(Params::pumpAmount); pp.pumpRate = (int) P(Params::pumpRate); pp.pumpShape = P(Params::pumpShape);
        masterFx.processPre(buffer, pp, hostBpm, hostPpq, hostPlaying);
    }

    // Chorus
    if (apvts.getRawParameterValue(Params::chorusEnable)->load() > 0.5f)
    {
        chorus.setRate(apvts.getRawParameterValue(Params::chorusRate)->load());
        chorus.setDepth(apvts.getRawParameterValue(Params::chorusDepth)->load());
        chorus.setFeedback(apvts.getRawParameterValue(Params::chorusFeedback)->load());
        chorus.setMix(apvts.getRawParameterValue(Params::chorusMix)->load());
        chorus.setCentreDelay(7.0f);

        // juce::dsp::Chorus has scratch sized for the prepared block: hosts may send
        // larger blocks (offline bounce, some AU hosts), so feed it in chunks.
        juce::dsp::AudioBlock<float> block(buffer);
        for (size_t pos = 0; pos < block.getNumSamples(); pos += (size_t) chorusMaxBlock)
        {
            auto sub = block.getSubBlock (pos, juce::jmin ((size_t) chorusMaxBlock, block.getNumSamples() - pos));
            juce::dsp::ProcessContextReplacing<float> context(sub);
            chorus.process(context);
        }
    }

    // Delay
    if (buffer.getNumChannels() >= 2 && apvts.getRawParameterValue(Params::delayEnable)->load() > 0.5f)
    {
        float delayMs = apvts.getRawParameterValue(Params::delayTimeMs)->load();
        if (const float beats = Params::syncBeats((int) apvts.getRawParameterValue(Params::delaySync)->load()); beats > 0.0f)
            delayMs = juce::jlimit(1.0f, 1900.0f, beats * 60000.0f / (float) juce::jmax(20.0, hostBpm));   // tempo-synced
        delay.setParameters(delayMs,
                             apvts.getRawParameterValue(Params::delayFeedback)->load(),
                             apvts.getRawParameterValue(Params::delayMix)->load());

        auto* left = buffer.getWritePointer(0);
        auto* right = buffer.getWritePointer(1);
        delay.processBlock(left, right, buffer.getNumSamples());
    }

    // Reverb (Freeverb-based — room, shimmer/air, and width)
    if (apvts.getRawParameterValue(Params::reverbEnable)->load() > 0.5f)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize   = apvts.getRawParameterValue(Params::reverbRoom)->load();
        rp.damping    = apvts.getRawParameterValue(Params::reverbDamp)->load();
        const float wet = apvts.getRawParameterValue(Params::reverbWet)->load();
        // juce::dsp::Reverb scales wet by 3 and dry by 2 internally: these give real gains of `wet` and `1 - wet`
        // (2.4 and earlier set them directly, so switching the reverb on made the whole synth ~6 dB louder)
        rp.wetLevel   = wet / 3.0f;
        rp.dryLevel   = 0.5f * (1.0f - wet);
        rp.width      = apvts.getRawParameterValue(Params::reverbWidth)->load();
        rp.freezeMode = 0.0f;
        reverb.setParameters(rp);

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        reverb.process(ctx);
    }

    // stereo-safe width: lows centred below the Mono Below corner, width above it
    {
        BPFx::PostParams po;
        po.monoBelow = apvts.getRawParameterValue(Params::monoBelow)->load();
        if (proOn && po.monoBelow < 19.5f) po.monoBelow = 100.0f;      // PRO master: bass tight in the centre (mono-safe for clubs and vinyl)
        po.width = apvts.getRawParameterValue(Params::stereoWidth)->load();
        masterFx.processPost(buffer, po);
    }

    // Final output gain, then a safety clipper: untouched below -1 dBFS, peaks rounded off just under 0 dBFS
    // (2.4 and earlier could leave the plug-in at +1 dBFS on two held notes)
    // PRO master: the rounding starts lower (-6 dBFS) so spiky transients are tamed smoothly instead of just stopping at the ceiling
    const float knee = proOn ? 0.5f : 0.891f, room = 0.985f - knee;
    float blockPeak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        for (int s = 0; s < buffer.getNumSamples(); ++s)
        {
            float x = data[s] * gain;
            const float a = std::abs (x);
            blockPeak = juce::jmax (blockPeak, a);
            if (a > knee) x = std::copysign (knee + room * std::tanh ((a - knee) / room), x);
            data[s] = x;
        }
    }
    prePeak.store (juce::jmax (prePeak.load(), blockPeak));
}

juce::AudioProcessorEditor* UndertowAudioProcessor::createEditor()
{
    return new UndertowAudioProcessorEditor(*this);
}

void UndertowAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        // Stash the current preset index alongside the parameter state so the
        // selector shows the right name when the project reopens.
        state.setProperty("currentPreset", currentPreset, nullptr);
        if (auto xml = state.createXml())
            copyXmlToBinary(*xml, destData);
    }
}

void UndertowAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml(*xml);
            if (tree.hasProperty("currentPreset"))
                currentPreset = juce::jlimit (-1, (int) BPPresets::getAll().size() - 1,
                                              (int) tree.getProperty("currentPreset"));
            apvts.replaceState(tree);

            // projects saved before 2.7 know nothing of the PRO master: they must sound exactly as they did, so it goes off
            bool hasPro = false;
            for (auto* c : xml->getChildIterator())
                if (c->getStringAttribute("id") == Params::proMaster) hasPro = true;
            if (! hasPro)
                if (auto* pm = apvts.getParameter(Params::proMaster)) pm->setValueNotifyingHost(0.0f);
        }
    }
}

// --- Presets ---

int UndertowAudioProcessor::getNumBassPresets() const
{
    return (int) BPPresets::getAll().size();
}

juce::StringArray UndertowAudioProcessor::getBassPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : BPPresets::getAll())
        names.add(juce::String(p.name));
    return names;
}

juce::String UndertowAudioProcessor::getBassPresetCategory(int index) const
{
    const auto& all = BPPresets::getAll();
    if (index < 0 || index >= (int) all.size())
        return {};
    return juce::String(all[(size_t) index].category);
}

juce::String UndertowAudioProcessor::getBassPresetDescription(int index) const
{
    const auto& all = BPPresets::getAll();
    if (index < 0 || index >= (int) all.size())
        return {};
    return juce::String(all[(size_t) index].description);
}

void UndertowAudioProcessor::applyBassPreset(int index)
{
    const auto& all = BPPresets::getAll();
    if (index < 0 || index >= (int) all.size())
        return;

    // Reset every parameter to its default first, so presets are deterministic
    // regardless of what was dialled in before.
    // (the PRO master switch belongs to the instrument, not to a preset: loading a preset leaves it alone)
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p); rp == nullptr || rp->paramID != Params::proMaster)
            p->setValueNotifyingHost(p->getDefaultValue());

    // Apply this preset's overrides (real values converted to normalized).
    for (const auto& [id, value] : all[(size_t) index].params)
        if (auto* rp = apvts.getParameter(juce::String(id)))
            rp->setValueNotifyingHost(rp->convertTo0to1(value));

    currentPreset = index;
}

bool UndertowAudioProcessor::isBassPresetModified() const
{
    const auto& all = BPPresets::getAll();
    if (currentPreset < 0 || currentPreset >= (int) all.size())
        return false;

    // what applyBassPreset() would have set: every parameter at its default, then the preset's overrides
    std::map<juce::String, float> overrides;
    for (const auto& [id, value] : all[(size_t) currentPreset].params)
        overrides[juce::String (id)] = value;

    for (auto* p : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr || rp->paramID == Params::proMaster) continue;
        float expected = rp->getDefaultValue();
        const auto it = overrides.find (rp->paramID);
        if (it != overrides.end())
        {
            const auto range = rp->getNormalisableRange();
            expected = rp->convertTo0to1 (range.snapToLegalValue (it->second));
        }
        if (std::abs (rp->getValue() - expected) > 0.003f)
            return true;
    }
    return false;
}

// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UndertowAudioProcessor();
}
