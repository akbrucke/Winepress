#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace WinepressTuning
{
    // Dynamic runtime loader for ODDSound MTS-ESP Client (LIBMTS.dll / libMTS.dylib / libMTS.so)
    // Zero external header/link dependency required at compile time.
    class DynamicMTSClient
    {
    public:
        DynamicMTSClient()
        {
            bool opened = false;
           #if JUCE_WINDOWS
            opened = library.open ("LIBMTS.dll")
                  || library.open ("C:\\Program Files\\Common Files\\MTS-ESP\\LIBMTS.dll");
           #elif JUCE_MAC
            opened = library.open ("/Library/Application Support/MTS-ESP/libMTS.dylib");
           #else
            opened = library.open ("libMTS.so")
                  || library.open ("/usr/local/lib/libMTS.so");
           #endif

            if (opened)
            {
                fnRegisterClient             = reinterpret_cast<FnRegisterClient>             (library.getFunction ("MTS_RegisterClient"));
                fnDeregisterClient           = reinterpret_cast<FnDeregisterClient>           (library.getFunction ("MTS_DeregisterClient"));
                fnHasMaster                  = reinterpret_cast<FnHasMaster>                  (library.getFunction ("MTS_HasMaster"));
                fnMasterIsBypassed           = reinterpret_cast<FnMasterIsBypassed>           (library.getFunction ("MTS_MasterIsBypassed"));
                fnGetTuningTable             = reinterpret_cast<FnGetTuningTable>             (library.getFunction ("MTS_GetTuningTable"));
                fnGetMultiChannelTuningTable = reinterpret_cast<FnGetMultiChannelTuningTable> (library.getFunction ("MTS_GetMultiChannelTuningTable"));
                fnUseMultiChannelTuning      = reinterpret_cast<FnUseMultiChannelTuning>      (library.getFunction ("MTS_UseMultiChannelTuning"));
                fnShouldFilterNote           = reinterpret_cast<FnShouldFilterNote>           (library.getFunction ("MTS_ShouldFilterNote"));
                fnShouldFilterNoteMC         = reinterpret_cast<FnShouldFilterNoteMC>         (library.getFunction ("MTS_ShouldFilterNoteMultiChannel"));
                fnGetScaleName               = reinterpret_cast<FnGetScaleName>               (library.getFunction ("MTS_GetScaleName"));

                if (fnRegisterClient != nullptr)
                    clientHandle = fnRegisterClient();
            }
        }

        ~DynamicMTSClient()
        {
            if (clientHandle != nullptr && fnDeregisterClient != nullptr)
                fnDeregisterClient (clientHandle);
        }

        bool hasMaster() const noexcept
        {
            if (clientHandle == nullptr || fnHasMaster == nullptr || ! fnHasMaster (clientHandle))
                return false;

            if (fnMasterIsBypassed != nullptr && fnMasterIsBypassed (clientHandle))
                return false;

            return true;
        }

        bool shouldFilterNote (int midiNote, int midiChannel = -1) const noexcept
        {
            if (clientHandle == nullptr)
                return false;

            const char note = static_cast<char> (juce::jlimit (0, 127, midiNote));
            if (midiChannel >= 0 && midiChannel < 16
                && fnUseMultiChannelTuning != nullptr
                && fnShouldFilterNoteMC != nullptr
                && fnUseMultiChannelTuning (clientHandle, static_cast<char> (midiChannel)))
            {
                return fnShouldFilterNoteMC (clientHandle, note, static_cast<char> (midiChannel));
            }

            if (fnShouldFilterNote != nullptr)
                return fnShouldFilterNote (clientHandle, note);

            return false;
        }

        double noteToFrequency (int midiNote, int midiChannel = -1) const noexcept
        {
            const int n = juce::jlimit (0, 127, midiNote);

            if (clientHandle != nullptr)
            {
                if (midiChannel >= 0 && midiChannel < 16
                    && fnUseMultiChannelTuning != nullptr
                    && fnGetMultiChannelTuningTable != nullptr
                    && fnUseMultiChannelTuning (clientHandle, static_cast<char> (midiChannel)))
                {
                    if (const double* mcTable = fnGetMultiChannelTuningTable (clientHandle, static_cast<char> (midiChannel)))
                        if (mcTable[n] > 1.0)
                            return mcTable[n];
                }

                if (fnGetTuningTable != nullptr)
                {
                    if (const double* table = fnGetTuningTable (clientHandle))
                        if (table[n] > 1.0)
                            return table[n];
                }
            }

            return 440.0 * std::pow (2.0, (n - 69) / 12.0);
        }

        juce::String getScaleName() const
        {
            if (clientHandle != nullptr && fnGetScaleName != nullptr)
                if (const char* name = fnGetScaleName (clientHandle))
                    return juce::String (name);
            return {};
        }

        juce::String getDebugStatus() const
        {
            if (clientHandle == nullptr)
                return "No DLL";
            if (fnGetTuningTable == nullptr)
                return "Missing Table Fn";

            const double c4Hz = noteToFrequency (60, -1);
            return "C4=" + juce::String (c4Hz, 2) + "Hz";
        }

    private:
        using FnRegisterClient             = void* (*)();
        using FnDeregisterClient           = void (*)(void*);
        using FnHasMaster                  = bool (*)(void*);
        using FnMasterIsBypassed           = bool (*)(void*);
        using FnGetTuningTable             = const double* (*)(void*);
        using FnGetMultiChannelTuningTable = const double* (*)(void*, char);
        using FnUseMultiChannelTuning      = bool (*)(void*, char);
        using FnShouldFilterNote           = bool (*)(void*, char);
        using FnShouldFilterNoteMC         = bool (*)(void*, char, char);
        using FnGetScaleName               = const char* (*)(void*);

        juce::DynamicLibrary library;
        void* clientHandle = nullptr;
        FnRegisterClient             fnRegisterClient             = nullptr;
        FnDeregisterClient           fnDeregisterClient           = nullptr;
        FnHasMaster                  fnHasMaster                  = nullptr;
        FnMasterIsBypassed           fnMasterIsBypassed           = nullptr;
        FnGetTuningTable             fnGetTuningTable             = nullptr;
        FnGetMultiChannelTuningTable fnGetMultiChannelTuningTable = nullptr;
        FnUseMultiChannelTuning      fnUseMultiChannelTuning      = nullptr;
        FnShouldFilterNote           fnShouldFilterNote           = nullptr;
        FnShouldFilterNoteMC         fnShouldFilterNoteMC         = nullptr;
        FnGetScaleName               fnGetScaleName               = nullptr;
    };

    struct ScaleData
    {
        juce::String description { "12-TET Equal Temperament" };
        std::vector<double> ratios {
            std::pow (2.0, 1.0 / 12.0),  std::pow (2.0, 2.0 / 12.0),  std::pow (2.0, 3.0 / 12.0),
            std::pow (2.0, 4.0 / 12.0),  std::pow (2.0, 5.0 / 12.0),  std::pow (2.0, 6.0 / 12.0),
            std::pow (2.0, 7.0 / 12.0),  std::pow (2.0, 8.0 / 12.0),  std::pow (2.0, 9.0 / 12.0),
            std::pow (2.0, 10.0 / 12.0), std::pow (2.0, 11.0 / 12.0), 2.0
        };
    };

    struct KbmData
    {
        int    mapSize         = 12;
        int    firstMidiNote   = 0;
        int    lastMidiNote    = 127;
        int    middleNote      = 60;    // Scale degree 0 anchor
        int    referenceNote   = 69;    // Reference pitch MIDI note
        double referenceFreqHz = 440.0; // Reference pitch frequency
        int    formalOctaveDeg = 12;    // Scale degree representing period/octave
        std::vector<int> degreeMap { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }; // -1 = unmapped ('x')
    };

    class MicrotuningEngine
    {
    public:
        MicrotuningEngine()
        {
            rebuildTable();
        }

        void resetTo12TET()
        {
            const juce::ScopedLock sl (lock);
            scale = ScaleData {};
            kbm   = KbmData {};
            sclFileName = "12-TET";
            kbmFileName = "Default (A4=440)";
            rawSclText.clear();
            rawKbmText.clear();
            rebuildTable();
        }

        bool loadSclFromString (const juce::String& text, const juce::String& fileName)
        {
            juce::StringArray rawLines;
            rawLines.addLines (text);

            juce::StringArray cleanLines;
            for (const auto& line : rawLines)
            {
                auto trimmed = line.trim();
                if (trimmed.isEmpty() || trimmed.startsWithChar ('!'))
                    continue;
                cleanLines.add (trimmed);
            }

            if (cleanLines.size() < 2)
                return false;

            ScaleData parsed;
            parsed.description = cleanLines[0];
            const int noteCount = cleanLines[1].getIntValue();
            if (noteCount <= 0 || cleanLines.size() < noteCount + 2)
                return false;

            parsed.ratios.clear();
            for (int i = 0; i < noteCount; ++i)
            {
                // Strip inline comments or trailing descriptions after whitespace
                auto token = cleanLines[2 + i].upToFirstOccurrenceOf (" ", false, false)
                                              .upToFirstOccurrenceOf ("\t", false, false)
                                              .upToFirstOccurrenceOf ("!", false, false)
                                              .trim();

                double ratio = 1.0;
                if (token.containsChar ('.'))
                {
                    const double cents = token.getDoubleValue();
                    ratio = std::pow (2.0, cents / 1200.0);
                }
                else if (token.containsChar ('/'))
                {
                    const double num = token.upToFirstOccurrenceOf ("/", false, false).getDoubleValue();
                    const double den = token.fromFirstOccurrenceOf ("/", false, false).getDoubleValue();
                    if (den <= 0.0 || num <= 0.0)
                        return false;
                    ratio = num / den;
                }
                else
                {
                    const double intVal = token.getDoubleValue();
                    if (intVal <= 0.0)
                        return false;
                    ratio = intVal;
                }

                parsed.ratios.push_back (ratio);
            }

            const juce::ScopedLock sl (lock);
            scale = std::move (parsed);
            sclFileName = fileName;
            rawSclText = text;
            // If no custom KBM is active, align formal octave degree to loaded scale size
            if (rawKbmText.isEmpty())
            {
                kbm.mapSize = static_cast<int> (scale.ratios.size());
                kbm.formalOctaveDeg = kbm.mapSize;
                kbm.degreeMap.resize (static_cast<size_t> (kbm.mapSize));
                for (int d = 0; d < kbm.mapSize; ++d)
                    kbm.degreeMap[static_cast<size_t> (d)] = d;
            }
            rebuildTable();
            return true;
        }

        bool loadKbmFromString (const juce::String& text, const juce::String& fileName)
        {
            juce::StringArray rawLines;
            rawLines.addLines (text);

            juce::StringArray cleanLines;
            for (const auto& line : rawLines)
            {
                auto trimmed = line.upToFirstOccurrenceOf ("!", false, false).trim();
                if (trimmed.isNotEmpty())
                    cleanLines.add (trimmed);
            }

            if (cleanLines.size() < 7)
                return false;

            KbmData parsed;
            parsed.mapSize         = std::max (1, cleanLines[0].getIntValue());
            parsed.firstMidiNote   = juce::jlimit (0, 127, cleanLines[1].getIntValue());
            parsed.lastMidiNote    = juce::jlimit (0, 127, cleanLines[2].getIntValue());
            parsed.middleNote      = juce::jlimit (0, 127, cleanLines[3].getIntValue());
            parsed.referenceNote   = juce::jlimit (0, 127, cleanLines[4].getIntValue());
            parsed.referenceFreqHz = std::max (1.0, cleanLines[5].getDoubleValue());
            parsed.formalOctaveDeg = std::max (1, cleanLines[6].getIntValue());

            parsed.degreeMap.clear();
            for (int i = 0; i < parsed.mapSize; ++i)
            {
                if (7 + i < cleanLines.size())
                {
                    auto tok = cleanLines[7 + i].trim();
                    if (tok.equalsIgnoreCase ("x"))
                        parsed.degreeMap.push_back (-1);
                    else
                        parsed.degreeMap.push_back (tok.getIntValue());
                }
                else
                {
                    parsed.degreeMap.push_back (i);
                }
            }

            const juce::ScopedLock sl (lock);
            kbm = std::move (parsed);
            kbmFileName = fileName;
            rawKbmText = text;
            rebuildTable();
            return true;
        }

        // Audio-thread lock-free fractional MIDI lookup
        float getMappedMidiNote (int midiNote, int /*midiChannel*/ = -1) const noexcept
        {
            const int n = juce::jlimit (0, 127, midiNote);
            if (mtsEnabled.load (std::memory_order_relaxed) && mtsClient.hasMaster())
            {
                const double hz = mtsClient.noteToFrequency (n, -1);
                if (hz > 1.0)
                    return static_cast<float> (69.0 + 12.0 * std::log2 (hz / 440.0));
            }
            return mappedNotes[static_cast<size_t> (n)].load (std::memory_order_relaxed);
        }

        bool isNoteFiltered (int midiNote, int /*midiChannel*/ = -1) const noexcept
        {
            const int n = juce::jlimit (0, 127, midiNote);
            if (mtsEnabled.load (std::memory_order_relaxed) && mtsClient.hasMaster())
                return mtsClient.shouldFilterNote (n, -1);
            return unmappedNotes[static_cast<size_t> (n)].load (std::memory_order_relaxed);
        }

        void setMtsEnabled (bool enabled) noexcept { mtsEnabled.store (enabled, std::memory_order_relaxed); }
        bool isMtsEnabled() const noexcept         { return mtsEnabled.load (std::memory_order_relaxed); }
        bool isMtsMasterConnected() const noexcept { return mtsClient.hasMaster(); }
        juce::String getMtsScaleName() const       { return mtsClient.getScaleName(); }
        juce::String getMtsDebugStatus() const     { return mtsClient.getDebugStatus(); }

        juce::String getSclName() const { const juce::ScopedLock sl (lock); return sclFileName; }
        juce::String getKbmName() const { const juce::ScopedLock sl (lock); return kbmFileName; }

        void saveToXml (juce::XmlElement& parent) const
        {
            const juce::ScopedLock sl (lock);
            auto* tuningXml = parent.createNewChildElement ("MICROTUNING");
            tuningXml->setAttribute ("mtsEnabled", mtsEnabled.load() ? 1 : 0);
            tuningXml->setAttribute ("sclName", sclFileName);
            tuningXml->setAttribute ("kbmName", kbmFileName);
            if (rawSclText.isNotEmpty())
                tuningXml->createNewChildElement ("SCL_DATA")->addTextElement (rawSclText);
            if (rawKbmText.isNotEmpty())
                tuningXml->createNewChildElement ("KBM_DATA")->addTextElement (rawKbmText);
        }

        void loadFromXml (const juce::XmlElement& parent)
        {
            if (auto* tuningXml = parent.getChildByName ("MICROTUNING"))
            {
                resetTo12TET();
                setMtsEnabled (tuningXml->getIntAttribute ("mtsEnabled", 1) != 0);
                const auto sName = tuningXml->getStringAttribute ("sclName", "12-TET");
                const auto kName = tuningXml->getStringAttribute ("kbmName", "Default (A4=440)");

                if (auto* sclEl = tuningXml->getChildByName ("SCL_DATA"))
                    loadSclFromString (sclEl->getAllSubText(), sName);
                if (auto* kbmEl = tuningXml->getChildByName ("KBM_DATA"))
                    loadKbmFromString (kbmEl->getAllSubText(), kName);
            }
        }

    private:
        mutable juce::CriticalSection lock;
        DynamicMTSClient mtsClient;
        std::atomic<bool> mtsEnabled { true };

        ScaleData scale;
        KbmData kbm;
        juce::String sclFileName { "12-TET" };
        juce::String kbmFileName { "Default (A4=440)" };
        juce::String rawSclText;
        juce::String rawKbmText;

        std::array<std::atomic<float>, 128> mappedNotes {};
        std::array<std::atomic<bool>,  128> unmappedNotes {};

        double degreeToRatio (int totalDegree) const
        {
            const int scaleLen = static_cast<int> (scale.ratios.size());
            if (scaleLen <= 0)
                return 1.0;

            const double periodRatio = scale.ratios.back();
            int octaves = totalDegree / scaleLen;
            int step    = totalDegree % scaleLen;
            if (step < 0)
            {
                step += scaleLen;
                --octaves;
            }

            const double stepRatio = (step == 0) ? 1.0 : scale.ratios[static_cast<size_t> (step - 1)];
            return std::pow (periodRatio, static_cast<double> (octaves)) * stepRatio;
        }

        double midiToScaleDegree (int midiNote, bool& isUnmapped) const
        {
            if (midiNote < kbm.firstMidiNote || midiNote > kbm.lastMidiNote || kbm.mapSize <= 0)
            {
                isUnmapped = true;
                return 0.0;
            }

            const int rel = midiNote - kbm.middleNote;
            int cycle = rel / kbm.mapSize;
            int idx   = rel % kbm.mapSize;
            if (idx < 0)
            {
                idx += kbm.mapSize;
                --cycle;
            }

            const int deg = kbm.degreeMap[static_cast<size_t> (idx)];
            if (deg < 0)
            {
                isUnmapped = true;
                return 0.0;
            }

            isUnmapped = false;
            return static_cast<double> (cycle * kbm.formalOctaveDeg + deg);
        }

        void rebuildTable()
        {
            bool refUnmapped = false;
            const int refDeg = static_cast<int> (std::llround (midiToScaleDegree (kbm.referenceNote, refUnmapped)));
            const double refDegreeRatio = refUnmapped ? 1.0 : degreeToRatio (refDeg);

            for (int n = 0; n < 128; ++n)
            {
                bool unmapped = false;
                const int deg = static_cast<int> (std::llround (midiToScaleDegree (n, unmapped)));
                unmappedNotes[static_cast<size_t> (n)].store (unmapped, std::memory_order_relaxed);

                if (unmapped)
                {
                    mappedNotes[static_cast<size_t> (n)].store (static_cast<float> (n), std::memory_order_relaxed);
                }
                else
                {
                    const double ratio = degreeToRatio (deg) / refDegreeRatio;
                    const double hz    = kbm.referenceFreqHz * ratio;
                    const float fracMidi = static_cast<float> (69.0 + 12.0 * std::log2 (std::max (1.0, hz) / 440.0));
                    mappedNotes[static_cast<size_t> (n)].store (fracMidi, std::memory_order_relaxed);
                }
            }
        }
    };
}