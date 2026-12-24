#!/bin/bash
# Mathias bruker PC-en samtidig. Derfor går testspillene uten synlig vindu og uten lyd, og høyst tre om gangen, på tvers av alle trådene og kopiene.
# source Verktoy/laas.sh; TaLaas "trådnavn"; ... $STILLE ...; SlippLaas. Plassen slippes av seg selv når skriptet, eller delen i ( ), er ferdig
# Tidsmålinger trenger maskinen for seg selv: TaAlle "trådnavn" venter på alle tre
# -Multiprocess: uten den starter hvert spill Build.bat for å sjekke byggeverktøyene, og står i kø bak alle trådene som bygger, ofte i flere minutter
PLASSER="${PLASSER:-C:/Users/mathi/Desktop/Beta/spill-plass-1.lock C:/Users/mathi/Desktop/Beta/spill-plass-2.lock C:/Users/mathi/Desktop/Beta/spill-plass-3.lock}"
MINNE=${MINNE:-5000}; STILLE="-RenderOffscreen -nosound -unattended -Multiprocess"; LAASPID=$(cat /proc/$$/winpid); MINE= # MINNE: så mange MB må være ledig før enda et spill starter
SlippLaas() { local L; for L in $MINE; do [ "$(sed -n 2p "$L" 2>/dev/null | tr -d '\r')" = "$LAASPID" ] && rm -f "$L"; done; MINE=; return 0; }
Ledig() { awk '/MemFree/ { print int($2 / 1024) }' /proc/meminfo; }
# $1: plassen, $2: navnet. noclobber: bare én kan lage filen. Er eieren borte, tas plassen over, og mv sørger for at bare én får gjort det
Prov()
{
	local Pid; if [ -e "$1" ]; then Pid=$(sed -n 2p "$1" 2>/dev/null | grep -oE '[0-9]+'); [ -n "$Pid" ] || Pid=$(grep -oE '[0-9]+' "$1" 2>/dev/null | tail -1); [ -n "$Pid" ] || return 1
		MSYS_NO_PATHCONV=1 tasklist /FI "PID eq $Pid" /NH 2>/dev/null | grep -q " $Pid " && return 1; mv "$1" "$1.$LAASPID.$BASHPID" 2>/dev/null && rm -f "$1.$LAASPID.$BASHPID"; fi
	(set -C; printf '%s\n%s\n' "$2" "$LAASPID" > "$1") 2>/dev/null && MINE="$MINE $1"
}
Feller() { trap SlippLaas EXIT; trap 'exit 130' INT TERM; }
TaLaas()
{
	local L Sagt=; Feller
	while :; do
		if [ "$(Ledig)" -ge "$MINNE" ]; then for L in $PLASSER; do Prov "$L" "$1" && return 0; done; fi
		[ -n "$Sagt" ] || { echo "Venter på en ledig plass ($(Ledig) MB ledig minne)"; Sagt=1; }; sleep 3
	done
}
TaAlle() { local L; Feller; for L in $PLASSER; do until Prov "$L" "$1"; do sleep 3; done; done; } # alltid i samme rekkefølge, så to som måler, ikke låser hverandre
