#!/usr/bin/env bash
# Bygger og kjører alle regelprøvene, flere om gangen. Prøver som måler fart, kjører alene til slutt
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
export bygg kjerne=Source/Gardsspill/Kjerne flagg="-std=c++20 -O2 -pthread"
antall=$(nproc)
# Samme utvalg som før med GARD_ALLE_FRO=1. Bygg Bygd.h én gang for
# prøver som starter med Bygd.h eller Juks.h (som selv starter med Bygd.h).
printf '#include "%s/%s/Bygd.h"\n' "$PWD" "$kjerne" > "$bygg/felles.h"
mkdir "$bygg/prover"
g++ $flagg -x c++-header "$bygg/felles.h" -o "$bygg/felles.h.gch"

prov() {
    local navn=$1 valg=()
    if [[ $(grep -m1 -vE '^[[:space:]]*(//|$)' "Tester/${navn}_test.cpp") =~ ^#include\ \"\.\./Source/Gardsspill/Kjerne/(Bygd|Juks)\.h\"$ ]]; then
        valg=(-include "$bygg/felles.h")
    fi
    g++ $flagg "${valg[@]}" -c "Tester/${navn}_test.cpp" -o "$bygg/prover/$navn.o"
}
# De tyngste først, så ingen av dem blir igjen til slutt. En ny prøve trenger ikke stå her
tunge=(spiller utferd kart statistikk naboskap juks herjing arbeidsplass analyse slektsbok aand vinter folk)
# Krav i millisekunder. De blir røde uten grunn når de deler maskinen med andre
alene=(avgjorelse land landskap leting minner nabo stor syn utseende veinett ytelse)

en() {
    local s=$SECONDS arg=()
    [[ $1 == lyd ]] && arg=("$bygg")
    if { [[ $1 == folk ]] || prov "$1"; } > "$bygg/$1.log" 2>&1 && g++ $flagg "$bygg/prover/$1.o" "$bygg"/*.o -o "$bygg/$1_test" >> "$bygg/$1.log" 2>&1 && "$bygg/$1_test" "${arg[@]}" >> "$bygg/$1.log" 2>&1; then
        printf '%s OK på %d s\n%s\n' "$1_test" $((SECONDS - s)) "$(cat "$bygg/$1.log")"
    else
        printf '%s FEIL\n%s\n' "$1_test" "$(cat "$bygg/$1.log")"; touch "$bygg/$1.feil"; return 1
    fi
}
# Bare Bygd.cpp bruker GARD_FEIL. Med feilen inne skal folk_test svare 1
innlagt() {
    local status=0
    g++ $flagg -DGARD_FEIL="$1" "$bygg/prover/folk.o" "$kjerne/Bygd.cpp" $(ls "$bygg"/*.o | grep -v '/Bygd.o$') -o "$bygg/feil$1" || { touch "$bygg/feil$1.feil"; return 1; }
    "$bygg/feil$1" > "$bygg/feil$1.log" 2>&1 || status=$?
    if (( status != 1 )); then echo "folk_test ga status $status med GARD_FEIL=$1, ventet 1"; touch "$bygg/feil$1.feil"; return 1; fi
    echo "folk_test med GARD_FEIL=$1 feilet, som den skal: $(tail -n 1 "$bygg/feil$1.log")"
}
export -f prov en innlagt

# Bare Bygd.cpp bruker GARD_FEIL. Samme prøveobjekt lenkes i alle tre tilfellene.
prov folk

printf '%s\n' "$kjerne"/*.cpp | xargs -P "$antall" -I{} bash -c 'g++ $flagg -c {} -o "$bygg/$(basename {} .cpp).o"' || { echo "Kjerne bygger ikke" >&2; exit 1; }

er() { local n=$1 x; shift; for x; do [[ $x == "$n" ]] && return 0; done; return 1; }
jobber=()
for n in "${tunge[@]}"; do [[ -f Tester/${n}_test.cpp ]] && jobber+=("en $n"); done
jobber+=("innlagt 1" "innlagt 2")
for fil in Tester/*_test.cpp; do
    n=$(basename "$fil" _test.cpp)
    er "$n" "${tunge[@]}" "${alene[@]}" || jobber+=("en $n")
done
# Alle får kjøre ferdig, så en rød kjøring viser alt som er galt
printf '%s\n' "${jobber[@]}" | xargs -P "$antall" -I{} bash -c '{}' || true
for n in "${alene[@]}"; do [[ -f Tester/${n}_test.cpp ]] && { en "$n" || true; }; done

shopt -s nullglob
feilet=("$bygg"/*.feil)
if (( ${#feilet[@]} )); then echo "Feilet: $(basename -a -s .feil "${feilet[@]}" | tr '\n' ' ')" >&2; exit 1; fi
ferdig=("$bygg"/*.log) prover=(Tester/*_test.cpp)
if (( ${#ferdig[@]} != ${#prover[@]} + 2 )); then echo "Bare ${#ferdig[@]} av $(( ${#prover[@]} + 2 )) prøver kjørte" >&2; exit 1; fi
echo "Alle prøvene besto og begge de innlagte feilene ble oppdaget."
