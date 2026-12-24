#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
prov() {
    echo "Prøver $1 $2"
    "$1" -std=c++20 "$2" -pthread Tester/lik_test.cpp Source/Gardsspill/Kjerne/*.cpp -o "$bygg/lik"
    "$bygg/lik" skriv > "$bygg/$1$2"
    cmp "$bygg/g++-O0" "$bygg/$1$2"
}
prov g++ -O0
prov g++ -O2
if command -v clang++ >/dev/null; then
    prov clang++ -O2
fi
echo "Alle lagringene er like."
