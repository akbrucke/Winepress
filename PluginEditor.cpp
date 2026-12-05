#include "PluginEditor.h"
#include <cmath>

namespace WinepressThemes
{
    static const WinepressThemeColors kPinotNoirTheme {
        juce::Colour::fromString ("FF0C090A"),
        juce::Colour::fromString ("FF190E12"),
        juce::Colour::fromString ("FF211117"),
        juce::Colour::fromString ("FF3B1D27"),
        juce::Colour::fromString ("FF2B151D"),
        juce::Colour::fromString ("FFE2E5EA"),
        juce::Colour::fromString ("FF989CA6"),
        juce::Colour::fromString ("FF9E1B3B"),
        juce::Colour::fromString ("FFD43D63"),
        juce::Colour::fromString ("FFE59A4C")
    };

    static const WinepressThemeColors kWhiteWineTheme {
        juce::Colour::fromString ("FFF3EFE6"),
        juce::Colour::fromString ("FFE8E2D4"),
        juce::Colour::fromString ("FFDFD8C7"),
        juce::Colour::fromString ("FFBFC3B0"),
        juce::Colour::fromString ("FFD5D8C7"),
        juce::Colour::fromString ("FF1E241C"),
        juce::Colour::fromString ("FF5C6558"),
        juce::Colour::fromString ("FF386628"),
        juce::Colour::fromString ("FF4E8537"),
        juce::Colour::fromString ("FFB87A24")
    };

    static WinepressThemeColors gCurrentTheme = kPinotNoirTheme;
    static juce::String gCurrentThemeName = "Pinot Noir";
    static bool gInitialized = false;

    juce::File getThemesDirectory()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                       .getChildFile ("VST3 Presets")
                       .getChildFile ("Hanging Puppet Audio")
                       .getChildFile ("Winepress")
                       .getChildFile ("Themes");
        if (! dir.exists())
            dir.createDirectory();
        return dir;
    }

    bool saveThemeToFile (const juce::File& file, const juce::String& themeName, const WinepressThemeColors& c)
    {
        auto xml = std::make_unique<juce::XmlElement> ("WinepressTheme");
        xml->setAttribute ("name", themeName);

        auto addCol = [&xml] (const char* id, juce::Colour col)
        {
            auto* el = xml->createNewChildElement ("Color");
            el->setAttribute ("id", id);
            el->setAttribute ("value", col.toString());
        };

        addCol ("bgCanvas",        c.bgCanvas);
        addCol ("panelCard",       c.panelCard);
        addCol ("drawerCard",      c.drawerCard);
        addCol ("borderLine",      c.borderLine);
        addCol ("scopeGrid",       c.scopeGrid);
        addCol ("textPrimary",     c.textPrimary);
        addCol ("textMuted",       c.textMuted);
        addCol ("accentDeep",      c.accentDeep);
        addCol ("accentPrimary",   c.accentPrimary);
        addCol ("accentSecondary", c.accentSecondary);

        return xml->writeTo (file);
    }

    bool loadThemeFromFile (const juce::File& file, WinepressThemeColors& outColors, juce::String& outName)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName ("WinepressTheme"))
            return false;

        outColors = kPinotNoirTheme;
        outName = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());

        for (auto* child : xml->getChildIterator())
        {
            if (! child->hasTagName ("Color"))
                continue;

            const auto id  = child->getStringAttribute ("id");
            const auto hex = child->getStringAttribute ("value").trim();
            if (hex.isEmpty())
                continue;

            const auto col = hex.startsWithChar ('#')
                           ? juce::Colour::fromString ("FF" + hex.substring (1))
                           : juce::Colour::fromString (hex.length() == 6 ? ("FF" + hex) : hex);

            if      (id == "bgCanvas")        outColors.bgCanvas        = col;
            else if (id == "panelCard")       outColors.panelCard       = col;
            else if (id == "drawerCard")      outColors.drawerCard      = col;
            else if (id == "borderLine")      outColors.borderLine      = col;
            else if (id == "scopeGrid")       outColors.scopeGrid       = col;
            else if (id == "textPrimary")     outColors.textPrimary     = col;
            else if (id == "textMuted")       outColors.textMuted       = col;
            else if (id == "accentDeep")      outColors.accentDeep      = col;
            else if (id == "accentPrimary")   outColors.accentPrimary   = col;
            else if (id == "accentSecondary") outColors.accentSecondary = col;
        }
        return true;
    }

    void ensureDefaultThemesExist()
    {
        const auto dir = getThemesDirectory();
        const auto pinotFile = dir.getChildFile ("Pinot Noir.xml");
        const auto whiteFile = dir.getChildFile ("White Wine.xml");

        if (! pinotFile.existsAsFile())
            saveThemeToFile (pinotFile, "Pinot Noir", kPinotNoirTheme);
        if (! whiteFile.existsAsFile())
            saveThemeToFile (whiteFile, "White Wine", kWhiteWineTheme);
    }

    void persistActiveThemeName (const juce::String& name)
    {
        const auto stateFile = getThemesDirectory().getChildFile ("active_theme.txt");
        stateFile.replaceWithText (name);
    }

    void initializeIfNeeded()
    {
        if (gInitialized)
            return;
        gInitialized = true;

        ensureDefaultThemesExist();
        const auto stateFile = getThemesDirectory().getChildFile ("active_theme.txt");
        if (stateFile.existsAsFile())
        {
            const auto savedName = stateFile.loadFileAsString().trim();
            if (savedName.isNotEmpty() && loadThemeByName (savedName))
                return;
        }
        gCurrentTheme = kPinotNoirTheme;
        gCurrentThemeName = "Pinot Noir";
    }

    const WinepressThemeColors& getCurrent()
    {
        initializeIfNeeded();
        return gCurrentTheme;
    }

    void setCurrent (const WinepressThemeColors& colors, const juce::String& name)
    {
        initializeIfNeeded();
        gCurrentTheme = colors;
        if (name.isNotEmpty())
            gCurrentThemeName = name;
    }

    juce::String getCurrentName()
    {
        initializeIfNeeded();
        return gCurrentThemeName;
    }

    bool isLightTheme()
    {
        return getCurrent().bgCanvas.getPerceivedBrightness() > 0.5f;
    }

    juce::StringArray getAvailableThemeNames()
    {
        initializeIfNeeded();
        juce::StringArray names;
        for (const auto& f : getThemesDirectory().findChildFiles (juce::File::findFiles, false, "*.xml"))
            names.add (f.getFileNameWithoutExtension());
        names.sort (true);
        return names;
    }

    bool loadThemeByName (const juce::String& name)
    {
        const auto file = getThemesDirectory().getChildFile (name + ".xml");
        WinepressThemeColors loaded;
        juce::String loadedName;
        if (file.existsAsFile() && loadThemeFromFile (file, loaded, loadedName))
        {
            gCurrentTheme = loaded;
            gCurrentThemeName = loadedName;
            persistActiveThemeName (loadedName);
            return true;
        }
        return false;
    }

    bool importThemeFile (const juce::File& sourceFile, juce::String& importedName)
    {
        WinepressThemeColors importedColors;
        if (! loadThemeFromFile (sourceFile, importedColors, importedName))
            return false;

        const auto safeName = juce::File::createLegalFileName (importedName.isNotEmpty()
                                                               ? importedName
                                                               : sourceFile.getFileNameWithoutExtension());
        const auto destFile = getThemesDirectory().getChildFile (safeName + ".xml");
        if (! saveThemeToFile (destFile, safeName, importedColors))
            return false;

        importedName = safeName;
        gCurrentTheme = importedColors;
        gCurrentThemeName = safeName;
        persistActiveThemeName (safeName);
        return true;
    }
}

