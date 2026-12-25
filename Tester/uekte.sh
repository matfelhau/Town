#!/usr/bin/env bash
# Kompilerer skjermfilene mot den uekte motoren i Tester/uekte/, uten Unreal. Bygger ikke noe program, og erstatter ikke en prøve i Unreal.
# Se Dokumenter/Uekte-unreal.md. Med filnavn prøves bare de filene: Tester/uekte.sh Verden.cpp Flate.cpp
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
filer=$(node Tester/uekte.js "$bygg")
prov=(g++ -std=c++20 -fsyntax-only -isystem "$bygg" -ISource/Gardsspill)
(( $# )) && filer=$(printf 'Source/Gardsspill/%s\n' "$@")

"${prov[@]}" -DFEIL=0 Tester/uekte/feil.cpp
for feil in {1..9}; do
    if "${prov[@]}" -DFEIL="$feil" Tester/uekte/feil.cpp 2>/dev/null; then
        echo "Tester/uekte/feil.cpp med FEIL=$feil skulle ikke latt seg kompilere." >&2
        exit 1
    fi
done
if ! xargs -P "$(nproc)" -n 1 "${prov[@]}" -Wshadow <<<"$filer" 2>"$bygg/svar"; then
    grep -A3 "error" "$bygg/svar" >&2 || cat "$bygg/svar" >&2
    echo "Dette stopper trolig byggingen i Unreal. Mangler noe i den uekte motoren, står det i Dokumenter/Uekte-unreal.md hvordan det legges til." >&2
    exit 1
fi
# Unreal stopper også på en lokal variabel som skjuler et medlem (C4458)
if grep -E 'shadows a member' "$bygg/svar" >&2; then
    echo "Gi variabelen et annet navn enn medlemmet. Dette stopper byggingen i Unreal." >&2
    exit 1
fi
echo "$(wc -l <<<"$filer") skjermfiler lar seg kompilere, og alle de innlagte feilene ble oppdaget. De må fortsatt bygges og prøves i Unreal."
