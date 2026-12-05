#pragma once

#include "PluginProcessor.h"
#include "ThemeManager.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include <array>

class WinepressLookAndFeel : public juce::LookAndFeel_V4
{
public:
    WinepressLookAndFeel();

    void applyCurrentTheme();

    static juce::Font getGaramondFont (float height, bool isBold = false);
    static juce::Font getInterFont (float height, bool isBold = false);

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getAlertWindowMessageFont() override;
};

class WinepressKnob : public juce::Component
{
public:
    enum class AccentRole
    {
        Primary,
        Secondary,
        Deep,
        Neutral
    };

    WinepressKnob (juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& paramID,
                   const juce::String& labelText,
                   const juce::String& unitText,
                   AccentRole accentRole,
                   bool isPrimary = false,
                   bool compactMode = false);

    void refreshThemeColors();
    void resized() override;
    void paint (juce::Graphics& g) override;

private:
    juce::Slider slider;
    juce::Label nameLabel;
    juce::Label valueLabel;
    AccentRole role;
    juce::String unit;
    bool primary;
    bool compact;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    void updateValueText();
};

class WinepressOscToggle : public juce::ToggleButton
{
public:
    explicit WinepressOscToggle (const juce::String& labelText);
    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class WinepressAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit WinepressAudioProcessorEditor (WinepressAudioProcessor&);
    ~WinepressAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    WinepressAudioProcessor& audioProcessor;
    WinepressLookAndFeel winepressLnf;

    // Header Logo & Pop-up Theme Studio
    std::unique_ptr<juce::Drawable> logoSvg;
    juce::Colour currentLogoColour { juce::Colours::white };
    std::unique_ptr<ThemeEditorWindow> themeWindow;
    void openThemeEditorWindow();

    // Header Controls
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetSelector;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };

    juce::ComboBox   voiceModeSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceModeAttachment;

    juce::TextButton matrixToggleBtn { "MATRIX" };
    juce::TextButton drawerToggleBtn { "MORE" };
    bool isDrawerOpen = false;
    bool isMatrixView = false;

    // Oscillator Enable Toggles (Bottom-Right Top Sub-Card)
    WinepressOscToggle osc1Toggle { "1" };
    WinepressOscToggle osc2Toggle { "2" };
    WinepressOscToggle subToggle  { "SUB" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc1OnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2OnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subOnAttachment;

    // Bottom-Right Power & Master
    WinepressKnob acxKnob;
    WinepressKnob glideKnob;
    WinepressKnob masterKnob;
    juce::ComboBox voicingSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voicingAttachment;

    // Oscillator 1
    WinepressKnob osc1ShapeKnob;
    WinepressKnob osc1BiasKnob;
    WinepressKnob osc1LevelKnob;
    WinepressKnob osc1DriveKnob;

    // Oscillator 2 + Sub
    WinepressKnob osc2ShapeKnob;
    WinepressKnob osc2SemiKnob;
    WinepressKnob osc2DetuneKnob;
    WinepressKnob osc2BiasKnob;
    WinepressKnob osc2LevelKnob;
    WinepressKnob subLevelKnob;

    // ZDF / TPT Filter
    juce::ComboBox filterSlopeSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterSlopeAttachment;
    WinepressKnob cutoffKnob;
    WinepressKnob resKnob;
    WinepressKnob fltEnvKnob;
    WinepressKnob keyTrackKnob;

    // Amp & Filter Envelopes
    WinepressKnob ampAKnob, ampDKnob, ampSKnob, ampRKnob;
    WinepressKnob fltAKnob, fltDKnob, fltSKnob, fltRKnob;

    // Bottom Calibration Drawer Trimmers & Microtuning
    WinepressKnob spreadKnob;
    WinepressKnob toleranceKnob;
    WinepressKnob sagKnob;

    juce::TextButton   loadSclBtn     { "LOAD .SCL" };
    juce::TextButton   loadKbmBtn     { "LOAD .KBM" };
    juce::ToggleButton mtsToggleBtn   { "MTS-ESP" };
    juce::TextButton   resetTuningBtn { "12-TET" };
    std::unique_ptr<juce::FileChooser> tuningChooser;
    juce::Rectangle<int> tuningBoxArea;

    void openTuningFileChooser (bool isKbm);

    // Morphed Center Card: LFO 1 & LFO 2 + 4 CV-Slew Routing Nodes
    struct LfoUiGroup
    {
        juce::ToggleButton syncBtn { "SYNC" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAtt;
        juce::ComboBox syncDivBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncDivAtt;
        std::unique_ptr<WinepressKnob> rateKnob;
        std::unique_ptr<WinepressKnob> shapeKnob;
        std::unique_ptr<WinepressKnob> noiseKnob;
    };
    std::array<LfoUiGroup, 2> lfoGroups;

    struct NodeUiGroup
    {
        juce::ComboBox destBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> destAtt;
        std::unique_ptr<WinepressKnob> depthKnob;
        std::unique_ptr<WinepressKnob> slewKnob;
    };
    std::array<NodeUiGroup, 4> nodeGroups;

    // Layout Regions
    juce::Rectangle<int> logoArea;
    juce::Rectangle<int> osc1Area;
    juce::Rectangle<int> osc2Area;
    juce::Rectangle<int> centerCardArea;
    juce::Rectangle<int> filterArea;
    juce::Rectangle<int> envArea;
    juce::Rectangle<int> oscSwitchArea;
    juce::Rectangle<int> powerArea;
    juce::Rectangle<int> drawerArea;

    float smoothOutDb = -60.0f;

    void timerCallback() override;
    void refreshPresetSelector();
    void promptSavePreset();
    void toggleDrawer();
    void applyThemeToAllControls();
    void updateMatrixVisibility();
    void layoutMatrixControls();
    void drawCardFrame (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title);
    void drawCenterCard (juce::Graphics& g, juce::Rectangle<int> area);
    void drawLfoMiniWave (juce::Graphics& g, juce::Rectangle<float> box, int lfoIdx, juce::Colour accent);
    void drawCalibrationDrawer (juce::Graphics& g, juce::Rectangle<int> area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WinepressAudioProcessorEditor)
};