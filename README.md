<p align="center"><img src="brandkit/farmer.png" alt="Yellow Belly: a farmer asleep on a couch with his belly out" width="420"></p>

# Yellow Belly Frequency Maximizer

Pick a frequency band on the spectrum and limit only that band. Everything outside it passes through.

**[Download the latest version](https://github.com/Yeldor/Yellow-Belly-Frequency-Maximizer/releases/latest)** (Windows 64-bit, VST3)

![Screenshot](docs/screenshot.png)

## Install

1. Close your DAW.
2. Copy the `Yellow Belly Frequency Maximizer.vst3` folder from the zip into `C:\Program Files\Common Files\VST3`.
3. Open your DAW and rescan plugins. In FL Studio: *Options > Manage plugins > Find more plugins*.

Every plugin in the family starts with **Yellow Belly**, so searching for that finds them all.

## Update

Press the yellow **UPDATE** button at the bottom of the plugin, then restart your DAW. The button fetches the newest
release from this page, checks its SHA-256 and swaps the plugin file. It contacts GitHub only when you press it.

## Controls

| Control | What it does |
|---|---|
| **Spectrum** | Shows the input and output. Drag the two band edges to choose the range (low 20 Hz to 4 kHz, high 50 Hz to 20 kHz). |
| **Threshold / Ceiling** | Where limiting starts, and the level the band never passes. |
| **Attack / Release** | How fast it clamps down and lets go. |
| **Band Gain** | Level of the limited band. |
| **Mix** | Blend of limited and dry band. |
| **GR** | Live gain reduction. |

## Build

Visual Studio 2022 with "Desktop development with C++" and CMake. JUCE 8.0.14 is fetched automatically.

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target FreqMaximizer_VST3
```

## Licence

[AGPL-3.0](LICENSE), because it is built with the open-source edition of [JUCE](https://juce.com). Provided as is, without
warranty. VST is a trademark of Steinberg Media Technologies GmbH.
