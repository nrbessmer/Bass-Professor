#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "BassProfessorLookAndFeel.h"
#include "PresetBrowser.h"

class UndertowAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit UndertowAudioProcessorEditor(UndertowAudioProcessor&);
    ~UndertowAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // for the screenshot / QA tools: switch tab, open or close the preset chooser
    void showTab(int index) { setActiveTab(index); }
    void showBrowser(bool show);

private:
    UndertowAudioProcessor& processor;
    BassProfessorLookAndFeel lnf;

    static constexpr int headerHeight = 92;
    static constexpr int tabStripH    = 46;
    static constexpr int numTabs      = 6;

    // ---- preset bar (header) ----------------------------------------------------------------------------------
    // the big name display: genre family > category, the preset name, and a quiet "edited" tag
    struct PresetDisplay : juce::Component, public juce::SettableTooltipClient
    {
        juce::String crumb, name, scope;
        bool edited = false;
        std::function<void()> onClick;
        void paint(juce::Graphics&) override;
        void mouseUp(const juce::MouseEvent& e) override { if (onClick && contains(e.getPosition())) onClick(); }
        void mouseEnter(const juce::MouseEvent&) override { hot = true; repaint(); }
        void mouseExit(const juce::MouseEvent&) override { hot = false; repaint(); }
        bool hot = false;
    };
    PresetDisplay presetDisplay;
    BPUI::ArrowButton prevButton { false };
    BPUI::ArrowButton nextButton { true };
    BPUI::StarButton  favButton;
    juce::TextButton  browseButton { "BROWSE" };
    juce::Label presetDescription;     // what the preset is, one line
    std::unique_ptr<BPUI::PresetBrowser> browser;

    void pickPreset(int index);
    void stepPreset(int delta);
    void refreshPresetBar();
    void timerCallback() override;
    int  shownPreset = -2;
    bool shownEdited = false, shownFav = false;
    juce::String shownScope;

    // ---- tabs --------------------------------------------------------------------------------------------------
    int activeTab = 0;
    juce::TextButton tabButtons[numTabs];
    juce::TextButton proButton { "PRO MASTER" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> proAttachment;
    void setActiveTab(int index);
    void updateControlVisibility();

    juce::Image logoImage, tullyImage;
    neon::BackdropCache backdrop;

    juce::HyperlinkButton emailLink { "info@tullyedmvibe.com",
                                      juce::URL ("mailto:info@tullyedmvibe.com") };

    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };

    struct Combo
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };

    struct Cell { Knob* knob = nullptr; Combo* combo = nullptr; Toggle* toggle = nullptr; };

    struct Section
    {
        juce::String title;
        int cols = 3;                              // controls per row inside the panel
        juce::Rectangle<int> bounds;
        std::vector<Cell> cells;                   // in reading order
        std::function<bool()> isActive;            // false = this part of the sound is not in use right now (drawn dimmed)
        bool dimmed = false;
        int gridRows() const { return ((int) cells.size() + cols - 1) / juce::jmax(1, cols); }
    };

    std::vector<std::unique_ptr<Knob>> allKnobs;
    std::vector<std::unique_ptr<Combo>> allCombos;
    std::vector<std::unique_ptr<Toggle>> allToggles;
    std::vector<std::unique_ptr<Section>> sections;
    std::vector<std::vector<std::vector<Section*>>> tabRows;   // tab -> rows -> sections

    void addKnob(Section& section, const juce::String& paramID, const juce::String& labelText, const juce::String& tip = {});
    void addCombo(Section& section, const juce::String& paramID, const juce::String& labelText, const juce::String& tip = {});
    void addToggle(Section& section, const juce::String& paramID, const juce::String& labelText, const juce::String& tip = {});
    Section& addSection(const juce::String& title, int cols);
    void updateDimming();
    float param(const char* id) const { return processor.apvts.getRawParameterValue(id)->load(); }

    juce::TooltipWindow tooltipWindow { this, 450 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UndertowAudioProcessorEditor)
};