juce::Font WinepressLookAndFeel::getGaramondFont (float height, bool isBold)
{
    static const juce::Typeface::Ptr garamondTypeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::EBGaramond_ttf, BinaryData::EBGaramond_ttfSize);

    auto options = juce::FontOptions (garamondTypeface).withHeight (height);
    if (isBold)
        options = options.withStyle ("Bold");

    return juce::Font (options);
}

juce::Font WinepressLookAndFeel::getInterFont (float height, bool isBold)
{
    static const juce::Typeface::Ptr interTypeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::Inter_ttf, BinaryData::Inter_ttfSize);

    auto options = juce::FontOptions (interTypeface).withHeight (height);
    if (isBold)
        options = options.withStyle ("Bold");

    return juce::Font (options);
}

WinepressLookAndFeel::WinepressLookAndFeel()
{
    applyCurrentTheme();
}

void WinepressLookAndFeel::applyCurrentTheme()
{
    const auto& t = WinepressThemes::getCurrent();

    setColour (juce::TextButton::textColourOffId, t.textPrimary);
    setColour (juce::TextButton::textColourOnId, t.textPrimary);
    setColour (juce::ComboBox::textColourId, t.textPrimary);
    setColour (juce::ComboBox::outlineColourId, t.borderLine);
    setColour (juce::Label::textColourId, t.textPrimary);
    setColour (juce::AlertWindow::backgroundColourId, t.panelCard);
    setColour (juce::AlertWindow::textColourId, t.textPrimary);
    setColour (juce::AlertWindow::outlineColourId, t.accentPrimary);
    setColour (juce::PopupMenu::backgroundColourId, t.panelCard);
    setColour (juce::PopupMenu::textColourId, t.textPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accentDeep.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, t.textPrimary);
}

void WinepressLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider& slider)
{
    const auto& t = WinepressThemes::getCurrent();
    const float radius  = std::min (width, height) * 0.5f - 3.5f;
    const float centreX = x + width * 0.5f;
    const float centreY = y + height * 0.5f;
    const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    g.setColour (t.bgCanvas);
    g.fillEllipse (centreX - radius + 3.0f, centreY - radius + 3.0f,
                   (radius - 3.0f) * 2.0f, (radius - 3.0f) * 2.0f);

    g.setColour (t.textMuted.withAlpha (0.32f));
    g.drawEllipse (centreX - radius + 3.0f, centreY - radius + 3.0f,
                   (radius - 3.0f) * 2.0f, (radius - 3.0f) * 2.0f, 1.0f);

    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (WinepressThemes::isLightTheme() ? t.borderLine.darker (0.08f) : t.borderLine.brighter (0.25f));
    g.strokePath (bgArc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (slider.isEnabled())
    {
        juce::Path valArc;
        valArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Path pointer;
    const float innerR = radius * 0.30f;
    const float outerR = radius - 3.0f;
    pointer.startNewSubPath (centreX + innerR * std::sin (angle), centreY - innerR * std::cos (angle));
    pointer.lineTo          (centreX + outerR * std::sin (angle), centreY - outerR * std::cos (angle));

    g.setColour (t.textPrimary);
    g.strokePath (pointer, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void WinepressLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox& box)
{
    const auto& t = WinepressThemes::getCurrent();
    auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);

    g.setColour (t.bgCanvas);
    g.fillRoundedRectangle (bounds, 4.5f);

    g.setColour (box.hasKeyboardFocus (true) ? t.accentPrimary
                                             : (WinepressThemes::isLightTheme() ? t.borderLine.darker (0.10f) : t.borderLine.brighter (0.2f)));
    g.drawRoundedRectangle (bounds, 4.5f, 1.0f);

    const float arrowX = width - 11.0f;
    const float arrowY = height * 0.5f;
    juce::Path p;
    p.startNewSubPath (arrowX - 3.0f, arrowY - 1.5f);
    p.lineTo          (arrowX,        arrowY + 1.8f);
    p.lineTo          (arrowX + 3.0f, arrowY - 1.5f);
    g.setColour (t.textMuted);
    g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void WinepressLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    const auto& t = WinepressThemes::getCurrent();
    label.setColour (juce::Label::textColourId, t.textPrimary);
    label.setBounds (6, 0, box.getWidth() - 18, box.getHeight());
    label.setFont (getInterFont (box.getHeight() < 22 ? 10.2f : 11.2f, true));
    label.setJustificationType (juce::Justification::centredLeft);
}

void WinepressLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted, bool)
{
    const auto& t = WinepressThemes::getCurrent();
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    g.setColour (on ? t.accentDeep.withAlpha (WinepressThemes::isLightTheme() ? 0.24f : 0.42f) : t.bgCanvas);
    g.fillRoundedRectangle (bounds, 4.5f);

    g.setColour (on ? t.accentPrimary
                    : (shouldDrawButtonAsHighlighted ? t.textMuted
                                                     : (WinepressThemes::isLightTheme() ? t.borderLine.darker (0.10f) : t.borderLine.brighter (0.2f))));
    g.drawRoundedRectangle (bounds, 4.5f, on ? 1.2f : 1.0f);

    g.setColour (on ? t.textPrimary : t.textMuted);
    g.setFont (getInterFont (9.8f, true));
    g.drawText (button.getButtonText(), bounds, juce::Justification::centred);
}

void WinepressLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour&,
                                                 bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    const auto& t = WinepressThemes::getCurrent();
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = button.getToggleState();

    const auto hoverBg = WinepressThemes::isLightTheme() ? t.panelCard.darker (0.06f) : t.panelCard.brighter (0.14f);
    const auto activeBg = t.accentDeep.withAlpha (WinepressThemes::isLightTheme() ? 0.24f : 0.45f);

    g.setColour ((shouldDrawButtonAsDown || toggled) ? activeBg
                                                     : (shouldDrawButtonAsHighlighted ? hoverBg : t.bgCanvas));
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour ((shouldDrawButtonAsHighlighted || toggled) ? t.accentPrimary
                                                            : (WinepressThemes::isLightTheme() ? t.borderLine.darker (0.10f) : t.borderLine.brighter (0.2f)));
    g.drawRoundedRectangle (bounds, 5.0f, 1.1f);
}

juce::Font WinepressLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return getInterFont (10.5f, true); }
juce::Font WinepressLookAndFeel::getPopupMenuFont()                           { return getInterFont (11.5f, false); }
juce::Font WinepressLookAndFeel::getAlertWindowMessageFont()                  { return getInterFont (12.0f, false); }

//==============================================================================
WinepressKnob::WinepressKnob (juce::AudioProcessorValueTreeState& apvts,
                              const juce::String& paramID,
                              const juce::String& labelText,
                              const juce::String& unitText,
                              AccentRole accentRole,
                              bool isPrimary,
                              bool compactMode)
    : role (accentRole), unit (unitText), primary (isPrimary), compact (compactMode)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setMouseDragSensitivity (160);
    slider.onValueChange = [this] { updateValueText(); };
    addAndMakeVisible (slider);

    nameLabel.setText (labelText, juce::dontSendNotification);
    nameLabel.setJustificationType (juce::Justification::centred);
    nameLabel.setFont (WinepressLookAndFeel::getInterFont (compact ? 9.5f : (primary ? 10.8f : 10.0f), true));
    addAndMakeVisible (nameLabel);

    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setFont (WinepressLookAndFeel::getInterFont (compact ? 9.8f : (primary ? 11.4f : 10.4f), true));
    valueLabel.setEditable (false, true, false);
    valueLabel.onTextChange = [this]
    {
        const double typed = valueLabel.getText().getDoubleValue();
        slider.setValue (typed, juce::sendNotificationSync);
        updateValueText();
    };
    addAndMakeVisible (valueLabel);

    refreshThemeColors();

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);
    updateValueText();
}

