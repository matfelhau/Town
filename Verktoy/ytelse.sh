#!/bin/bash
# Fast ytelsesprøve av selve spillet, i 1920 x 1080 og på en bred skjerm, uten synlig vindu. Med -Krav feiler den når målene i Dokumenter/Ytelse.md ikke holdes
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); F=0
"C:/Users/mathi/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -WaitMutex > Saved/bygg.log 2>&1
grep -q "Result: Succeeded" Saved/bygg.log || { grep -E "error|Result" Saved/bygg.log | sort -u | cut -c1-260 | head -30; exit 1; }
for S in ${SKJERMER:-1920x1080 5120x1440}; do bash Verktoy/spill.sh "ytelse_$S" "BilderYtelse_$S" ${S%x*} ${S#*x} -Ytelse $1 || F=1; done
exit $F
