#!/bin/bash
# Bygger og kjører regelprøvene samtidig, og så selvtestene ved siden av hverandre, uten vindu og lyd. MAAL=1 måler tiden i selvtesten med maskinen for seg selv. Bildene havner i Saved/Bilder, Saved/BilderEkstra, Saved/BilderVinter, Saved/BilderFamilie og Saved/BilderUtvikler Saved/BilderForside
cd "$(dirname "$0")/.." || exit 1; source Verktoy/laas.sh
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; mkdir -p Saved/Bilder Saved/BilderEkstra Saved/BilderVinter Saved/BilderFamilie Saved/BilderHytter Saved/BilderOmraader Saved/BilderHaandverk Saved/BilderLege Saved/BilderTegn Saved/BilderKro Saved/BilderUtvikler Saved/BilderForside
# reglene bruker ikke Unreal, så de prøves mens spillet bygges
[ "$1" = spill ] || { cmd //c "Tester\\bygg.bat" > Saved/regler.log 2>&1; tail -3 Saved/regler.log; } &
"$UE/Build/BatchFiles/Build.bat" GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -WaitMutex > Saved/bygg.log 2>&1
grep -q "Result: Succeeded" Saved/bygg.log || { grep -E "error|Result" Saved/bygg.log | sort -u | cut -c1-260 | head -30; wait; exit 1; }
# $1: navn på loggen, $2: bildemappe, $3: ekstra valg
Spill() { timeout 280 "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -Selvtest -Bildemappe="$P/Saved/$2" -abslog="$P/Saved/$1.log" $STILLE -nosplash $3; local K=$?; echo "$1: exit $K"; grep -aE "SELVTEST|MANGLER|Fatal|Assert" "Saved/$1.log" | sed 's/.*Display: //' | cut -c1-200; }
# hver tar en av de tre plassene, og slipper den når spillet er ferdig
Tur() { ( TaLaas "${TRAAD:-$(basename "$P")}"; Spill "$@" ) & }
if [ -n "$MAAL" ]; then ( TaAlle "${TRAAD:-$(basename "$P")} måler"; Spill selvtest Bilder ); else Tur selvtest Bilder; fi
Tur ekstra BilderEkstra -Ekstra; Tur vinter BilderVinter "-Vinter${LAGRING:+ -Lagring=$LAGRING}"; Tur familie BilderFamilie -Familie; Tur hytter BilderHytter -Hytter; Tur omraader BilderOmraader -Omraader; Tur haandverk BilderHaandverk -Haandverk; Tur lege BilderLege -Lege; Tur tegn BilderTegn -Tegn; Tur kro BilderKro -Kro; Tur utvikler BilderUtvikler -Utvikler; Tur forside BilderForside "-Forside -Skjermbytte${GAMMEL:+ -Gammel=$GAMMEL}"; wait
