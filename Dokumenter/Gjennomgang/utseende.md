# C67. Utseende og lagring

Gjennomgått på samlegrenen ved `27877f9`. Menyen viser 0.8. Prøven kjørte med Clang C++20 i Windows og frø 67. Endringene nedenfor ble bare gjort i minnet. Med de medfølgende filene ga `Innbyggere.cpp:38–42` fire startpersoner i NyVerden. Lagringen var bytevis lik etter lasting, og alle fire hadde samme drakt som før.

## 1. Katalogen kan gi en lagring spillet avviser

Bytt vektene for ansiktsform i en kopi av folk.txt til tusen nuller fulgt av en ener. Katalogen godkjenner listen. Begge anleggene trekkes nå fra nummer 1000. `Fremmed` fikk form 1000, og både `utseende::Les` og `Bygd::Last` svarte 0 etter lagring. Spilleren kan starte en verden med en slik utvidet katalog og mister muligheten til å åpne den lagrede bygda.

`Katalog.cpp:64,96` sjekker hver vekt og at listen har innhold. `Utseende.cpp:39,48` bruker indeksen direkte. `Utseende.cpp:211,224` godtar bare 0–999 ved lasting. La begge bruke samme grense og avvis mer enn 1000 vekter per ansiktsdel allerede ved lesing av katalogen. Det er fem vekter for form i filen som følger spillet.

## 2. Ugyldig hudfarge gir feil farge på figuren

Bytt bare de 42 fargetegnene for første rampe, `hudD`, med 42 z-er i en kopi av deler.bin. Begge filene ble godtatt. Samme figur med hudverdi 0 fikk 450 endrede piksler i vanlig stilling. Spilleren kan dermed få feil hudfarge når bildefilen er skadet.

`Drakt.cpp:32,34–35` sjekker lengden på rampen, men regner også z som et siffer. Avvis andre tegn enn heksadesimale sifre og krev seks tegn per enkeltfarge. Da kan `Drakter.cpp:19–21` melde fra ved oppstart.

## Gjenta begge forsøk fra roten av repoet

Kommandoen trekker ut prøven nedenfor og legger bygget i en midlertidig mappe. Kjør bygg og prøve etter tur.

```sh
m=$(mktemp -d)
sed -n '/^```cpp$/,/^```$/p' Dokumenter/Gjennomgang/utseende.md | sed '1d;$d' > "$m/c67.cpp"
timeout 10m nice -n 19 g++ -std=c++20 -O0 -pthread -I Source/Gardsspill/Kjerne "$m/c67.cpp" Source/Gardsspill/Kjerne/*.cpp -o "$m/c67" && timeout 10s nice -n 19 "$m/c67"
```

Utskrift fra prøven

```text
kontroll 4
form 1000 les 0 last 0
hudD tegn 42 endrede piksler 450
```

```cpp
#include "Juks.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace gard;

int main()
{
    std::ifstream f("Content/Bilder/folk.txt", std::ios::binary);
    std::string tekst((std::istreambuf_iterator<char>(f)), {});
    auto k = std::make_shared<katalog::Katalog>();
    if (!k->Les(tekst)) return 2;
    Bygd::Deler = k;
    Bygd g, h; g.NyVerden(67, 5);
    const auto lagret = g.Lagre();
    if (!h.Last(lagret) || h.Lagre() != lagret) return 3;
    for (const auto& a : g.folk)
        if (h.Klaer(*h.Finn(a.id)) != g.Klaer(a)) return 4;
    std::cout << "kontroll " << g.folk.size() << '\n';

    auto endret = tekst;
    const auto start = endret.find("ansikt form vekter=");
    if (start == std::string::npos) return 5;
    std::string rad = "ansikt form vekter=";
    for (int i = 0; i < 1000; ++i) rad += "0,";
    endret.replace(start, endret.find('\n', start) - start, rad + "1");
    if (!k->Les(endret)) return 6;
    const auto u = utseende::Fremmed(*k, 67);
    std::stringstream s; utseende::Skriv(s, u);
    utseende::Utseende v;
    Bygd b, c; b.NyVerden(67, 5);
    std::cout << "form " << u.g.ansikt[0][0] << " les " << utseende::Les(s, v)
              << " last " << c.Last(b.Lagre()) << '\n';

    std::ifstream r("Content/Bilder/deler.bin", std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(r)), {});
    drakt::Lager forst, etter;
    auto les = [&](auto& lager) { return lager.Les(reinterpret_cast<const uint8_t*>(data.data()), data.size()); };
    if (!les(forst)) return 7;
    std::istringstream hode(data);
    std::string t, navn, farger;
    int n; hode >> t >> n >> navn >> farger;
    data.replace(data.find(farger), farger.size(), farger.size(), 'z');
    if (!les(etter)) return 8;
    drakt::Drakt d; d.hud = 0;
    const auto a = forst.Tegn(d, drakt::Stilling::Vanlig), z = etter.Tegn(d, drakt::Stilling::Vanlig);
    int ulik = 0;
    for (size_t i = 0; i < a.rgba.size(); i += 4)
        for (int j = 0; j < 4; ++j) if (a.rgba[i+j] != z.rgba[i+j]) { ++ulik; break; }
    std::cout << navn << " tegn " << farger.size() << " endrede piksler " << ulik << '\n';
}
```
