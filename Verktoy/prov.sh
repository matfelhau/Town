#!/bin/bash
# Bygger og kjører regelprøvene samtidig, og så selvtestene én om gangen, uten vindu og lyd. Bildene havner i Saved/Bilder, Saved/BilderEkstra, Saved/BilderVinter, Saved/BilderFamilie og Saved/BilderUtvikler
cd "$(dirname "$0")/.." || exit 1; source Verktoy/laas.sh
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; mkdir -p Saved/Bilder Saved/BilderEkstra Saved/BilderVinter Saved/BilderFamilie Saved/BilderUtvikler
# reglene bruker ikke Unreal, så de prøves mens spillet bygges
[ "$1" = spill ] || { cmd //c "Tester\\bygg.bat" > Saved/regler.log 2>&1; tail -3 Saved/regler.log; } &
"$UE/Build/BatchFiles/Build.bat" GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -WaitMutex > Saved/bygg.log 2>&1
grep -q "Result: Succeeded" Saved/bygg.log || { grep -E "error|Result" Saved/bygg.log | sort -u | cut -c1-260 | head -30; wait; exit 1; }
# $1: navn på loggen, $2: bildemappe, $3: ekstra valg
Spill() { timeout 280 "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -Selvtest -Bildemappe="$P/Saved/$2" -abslog="$P/Saved/$1.log" $STILLE -nosplash $3; local K=$?; echo "$1: exit $K"; grep -aE "SELVTEST|MANGLER|Fatal|Assert" "Saved/$1.log" | sed 's/.*Display: //' | cut -c1-200; }
# låsen slippes mellom hver, så andre tråder slipper til
Tur() { TaLaas "${TRAAD:-$(basename "$P")}"; Spill "$@"; SlippLaas; sleep 4; }
Tur selvtest Bilder; Tur ekstra BilderEkstra -Ekstra; Tur vinter BilderVinter "-Vinter${LAGRING:+ -Lagring=$LAGRING}"; Tur familie BilderFamilie -Familie; Tur utvikler BilderUtvikler -Utvikler; wait
