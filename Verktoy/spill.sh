#!/bin/bash
# Kjører et spill uten synlig vindu og uten lyd. Mathias kan sitte ved PC-en, og flere tråder deler den.
# Uten -Multiprocess venter hvert spill på byggekøen når det starter.
# spill.sh <logg> <bildemappe> <bredde> <høyde> [flere valg]. Tre spill kan gå samtidig. Med -Ytelse tas alle tre plassene, ellers blir tallene feil
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; PLASS="${PLASS:-$P/../spill-plass}"; L=$1; M=$2; B=$3; H=$4; shift 4; mkdir -p "Saved/$M"
Lever() { [ -n "$1" ] && tasklist //FI "PID eq $1" //NH 2>/dev/null | grep -q " $1 "; }
MIN=$(cat /proc/$$/winpid); MINE=()
# tar en plass hvis den er ledig. En lås fra et program som ikke lever, fjernes. Er filen tom, skriver den andre akkurat nå
Ta() {
	(set -C; echo "$(basename "$P") $MIN" > "$1") 2>/dev/null && { MINE+=("$1"); return 0; }
	local E N; E=$(cat "$1" 2>/dev/null); N=$(grep -oE "[0-9]+" <<< "$E" | tail -1)
	[ -n "$N" ] && ! Lever "$N" && [ "$(cat "$1" 2>/dev/null)" = "$E" ] && rm -f "$1"
	return 1
}
trap 'rm -f "${MINE[@]}"' EXIT
sleep 3 # så andre som venter, slipper til mellom kjøringene
if [[ " $* " == *" -Ytelse "* ]]; then
	# alltid i samme rekkefølge, så to målinger aldri venter på hverandre
	for I in 1 2 3; do until Ta "$PLASS-$I.lock"; do sleep 2; done; done
else
	until Ta "$PLASS-1.lock" || Ta "$PLASS-2.lock" || Ta "$PLASS-3.lock"; do sleep 2; done
fi
timeout ${TID:-280} "$UE/Binaries/Win64/UnrealEditor.exe" "$P/Gardsspill.uproject" -game -RenderOffscreen -windowed -ResX=$B -ResY=$H -ForceRes -Selvtest -Bildemappe="$P/Saved/$M" -abslog="$P/Saved/$L.log" -unattended -nosplash -nosound -Multiprocess "$@"; K=$?
echo "$L: exit $K"; grep -aE "SELVTEST FEIL|SELVTEST FERDIG|SELVTEST TALL|YTELSE|MANGLER|Fatal|Assert" "Saved/$L.log" | sed 's/.*Display: //' | cut -c1-260
exit $K
