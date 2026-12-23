#!/bin/bash
# Bygger prosjektet i mappen skriptet ligger i. Høyst to bygg går samtidig på maskinen, hver med sin egen logg og sitt eget lager.
# bygg.sh [flere valg]. Venter mens begge plassene er tatt. KJERNER = hvor mange filer som bygges samtidig (6)
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); UE="C:/Users/mathi/Epic Games/UE_5.9/Engine"; N="$UE/Binaries/ThirdParty/DotNet/10.0/win-x64"; LAAS=${PLASS:-$P/../bygg-plass}; mkdir -p Saved
Lever() { [ -n "$1" ] && tasklist //FI "PID eq $1" //NH 2>/dev/null | grep -q " $1 "; }
MIN=$(cat /proc/$$/winpid); FIKK=
trap '[ -n "$FIKK" ] && rm -f "$FIKK"' EXIT
while [ -z "$FIKK" ]; do
	for I in 1 2; do
		if (set -C; echo "$(basename "$P") $MIN" > "$LAAS-$I.lock") 2>/dev/null; then FIKK="$LAAS-$I.lock"; break; fi
		E=$(cat "$LAAS-$I.lock" 2>/dev/null); H=$(grep -oE "[0-9]+" <<< "$E" | tail -1)
		if [ -n "$H" ] && ! Lever "$H"; then [ "$(cat "$LAAS-$I.lock" 2>/dev/null)" = "$E" ] && rm -f "$LAAS-$I.lock"; fi # den som hadde plassen, er borte
	done
	[ -z "$FIKK" ] && sleep 2
done
# rett til UnrealBuildTool: Build.bat har en egen lås som slipper til ett bygg om gangen for hele motoren
export DOTNET_ROOT="$N" DOTNET_MULTILEVEL_LOOKUP=0 DOTNET_ROLL_FORWARD=LatestMajor
S=$SECONDS; (cd "$UE/Source" && "$N/dotnet.exe" ../Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll GardsspillEditor Win64 Development -Project="$P/Gardsspill.uproject" -NoMutex -NoHotReloadFromIDE -MaxParallelActions=${KJERNER:-6} -Log="$P/Saved/UBT.txt" -UBARootDir="$P/Intermediate/UBA" -UBAStoreCapacityGb=5 "$@") > Saved/bygg.log 2>&1; K=$?
echo "bygg $(basename "$P"): exit $K etter $((SECONDS - S)) s"; grep -aE "error|Result:|Unable" Saved/bygg.log | sort -u | cut -c1-300 | head -20
exit $K
