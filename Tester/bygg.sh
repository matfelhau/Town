#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
flagg=(-std=c++20 -O2 -pthread)
kjerne=Source/Gardsspill/Kjerne

# Bare Bygd.cpp bruker GARD_FEIL. Bygg resten én gang.
for fil in "$kjerne"/*.cpp; do
    [[ $fil == "$kjerne/Bygd.cpp" ]] && continue
    g++ "${flagg[@]}" -c "$fil" -o "$bygg/$(basename "$fil" .cpp).o"
done
felles=("$bygg"/*.o)
g++ "${flagg[@]}" -c "$kjerne/Bygd.cpp" -o "$bygg/Bygd.o"

for fil in Tester/*_test.cpp; do
    navn=$(basename "$fil" .cpp)
    echo "Kjører $navn"
    g++ "${flagg[@]}" "$fil" "${felles[@]}" "$bygg/Bygd.o" -o "$bygg/$navn"
    if [[ $navn == lyd_test ]]; then
        "$bygg/$navn" "$bygg"
    else
        "$bygg/$navn"
    fi
done

for feil in 1 2; do
    echo "Kjører folk_test med GARD_FEIL=$feil (forventer feil)"
    g++ "${flagg[@]}" -DGARD_FEIL="$feil" Tester/folk_test.cpp "$kjerne/Bygd.cpp" "${felles[@]}" -o "$bygg/folk_test"
    status=0
    "$bygg/folk_test" || status=$?
    if (( status != 1 )); then
        echo "folk_test ga status $status med GARD_FEIL=$feil, ventet 1" >&2
        exit 1
    fi
done
echo "Alle prøvene besto og begge de innlagte feilene ble oppdaget."