void WinepressKnob::refreshThemeColors()
{
    const auto& t = WinepressThemes::getCurrent();
    juce::Colour c = t.accentPrimary;
    switch (role)
    {
        case AccentRole::Primary:   c = t.accentPrimary;   break;
        case AccentRole::Secondary: c = t.accentSecondary; break;
        case AccentRole::Deep:      c = t.accentDeep;      break;
        case AccentRole::Neutral:   c = t.textPrimary;     break;
    }

    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    nameLabel.setColour (juce::Label::textColourId, t.textMuted);
    valueLabel.setColour (juce::Label::textColourId, t.textPrimary);
}

void WinepressKnob::updateValueText()
{
    const double val = slider.getValue();
    if (unit == "Hz" && val >= 1000.0)
    {
        valueLabel.setText (juce::String (val / 1000.0, 2) + "k", juce::dontSendNotification);
        return;
    }

    int decimals = 1;
    if (unit == "Hz" || unit == "%" || unit == "st" || (unit == "ms" && val >= 10.0))
        decimals = 0;
    else if (unit == "s")
        decimals = (val < 0.1) ? 3 : 2;
    else if (unit == "Hz")
        decimals = (val < 10.0) ? 2 : 1;

    juce::String txt (val, decimals);
    if ((unit == "dB" || unit == "st" || unit == "ct") && val > 0.005)
        txt = "+" + txt;

    valueLabel.setText (txt + (unit.isEmpty() ? "" : (" " + unit)), juce::dontSendNotification);
}

void WinepressKnob::paint (juce::Graphics&) {}

void WinepressKnob::resized()
{
    auto b = getLocalBounds();
    const int nameH = compact ? 13 : 15;
    const int valH  = compact ? 14 : 16;
    const int pad   = compact ? 0 : 1;

    const int availW   = std::max (12, b.getWidth() - pad * 2);
    const int availH   = std::max (12, b.getHeight() - nameH - valH - pad * 2);
    const int knobSize = std::min (availW, availH);

    const int totalH = nameH + knobSize + valH;
    auto stack = b.withSizeKeepingCentre (b.getWidth(), std::min (b.getHeight(), totalH));

    nameLabel.setBounds  (stack.removeFromTop (nameH));
    valueLabel.setBounds (stack.removeFromBottom (valH));
    slider.setBounds     (stack.withSizeKeepingCentre (knobSize, knobSize));
}

//==============================================================================
WinepressOscToggle::WinepressOscToggle (const juce::String& labelText)
    : juce::ToggleButton (labelText)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void WinepressOscToggle::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool)
{
    const auto& t = WinepressThemes::getCurrent();
    const bool on = getToggleState();
    auto bounds = getLocalBounds().toFloat();

    constexpr float circleD = 15.0f;
    const float circleX = bounds.getX() + 2.0f;
    const float circleY = bounds.getCentreY() - circleD * 0.5f;
    juce::Rectangle<float> dot (circleX, circleY, circleD, circleD);

    g.setColour (t.bgCanvas);
    g.fillEllipse (dot);
    g.setColour (on ? t.accentPrimary
                    : (shouldDrawButtonAsHighlighted ? t.textMuted
                                                     : (WinepressThemes::isLightTheme() ? t.borderLine.darker (0.12f) : t.borderLine.brighter (0.22f))));
    g.drawEllipse (dot, 1.3f);

    if (on)
    {
        g.setColour (t.accentPrimary.withAlpha (0.28f));
        g.fillEllipse (dot.reduced (1.5f));
        g.setColour (t.accentPrimary);
        g.fillEllipse (dot.reduced (3.8f));
    }

    auto textRect = bounds.withTrimmedLeft (circleD + 7.0f);
    g.setColour (on ? t.textPrimary : t.textMuted);
    g.setFont (WinepressLookAndFeel::getInterFont (10.5f, true));
    g.drawText (getButtonText(), textRect, juce::Justification::centredLeft);
}

