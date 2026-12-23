#!/bin/bash
# Mathias bruker PC-en samtidig. Derfor kjøres bare ett testspill om gangen, uten synlig vindu og uten lyd, også når flere tråder prøver hver sin kopi.
# source Verktoy/laas.sh; TaLaas "trådnavn"; ... $STILLE ...; låsen slettes av seg selv når skriptet er ferdig
LAAS="${LAAS:-C:/Users/mathi/Desktop/Beta/spill-kjorer.lock}"; STILLE="-RenderOffscreen -nosound -unattended"; LAASPID=$(cat /proc/$$/winpid)
SlippLaas() { [ "$(sed -n 2p "$LAAS" 2>/dev/null | tr -d '\r')" = "$LAASPID" ] && rm -f "$LAAS"; return 0; }
TaLaas()
{
	local Eier Pid Sagt=
	trap SlippLaas EXIT; trap 'exit 130' INT TERM
	# noclobber: bare én kan lage filen
	until (set -C; printf '%s\n%s\n' "$1" "$LAASPID" > "$LAAS") 2>/dev/null; do
		Eier=$(sed -n 1p "$LAAS" 2>/dev/null); Pid=$(grep -oE '[0-9]+' "$LAAS" 2>/dev/null | tail -1)
		# er prosessen borte, tas låsen over. mv sørger for at bare én får gjort det
		if [ -n "$Pid" ] && ! MSYS_NO_PATHCONV=1 tasklist /FI "PID eq $Pid" /NH 2>/dev/null | grep -q " $Pid "; then mv "$LAAS" "$LAAS.$LAASPID" 2>/dev/null && rm -f "$LAAS.$LAASPID"; continue; fi
		[ -n "$Sagt" ] || { echo "Venter på spillet til «$Eier» (prosess $Pid)"; Sagt=1; }
		sleep 3
	done
}
