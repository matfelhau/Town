#!/bin/bash
# Tar bilde av begge dalene i Unreal samtidig. Bildene havner i Saved/<navn>.png. Bruk: bilde.sh [navn...]
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"
Ta() { rm -f "Saved/$1.png"; timeout 280 "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -Dal=$1 -Bilde="$P/Saved/$1.png" -abslog="$P/Saved/$1.log" -unattended -nosplash -nosound; echo "$1: exit $?"; grep -aE "DAL |Fatal|Assert" "Saved/$1.log" | sed 's/.*Log/Log/' | head -5; }
for N in "${@:-aar3}"; do Ta "$N" & done; wait