//==============================================================================
WinepressAudioProcessorEditor::WinepressAudioProcessorEditor (WinepressAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      acxKnob       (p.apvts, "variac",         "AC-X",       "V",  WinepressKnob::AccentRole::Secondary, true),
      glideKnob     (p.apvts, "glide",          "GLIDE",      "s",  WinepressKnob::AccentRole::Neutral,   false),
      masterKnob    (p.apvts, "masterGain",     "MASTER",     "dB", WinepressKnob::AccentRole::Primary,   false),
      osc1ShapeKnob (p.apvts, "osc1Shape",      "SHAPE",      "%",  WinepressKnob::AccentRole::Primary,   true),
      osc1BiasKnob  (p.apvts, "osc1Bias",       "GRID BIAS",  "%",  WinepressKnob::AccentRole::Secondary, false),
      osc1LevelKnob (p.apvts, "osc1Level",      "LEVEL",      "%",  WinepressKnob::AccentRole::Neutral,   false),
      osc1DriveKnob (p.apvts, "osc1Drive",      "DRIVE",      "%",  WinepressKnob::AccentRole::Deep,      false),
      osc2ShapeKnob (p.apvts, "osc2Shape",      "SHAPE",      "%",  WinepressKnob::AccentRole::Primary,   true),
      osc2SemiKnob  (p.apvts, "osc2Semi",       "SEMI",       "st", WinepressKnob::AccentRole::Neutral,   false),
      osc2DetuneKnob(p.apvts, "osc2Detune",     "DETUNE",     "ct", WinepressKnob::AccentRole::Neutral,   false),
      osc2BiasKnob  (p.apvts, "osc2Bias",       "GRID BIAS",  "%",  WinepressKnob::AccentRole::Secondary, false),
      osc2LevelKnob (p.apvts, "osc2Level",      "LEVEL",      "%",  WinepressKnob::AccentRole::Neutral,   false),
      subLevelKnob  (p.apvts, "subLevel",       "SUB",        "%",  WinepressKnob::AccentRole::Deep,      false),
      cutoffKnob    (p.apvts, "filterCutoff",   "CUTOFF",     "Hz", WinepressKnob::AccentRole::Primary,   true),
      resKnob       (p.apvts, "filterRes",      "RESONANCE",  "%",  WinepressKnob::AccentRole::Secondary, true),
      fltEnvKnob    (p.apvts, "filterEnvAmt",   "ENV AMT",    "%",  WinepressKnob::AccentRole::Neutral,   false),
      keyTrackKnob  (p.apvts, "filterKeyTrack", "KEY TRACK",  "%",  WinepressKnob::AccentRole::Neutral,   false),
      ampAKnob      (p.apvts, "ampAttack",      "A",          "s",  WinepressKnob::AccentRole::Primary,   false),
      ampDKnob      (p.apvts, "ampDecay",       "D",          "s",  WinepressKnob::AccentRole::Primary,   false),
      ampSKnob      (p.apvts, "ampSustain",     "S",          "%",  WinepressKnob::AccentRole::Primary,   false),
      ampRKnob      (p.apvts, "ampRelease",     "R",          "s",  WinepressKnob::AccentRole::Primary,   false),
      fltAKnob      (p.apvts, "fltAttack",      "A",          "s",  WinepressKnob::AccentRole::Secondary, false),
      fltDKnob      (p.apvts, "fltDecay",       "D",          "s",  WinepressKnob::AccentRole::Secondary, false),
      fltSKnob      (p.apvts, "fltSustain",     "S",          "%",  WinepressKnob::AccentRole::Secondary, false),
      fltRKnob      (p.apvts, "fltRelease",     "R",          "s",  WinepressKnob::AccentRole::Secondary, false),
      spreadKnob    (p.apvts, "voiceSpread",    "VOICE SPREAD",   "%", WinepressKnob::AccentRole::Primary,   false),
      toleranceKnob (p.apvts, "compTolerance",  "COMP TOLERANCE", "%", WinepressKnob::AccentRole::Secondary, false),
      sagKnob       (p.apvts, "rectifierSag",   "RECTIFIER SAG",  "%", WinepressKnob::AccentRole::Deep,      false)
{
    setLookAndFeel (&winepressLnf);

    prevPresetBtn.onClick = [this] { audioProcessor.presetManager.loadPreviousPreset(); refreshPresetSelector(); };
    nextPresetBtn.onClick = [this] { audioProcessor.presetManager.loadNextPreset(); refreshPresetSelector(); };
    savePresetBtn.onClick = [this] { promptSavePreset(); };

    presetSelector.setTextWhenNothingSelected ("Init / Custom");
    presetSelector.onChange = [this]
    {
        const int selectedId = presetSelector.getSelectedId();
        if (selectedId > 0)
            audioProcessor.presetManager.loadPreset (selectedId - 1);
    };

    voiceModeSelector.addItemList ({ "8 Voices", "16 Voices" }, 1);
    voiceModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        p.apvts, "voiceMode", voiceModeSelector);

    matrixToggleBtn.setClickingTogglesState (true);
    matrixToggleBtn.onClick = [this]
    {
        isMatrixView = matrixToggleBtn.getToggleState();
        updateMatrixVisibility();
        repaint();
    };

    drawerToggleBtn.setClickingTogglesState (true);
    drawerToggleBtn.onClick = [this] { toggleDrawer(); };

    for (auto* c : std::initializer_list<juce::Component*> {
             &prevPresetBtn, &presetSelector, &nextPresetBtn, &savePresetBtn,
             &voiceModeSelector, &matrixToggleBtn, &drawerToggleBtn })
    {
        addAndMakeVisible (c);
    }
    refreshPresetSelector();

    // Oscillator Mute/Enable Circular Switches
    osc1OnAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "osc1On", osc1Toggle);
    osc2OnAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "osc2On", osc2Toggle);
    subOnAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "subOn",  subToggle);
    addAndMakeVisible (osc1Toggle);
    addAndMakeVisible (osc2Toggle);
    addAndMakeVisible (subToggle);

    filterSlopeSelector.addItemList ({ "12 dB", "24 dB" }, 1);
    filterSlopeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        p.apvts, "filterSlope", filterSlopeSelector);
    addAndMakeVisible (filterSlopeSelector);

    voicingSelector.addItemList ({ "New", "Aged" }, 1);
    voicingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        p.apvts, "outputVoicing", voicingSelector);
    addAndMakeVisible (voicingSelector);

    for (auto* k : { &acxKnob, &glideKnob, &masterKnob,
                     &osc1ShapeKnob, &osc1BiasKnob, &osc1LevelKnob, &osc1DriveKnob,
                     &osc2ShapeKnob, &osc2SemiKnob, &osc2DetuneKnob, &osc2BiasKnob, &osc2LevelKnob, &subLevelKnob,
                     &cutoffKnob, &resKnob, &fltEnvKnob, &keyTrackKnob,
                     &ampAKnob, &ampDKnob, &ampSKnob, &ampRKnob,
                     &fltAKnob, &fltDKnob, &fltSKnob, &fltRKnob })
    {
        addAndMakeVisible (k);
    }

    // Morphed Matrix Card Controls (LFO 1 & 2 + 4 CV-Slew Nodes)
    const juce::StringArray syncDivs { "1/1", "1/2", "1/4D", "1/4", "1/8D", "1/8", "1/8T", "1/16" };
    for (int i = 0; i < 2; ++i)
    {
        const auto prefix = "lfo" + juce::String (i + 1);
        auto& grp = lfoGroups[static_cast<size_t> (i)];
        const auto role = (i == 0) ? WinepressKnob::AccentRole::Primary : WinepressKnob::AccentRole::Secondary;

        grp.syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            p.apvts, prefix + "Sync", grp.syncBtn);
        grp.syncBtn.onClick = [this] { updateMatrixVisibility(); };

        grp.syncDivBox.addItemList (syncDivs, 1);
        grp.syncDivAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            p.apvts, prefix + "SyncDiv", grp.syncDivBox);

        grp.rateKnob  = std::make_unique<WinepressKnob> (p.apvts, prefix + "Rate",  "RATE",  "Hz", role, false, true);
        grp.shapeKnob = std::make_unique<WinepressKnob> (p.apvts, prefix + "Shape", "SHAPE", "%",  role, false, true);
        grp.noiseKnob = std::make_unique<WinepressKnob> (p.apvts, prefix + "Noise", "NOISE", "%",  WinepressKnob::AccentRole::Neutral, false, true);

        addChildComponent (grp.syncBtn);
        addChildComponent (grp.syncDivBox);
        addChildComponent (*grp.rateKnob);
        addChildComponent (*grp.shapeKnob);
        addChildComponent (*grp.noiseKnob);
    }

    const juce::StringArray destNames {
        "Off", "Osc 1 Pitch", "Osc 2 Pitch", "All Pitch",
        "Osc 1 Shape", "Osc 2 Shape", "Osc 1 Bias", "Osc 2 Bias",
        "Filter Cutoff", "Filter Res", "Amp Level", "Voice Spread"
    };
    const char* nodeTags[4] = { "1A", "1B", "2A", "2B" };
    for (int n = 0; n < 4; ++n)
    {
        const auto prefix = "mod" + juce::String (nodeTags[n]);
        auto& node = nodeGroups[static_cast<size_t> (n)];
        const auto role = (n < 2) ? WinepressKnob::AccentRole::Primary : WinepressKnob::AccentRole::Secondary;

        node.destBox.addItemList (destNames, 1);
        node.destAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            p.apvts, prefix + "Dest", node.destBox);

        node.depthKnob = std::make_unique<WinepressKnob> (p.apvts, prefix + "Depth", "DEPTH", "%",  role, false, true);
        node.slewKnob  = std::make_unique<WinepressKnob> (p.apvts, prefix + "Slew",  "SLEW",  "ms", WinepressKnob::AccentRole::Neutral, false, true);

        addChildComponent (node.destBox);
        addChildComponent (*node.depthKnob);
        addChildComponent (*node.slewKnob);
    }

    loadSclBtn.onClick = [this] { openTuningFileChooser (false); };
    loadKbmBtn.onClick = [this] { openTuningFileChooser (true); };

    mtsToggleBtn.setToggleState (audioProcessor.microtuning.isMtsEnabled(), juce::dontSendNotification);
    mtsToggleBtn.onClick = [this]
    {
        audioProcessor.microtuning.setMtsEnabled (mtsToggleBtn.getToggleState());
        repaint();
    };

    resetTuningBtn.onClick = [this]
    {
        audioProcessor.microtuning.resetTo12TET();
        repaint();
    };

    for (auto* trim : std::initializer_list<juce::Component*> {
             &spreadKnob, &toleranceKnob, &sagKnob,
             &loadSclBtn, &loadKbmBtn, &mtsToggleBtn, &resetTuningBtn })
    {
        addChildComponent (trim);
    }

    logoSvg = juce::Drawable::createFromImageData (BinaryData::WinepressLogo_svg,
                                               BinaryData::WinepressLogo_svgSize);
    applyThemeToAllControls();

    isDrawerOpen = audioProcessor.isDrawerOpen;
    drawerToggleBtn.setToggleState (isDrawerOpen, juce::dontSendNotification);
    for (auto* trim : std::initializer_list<juce::Component*> {
            &spreadKnob, &toleranceKnob, &sagKnob,
            &loadSclBtn, &loadKbmBtn, &mtsToggleBtn, &resetTuningBtn })
    {
        trim->setVisible (isDrawerOpen);
    }

    constexpr int drawerDelta = 126;
    const int initH = isDrawerOpen ? (580 + drawerDelta) : 580;

    setResizable (true, true);
    setResizeLimits (980, initH, 1680, 1040 + (isDrawerOpen ? drawerDelta : 0));
    setSize (980, initH);

    startTimerHz (60);
}

