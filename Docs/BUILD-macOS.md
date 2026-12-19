# Building LeDelai on macOS

On macOS LeDelai builds as a **VST3** plug-in, an **Audio Unit (AU)** and a
**Standalone** application. Release builds are universal binaries for Apple
Silicon and Intel Macs (`arm64;x86_64`) with a minimum deployment target of
macOS 11.0.

## Prerequisites

| Tool | Minimum | Notes |
| --- | --- | --- |
| macOS | 11.0 | Big Sur or newer |
| Xcode Command Line Tools | Xcode 14+ | Provides Apple Clang and the macOS SDK |
| CMake | 3.22 | 3.25+ recommended |
| Ninja | any | Required by the `release` / `dev` presets |
| Git | any | Only needed for the automatic JUCE download |
| JUCE | 9.0.7 | Local checkout or automatic FetchContent |

## Install the tools

```bash
# Compiler and SDK
xcode-select --install

# CMake and Ninja (Homebrew)
brew install cmake ninja

# Verify
cmake --version
ninja --version
clang++ --version
```

If you prefer the full Xcode IDE, install Xcode from the App Store and accept
its licence once:

```bash
sudo xcodebuild -license accept
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
```

## Getting JUCE

The build looks for JUCE in this order:

1. `JUCE_DIR` (environment or CMake cache variable)
2. `~/JUCE/CMakeLists.txt`
3. GitHub (`juce-framework/JUCE`, tag `9.0.7`) through CMake `FetchContent`

To use a local checkout (recommended, and required for offline builds):

```bash
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git ~/JUCE
```

## Build with the helper script

```bash
# Universal release build (VST3 + AU + Standalone)
./Scripts/build-macos.sh

# Debug build with the preview tool and tests, then run ctest
./Scripts/build-macos.sh dev

# Xcode project, built in Debug
./Scripts/build-macos.sh xcode
```

The script exports `JUCE_DIR="$HOME/JUCE"` automatically when that directory
exists.

## Build with CMake presets directly

```bash
# Universal release build
JUCE_DIR=~/JUCE cmake --preset release
cmake --build --preset release --parallel

# Debug + tools + tests
JUCE_DIR=~/JUCE cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev --output-on-failure

# Xcode project
JUCE_DIR=~/JUCE cmake --preset xcode
cmake --build --preset xcode --config Debug --parallel
```

After configuring the `xcode` preset, open `build/xcode/LeDelai.xcodeproj` to
edit, run and debug from Xcode.

### Building only one architecture

To speed up local development you can override the universal list:

```bash
cmake --preset release -DCMAKE_OSX_ARCHITECTURES=arm64
```

or use `x86_64` on an Intel Mac. Remove the override before producing a
release, or configure a fresh build directory.

## Artefacts

| Preset | Artefact | Path |
| --- | --- | --- |
| `release` / `dev` | VST3 | `build/<preset>/LeDelai_artefacts/<Config>/VST3/LeDelai.vst3` |
| `release` / `dev` | AU | `build/<preset>/LeDelai_artefacts/<Config>/AU/LeDelai.component` |
| `release` / `dev` | Standalone | `build/<preset>/LeDelai_artefacts/<Config>/Standalone/LeDelai.app` |
| `dev` | Preview tool | `build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview` |
| `dev` | Tests | `build/dev/LeDelaiTests_artefacts/Debug/LeDelaiTests` |

`<Config>` is `Release` for the `release` preset and `Debug` for `dev`. For
the Xcode preset, artefacts live under `build/xcode/LeDelai_artefacts/Debug/`.

Verify the universal architectures with:

```bash
lipo -info build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3/Contents/MacOS/LeDelai
```

## Installing the plug-in

```bash
# VST3 for the current user
mkdir -p ~/Library/Audio/Plug-Ins/VST3
cp -R build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3 \
      ~/Library/Audio/Plug-Ins/VST3/

# AU for the current user
mkdir -p ~/Library/Audio/Plug-Ins/Components
cp -R build/release/LeDelai_artefacts/Release/AU/LeDelai.component \
      ~/Library/Audio/Plug-Ins/Components/

# System-wide installation
sudo cp -R build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3 \
      /Library/Audio/Plug-Ins/VST3/
sudo cp -R build/release/LeDelai_artefacts/Release/AU/LeDelai.component \
      /Library/Audio/Plug-Ins/Components/
```

Restart your host or rescan plug-ins. To audition without a DAW, double-click
`build/release/LeDelai_artefacts/Release/Standalone/LeDelai.app`.

Validate the Audio Unit from the command line:

```bash
auval -v aufx Ldly Onct
```

Validate the VST3 with [pluginval](https://github.com/Tracktion/pluginval):

```bash
pluginval --strictness-level 7 --validate \
    build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3
```

## Code signing and notarisation

Local development builds are ad-hoc signed and work on the machine that built
them. If you download a pre-built artefact through a browser, macOS may attach
a quarantine flag; you can clear it for local testing:

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/LeDelai.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/LeDelai.component
```

For distribution, sign both bundles with a Developer ID Application
certificate, enable the hardened runtime and notarise the archive:

```bash
codesign --force --deep --options runtime \
    --sign "Developer ID Application: Your Name (TEAMID)" \
    build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3
codesign --force --deep --options runtime \
    --sign "Developer ID Application: Your Name (TEAMID)" \
    build/release/LeDelai_artefacts/Release/AU/LeDelai.component

ditto -c -k --keepParent build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3 LeDelai-vst3.zip
xcrun notarytool submit LeDelai-vst3.zip --keychain-profile "notary-profile" --wait
xcrun stapler staple build/release/LeDelai_artefacts/Release/VST3/LeDelai.vst3
```

You can also pass signing options through CMake when configuring, for example:

```bash
cmake --preset release \
  -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY="Developer ID Application"
```

## Running the tests and preview

```bash
ctest --preset dev --output-on-failure
```

On macOS a window server is available in a normal desktop session, so the
preview tool can render directly:

```bash
./build/dev/LeDelaiPreview_artefacts/Debug/LeDelaiPreview Docs/screenshot.png 1.5
```

In a headless CI session without a window server, skip the screenshot step;
the plug-in tests do not require one.

## Troubleshooting

**`xcrun: error: invalid active developer path`.**  
Run `xcode-select --install` and make sure the command completes.

**CMake cannot find a generator named Ninja.**  
Install Ninja with `brew install ninja`. Alternatively use the `xcode` preset,
which uses the Xcode generator and does not need Ninja.

**AU not listed in a host.**  
Confirm `LeDelai.component` is in `~/Library/Audio/Plug-Ins/Components`, run
`auval -v aufx Ldly Onct` to check the component is valid, then restart the
host. Logic Pro and GarageBand cache Audio Units; a restart or a plug-in rescan
is usually required.

**The plug-in is blocked by Gatekeeper.**  
Unsigned builds downloaded from the internet are quarantined. Build locally,
remove the quarantine attribute for testing (see above), or sign and notarise
the bundle for distribution.

**Apple Silicon vs. Intel host cannot load the plug-in.**  
A universal binary should load in both. Check with `lipo -info` and make sure
you did not configure with a single `CMAKE_OSX_ARCHITECTURES` override.
