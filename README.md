![GitHub Release](https://img.shields.io/github/v/release/akbrucke/Winepress?color=%23C1385B) [![Windows](https://custom-icon-badges.demolab.com/badge/Windows-0078D6?logo=windows11&logoColor=white)](#) [![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black)](#)


# Winepress
<p align="center">
   <img width="546" height="131" alt="WinepressLogo" src="https://github.com/user-attachments/assets/95e3c9ba-7fe1-4561-9e9e-d70211c753c4" />
</p>
Custom analog-modeled tube-driven polyphonic synthesizer made with JUCE Framework and chowdsp_wdf, vibe-coded and then refined with a human touch

## Overview & Design Philosophy  

Winepress is an 8 or 16-voice polyphonic synthesizer designed to squeeze the most out of the concept of inertia. Basic DSP math is fast - too fast to sound analog. Winepress is a test case for all the ways you can slow that math down. It's modeled around vintage vacuum tube circuits, Wave Digital Filter (WDF) reactive networks, passive capacitor envelopes, and an interactive high-voltage power supply. Rather than treating each voice as an isolated mathematical oscillator, every active voice in Winepress draws current from a shared 5U4GB tube-rectified B+ voltage rail fed by the front-panel AC-X line transformer.  

When dense chords are played, high current draw causes the B+ rail to sag dynamically, gently compressing headroom, shifting triode grid bias, slowing capacitor slew rates, and introducing subtle 120 Hz full-wave rectifier ripple. Paired with per-voice passive component tolerances, continuous waveform morphing, noisy LFOs, and per-node CV slew, Winepress naturally produces living harmonic movement even before external modulation is applied.  

Audio samples can be heard [**here.**](https://samply.app/p/CW9pcaPl5PbUUSlQi1RZ?si=ZNlMnK9YXVcDfxra15bapXF2FXi2)  

## What's New in v2.0.0

* **Wave Digital Filter (WDF) Ladder Core (`chowdsp_wdf`):** Replaced the v1 algebraic filter with a 2x polyphase-oversampled 4-stage WDF RC capacitor ladder driven by a wave-digital differential-pair diode saturation stage whose thermal voltage dynamically tracks live B+ rail headroom.  

* **8x-Oversampled WDF Pentode & Transformer Output Stage:** Models grid-coupling capacitor charging, asymmetric pentode conduction, and transformer primary core saturation across the stereo bus.  

* **New / Aged Output Voicing Toggle:** Added a switchable voicing selector in the **B+ POWER** header. **New** runs the transformer output stage wide open; **Aged** engages a vintage transformer winding roll-off, dipping further as AC-X voltage is starved.  

* **Click-Free Voice & Envelope Handling:** Seamless same-note retriggering preserves active filter capacitor charge, oscillator phase, and envelope slew state, paired with a 3 ms de-click crossfade tail when stealing voices across different pitches.

## Per-Voice & Global Signal Flow  

Each voice generates two continuous-morph oscillators and a sub-oscillator, drives them through asymmetric triode grid-conduction stages, filters the summed signal through a 2x-oversampled Wave Digital Filter (WDF) capacitor ladder, and shapes amplitude through a capacitor-coupled VCA before summing into the shared 8x-oversampled WDF stereo power-tube and output transformer stage.  

* **Per-Voice Component Tolerances:** At initialization, each of the 16 voices receives deterministic analog tolerances for pitch offset, filter cutoff tracking, capacitor charge/discharge timing, and triode grid bias, scaled globally by the Comp Tolerance trimmer.  

* **Shared B+ Power Coupling:** Every active voice feeds its instantaneous current draw back into the shared power supply, modulating pitch stability, filter saturation headroom, cutoff ceiling, and envelope slew across all sounding notes simultaneously.

## Oscillators & Triode Grid Saturation  

Winepress pairs two continuously morphing, antialiased PolyBLEP oscillators (Triangle → Saw → Pulse) with dedicated triode tube saturation stages before the filter. Each oscillator runs through an asymmetric vacuum-tube waveshaper governed by a Grid Bias control - shifting the operating point to generate rich even-order harmonics and dynamic duty-cycle compression - while Osc 1 adds a two-stage Drive circuit for aggressive preamp clipping and punch. Because every voice draws from a shared, sag-reactive B+ power rail, starving the AC-X voltage introduces organic thermal pitch drift, ripple, and headroom compression directly at the oscillator core.  

## WDF Ladder Filter & Capacitor Envelopes  

The filter section implements a 2x-oversampled 4-pole Wave Digital Filter RC capacitor ladder with a nonlinear differential-pair diode saturation input stage and selectable 12 dB or 24 dB slopes. Internal feedback incorporates frequency-dependent high-frequency resonance tapering alongside live B+ rail headroom scaling so self-oscillation stays warm, musical, and controlled across the keyboard.  

* **RC Capacitor Envelopes (AMP & FLT):** Both ADSR generators model exponential RC capacitor charging toward an internal overshoot rail with voltage-starved output slew. Lowering AC-X voltage increases capacitor inertia, giving even short attacks a velvety, rounded transient edge.

## B+ Power Supply, AC-X & Calibration Drawer

The B+ Power section and expandable MORE calibration drawer govern the global electrical behavior, output voicing, and voice distribution of the synthesizer. Every voice draws current from a shared, sag-reactive B+ high-voltage rail governed by the AC-X variable voltage control. Lowering the AC-X supply introduces organic thermal pitch drift, 120 Hz full-wave rectifier ripple, slower capacitor charge curves, and earlier tube and transformer core saturation across the entire synthesizer.  

* **New / Aged Voicing:** Toggles the 8x-oversampled WDF output stage between modern full-bandwidth response (**New**) and vintage transformer winding capacitance roll-off (**Aged**).

* **Voice Spread:** Fans alternating voices across the stereo field up to 80%, transitioning into hard left/right dual-channel panning from 80% to 100%.  

* **Comp Tolerance:** Scales per-voice analog drift in pitch, filter cutoff, envelope capacitor timing, and triode grid bias.  

* **Rectifier Sag:** Controls the depth and recovery time of the 5U4GB vacuum-tube rectifier B+ voltage droop during polyphonic chord swells.

## Dirty LFOs & CV-Slew Modulation Matrix

Clicking MATRIX in the top header flips the center display from the dual-trace oscilloscope to two AC-X-coupled noisy LFOs, feeding four independent modulation routing nodes with dedicated per-node analog CV slew.  

## Microtuning Support

Winepress includes native microtuning support via direct Scala (`.scl` and `.kbm`) file loading and real-time ODDSOUND MTS-ESP client integration. Accessible from the expandable calibration drawer, you can import custom scale definitions and keyboard mappings - complete with unmapped-key filtering and XML preset state saving - or toggle MTS-ESP to lock automatically onto a session-wide tuning master. Every active voice continuously tracks tuning updates per sample, allowing smooth, real-time pitch morphing across sustained chords without retriggering envelopes or losing Winepress's per-voice analog tolerance and voltage-starved pitch drift.  

## Screenshots 

<img width="982" height="640" alt="Winepress" src="https://github.com/user-attachments/assets/bac24c2e-f68b-4551-a541-4a2daa866da5" />  
<img width="982" height="766" alt="Winepress 2" src="https://github.com/user-attachments/assets/a0541ebc-dd2d-4b12-a24f-c635072b85be" />

## Theme Studio
Clicking the Winepress logo opens the Theme Studio, where you can select from available themes, as well as create your own and save them to the themes folder (created automatically on startup.) Themes are stored as simple XML files. For additional themes and presets, I've started a Winepress-Extra repo [**here**](https://github.com/akbrucke/Winepress-Extra) (that you can contribute to!)  

## Installation
Currently, Winepress is released for Windows (VST3) and Linux (CLAP). Mac releases coming soon. To grab the latest prebuilt release, head to the [releases page.](https://github.com/akbrucke/Winepress/releases) 

If building from source, Winepress uses CMake and automatically fetches JUCE (`9.0.5`), chowdsp_wdf, and CLAP (if needed) during configuration.   

## Building from Source (Windows)  

### Prerequisites
* **Git**
* **CMake 3.22 or newer**
* **Visual Studio 2022** (Community Edition or newer) with the **Desktop development with C++** workload installed

### Build Steps

1. Clone the repository
   
2. Open a terminal in the root folder and run  
`cmake -B build -G "Visual Studio 17 2022" -A x64`  
And then compile the release build:  
`cmake --build build --config Release`

3. Locate & Install the VST3 Plugin  
The finished VST3 bundle/CLAP plugin will be located in `build\Winepress_artefacts\Release`  
Copy `Winepress.vst3` into your system VST3 folder so your DAW can detect it.  
On Windows, this would be: `C:\Program Files\Common Files\VST3\`  
Or, for Standalone, copy `Winepress.exe` into `C:\Program Files\Hanging Puppet Audio\Winepress`  

## Building from Source (macOS, Apple silicon)

### Prerequisites
* **Xcode Command Line Tools**  
* **Homebrew**  
* **CMake 3.22 or newer**  
* **Ninja**  
(Full Xcode is not required)  

### Build Steps

1. Clone the repository  

2. Open a terminal in the root folder and run  
`cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`   
then `cmake --build build`  

3. Locate & Install the VST3/AU Plugin  
The finished VST3/AU bundles will be located in `build\Winepress_artefacts\Release`  
Copy `Winepress.vst3` into your system VST3 folder so your DAW can detect it.  
On macOS, this would be: `~/Library/Audio/Plug-Ins/VST3/`  
Or, for AU, copy `Winepress.component` into `~/Library/Audio/Plug-Ins/Components/`  

- *Note that macOS AU builds are untested currently*  

## Building from Source (Linux)  

### Prerequisites  

- Winepress requires standard C++ build tools along with X11, FreeType, ALSA, and WebKit/GTK to compile CLAP targets on Linux. The CMakeLists.txt automatically fetches JUCE, chowdsp_wdf, CLAP.  

### Build Steps  

1. Clone the repository  

2. Open a terminal in the root folder and run:  
`cmake -B build -DCMAKE_BUILD_TYPE=Release`  
And then compile the CLAP release target:  
`cmake --build build`  

3. Locate & Install the CLAP Plugin  
The finished CLAP binary will be located at `build/Winepress_artefacts/Release/CLAP/Winepress.clap`  
Copy `Winepress.clap` into your local CLAP folder so your DAW can detect it:  
`~/.clap` 

## Changelog  
WINEPRESS v2.0.0 (December 2, 2026)  
-Replaced the algebraic ZDF/TPT filter with a 2x polyphase-oversampled 4-stage Wave Digital Filter (`chowdsp_wdf`) RC capacitor ladder and differential-pair diode saturation stage coupled to live B+ rail headroom.  
-Replaced the output stage with an 8x-oversampled WDF pentode and output transformer model (`lPrimary` / `rLoad`) with block-batched oversampling.  
-Added the **New / Aged** output voicing selector to the B+ Power card header (full-bandwidth vs. vintage transformer winding roll-off).  
-Added seamless same-note retriggering and a 3 ms crossfade tail for voice stealing to eliminate transient clicks.  
-Fixed window height compounding when closing and re-opening the editor with the MORE calibration drawer open, and tightened knob label/value alignment.  
-Recalibrated all factory presets and updated the user manual for v2.0.0.  

WINEPRESS v1.1.0 (November 30, 2026)  
-Added Theme Studio: click the logo to open a separate window to select, create, and save themes (stored in your local Winepress presets folder inside a new folder called Themes.) Opening the plugin for the first time creates the Themes folder and populates it with the two stock themes.  
-Turning Slew to zero on either LFO no longer makes the LFO modulation noise audible through the signal.  
-The Glide function has been updated to feel predictable and consistent.  

WINEPRESS v1.0.0 (November 30, 2026)  
-Released
