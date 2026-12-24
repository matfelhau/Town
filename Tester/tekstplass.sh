#!/usr/bin/env bash
# Samme motor og bilder som skjerm.sh. Mål bokstavrutene uten skygger i en midlertidig kopi.
set -euo pipefail
cd "$(dirname "$0")/.."
rot=$(mktemp -d)
trap 'rm -rf -- "$rot"' EXIT
mkdir "$rot/Tester"
cp -R Source "$rot/"
cp -R Tester/{skjerm.sh,uekte,uekte.js} "$rot/Tester/"
ln -s "$PWD/Content" "$rot/Content"

node - "$rot" <<'JS'
const fs = require('fs');
process.chdir(process.argv[2]);
function endre(fil, fra, til) {
    const s = fs.readFileSync(fil,'utf8');
    if (s.split(fra).length !== 2) throw Error('Sjekk festet i '+fil+' ved '+fra);
    fs.writeFileSync(fil,s.replace(fra,til));
}
const p='Source/Gardsspill/Pensel.cpp', t='Source/Gardsspill/Tegning.cpp', k='Tester/uekte/Kjor.cpp';
endre(t,'TegnVerden();','extern bool IVerden; IVerden = true; TegnVerden(); IVerden = false;');
endre(p,'void UPensel::Tekst(',`
#include <vector>
#include <string>
bool IVerden = false;
struct Tekstrute
{
    std::string ord;
    double x, y, slutt, bunn;
    bool verden;
};
static std::vector<Tekstrute> ruter;
void NyTekstmaaling() { ruter.clear(); }
void SjekkTekst(const char* bilde, double b, double h)
{
    auto vis = [](const Tekstrute& r) { std::printf(" %s (%.1f,%.1f)-(%.1f,%.1f)",r.ord.c_str(),r.x,r.y,r.slutt,r.bunn); };
    for (size_t i=0; i<ruter.size(); ++i)
    {
        const auto& a = ruter[i];
        if (a.x<0 || a.y<0 || a.slutt>b || a.bunn>h)
        {
            std::printf("TEKST %s %s utenfor",bilde,a.verden?"verden":"skjerm"); vis(a); std::puts("");
        }
        for (size_t j=0; j<i; ++j)
        {
            const auto& q = ruter[j];
            if (a.x>=q.slutt || q.x>=a.slutt || a.y>=q.bunn || q.y>=a.bunn) continue;
            std::printf("TEKST %s %s overlapp",bilde,a.verden||q.verden?"verden":"skjerm"); vis(a); vis(q); std::puts("");
        }
    }
}
void UPensel::Tekst(`);
endre(p,'for (int32 Lag = bSkygge',`if (Tone.A > 0.003f)
    {
        double x = FMath::RoundToDouble(Sted.X - Bredde(Ord, Str) * Justering);
        Tekstrute r{TCHAR_TO_UTF8(*Ord),1e12,1e12,-1e12,-1e12,IVerden};
        for (const TCHAR c : Ord)
        {
            if (c == ' ') { x += 4.0*Str; continue; }
            const FFigur& f = Bokstaver[c < 256 ? c : '?'];
            const auto a = Pa(FVector2D(x-f.Fot.X*Str, Sted.Y-f.Fot.Y*Str));
            r.x = std::min(r.x,double(a.X)); r.y = std::min(r.y,double(a.Y));
            r.slutt = std::max(r.slutt,a.X + f.Storrelse.X*Str*Skala);
            r.bunn = std::max(r.bunn,a.Y + f.Storrelse.Y*Str*Skala);
            x += (f.Storrelse.X+1.0)*Str;
        }
        if (r.slutt>r.x && r.bunn>r.y) ruter.push_back(r);
    }
    for (int32 Lag = bSkygge`);
endre(k,'const FSlateWindowElementList U = Mal(*Flaten.Get());','extern void NyTekstmaaling(); NyTekstmaaling(); const FSlateWindowElementList U = Mal(*Flaten.Get());');
endre(k,'if (!SkrivPng(*Foto,','extern void SjekkTekst(const char*,double,double); SjekkTekst(Sti(*Foto).filename().string().c_str(),Vindu.X,Vindu.Y); if (!SkrivPng(*Foto,');
JS

status=0
bash "$rot/Tester/skjerm.sh" "$rot/bilder" "$@" || status=$?
for logg in "$rot"/bilder/*/logg.txt; do
    [[ -f $logg ]] || continue
    awk -v test="$(basename "$(dirname "$logg")")" '/^TEKST / {print test, substr($0,7)}' "$logg"
done
exit "$status"
