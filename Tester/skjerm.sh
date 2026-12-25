#!/usr/bin/env bash
# Kjører spillets egne selvtester uten Unreal, og tar vare på skjermbildene: Tester/skjerm.sh <mappe til bildene> [Vanlig Ekstra Vinter Familie Hytter Skole Kro Aaker Omraader Haandverk Lege Tegn Utvikler Forside Byer Krig Allianse Fanger Handel Reisende Hjelp Bistand Krigstog Trinn Marked Avskjed Ferdsel Bypil Graver Mur Tegnmur Virketall Byen Kronike Sjeldent Stier Vei Brygge Veivekst Styre Raad Film Aapning]
# Trenger g++, node og zlib. Se Dokumenter/Uekte-unreal.md for hva den ikke finner. Den erstatter ikke en prøve i Unreal.
# RENS=1 leter også etter feil bruk av minnet og tall som sprekker. Det tar lengre tid.
set -euo pipefail
cd "$(dirname "$0")/.."
ut=$(mkdir -p "${1:?Bruk: Tester/skjerm.sh <mappe til bildene> [prøver]}" && cd "$1" && pwd); shift
prover=("$@"); (( $# )) || prover=(Vanlig Ekstra Vinter Familie Hytter Skole Kro Aaker Omraader Haandverk Lege Tegn Utvikler Forside Byer Krig Allianse Fanger Handel Reisende Hjelp Bistand Krigstog Trinn Marked Avskjed Ferdsel Bypil Graver Mur Tegnmur Virketall Byen Kronike Sjeldent Stier Vei Brygge Veivekst Styre Raad Film Aapning)
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
node Tester/uekte.js "$bygg/uekte" >/dev/null
export bygg ut flagg="-std=c++20 -O2 -g1 -pthread -fno-lifetime-dse" # det siste fordi nye objekter skal være nullet ut, som i Unreal
[[ -z ${RENS:-} ]] || flagg+=" -fsanitize=address,undefined -fno-sanitize-recover=all"

# Dal.cpp er 3D-dalen, og Gardsspill.cpp bare navnet på modulen
for fil in Source/Gardsspill/*.cpp Source/Gardsspill/Kjerne/*.cpp Tester/uekte/Kjor.cpp; do
    [[ $fil == */Dal.cpp || $fil == */Gardsspill.cpp ]] || echo "$fil"
done | xargs -P "$(nproc)" -I{} sh -c 'g++ $flagg -isystem "$bygg/uekte" -ISource/Gardsspill -c "{}" -o "$bygg/$(basename "{}" .cpp).o"'
g++ $flagg "$bygg"/*.o -lz -o "$bygg/Kjor"

prov() {
    local navn=$1 rot=$2 mappe=$3 status=0
    rm -rf "${mappe:?}/$navn"; mkdir -p "$mappe/$navn"
    ASAN_OPTIONS=detect_leaks=0 "$bygg/Kjor" "$rot" "$bygg/lagret_$navn" -Selvtest "-$navn" -Bildemappe="$mappe/$navn" >"$mappe/$navn/logg.txt" 2>&1 || status=$?
    echo "$navn: $(grep -c 'SELVTEST OK' "$mappe/$navn/logg.txt") riktige, $(find "$mappe/$navn" -maxdepth 1 -name '*.png' | wc -l) bilder, svarte $status"
    grep -E 'SELVTEST FEIL|MANGLER|^Error|ERROR|runtime error' "$mappe/$navn/logg.txt" | sort | uniq -c | head -20 || true
    return "$status"
}
export -f prov
# Uten bilder skal selvtesten feile. Ellers sier ikke resten noe
mkdir "$bygg/tom"; status=0; prov Ekstra "$bygg/tom" "$bygg/feil" >/dev/null || status=$?
(( status == 1 )) || { echo "Selvtesten uten bilder svarte $status, ventet 1." >&2; exit 1; }
if ! printf '%s\n' "${prover[@]}" | xargs -P "$(nproc)" -I{} bash -c 'prov "{}" "$PWD" "$ut"'; then
    echo "En selvtest er rød. Hele loggen ligger ved siden av bildene." >&2
    exit 1
fi
echo "Selvtestene er grønne uten Unreal, og feilen uten bilder ble oppdaget. Se bildene i $ut. Spillet må fortsatt prøves i Unreal."
