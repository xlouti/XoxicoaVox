# Xoxicoa Vox

A vocal-chop / choir effect: forces any sound through A-E-I-O-U vowel shapes (5-formant vocal tract) with a drawable
tempo-synced vowel sequencer, syllable chops with consonant onsets, a choir of up to 6 singers, breath and throat buzz.
JUCE 8, VST3 + AU (+ Standalone), macOS 10.15+ universal. See FEATURE_LIST.md for the producer-facing list and
CHANGELOG.md for changes.

## Build on a Mac (CI does this on macos-15-intel)
    cmake -S . -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
    cmake --build build-mac --config Release

The deployment target is fixed to 10.15 in CMakeLists.txt. After linking, cmake/weak_os_workgroup.py marks the
macOS 11 os_workgroup imports weak so Catalina can load the Intel slice. Pushing a tag like v1.0.0 builds and
publishes a release with XoxicoaVox_mac_vst3_au.zip and XoxicoaVox_mac_universal.zip.

## Tests (Linux or Mac)
    cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DXVX_BUILD_TESTS=ON
    cmake --build build-linux
    tests/run_all.sh build-linux

That writes reports/UNIT_TESTS.txt, reports/KNOB_AUDIBILITY.txt and reports/UI_TESTS.txt.
`XoxicoaVoxAudit demos <dir>` renders the before / after demo WAVs.

## Install
Copy `Xoxicoa Vox.vst3` to ~/Library/Audio/Plug-Ins/VST3 and `Xoxicoa Vox.component` to
~/Library/Audio/Plug-Ins/Components, then rescan in FL Studio.
