#!/bin/bash
# Installerar FRAS. Kör från Terminal:  bash installera.command
set -e
cd "$(dirname "$0")"

VST3="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3" "$AU"

rm -rf "$VST3/FRAS.vst3" "$AU/FRAS.component"
cp -R FRAS.vst3 "$VST3/"
cp -R FRAS.component "$AU/"

# Pluginet är osignerat, så macOS spärrar det. Detta tar bort spärren.
xattr -dr com.apple.quarantine "$VST3/FRAS.vst3" "$AU/FRAS.component" FRAS.app 2>/dev/null || true

echo ""
echo "Klart! FRAS ligger nu i:"
echo "  $VST3"
echo "Starta om Bitwig, eller tryck Rescan under Settings > Locations > Plug-ins."
