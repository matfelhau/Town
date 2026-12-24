#!/usr/bin/env bash
# Leter etter minnefeil og udefinert oppførsel i Kjerne/ ved å kjøre regelprøvene med gcc sine kontroller på. Mange ganger tregere enn bygg.sh, så velg gjerne prøver:
#   Tester/sikker.sh                 alle prøvene
#   Tester/sikker.sh folk vinter     bare folk_test og vinter_test
#   Tester/sikker.sh --traader kart  ser i stedet etter tråder som skriver i det samme samtidig
# Skriptet feiler bare når kontrollene finner noe. Alle prøvene tar rundt en time på fire kjerner
# Loggene blir liggende i mappen som skrives ut til slutt
set -uo pipefail
cd "$(dirname "$0")/.."
kontroll=address,undefined
if [[ ${1:-} == --traader ]]; then kontroll=thread; shift; fi
ut=$(mktemp -d); export ut
export flagg="-std=c++20 -O1 -g -pthread -fsanitize=$kontroll -fno-sanitize-recover=all"
navn=("$@")
if (( ! $# )); then
    for fil in Tester/*_test.cpp; do
        [[ $kontroll == thread ]] && ! grep -q '<thread>' "$fil" && continue
        # ytelse_test har sin egen minneteller i stedet for new og delete, og den går i veien for kontrollene
        [[ $fil == Tester/ytelse_test.cpp ]] && continue
        navn+=("$(basename "$fil" _test.cpp)")
    done
fi
printf '%s\n' Source/Gardsspill/Kjerne/*.cpp | xargs -P "$(nproc)" -I{} bash -c 'g++ $flagg -c {} -o "$ut/$(basename {} .cpp).o"' || { echo "Kjerne bygger ikke"; exit 1; }
en() {
    local s=$SECONDS arg=()
    [[ $1 == lyd ]] && arg=("$ut")
    if ! g++ $flagg "Tester/$1_test.cpp" "$ut"/*.o -o "$ut/$1_test" > "$ut/$1.log" 2>&1; then echo "$1: bygger ikke"; return 1; fi
    if "$ut/$1_test" "${arg[@]}" > "$ut/$1.log" 2>&1; then echo "$1: ingen funn, $((SECONDS - s)) s"; return 0; fi
    if grep -m3 -E 'runtime error|ERROR: (Address|Leak)Sanitizer|WARNING: ThreadSanitizer' "$ut/$1.log"; then echo "$1: FUNN, $((SECONDS - s)) s"; return 1; fi
    # Kontrollene gjør alt tregt, så en prøve med tidsgrense kan bli rød her uten at noe er galt. bygg.sh avgjør om prøven består
    echo "$1: ingen funn, men prøven besto ikke, $((SECONDS - s)) s"; tail -n 3 "$ut/$1.log"; return 0
}
export -f en
printf '%s\n' "${navn[@]}" | xargs -P "$(nproc)" -I{} bash -c 'en {}'
status=$?
echo "Logger: $ut"
exit $(( status != 0 ))
