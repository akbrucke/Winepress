#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <functional>
#include <vector>

struct WinepressThemeColors
{
    juce::Colour bgCanvas;
    juce::Colour panelCard;
    juce::Colour drawerCard;
    juce::Colour borderLine;
    juce::Colour scopeGrid;
    juce::Colour textPrimary;
    juce::Colour textMuted;
    juce::Colour accentDeep;
    juce::Colour accentPrimary;
    juce::Colour accentSecondary;
};

namespace WinepressThemes
{
    const WinepressThemeColors& getCurrent();
    void setCurrent (const WinepressThemeColors& colors, const juce::String& name = {});
    juce::String getCurrentName();
    bool isLightTheme();

    juce::File getThemesDirectory();
    void ensureDefaultThemesExist();
    juce::StringArray getAvailableThemeNames();

    bool loadThemeByName (const juce::String& name);
    bool loadThemeFromFile (const juce::File& file, WinepressThemeColors& outColors, juce::String& outName);
    bool saveThemeToFile (const juce::File& file, const juce::String& themeName, const WinepressThemeColors& colors);
    bool importThemeFile (const juce::File& sourceFile, juce::String& importedName);
    void persistActiveThemeName (const juce::String& name);
}

//==============================================================================
class ThemeEditorContent : public juce::Component,
                           private juce::ChangeListener
{
public:
    ThemeEditorContent (juce::LookAndFeel& lnf, std::function<void()> onThemeAppliedCallback)
        : onThemeApplied (std::move (onThemeAppliedCallback)),
          colourSelector (juce::ColourSelector::showColourAtTop
                        | juce::ColourSelector::showSliders
                        | juce::ColourSelector::showColourspace)
    {
        setLookAndFeel (&lnf);

        themeSelector.onChange = [this]
        {
            const auto selected = themeSelector.getText();
            if (selected.isNotEmpty() && WinepressThemes::loadThemeByName (selected))
            {
                workingColors = WinepressThemes::getCurrent();
                nameEditor.setText (selected, juce::dontSendNotification);
                syncSelectorToActiveToken();
                notifyChanged();
            }
        };
        addAndMakeVisible (themeSelector);

        importBtn.onClick = [this] { openImportChooser(); };
        addAndMakeVisible (importBtn);

        static const char* tokenLabels[10] = {
            "Canvas BG", "Panel Card", "Drawer BG", "Border Line", "Scope Grid",
            "Text Primary", "Text Muted", "Accent Deep", "Accent Main", "Accent Alt"
        };

        for (int i = 0; i < 10; ++i)
        {
            auto& btn = swatchButtons[static_cast<size_t> (i)];
            btn.setButtonText (tokenLabels[i]);
            btn.setClickingTogglesState (true);
            btn.setRadioGroupId (4041);
            btn.onClick = [this, i]
            {
                selectedToken = i;
                syncSelectorToActiveToken();
                repaint();
            };
            addAndMakeVisible (btn);
        }
        swatchButtons[0].setToggleState (true, juce::dontSendNotification);

        colourSelector.addChangeListener (this);
        addAndMakeVisible (colourSelector);

        nameEditor.setText (WinepressThemes::getCurrentName(), juce::dontSendNotification);
        addAndMakeVisible (nameEditor);

        saveBtn.onClick = [this] { saveCurrentTheme(); };
        addAndMakeVisible (saveBtn);

        workingColors = WinepressThemes::getCurrent();
        refreshDropdown (WinepressThemes::getCurrentName());
        syncSelectorToActiveToken();
    }

    ~ThemeEditorContent() override
    {
        colourSelector.removeChangeListener (this);
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& t = WinepressThemes::getCurrent();
        g.fillAll (t.panelCard);

        auto area = getLocalBounds().reduced (14);

        g.setColour (t.accentPrimary);
        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        g.drawText ("WINEPRESS THEME STUDIO", area.removeFromTop (20), juce::Justification::centredLeft);

        area.removeFromTop (40); // dropdown row
        area.removeFromTop (64); // swatch grid

        // Draw live color dots on the right side of each swatch button
        for (int i = 0; i < 10; ++i)
        {
            auto b = swatchButtons[static_cast<size_t> (i)].getBounds().toFloat();
            auto dot = b.removeFromRight (16.0f).withSizeKeepingCentre (10.0f, 10.0f);
            g.setColour (getTokenColour (workingColors, i));
            g.fillEllipse (dot);
            g.setColour (t.borderLine);
            g.drawEllipse (dot, 1.0f);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (14);
        area.removeFromTop (24);

        auto topRow = area.removeFromTop (28);
        importBtn.setBounds (topRow.removeFromRight (110));
        topRow.removeFromRight (8);
        themeSelector.setBounds (topRow);

        area.removeFromTop (10);

        // 2x5 grid of theme token buttons
        auto grid = area.removeFromTop (56);
        const int colW = grid.getWidth() / 5;
        const int rowH = grid.getHeight() / 2;
        for (int i = 0; i < 10; ++i)
        {
            const int r = i / 5;
            const int c = i % 5;
            swatchButtons[static_cast<size_t> (i)].setBounds (
                juce::Rectangle<int> (grid.getX() + c * colW, grid.getY() + r * rowH, colW, rowH).reduced (2));
        }

        area.removeFromTop (8);

        auto bottomRow = area.removeFromBottom (28);
        saveBtn.setBounds (bottomRow.removeFromRight (104));
        bottomRow.removeFromRight (8);
        nameEditor.setBounds (bottomRow);

        area.removeFromBottom (8);
        colourSelector.setBounds (area);
    }

private:
    std::function<void()> onThemeApplied;
    WinepressThemeColors workingColors;
    int selectedToken = 0;
    bool suppressSelectorCallback = false;

    juce::ComboBox themeSelector;
    juce::TextButton importBtn { "IMPORT XML..." };
    std::array<juce::TextButton, 10> swatchButtons;
    juce::ColourSelector colourSelector;
    juce::TextEditor nameEditor;
    juce::TextButton saveBtn { "SAVE THEME" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    static juce::Colour getTokenColour (const WinepressThemeColors& c, int idx)
    {
        switch (idx)
        {
            case 0: return c.bgCanvas;
            case 1: return c.panelCard;
            case 2: return c.drawerCard;
            case 3: return c.borderLine;
            case 4: return c.scopeGrid;
            case 5: return c.textPrimary;
            case 6: return c.textMuted;
            case 7: return c.accentDeep;
            case 8: return c.accentPrimary;
            case 9: return c.accentSecondary;
            default: return c.accentPrimary;
        }
    }

    static void setTokenColour (WinepressThemeColors& c, int idx, juce::Colour col)
    {
        switch (idx)
        {
            case 0: c.bgCanvas        = col; break;
            case 1: c.panelCard       = col; break;
            case 2: c.drawerCard      = col; break;
            case 3: c.borderLine      = col; break;
            case 4: c.scopeGrid       = col; break;
            case 5: c.textPrimary     = col; break;
            case 6: c.textMuted       = col; break;
            case 7: c.accentDeep      = col; break;
            case 8: c.accentPrimary   = col; break;
            case 9: c.accentSecondary = col; break;
            default: break;
        }
    }

    void syncSelectorToActiveToken()
    {
        suppressSelectorCallback = true;
        colourSelector.setCurrentColour (getTokenColour (workingColors, selectedToken), juce::dontSendNotification);
        suppressSelectorCallback = false;
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (suppressSelectorCallback)
            return;

        setTokenColour (workingColors, selectedToken, colourSelector.getCurrentColour());
        WinepressThemes::setCurrent (workingColors, nameEditor.getText().trim());
        notifyChanged();
    }

    void notifyChanged()
    {
        const auto& t = WinepressThemes::getCurrent();
        nameEditor.setColour (juce::TextEditor::backgroundColourId, t.bgCanvas);
        nameEditor.setColour (juce::TextEditor::textColourId, t.textPrimary);
        nameEditor.setColour (juce::TextEditor::outlineColourId, t.borderLine);
        repaint();

        if (onThemeApplied)
            onThemeApplied();
    }

    void refreshDropdown (const juce::String& selectName)
    {
        themeSelector.clear (juce::dontSendNotification);
        const auto names = WinepressThemes::getAvailableThemeNames();
        for (int i = 0; i < names.size(); ++i)
        {
            themeSelector.addItem (names[i], i + 1);
            if (names[i].equalsIgnoreCase (selectName))
                themeSelector.setSelectedId (i + 1, juce::dontSendNotification);
        }
    }

    void openImportChooser()
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Import Winepress XML Theme",
                                                           WinepressThemes::getThemesDirectory(),
                                                           "*.xml");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            juce::String importedName;
            if (file.existsAsFile() && WinepressThemes::importThemeFile (file, importedName))
            {
                workingColors = WinepressThemes::getCurrent();
                nameEditor.setText (importedName, juce::dontSendNotification);
                refreshDropdown (importedName);
                syncSelectorToActiveToken();
                notifyChanged();
            }
        });
    }

    void saveCurrentTheme()
    {
        auto cleanName = juce::File::createLegalFileName (nameEditor.getText().trim());
        if (cleanName.isEmpty())
            cleanName = "Custom Theme";

        const auto targetFile = WinepressThemes::getThemesDirectory().getChildFile (cleanName + ".xml");
        if (WinepressThemes::saveThemeToFile (targetFile, cleanName, workingColors))
        {
            WinepressThemes::setCurrent (workingColors, cleanName);
            WinepressThemes::persistActiveThemeName (cleanName);
            refreshDropdown (cleanName);
            notifyChanged();
        }
    }
};

//==============================================================================
class ThemeEditorWindow : public juce::DocumentWindow
{
public:
    ThemeEditorWindow (juce::LookAndFeel& lnf, std::function<void()> onThemeAppliedCallback)
        : DocumentWindow ("Winepress Theme Studio",
                          WinepressThemes::getCurrent().panelCard,
                          DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new ThemeEditorContent (lnf, std::move (onThemeAppliedCallback)), true);
        setResizable (false, false);
        centreWithSize (490, 440);
        setVisible (true);
        toFront (true);
    }

    void closeButtonPressed() override
    {
        setVisible (false);
    }
};