# Gravity
**Bass enhancer for VST3 and Audio Units • Julas Audio**

Give a sub bass a little more presence on small speakers, reinforce a kick, or draw your own harmonic profile. Gravity adds a mono layer to the original signal, so the stereo image of the dry track stays intact.

**[Download Gravity 0.1.0 for macOS](https://github.com/julass-sys/Gravity/releases/download/v0.1.0/Gravity-0.1.0.zip)** · [Instrukcja po polsku](START-PL.txt)

![Gravity in Advanced view, with individual level controls for harmonics 2 through 32](Gravity-Advanced.png)

## Install on macOS

The release ZIP contains universal VST3 and AU builds for macOS 12 or later, the complete source, and the JUCE archive for offline builds. The green Code menu on GitHub downloads the source tree only.

1. Quit your DAW and unzip the release.
2. In Finder press **Cmd + Shift + G** and enter the destination for your preferred format.
3. Copy the entire plug-in bundle from the extracted Mac folder, then reopen your DAW and rescan plug-ins. Look for **Julas Audio → Gravity**.

| Format | Bundle | Destination |
| --- | --- | --- |
| VST3 | Gravity.vst3 | `~/Library/Audio/Plug-Ins/VST3/` |
| Audio Units | Gravity.component | `~/Library/Audio/Plug-Ins/Components/` |

The plug-ins are signed locally (ad hoc) and have no Apple notarization. If macOS blocks a downloaded bundle, you can build it locally from the included source. The optional Install-VST3.command script installs VST3 for the current user without overwriting an existing copy.

## Try it

- **Garage bite** brings out the upper harmonics of a bass line. Use Delta to hear just the added layer.
- **Deep octaves** adds two voices below the detected note. Floor mutes voices below the selected frequency. With a 60 Hz input and Floor at 20 Hz, the 30 Hz voice plays and the 15 Hz voice stays silent.
- **Custom** lets you draw the levels of H2 through H32 in Advanced view. Click a number to solo a partial. Flex is an extra voice tunable from −36 to +24 semitones.
- **Mix bus** uses Body, a parallel low-band saturation stage that works without pitch detection. Pitched voices follow one dominant note at a time and may jump or drop out on chords or short transients.

Mix controls the amount of added signal. The dry path stays at unity before Output and Guard. Guard limits sample peaks, so leave headroom for intersample peaks.

## Build from source

Use CMake 3.22+ and a C++20 compiler. The first build fetches JUCE 9.0.7 with a pinned SHA-256 digest. For offline use, place the JUCE-9.0.7.tar.gz file from the release's Project folder next to CMakeLists.txt.

- **macOS** — install Xcode Command Line Tools and CMake, then run `zsh Build-Mac.command`.
- **Windows x64** — install Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake on PATH. Run `Build-Windows.cmd`. Windows is source-only and untested in this release.

To run the portable engine tests without JUCE, use the following commands.

```sh
cmake -S . -B engine -DDSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build engine --config Release
ctest --test-dir engine -C Release --output-on-failure
```

For the full test suite, use `-DGRAVITY_QA=ON` instead of `-DDSP_ONLY=ON` in a fresh build directory. The macOS release passed DSP tests at 44.1, 48 and 96 kHz, editor checks, VST3 host rendering and a direct AU factory render on Apple Silicon. Intel runtime, system AU validation and individual DAWs have not been independently tested.

## Licence

Gravity is distributed under the [GNU Affero General Public License v3](LICENSE.md). See the [JUCE licensing notes](JUCE-LICENSE.md) and [VST3 SDK licence](VST3-LICENSE.txt). Full dependency sources and notices are included in the release.