WinepressAudioProcessorEditor::~WinepressAudioProcessorEditor()
{
    themeWindow.reset();
    stopTimer();
    setLookAndFeel (nullptr);
}

void WinepressAudioProcessorEditor::applyThemeToAllControls()
{
    winepressLnf.applyCurrentTheme();

    for (auto* k : { &acxKnob, &glideKnob, &masterKnob,
                     &osc1ShapeKnob, &osc1BiasKnob, &osc1LevelKnob, &osc1DriveKnob,
                     &osc2ShapeKnob, &osc2SemiKnob, &osc2DetuneKnob, &osc2BiasKnob, &osc2LevelKnob, &subLevelKnob,
                     &cutoffKnob, &resKnob, &fltEnvKnob, &keyTrackKnob,
                     &ampAKnob, &ampDKnob, &ampSKnob, &ampRKnob,
                     &fltAKnob, &fltDKnob, &fltSKnob, &fltRKnob,
                     &spreadKnob, &toleranceKnob, &sagKnob })
    {
        k->refreshThemeColors();
    }

    for (auto& grp : lfoGroups)
    {
        grp.rateKnob->refreshThemeColors();
        grp.shapeKnob->refreshThemeColors();
        grp.noiseKnob->refreshThemeColors();
        grp.syncDivBox.lookAndFeelChanged();
    }

    for (auto& node : nodeGroups)
    {
        node.depthKnob->refreshThemeColors();
        node.slewKnob->refreshThemeColors();
        node.destBox.lookAndFeelChanged();
    }

    presetSelector.lookAndFeelChanged();
    voiceModeSelector.lookAndFeelChanged();
    filterSlopeSelector.lookAndFeelChanged();
    voicingSelector.lookAndFeelChanged();
    sendLookAndFeelChange();
    repaint();
}

void WinepressAudioProcessorEditor::mouseMove (const juce::MouseEvent& event)
{
    if (logoArea.contains (event.getPosition()))
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    else
        setMouseCursor (juce::MouseCursor::NormalCursor);
}

void WinepressAudioProcessorEditor::openThemeEditorWindow()
{
    if (themeWindow == nullptr)
    {
        themeWindow = std::make_unique<ThemeEditorWindow> (winepressLnf, [this]
        {
            applyThemeToAllControls();
        });
    }
    else
    {
        themeWindow->setVisible (true);
        themeWindow->toFront (true);
    }
}

void WinepressAudioProcessorEditor::mouseUp (const juce::MouseEvent& event)
{
    if (logoArea.contains (event.getPosition()))
        openThemeEditorWindow();
}

void WinepressAudioProcessorEditor::toggleDrawer()
{
    const bool newState = drawerToggleBtn.getToggleState();
    if (newState == isDrawerOpen)
        return;

    isDrawerOpen = newState;
    audioProcessor.isDrawerOpen = newState;

    for (auto* trim : std::initializer_list<juce::Component*> {
             &spreadKnob, &toleranceKnob, &sagKnob,
             &loadSclBtn, &loadKbmBtn, &mtsToggleBtn, &resetTuningBtn })
    {
        trim->setVisible (isDrawerOpen);
    }

    constexpr int drawerDelta = 126;
    const int curW = std::max (980, getWidth());
    const int curH = getHeight();

    if (isDrawerOpen)
    {
        const int targetH = std::max (580 + drawerDelta, curH + drawerDelta);
        setSize (curW, targetH);
        setResizeLimits (980, 580 + drawerDelta, 1680, 1040 + drawerDelta);
    }
    else
    {
        const int targetH = std::max (580, curH - drawerDelta);
        setResizeLimits (980, 580, 1680, 1040);
        setSize (curW, targetH);
    }
}

void WinepressAudioProcessorEditor::updateMatrixVisibility()
{
    for (int i = 0; i < 2; ++i)
    {
        auto& grp = lfoGroups[static_cast<size_t> (i)];
        const bool synced = grp.syncBtn.getToggleState();
        grp.syncBtn.setVisible (isMatrixView);
        grp.syncDivBox.setVisible (isMatrixView && synced);
        grp.rateKnob->setVisible (isMatrixView && ! synced);
        grp.shapeKnob->setVisible (isMatrixView);
        grp.noiseKnob->setVisible (isMatrixView);
    }

    for (auto& node : nodeGroups)
    {
        node.destBox.setVisible (isMatrixView);
        node.depthKnob->setVisible (isMatrixView);
        node.slewKnob->setVisible (isMatrixView);
    }
}

void WinepressAudioProcessorEditor::refreshPresetSelector()
{
    audioProcessor.presetManager.refreshPresetList();
    presetSelector.clear (juce::dontSendNotification);

    const int numPresets = audioProcessor.presetManager.getNumPresets();
    for (int i = 0; i < numPresets; ++i)
        presetSelector.addItem (audioProcessor.presetManager.getPresetName (i), i + 1);

    const int curIdx = audioProcessor.presetManager.getCurrentPresetIndex();
    if (curIdx >= 0 && curIdx < numPresets)
        presetSelector.setSelectedId (curIdx + 1, juce::dontSendNotification);
    else
        presetSelector.setText ("Init / Custom", juce::dontSendNotification);
}

void WinepressAudioProcessorEditor::promptSavePreset()
{
    auto* window = new juce::AlertWindow ("Save Preset",
                                          "Enter a name for this Winepress preset:",
                                          juce::MessageBoxIconType::NoIcon);
    window->setLookAndFeel (&winepressLnf);
    window->addTextEditor ("presetName", audioProcessor.presetManager.getCurrentPresetName(), "Preset Name:");
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result == 1)
        {
            const auto name = window->getTextEditorContents ("presetName");
            audioProcessor.presetManager.savePreset (name);
            refreshPresetSelector();
        }
        window->setLookAndFeel (nullptr);
    }), true);
}

void WinepressAudioProcessorEditor::timerCallback()
{
    const float rawOut = audioProcessor.meterOutDb.load();
    smoothOutDb = (rawOut > smoothOutDb) ? rawOut : (smoothOutDb * 0.84f + rawOut * 0.16f);
    repaint();
}

void WinepressAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced (14);

    auto header = bounds.removeFromTop (30);
    logoArea = header.withWidth (122);

    drawerToggleBtn.setBounds   (header.removeFromRight (58).reduced (0, 2));
    header.removeFromRight (6);
    matrixToggleBtn.setBounds   (header.removeFromRight (72).reduced (0, 2));
    header.removeFromRight (8);
    voiceModeSelector.setBounds (header.removeFromRight (96).reduced (0, 2));
    header.removeFromRight (10);

    savePresetBtn.setBounds  (header.removeFromRight (48).reduced (0, 2));
    header.removeFromRight (4);
    nextPresetBtn.setBounds  (header.removeFromRight (26).reduced (0, 2));
    header.removeFromRight (4);
    presetSelector.setBounds (header.removeFromRight (172).reduced (0, 2));
    header.removeFromRight (4);
    prevPresetBtn.setBounds  (header.removeFromRight (26).reduced (0, 2));

    bounds.removeFromTop (10);

    if (isDrawerOpen)
    {
        drawerArea = bounds.removeFromBottom (116);
        bounds.removeFromBottom (10);

        auto innerDrawer = drawerArea.reduced (16, 8);
        innerDrawer.removeFromTop (18);

        // Far-right Microtuning & MTS-ESP block
        tuningBoxArea = innerDrawer.removeFromRight (340).reduced (4, 2);
        innerDrawer.removeFromRight (16);

        auto tunWork = tuningBoxArea.reduced (8, 6);
        auto topBtns = tunWork.removeFromTop (24);
        loadSclBtn.setBounds (topBtns.removeFromLeft (96));
        topBtns.removeFromLeft (6);
        loadKbmBtn.setBounds (topBtns.removeFromLeft (96));
        topBtns.removeFromLeft (6);
        mtsToggleBtn.setBounds (topBtns.removeFromLeft (72));
        topBtns.removeFromLeft (6);
        resetTuningBtn.setBounds (topBtns);

        // Left/Center Calibration Trimmers
        const int trioWidth = std::min (innerDrawer.getWidth(), 500);
        auto centeredTrio = innerDrawer.withSizeKeepingCentre (trioWidth, innerDrawer.getHeight());
        const int colW = centeredTrio.getWidth() / 3;

        spreadKnob.setBounds    (centeredTrio.removeFromLeft (colW).reduced (12, 0));
        toleranceKnob.setBounds (centeredTrio.removeFromLeft (colW).reduced (12, 0));
        sagKnob.setBounds       (centeredTrio.reduced (12, 0));
    }
    else
    {
        drawerArea = {};
        tuningBoxArea = {};
    }

    const int topRowH = static_cast<int> ((bounds.getHeight() - 10) * 0.51f);
    auto topRow = bounds.removeFromTop (topRowH);
    bounds.removeFromTop (10);
    auto bottomRow = bounds;

    const int w = topRow.getWidth();
    osc1Area = topRow.removeFromLeft (static_cast<int> (w * 0.22f));
    topRow.removeFromLeft (10);
    centerCardArea = topRow.removeFromLeft (static_cast<int> (w * 0.48f));
    topRow.removeFromLeft (10);
    osc2Area = topRow;

    layoutMatrixControls();

    // Osc 1 (2x2 grid: Shape, Grid Bias / Level, Drive)
    {
        auto b = osc1Area.reduced (10, 8);
        b.removeFromTop (18);
        auto r1 = b.removeFromTop (b.getHeight() / 2);
        const int cw = r1.getWidth() / 2;
        osc1ShapeKnob.setBounds (r1.removeFromLeft (cw).reduced (4));
        osc1BiasKnob.setBounds  (r1.reduced (4));

        osc1LevelKnob.setBounds (b.removeFromLeft (cw).reduced (4));
        osc1DriveKnob.setBounds (b.reduced (4));
    }

    // Osc 2 + Sub
    {
        auto b = osc2Area.reduced (10, 8);
        b.removeFromTop (18);
        auto r1 = b.removeFromTop (b.getHeight() / 2);
        const int cw = r1.getWidth() / 3;
        osc2ShapeKnob.setBounds  (r1.removeFromLeft (cw).reduced (3));
        osc2SemiKnob.setBounds   (r1.removeFromLeft (cw).reduced (3));
        osc2DetuneKnob.setBounds (r1.reduced (3));

        osc2BiasKnob.setBounds   (b.removeFromLeft (cw).reduced (3));
        osc2LevelKnob.setBounds  (b.removeFromLeft (cw).reduced (3));
        subLevelKnob.setBounds   (b.reduced (3));
    }

    // Bottom Row
    const int bw = bottomRow.getWidth();
    filterArea = bottomRow.removeFromLeft (static_cast<int> (bw * 0.36f));
    bottomRow.removeFromLeft (10);
    envArea = bottomRow.removeFromLeft (static_cast<int> (bw * 0.42f));
    bottomRow.removeFromLeft (10);

    // Bottom-Right Split Column: Top Oscillator Switches Card + Bottom B+ Power Card
    auto rightCol = bottomRow;
    oscSwitchArea = rightCol.removeFromTop (52);
    rightCol.removeFromTop (8);
    powerArea = rightCol;

    // Oscillator On/Off Circular Toggles
    {
        auto b = oscSwitchArea.reduced (10, 5);
        b.removeFromTop (16);
        const int colW = b.getWidth() / 3;
        osc1Toggle.setBounds (b.removeFromLeft (colW).withSizeKeepingCentre (36, 20));
        osc2Toggle.setBounds (b.removeFromLeft (colW).withSizeKeepingCentre (36, 20));
        subToggle.setBounds  (b.withSizeKeepingCentre (48, 20));
    }

    // Filter
    {
        auto b = filterArea.reduced (10, 8);
        auto titleRow = b.removeFromTop (22);
        filterSlopeSelector.setBounds (titleRow.removeFromRight (76));
        b.removeFromTop (8);

        const int kw = b.getWidth() / 4;
        cutoffKnob.setBounds   (b.removeFromLeft (kw).reduced (3));
        resKnob.setBounds      (b.removeFromLeft (kw).reduced (3));
        fltEnvKnob.setBounds   (b.removeFromLeft (kw).reduced (3));
        keyTrackKnob.setBounds (b.reduced (3));
    }

    // Envelopes
    {
        auto b = envArea.reduced (10, 8);
        b.removeFromTop (18);
        auto ampRow = b.removeFromTop (b.getHeight() / 2);
        ampRow.removeFromLeft (38);
        const int kw = ampRow.getWidth() / 4;
        ampAKnob.setBounds (ampRow.removeFromLeft (kw).reduced (2));
        ampDKnob.setBounds (ampRow.removeFromLeft (kw).reduced (2));
        ampSKnob.setBounds (ampRow.removeFromLeft (kw).reduced (2));
        ampRKnob.setBounds (ampRow.reduced (2));

        b.removeFromLeft (38);
        fltAKnob.setBounds (b.removeFromLeft (kw).reduced (2));
        fltDKnob.setBounds (b.removeFromLeft (kw).reduced (2));
        fltSKnob.setBounds (b.removeFromLeft (kw).reduced (2));
        fltRKnob.setBounds (b.reduced (2));
    }

    // Power / AC-X / Master
    {
        auto b = powerArea.reduced (10, 6);
        auto titleRow = b.removeFromTop (20);
        voicingSelector.setBounds (titleRow.removeFromRight (66));
        const int kw = b.getWidth() / 3;
        acxKnob.setBounds    (b.removeFromLeft (kw).reduced (2));
        glideKnob.setBounds  (b.removeFromLeft (kw).reduced (2));
        masterKnob.setBounds (b.reduced (2));
    }
}

void WinepressAudioProcessorEditor::layoutMatrixControls()
{
    auto inner = centerCardArea.reduced (10, 26);
    const int halfH = (inner.getHeight() - 8) / 2;

    for (int i = 0; i < 2; ++i)
    {
        auto row = (i == 0) ? inner.removeFromTop (halfH) : inner.removeFromBottom (halfH);
        auto lfoCol = row.removeFromLeft (static_cast<int> (row.getWidth() * 0.44f)).reduced (5, 4);
        row.removeFromLeft (8);

        auto lfoTop = lfoCol.removeFromTop (20);
        lfoGroups[static_cast<size_t> (i)].syncBtn.setBounds (lfoTop.removeFromRight (46).reduced (0, 1));
        lfoCol.removeFromTop (2);

        const int kw = lfoCol.getWidth() / 3;
        auto rateArea = lfoCol.removeFromLeft (kw);
        lfoGroups[static_cast<size_t> (i)].rateKnob->setBounds (rateArea);
        lfoGroups[static_cast<size_t> (i)].syncDivBox.setBounds (rateArea.withSizeKeepingCentre (rateArea.getWidth() - 2, 24));
        lfoGroups[static_cast<size_t> (i)].shapeKnob->setBounds (lfoCol.removeFromLeft (kw));
        lfoGroups[static_cast<size_t> (i)].noiseKnob->setBounds (lfoCol);

        const int nodeW = (row.getWidth() - 6) / 2;
        for (int sub = 0; sub < 2; ++sub)
        {
            const int nIdx = i * 2 + sub;
            auto nBox = (sub == 0 ? row.removeFromLeft (nodeW) : row).reduced (5, 4);
            auto nTop = nBox.removeFromTop (22);
            nTop.removeFromLeft (22);
            nodeGroups[static_cast<size_t> (nIdx)].destBox.setBounds (nTop);
            nBox.removeFromTop (2);

            const int nkw = nBox.getWidth() / 2;
            nodeGroups[static_cast<size_t> (nIdx)].depthKnob->setBounds (nBox.removeFromLeft (nkw));
            nodeGroups[static_cast<size_t> (nIdx)].slewKnob->setBounds (nBox);
        }
    }
}

