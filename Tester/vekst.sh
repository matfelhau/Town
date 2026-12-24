#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bygg=$(mktemp -d)
trap 'rm -rf "$bygg"' EXIT
k=Source/Gardsspill/Kjerne
node - "$k" "$bygg" <<'JS'
const fs = require('fs'), sti = require('path');
const [k,ut] = process.argv.slice(2);
for (const fil of ['Bygd.cpp','Vei.cpp','Arbeidsplass.cpp','Land.cpp','Dagligliv.cpp']) {
    const s = fs.readFileSync(sti.join(k,fil),'utf8');
    const t = s.replace(/^[\w :*&<>]+ Bygd::(\w+)\([^\n]*\r?\n\{/gm, (rad,navn,i) => {
        const nr = s.slice(0,i).split('\n').length;
        return rad + ' static double& sumTid = vekst::tid["'+fil+':'+nr+' '+navn+'"]; vekst::Maal tidsbruk(sumTid);';
    });
    if (s === t) throw Error(fil);
    fs.writeFileSync(sti.join(ut,fil),'#define VEKST_DEL\n#include "vekst.cpp"\n'+t);
}
JS
filer=()
for f in "$k"/*.cpp; do
    kopi="$bygg/$(basename "$f")"
    if [[ -f $kopi ]]; then filer+=("$kopi"); else filer+=("$f"); fi
done
echo "Med målere, mikrosekunder per tikk og vekst per person fra 30 folk, frø 7"
"${CXX:-g++}" -std=c++20 -O2 -pthread -I"$k" -IVerktoy Verktoy/vekst.cpp "${filer[@]}" -o "$bygg/vekst"
"$bygg/vekst" "$@"
echo "Uten målere"
"${CXX:-g++}" -std=c++20 -O2 -pthread Verktoy/vekst.cpp "$k"/*.cpp -o "$bygg/ren"
"$bygg/ren" "$@"
