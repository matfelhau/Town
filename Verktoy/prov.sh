#!/bin/bash
# Bygger og kjører regelprøvene samtidig, og så selvtestene, opptil tre om gangen, uten vindu og lyd. Bildene havner i Saved/Bilder, Saved/BilderEkstra, Saved/BilderVinter, Saved/BilderFamilie, Saved/BilderUtvikler og Saved/BilderForside
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; F=0
# reglene bruker ikke Unreal, så de prøves mens spillet bygges
[ "$1" = spill ] || { cmd //c "Tester\\bygg.bat" > Saved/regler.log 2>&1; tail -3 Saved/regler.log; } &
"$UE/Build/BatchFiles/Build.bat" GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -WaitMutex > Saved/bygg.log 2>&1
grep -q "Result: Succeeded" Saved/bygg.log || { grep -E "error|Result" Saved/bygg.log | sort -u | cut -c1-260 | head -30; wait; exit 1; }
# $1: navn på loggen, $2: bildemappe, resten: valg til spillet. spill.sh venter til en av de tre plassene er ledig
Tur() { local L=$1 M=$2; shift 2; bash Verktoy/spill.sh "$L" "$M" 1920 1080 "$@" > "Saved/$L.txt" 2>&1; local K=$?; cat "Saved/$L.txt"; return $K; }
PIDER=(); Start() { Tur "$@" & PIDER+=($!); }
Start selvtest Bilder; Start ekstra BilderEkstra -Ekstra; Start vinter BilderVinter -Vinter ${LAGRING:+"-Lagring=$LAGRING"}; Start familie BilderFamilie -Familie; Start utvikler BilderUtvikler -Utvikler; Start forside BilderForside -Forside -Skjermbytte ${GAMMEL:+"-Gammel=$GAMMEL"}
for I in "${PIDER[@]}"; do wait "$I" || F=1; done; wait; exit $F