void WinepressAudioProcessorEditor::drawCardFrame (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title)
{
    const auto& t = WinepressThemes::getCurrent();
    auto b = area.toFloat();
    g.setColour (t.panelCard);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (t.borderLine);
    g.drawRoundedRectangle (b, 8.0f, 1.0f);

    if (title.isNotEmpty())
    {
        g.setColour (t.accentPrimary);
        g.setFont (WinepressLookAndFeel::getInterFont (11.0f, true));
        g.drawText (title, b.reduced (10, 6).removeFromTop (14), juce::Justification::centredLeft);
    }
}

void WinepressAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto& t = WinepressThemes::getCurrent();
    g.fillAll (t.bgCanvas);

    auto header = getLocalBounds().reduced (14).removeFromTop (30);
    header.removeFromLeft (4);

    // Clickable SVG Wordmark (Pinot Noir <-> White Wine theme switch)
    int logoWidth = 122;
    if (logoSvg != nullptr)
    {
        if (currentLogoColour != t.accentPrimary)
        {
            logoSvg->replaceColour (currentLogoColour, t.accentPrimary);
            currentLogoColour = t.accentPrimary;
        }

        const auto nativeBounds = logoSvg->getDrawableBounds();
        const float targetH = 24.0f;
        const float aspect  = (nativeBounds.getHeight() > 0.0f)
                            ? (nativeBounds.getWidth() / nativeBounds.getHeight())
                            : 4.5f;
        logoWidth = juce::roundToInt (targetH * aspect);

        auto drawRect = header.removeFromLeft (logoWidth).toFloat().withSizeKeepingCentre (static_cast<float> (logoWidth), targetH);
        logoSvg->drawWithin (g, drawRect, juce::RectanglePlacement::centred, 1.0f);
        logoArea = drawRect.toNearestInt().expanded (4, 3);
    }
    else
    {
        g.setColour (t.accentPrimary);
        g.setFont (WinepressLookAndFeel::getGaramondFont (26.0f, false));
        g.drawText ("Winepress", header.removeFromLeft (118), juce::Justification::centredLeft);
    }

    header.removeFromLeft (10);
    auto subtitleArea = header.withTrimmedRight (535);
    if (subtitleArea.getWidth() > 40)
    {
        g.setColour (t.textMuted);
        g.setFont (WinepressLookAndFeel::getInterFont (10.5f, false));
        g.drawText ("THERMIONIC POLYPHONIC SYNTHESIZER", subtitleArea, juce::Justification::centredLeft, true);
    }

    drawCardFrame (g, osc1Area, "OSCILLATOR 1");
    drawCardFrame (g, osc2Area, "OSCILLATOR 2 + SUB");
    drawCardFrame (g, filterArea, "ZDF LADDER FILTER");
    drawCardFrame (g, envArea, "CAPACITOR ENVELOPES");
    drawCardFrame (g, oscSwitchArea, "OSCILLATORS");
    drawCardFrame (g, powerArea, "B+ POWER");

    // Envelope Row Labels
    {
        auto b = envArea.reduced (10, 8);
        b.removeFromTop (18);
        auto ampTag = b.removeFromTop (b.getHeight() / 2).removeFromLeft (36);
        auto fltTag = b.removeFromLeft (36);

        g.setFont (WinepressLookAndFeel::getInterFont (10.0f, true));
        g.setColour (t.accentPrimary);
        g.drawText ("AMP", ampTag, juce::Justification::centredLeft);
        g.setColour (t.accentSecondary);
        g.drawText ("FLT", fltTag, juce::Justification::centredLeft);
    }

    drawCenterCard (g, centerCardArea);

    if (isDrawerOpen && ! drawerArea.isEmpty())
        drawCalibrationDrawer (g, drawerArea);
}

void WinepressAudioProcessorEditor::drawLfoMiniWave (juce::Graphics& g, juce::Rectangle<float> box, int lfoIdx, juce::Colour accent)
{
    const auto& t = WinepressThemes::getCurrent();
    const auto prefix = "lfo" + juce::String (lfoIdx + 1);
    const float shape = audioProcessor.apvts.getRawParameterValue (prefix + "Shape")->load() * 0.01f;
    const float noise = audioProcessor.apvts.getRawParameterValue (prefix + "Noise")->load() * 0.01f;
    const float volts = audioProcessor.apvts.getRawParameterValue ("variac")->load();
    const float starvation = juce::jlimit (0.0f, 1.0f, (120.0f - volts) / 55.0f);
    const float totalNoise = juce::jlimit (0.0f, 1.0f, noise * (0.4f + starvation * 1.2f) + starvation * 0.25f);

    g.setColour (t.panelCard);
    g.fillRoundedRectangle (box, 3.0f);

    juce::Path wave;
    constexpr int steps = 40;
    for (int s = 0; s <= steps; ++s)
    {
        const float ph = static_cast<float> (s) / steps;
        float val = 0.0f;
        if (shape <= 0.3333f)
        {
            const float b = shape * 3.0f;
            const float tri = 1.0f - 4.0f * std::abs (std::round (ph - 0.25f) - (ph - 0.25f));
            const float sinW = std::sin (ph * juce::MathConstants<float>::twoPi);
            val = tri * (1.0f - b) + sinW * b;
        }
        else if (shape <= 0.6666f)
        {
            const float b = (shape - 0.3333f) * 3.0f;
            const float sinW = std::sin (ph * juce::MathConstants<float>::twoPi);
            const float saw  = 2.0f * ph - 1.0f;
            val = sinW * (1.0f - b) + saw * b;
        }
        else
        {
            const float b = (shape - 0.6666f) * 3.0f;
            const float saw = 2.0f * ph - 1.0f;
            const float sq  = (ph < 0.5f) ? 1.0f : -1.0f;
            val = saw * (1.0f - b) + sq * b;
        }

        const float hash = std::sin (static_cast<float> (s * 17 + lfoIdx * 31) * 12.9898f);
        val = juce::jlimit (-1.0f, 1.0f, val * (1.0f - totalNoise * 0.25f) + hash * totalNoise * 0.42f);

        const float px = box.getX() + 2.0f + ph * (box.getWidth() - 4.0f);
        const float py = box.getCentreY() - val * (box.getHeight() * 0.38f);
        if (s == 0)
            wave.startNewSubPath (px, py);
        else
            wave.lineTo (px, py);
    }

    g.setColour (accent);
    g.strokePath (wave, juce::PathStrokeType (1.3f));
}

