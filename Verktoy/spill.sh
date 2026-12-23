#!/bin/bash
# Kjører ett spill om gangen på maskinen, uten synlig vindu og uten lyd. Mathias kan sitte ved PC-en, og flere tråder deler den.
# spill.sh <logg> <bildemappe> <bredde> <høyde> [flere valg]. Venter mens et annet spill har låsen
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; LAAS="$P/../spill-kjorer.lock"; L=$1; M=$2; B=$3; H=$4; shift 4; mkdir -p "Saved/$M"
Lever() { [ -n "$1" ] && tasklist //FI "PID eq $1" //NH 2>/dev/null | grep -q " $1 "; }
sleep 10 # så andre som venter, slipper til mellom kjøringene
MIN=$(cat /proc/$$/winpid)
until (set -C; echo "$(basename "$P") $MIN" > "$LAAS") 2>/dev/null; do
	E=$(cat "$LAAS" 2>/dev/null); N=$(grep -oE "[0-9]+" <<< "$E" | tail -1)
	if [ -n "$N" ] && ! Lever "$N"; then [ "$(cat "$LAAS" 2>/dev/null)" = "$E" ] && rm -f "$LAAS"; else sleep 2; fi # tom fil: den andre skriver akkurat nå
done
trap 'rm -f "$LAAS"' EXIT
timeout ${TID:-280} "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -RenderOffscreen -windowed -ResX=$B -ResY=$H -ForceRes -Selvtest -Bildemappe="$P/Saved/$M" -abslog="$P/Saved/$L.log" -unattended -nosplash -nosound "$@"; K=$?
echo "$L: exit $K"; grep -aE "SELVTEST FEIL|SELVTEST FERDIG|SELVTEST TALL|YTELSE|MANGLER|Fatal|Assert" "Saved/$L.log" | sed 's/.*Display: //' | cut -c1-260
exit $K
