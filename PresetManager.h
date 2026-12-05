#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& apvtsRef)
        : apvts (apvtsRef)
    {
        auto dir = getPresetDirectory();
        if (! dir.exists())
            dir.createDirectory();

        refreshPresetList();
    }

    static juce::File getPresetDirectory()
    {
       #if JUCE_WINDOWS
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("VST3 Presets")
            .getChildFile ("Hanging Puppet Audio")
            .getChildFile ("Winepress");
       #elif JUCE_MAC
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
            .getChildFile ("Library")
            .getChildFile ("Audio")
            .getChildFile ("Presets")
            .getChildFile ("Hanging Puppet Audio")
            .getChildFile ("Winepress");
       #else
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
            .getChildFile (".clap")
            .getChildFile ("presets")
            .getChildFile ("Hanging Puppet Audio")
            .getChildFile ("Winepress");
       #endif
    }

    void refreshPresetList()
    {
        presetFiles.clear();
        auto dir = getPresetDirectory();
        for (const auto& file : dir.findChildFiles (juce::File::findFiles, false, "*.xml"))
            presetFiles.add (file);

        presetFiles.sort();
    }

    int getNumPresets() const noexcept { return presetFiles.size(); }

    juce::String getPresetName (int index) const
    {
        if (juce::isPositiveAndBelow (index, presetFiles.size()))
            return presetFiles[index].getFileNameWithoutExtension();
        return "Init / Custom";
    }

    int getCurrentPresetIndex() const noexcept { return currentIndex; }

    juce::String getCurrentPresetName() const
    {
        return (currentIndex >= 0) ? getPresetName (currentIndex) : currentName;
    }

    void savePreset (const juce::String& name)
    {
        const auto cleanName = juce::File::createLegalFileName (name.trim());
        if (cleanName.isEmpty())
            return;

        auto state = apvts.copyState();
        if (auto xml = state.createXml())
        {
            auto targetFile = getPresetDirectory().getChildFile (cleanName + ".xml");
            xml->writeTo (targetFile);
            refreshPresetList();

            for (int i = 0; i < presetFiles.size(); ++i)
            {
                if (presetFiles[i] == targetFile)
                {
                    currentIndex = i;
                    currentName  = cleanName;
                    break;
                }
            }
        }
    }

    void loadPreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, presetFiles.size()))
            return;

        auto xml = juce::XmlDocument::parse (presetFiles[index]);
        if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
            return;

        auto loadedTree = juce::ValueTree::fromXml (*xml);
        if (! loadedTree.isValid())
            return;

        for (int i = 0; i < loadedTree.getNumChildren(); ++i)
        {
            auto child = loadedTree.getChild (i);
            const auto paramId = child.getProperty ("id").toString();
            if (paramId.isEmpty())
                continue;

            if (auto* param = apvts.getParameter (paramId))
            {
                const float val = static_cast<float> (child.getProperty ("value", param->getDefaultValue()));
                param->setValueNotifyingHost (param->convertTo0to1 (val));
            }
        }

        currentIndex = index;
        currentName  = presetFiles[index].getFileNameWithoutExtension();
    }

    void loadNextPreset()
    {
        if (presetFiles.isEmpty())
            return;
        loadPreset ((currentIndex + 1) % presetFiles.size());
    }

    void loadPreviousPreset()
    {
        if (presetFiles.isEmpty())
            return;
        const int prev = (currentIndex <= 0) ? (presetFiles.size() - 1) : (currentIndex - 1);
        loadPreset (prev);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::Array<juce::File> presetFiles;
    int currentIndex = -1;
    juce::String currentName { "Init / Custom" };
};