void WinepressAudioProcessorEditor::drawCenterCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = WinepressThemes::getCurrent();
    drawCardFrame (g, area, isMatrixView ? "DIRTY LFOs & CV-SLEW MATRIX" : "TUBE OUTPUT & B+ TELEMETRY");

    if (isMatrixView)
    {
        auto inner = area.reduced (10, 26);
        const int halfH = (inner.getHeight() - 8) / 2;
        const char* nodeTags[4] = { "1A", "1B", "2A", "2B" };

        for (int i = 0; i < 2; ++i)
        {
            auto row = (i == 0) ? inner.removeFromTop (halfH) : inner.removeFromBottom (halfH);
            auto lfoBox = row.removeFromLeft (static_cast<int> (row.getWidth() * 0.44f));
            row.removeFromLeft (8);

            g.setColour (t.bgCanvas);
            g.fillRoundedRectangle (lfoBox.toFloat(), 5.0f);
            g.setColour (t.borderLine.withAlpha (0.85f));
            g.drawRoundedRectangle (lfoBox.toFloat(), 5.0f, 1.0f);

            const auto accent = (i == 0) ? t.accentPrimary : t.accentSecondary;
            auto headerStrip = lfoBox.reduced (6, 4).removeFromTop (18);
            g.setColour (accent);
            g.setFont (WinepressLookAndFeel::getInterFont (10.2f, true));
            g.drawText ("LFO " + juce::String (i + 1), headerStrip.removeFromLeft (42), juce::Justification::centredLeft);

            auto waveBox = headerStrip.withTrimmedRight (50).reduced (2, 2).toFloat();
            if (waveBox.getWidth() > 24.0f)
                drawLfoMiniWave (g, waveBox, i, accent);

            const int nodeW = (row.getWidth() - 6) / 2;
            for (int sub = 0; sub < 2; ++sub)
            {
                const int nIdx = i * 2 + sub;
                auto nBox = (sub == 0 ? row.removeFromLeft (nodeW) : row);
                g.setColour (t.bgCanvas);
                g.fillRoundedRectangle (nBox.toFloat(), 5.0f);
                g.setColour (t.borderLine.withAlpha (0.85f));
                g.drawRoundedRectangle (nBox.toFloat(), 5.0f, 1.0f);

                g.setColour (t.textMuted);
                g.setFont (WinepressLookAndFeel::getInterFont (9.8f, true));
                g.drawText (nodeTags[nIdx], nBox.reduced (6, 4).removeFromTop (20).removeFromLeft (20), juce::Justification::centredLeft);
            }
        }
        return;
    }

    auto plot = area.toFloat().reduced (12.0f, 26.0f);
    g.setColour (t.bgCanvas);
    g.fillRoundedRectangle (plot, 6.0f);
    g.setColour (t.borderLine.withAlpha (0.75f));
    g.drawRoundedRectangle (plot, 6.0f, 1.0f);

    g.setColour (t.scopeGrid);
    g.drawHorizontalLine (static_cast<int> (plot.getCentreY()), plot.getX(), plot.getRight());
    for (int i = 1; i < 4; ++i)
    {
        const float gx = plot.getX() + plot.getWidth() * (i / 4.0f);
        g.drawVerticalLine (static_cast<int> (gx), plot.getY(), plot.getBottom());
    }

    const int writeIdx = audioProcessor.scopeWritePos.load (std::memory_order_relaxed);
    constexpr int N = WinepressAudioProcessor::kScopeSize;

    juce::Path pathL, pathR;
    for (int i = 0; i < N; ++i)
    {
        const int idx = (writeIdx + i) % N;
        const float sL = juce::jlimit (-1.1f, 1.1f, audioProcessor.scopeL[static_cast<size_t> (idx)].load (std::memory_order_relaxed));
        const float sR = juce::jlimit (-1.1f, 1.1f, audioProcessor.scopeR[static_cast<size_t> (idx)].load (std::memory_order_relaxed));

        const float px  = plot.getX() + (static_cast<float> (i) / (N - 1)) * plot.getWidth();
        const float pyL = juce::jlimit (plot.getY() + 2.0f, plot.getBottom() - 2.0f,
                                        plot.getCentreY() - sL * (plot.getHeight() * 0.84f));
        const float pyR = juce::jlimit (plot.getY() + 2.0f, plot.getBottom() - 2.0f,
                                        plot.getCentreY() - sR * (plot.getHeight() * 0.84f));

        if (i == 0)
        {
            pathL.startNewSubPath (px, pyL);
            pathR.startNewSubPath (px, pyR);
        }
        else
        {
            pathL.lineTo (px, pyL);
            pathR.lineTo (px, pyR);
        }
    }

    g.setColour (t.accentSecondary.withAlpha (WinepressThemes::isLightTheme() ? 0.65f : 0.55f));
    g.strokePath (pathR, juce::PathStrokeType (1.5f));

    g.setColour (t.accentPrimary);
    g.strokePath (pathL, juce::PathStrokeType (2.0f));

    auto statusStrip = area.reduced (14, 5).removeFromBottom (14);
    const float volts = audioProcessor.activeVolts.load();
    const int voices  = audioProcessor.activeVoices.load();
    const int maxV    = (audioProcessor.apvts.getRawParameterValue ("voiceMode")->load() < 0.5f) ? 8 : 16;

    g.setFont (WinepressLookAndFeel::getInterFont (10.0f, true));
    g.setColour (volts < 95.0f ? t.accentSecondary : t.textMuted);
    g.drawText ("B+ RAIL: " + juce::String (volts, 1) + " V", statusStrip.removeFromLeft (140), juce::Justification::centredLeft);

    g.setColour (t.textMuted);
    g.drawText ("VOICES: " + juce::String (voices) + " / " + juce::String (maxV),
                statusStrip.removeFromRight (120), juce::Justification::centredRight);
}

void WinepressAudioProcessorEditor::drawCalibrationDrawer (juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = WinepressThemes::getCurrent();
    auto b = area.toFloat();
    g.setColour (t.drawerCard);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (t.borderLine);
    g.drawRoundedRectangle (b, 8.0f, 1.0f);

    g.setColour (t.textMuted);
    g.setFont (WinepressLookAndFeel::getInterFont (10.0f, true));
    g.drawText ("INTERNAL CALIBRATION TRIMMERS", b.reduced (12, 6).removeFromTop (14), juce::Justification::centredLeft);
    if (! tuningBoxArea.isEmpty())
    {
        auto tb = tuningBoxArea.toFloat();
        g.setColour (t.bgCanvas);
        g.fillRoundedRectangle (tb, 6.0f);
        g.setColour (t.borderLine.withAlpha (0.85f));
        g.drawRoundedRectangle (tb, 6.0f, 1.0f);

        auto statusArea = tuningBoxArea.reduced (10, 6);
        statusArea.removeFromTop (28);

        const bool mtsLinked = audioProcessor.microtuning.isMtsEnabled()
                            && audioProcessor.microtuning.isMtsMasterConnected();

        g.setFont (WinepressLookAndFeel::getInterFont (10.2f, true));
        if (mtsLinked)
        {
            g.setColour (t.accentSecondary);
            const auto mtsName = audioProcessor.microtuning.getMtsScaleName();
            const auto dbg     = audioProcessor.microtuning.getMtsDebugStatus();
            g.drawText ("MTS: " + (mtsName.isNotEmpty() ? mtsName : "Linked") + " (" + dbg + ")",
                        statusArea.removeFromTop (18), juce::Justification::centredLeft, true);
        }
        else
        {
            g.setColour (t.textPrimary);
            g.drawText ("SCL: " + audioProcessor.microtuning.getSclName(),
                        statusArea.removeFromTop (18), juce::Justification::centredLeft, true);
        }

        g.setColour (t.textMuted);
        g.setFont (WinepressLookAndFeel::getInterFont (9.8f, false));
        g.drawText ("KBM: " + audioProcessor.microtuning.getKbmName()
                    + (audioProcessor.microtuning.isMtsEnabled() && ! mtsLinked ? "  |  MTS: Standby" : ""),
                    statusArea, juce::Justification::centredLeft, true);
    }
}

void WinepressAudioProcessorEditor::openTuningFileChooser (bool isKbm)
{
    const auto pattern = isKbm ? "*.kbm" : "*.scl";
    const auto title   = isKbm ? "Select Scala Keyboard Mapping (.kbm)" : "Select Scala Scale File (.scl)";

    tuningChooser = std::make_unique<juce::FileChooser> (title, juce::File(), pattern);
    tuningChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                [this, isKbm] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
        {
            const auto content = file.loadFileAsString();
            if (isKbm)
                audioProcessor.microtuning.loadKbmFromString (content, file.getFileNameWithoutExtension());
            else
                audioProcessor.microtuning.loadSclFromString (content, file.getFileNameWithoutExtension());
            repaint();
        }
    });
}