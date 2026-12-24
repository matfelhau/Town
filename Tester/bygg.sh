#!/usr/bin/env bash
# Bygger og kjører alle regelprøvene, flere om gangen. Prøver som måler fart, kjører alene til slutt
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
export bygg kjerne=Source/Gardsspill/Kjerne flagg="-std=c++20 -O2 -pthread"
antall=$(nproc)
# De tyngste først, så ingen av dem blir igjen til slutt. En ny prøve trenger ikke stå her
tunge=(spiller statistikk herjing juks naboskap arbeidsplass utferd folk kart vinter)
# Krav i millisekunder. De blir røde uten grunn når de deler maskinen med andre
alene=(avgjorelse land landskap leting minner nabo stor syn utseende veinett ytelse)

en() {
    local s=$SECONDS arg=()
    [[ $1 == lyd ]] && arg=("$bygg")
    if g++ $flagg "Tester/$1_test.cpp" "$bygg"/*.o -o "$bygg/$1_test" > "$bygg/$1.log" 2>&1 && "$bygg/$1_test" "${arg[@]}" >> "$bygg/$1.log" 2>&1; then
        printf '%s OK på %d s\n%s\n' "$1_test" $((SECONDS - s)) "$(cat "$bygg/$1.log")"
    else
        printf '%s FEIL\n%s\n' "$1_test" "$(cat "$bygg/$1.log")"; touch "$bygg/$1.feil"; return 1
    fi
}
# Bare Bygd.cpp bruker GARD_FEIL. Med feilen inne skal folk_test svare 1
innlagt() {
    local status=0
    g++ $flagg -DGARD_FEIL="$1" Tester/folk_test.cpp "$kjerne/Bygd.cpp" $(ls "$bygg"/*.o | grep -v '/Bygd.o$') -o "$bygg/feil$1" || { touch "$bygg/feil$1.feil"; return 1; }
    "$bygg/feil$1" > "$bygg/feil$1.log" 2>&1 || status=$?
    if (( status != 1 )); then echo "folk_test ga status $status med GARD_FEIL=$1, ventet 1"; touch "$bygg/feil$1.feil"; return 1; fi
    echo "folk_test med GARD_FEIL=$1 feilet, som den skal: $(tail -n 1 "$bygg/feil$1.log")"
}
export -f en innlagt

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
