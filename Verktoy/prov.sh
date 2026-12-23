#!/bin/bash
# Bygger, og kjører regelprøvene og selvtesten samtidig. Bildene havner i Saved/Bilder
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; mkdir -p Saved/Bilder
"$UE/Build/BatchFiles/Build.bat" GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -WaitMutex > Saved/bygg.log 2>&1
grep -q "Result: Succeeded" Saved/bygg.log || { grep -E "error|Result" Saved/bygg.log | sort -u | cut -c1-260 | head -30; exit 1; }
Spill() { timeout 280 "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -Selvtest -Bildemappe="$P/Saved/Bilder" -abslog="$P/Saved/selvtest.log" -unattended -nosplash; echo "Selvtest: exit $?"; grep -aE "SELVTEST|MANGLER|Fatal|Assert" Saved/selvtest.log | sed 's/.*Display: //' | cut -c1-200; }
[ "$1" = spill ] || { cmd //c "Tester\\bygg.bat" > Saved/regler.log 2>&1; tail -3 Saved/regler.log; } &
Spill & wait
