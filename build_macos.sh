#!/bin/bash
# Small Tone - compilation locale du VST3 (macOS universel, Xcode + CMake 3.22+)
#   ./build_macos.sh           -> dist/Small Tone.vst3
#   ./build_macos.sh install   -> copie aussi dans ~/Library/Audio/Plug-Ins/VST3
set -e
cd "$(dirname "$0")"
JOPT=""; [ -n "$JUCE_DIR" ] && JOPT="-DJUCE_DIR=$JUCE_DIR"
cmake -B build -G Xcode $JOPT
cmake --build build --config Release --parallel -- -quiet
B="build/SmallTone_artefacts/Release/VST3/Small Tone.vst3"
codesign --force --deep --sign - "$B"
mkdir -p dist; rm -rf "dist/Small Tone.vst3"; cp -R "$B" dist/
if [ "$1" = "install" ]; then
  D="$HOME/Library/Audio/Plug-Ins/VST3"; mkdir -p "$D"; rm -rf "$D/Small Tone.vst3"; cp -R "dist/Small Tone.vst3" "$D/"
  xattr -cr "$D/Small Tone.vst3" || true
fi
echo "Done : dist/Small Tone.vst3"
