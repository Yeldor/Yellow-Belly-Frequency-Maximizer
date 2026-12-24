<p align="center"><img src="brandkit/farmer.png" alt="Yellow Belly: a farmer asleep on a couch with his belly out" width="420"></p>

# Yellow Belly Frequency Maximizer

Pick a frequency band on the spectrum and limit only that band. Everything outside it passes through.

**[Download the latest version](https://github.com/Yeldor/Yellow-Belly-Frequency-Maximizer/releases/latest)** (Windows 64-bit: VST®3. macOS 11 or newer, Apple silicon and Intel: VST3 and Audio Unit)

<img src="docs/vst-compatible.png" alt="VST Compatible" width="110">

![Screenshot](docs/screenshot.png)

## Install

### Windows

1. Close your DAW.
2. Copy the `Yellow Belly Frequency Maximizer.vst3` folder from the zip into `C:\Program Files\Common Files\VST3`.
3. Open your DAW and rescan plugins. In FL Studio: *Options > Manage plugins > Find more plugins*.

### Mac

1. Close your DAW and unzip the `-mac` download.
2. Open Terminal, type `bash` and a space, drag `install.sh` from the unzipped folder onto the window, and press Return.
3. Open your DAW and rescan plugins.

It installs the VST3 and the Audio Unit into `~/Library/Audio/Plug-Ins`. The Terminal step is needed because Apple charges developers a
yearly fee to vouch for their downloads. This free plugin isn't registered, so macOS blocks it until its "downloaded from the
internet" mark is removed, which [`install.sh`](brandkit/mac-install.sh) does. The zip's read-me explains how to do it by hand.

Every plugin in the family starts with **Yellow Belly**, so searching for that finds them all.

## Update

Press the yellow **UPDATE** button at the bottom of the plugin, then restart your DAW. The button fetches the newest
release from this page, checks its SHA-256 and swaps the plugin file. It contacts GitHub only when you press it.
On a Mac it updates the VST3 and the Audio Unit together.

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

macOS: install the Xcode command line tools, CMake and Ninja, then run `bash brandkit/mac-build.sh`. It builds the VST3 and Audio
Unit for Apple silicon and Intel and puts the zip in `dist/mac`. The downloads are built by
[GitHub's own Macs](.github/workflows/mac.yml), which also install them and run `auval` and `pluginval` on Apple silicon and Intel.

## Licence, terms and privacy

- **Licence:** [AGPL-3.0](LICENSE), because it is built with the open-source edition of [JUCE](https://juce.com).
- **Terms:** it is free and provided as is, without warranty. You use it at your own risk. [Read the terms](TERMS.md).
- **Privacy:** it collects nothing. [Read the privacy policy](PRIVACY.md).
- **Credits:** [licences of the code by other people](THIRD-PARTY-NOTICES.txt) that is built in.

VST is a registered trademark of Steinberg Media Technologies GmbH.
