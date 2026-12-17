#pragma once
#include "Presets.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "SynthSound.h"
#include "SynthVoice.h"
#include "DSP/StereoDelay.h"
#include "DSP/Shared.h"
#include "DSP/MasterFx.h"

class UndertowAudioProcessor : public juce::AudioProcessor
{
public:
    UndertowAudioProcessor();
    ~UndertowAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    // the presets in the host's own preset menu too (2.5)
    int getNumPrograms() override { return juce::jmax (1, (int) BPPresets::getAll().size()); }
    int getCurrentProgram() override { return juce::jmax (0, currentPreset); }
    void setCurrentProgram (int i) override { if (juce::isPositiveAndBelow (i, (int) BPPresets::getAll().size()) && i != currentPreset) applyBassPreset (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, (int) BPPresets::getAll().size()) ? juce::String (BPPresets::getAll()[(size_t) i].name) : juce::String(); }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // --- Presets ---
    int getNumBassPresets() const;
    juce::StringArray getBassPresetNames() const;
    juce::String getBassPresetCategory(int index) const;
    juce::String getBassPresetDescription(int index) const;
    void applyBassPreset(int index);
    int getCurrentBassPreset() const { return currentPreset; }
    // true when a control has been moved since the current preset was loaded (the editor shows "edited")
    bool isBassPresetModified() const;

    // QA: the highest level seen just before the output rounding since the last call (linear)
    float takePrePeak() { return prePeak.exchange (0.0f); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static constexpr int numVoices = 8;
    std::atomic<float> prePeak { 0.0f };
    BPShared shared;                 // tempo + mod wheel, read by every voice
    BPFx::MasterFx masterFx;
    juce::Synthesiser synth;

    // Mono mode bypasses juce::Synthesiser's voice-allocation entirely and
    // drives this single dedicated voice directly, with hand-rolled
    // last-note-priority + glide/legato handling. See handleMonoMidi().
    UndertowVoice monoVoice;
    std::vector<std::pair<int, float>> heldNotes; // (midiNote, velocity), most recent at back

    void processStereo(juce::AudioBuffer<float>&, juce::MidiBuffer&);   // the whole voice + FX chain, always on a 2-channel buffer
    juce::AudioBuffer<float> monoWork;   // 2-channel scratch: a mono output is rendered in stereo, then folded to (L+R)/2

    void applyMonoMidiEvent(const juce::MidiMessage& msg);
    void renderMonoBlock(juce::AudioBuffer<float>& buffer,
                         const juce::MidiBuffer& midiMessages,
                         int startSample, int numSamples);

    juce::dsp::Chorus<float> chorus;
    int chorusMaxBlock = 512;
    StereoDelay delay;
    juce::dsp::Reverb reverb;

    int currentPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UndertowAudioProcessor)
};
