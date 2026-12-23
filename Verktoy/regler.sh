#!/bin/bash
# Alle regelprøvene samtidig, og folk med de to kjente feilene, som skal slå ut. Uten valg kjøres alle, ellers de du nevner, for eksempel: regler.sh vinter folk:1
cd "$(dirname "$0")/.." || exit 1
ALLE=$(cd Tester && ls *_test.cpp | sed 's/_test.cpp//' | grep -v '^ytelse$'); mkdir -p Saved/Regler; F=0; declare -A N
for T in ${@:-$ALLE folk:1 folk:2}; do cmd //c "Tester\\en.bat ${T/:/ }" > "Saved/Regler/${T/:/_}.log" 2>&1 & N[$T]=$!; done
for T in "${!N[@]}"; do
	wait "${N[$T]}"; K=$?; L="Saved/Regler/${T/:/_}.log"
	if [[ $T == *:* ]]; then [ $K = 1 ] && S="feiler, som den skal" || { S="FEIL: skulle ha slått ut, kode $K"; F=1; }
	elif [ $K = 0 ]; then S="ok"; else S="FEIL, kode $K"; F=1; fi
	echo "$T: $S. $(grep -aE 'sjekker,|feil' "$L" | tail -1)"
done
exit $F
