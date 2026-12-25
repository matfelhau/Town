#!/bin/bash
# Kjører et spill uten synlig vindu og uten lyd. Mathias kan sitte ved PC-en, og flere tråder deler den.
# spill.sh <logg> <bildemappe> <bredde> <høyde> [flere valg]. Plassene styres av laas.sh. Med -Ytelse tas alle tre, ellers blir tallene feil
cd "$(dirname "$0")/.." || exit 1; source Verktoy/laas.sh
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; NAVN="${TRAAD:-$(basename "$P")}"; L=$1; M=$2; B=$3; H=$4; shift 4; mkdir -p "Saved/$M"
sleep 3 # så andre som venter, slipper til mellom kjøringene
if [[ " $* " == *" -Ytelse "* ]]; then TaAlle "$NAVN måler"; else TaLaas "$NAVN"; fi
timeout ${TID:-280} "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -windowed -ResX=$B -ResY=$H -ForceRes -Selvtest -Bildemappe="$P/Saved/$M" -abslog="$P/Saved/$L.log" $STILLE -nosplash "$@"; K=$?
echo "$L: exit $K"; grep -aE "SELVTEST FEIL|SELVTEST FERDIG|SELVTEST TALL|YTELSE|MANGLER|Fatal|Assert" "Saved/$L.log" | sed 's/.*Display: //' | cut -c1-260
exit $K
