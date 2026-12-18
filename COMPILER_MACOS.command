#!/bin/bash
# Small Tone (NINE HANDS | DSP) - compilation locale du VST3 sous macOS (binaire universel)
# Prerequis : Xcode (ou Command Line Tools), CMake 3.22+, Git.
# Usage : ./COMPILER_MACOS.command [dossier de destination]   (defaut : ~/Library/Audio/Plug-Ins/VST3)
set -e
cd "$(dirname "$0")"
DEST="${1:-$HOME/Library/Audio/Plug-Ins/VST3}"
JUCEOPT=""; [ -n "$JUCE_DIR" ] && JUCEOPT="-DJUCE_DIR=$JUCE_DIR"
command -v cmake >/dev/null || { echo "CMake introuvable (brew install cmake)"; exit 1; }
cmake -B build -G Xcode $JUCEOPT
cmake --build build --config Release --parallel -- -quiet
B="build/SmallTone_artefacts/Release/VST3/Small Tone.vst3"
codesign --force --deep --sign - "$B"
mkdir -p "$DEST"; rm -rf "$DEST/Small Tone.vst3"; cp -R "$B" "$DEST/"
xattr -cr "$DEST/Small Tone.vst3" || true
echo "Done : $DEST/Small Tone.vst3"
