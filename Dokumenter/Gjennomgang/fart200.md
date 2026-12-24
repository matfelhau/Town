# C85 · Hva tar tid når bygda vokser?

**Konklusjon.** Med 300 folk og frø 7 bruker reglene 9,06 sekunder på et døgn uten målere, mot 1,70 sekunder med 100 folk. Én person koster dermed 1,77 ganger så mye per tikk i den store bygda. Mye av tiden går til å finne og sammenlikne veier når folk velger arbeid. Ett tikk alene tok 182 ms. Profilen dekker døgnet og avgjør ikke hva som skjedde i akkurat det tikket. Det er slike pauser spilleren kan merke selv om snittet er lavt.

## Et helt døgn uten målere

`0091a61`, Clang 20.1.8 med C++20 og `-O2` på Windows. Hver bygd starter på frø 7 i `Tester/storbygd.h`, med 81 utforskede felt (432 × 306 ruter). Ingen oppvarming. Jeg målte alle 5 400 kall til `Tikk()`, med tømming av hendelser mellom kallene. Oppstart, tegning og lagring er utenfor. Tallene er ett gjennomløp, og annet arbeid på maskinen kan særlig påvirke toppene.

| Folk | ms per døgn | ms per tikk | 99-persentil, ms | Verste tikk, ms | Avtrykk |
|---:|---:|---:|---:|---:|---|
| 50 | 596,18 | 0,1104 | 0,500 | 10,00 | `11757b01` |
| 100 | 1 701,61 | 0,3151 | 2,150 | 25,93 | `39bf7787` |
| 200 | 4 842,77 | 0,8968 | 4,121 | 80,61 | `044870de` |
| 300 | 9 056,49 | 1,6771 | 5,845 | 182,25 | `bd20c34b` |

Referansemålet på 1 ms i snitt og 4 ms på det verste i [Ytelse.md](../Ytelse.md) gjelder 30 folk. Brukt som sammenlikning passerer 300 begge grensene. Ved 200 er selv 99-persentilen over 4 ms. Denne prøven alene sier ikke hvor raskt Unreal viser en hel by.

## Hvor tiden går

Prosent av døgnet med målere. Målte underkall er trukket fra funksjonen som kaller dem. Små, hyppige funksjoner påvirkes ekstra av målingen. Avtrykkene ble som i tabellen over.

| Funksjon | 50 | 100 | 200 | 300 |
|---|---:|---:|---:|---:|
| `Vei.cpp:132 Utover` | 31,27 | 31,49 | 32,09 | 31,03 |
| `Bygd.cpp:447 VelgJobb` | 18,73 | 17,97 | 17,75 | 17,52 |
| `Vei.cpp:256 KanNaa` | 6,39 | 7,98 | 9,31 | 10,40 |
| `Vei.cpp:267 Naa` | 6,24 | 7,18 | 7,50 | 7,78 |
| `Dagligliv.cpp:268 Grunner` | 4,61 | 6,06 | 6,55 | 7,34 |
| `Vei.cpp:74 Omraade` | 4,36 | 5,23 | 5,66 | 6,40 |
| `Bygd.cpp:321 Plass` | 3,73 | 4,46 | 5,22 | 5,79 |
| Øvrig og målekostnad | 24,67 | 19,63 | 15,92 | 13,74 |
| Døgn med målere, ms | 824,44 | 2 513,82 | 7 341,43 | 13 400,64 |

Ved 300 folk står de fire radene fra `Vei.cpp` for 55,61 % til sammen. `Utover` går gjennom naboene til hver ny rute. `Naa` leter etter den nærmeste ruten ved hver aktuell ting. `KanNaa` og `Omraade` avgjør om folk kommer fram. Flere folk gir også flere åkre, hus og lagre i `storbygd.h`. Det er derfor både flere som leter og flere steder å undersøke per person. `VelgJobb` er med i profilen og urørt i alle forsøk, siden C62 tar den.

## Tre endringer i kopier

Jeg sammenliknet sju muligheter på `0091a61`. I hver serie fikk originalen og hvert forslag de samme ti kartfrøene, 1–10, ett helt døgn med 200 folk per frø uten målere. For hver variant regnet jeg prosentvis endring i snittid for hvert kart og rangerte etter medianen av de ti endringene. Det reduserer utslaget fra en enkelt treg kjøring. Alle 100 kjøringer ga samme avtrykk som sin original for det enkelte frøet.

| Forsøk | Median endring per frø | Raskere på antall frø |
|---|---:|---:|
| Flat tabell i veisøket | −24,6 % | 10 |
| Hopp over husfordeling når alle bor alene | −8,3 % | 8 |
| Hopp over irrelevante hytteoppslag | −1,9 % | 6 |
| Stopp ved første tilgjengelige lager i `Velg` | −0,7 % | 5 |
| Utelukk lager som er for langt unna selv i rett linje | −0,6 % | 5 |
| Prøv ferdige naboer før `KanNaa` for trær og berg | +2,2 % | 4 |
| Svar ja i `KanNaa` hvis rutens avstand allerede er kjent | +3,3 % | 3 |

Jeg roterte rekkefølgen for hvert frø, først original pluss fire forslag, så original pluss to. Det siste forsøket, flat tabell, ble målt parvis i vekslende rekkefølge på samme logiske prosessor. Derfor målte jeg de tre beste og kombinasjonen på nytt under like vilkår.

### Kontroll mot nyere samlegren

Ny bygging på `ac0d9eb` med samme flagg. Original, husfordeling, hytteoppslag, flat tabell og alle tre samlet byttet startplass for hvert frø. Alle kjørte etter tur på samme logiske prosessor. Tabellen viser middel av snittidene i `ytelse_test` i ms per tikk. P99 er gjennomsnitt av døgnets 99-persentil over de ti frøene. Kolonnen for 300 folk er én ekstra kontroll på frø 7 og er mer utsatt for støy.

| Variant | 200 folk | Endring | Raskere i par | P99 | 300 folk |
|---|---:|---:|---:|---:|---:|
| Original | 0,8905 | – | – | 4,345 | 1,510 |
| Flat tabell | 0,6073 | −31,8 % | 10/10 | 3,004 | 1,337 |
| Husfordeling | 0,8070 | −9,4 % | 9/10 | 4,389 | 1,350 |
| Hytteoppslag | 0,7920 | −11,1 % | 9/10 | 4,089 | 1,793 |
| Alle tre | 0,5041 | −43,4 % | 10/10 | 2,924 | 1,111 |

Ved 200 folk er endringen for kombinasjonen −43,4 %. Den største gevinsten kommer fra veisøket. På frø 7 ved 300 folk tok det tregeste tikket med alle tre forslagene fortsatt 64,22 ms. Hytteoppslag alene gikk tregere på denne ene kjøringen med 300 folk. P99 for alle tre samlet økte fra 5,31 til 6,40 ms ved 300. Prøv derfor flere store bygder før innføring. Lavere gjennomsnitt løser ikke alle pausene.

Alle fem variantene på `ac0d9eb` ga samme avtrykk for hvert frø. For 200 folk var de i frørekkefølge `823433af`, `a0a7f65d`, `afdace55`, `2d299d94`, `963ed128`, `8ae0517b`, `b782df16`, `42018a93`, `936ecf91`, `50632232`. 300 folk ga `8a5abf54`. Sammenlikn innenfor én revisjon, siden lagringen også omfatter innhold som endret seg mellom målingene. Sluttavtrykket alene kan ikke avsløre alle forskjeller underveis.

I en separat kontroll på `ac0d9eb` brukte jeg `NyVerden(7919u * i, Bygd::STOR)` for i = 1–10. Etter ett døgn med `Provespiller::Tikk(g,100)` før hvert tikk var hele lagringsstrengen identisk med og uten de tre forslagene på alle ti kart på 16 384 × 16 384 ruter. `Tester/vei_test.cpp` med argumentene `1 200` besto med alle tre endringene, 27 125 mål nådd og 16 812 uten vei.

### 1. Velg hvordan rutene leses én gang per avstand

`Flis.h` bruker enten en flat tabell eller sider. På flate kart kan `Utover` gå rett på tabellene i hele løkka. Den andre veien beholder oppslag gjennom `Flis`. De to tabellene dekker samme kart. Køen, prisene 5 og 7, rekkefølgen på naboene og hjørnereglene er uendret. Forvent først og fremst gevinst på flate kart. Et kart på 16 384 × 16 384 ruter tar fortsatt veien om sidene.

```diff
--- a/Source/Gardsspill/Kjerne/Vei.cpp
+++ b/Source/Gardsspill/Kjerne/Vei.cpp
@@ -134,0 +135 @@ void Bygd::Utover() const
+	const auto utvid = [&](auto& lengde, const auto& stengt) {
@@ -137 +138 @@ void Bygd::Utover() const
-		if (avst[r] != d) continue; // kom hit kortere en annen vei
+		if (lengde[r] != d) continue; // kom hit kortere en annen vei
@@ -139,2 +140,2 @@ void Bygd::Utover() const
-		const auto til = [&](int k, int pris) { if (d + pris < avst[k]) { if (avst[k] == UENDELIG) rort.push_back(k); avst[k] = d + pris; koe[(d + pris) & 7].push_back(k); ++iKoe; } };
-		const bool fv = v && !sperret[r - 1], fh = h && !sperret[r + 1], fo = o && !sperret[r - B], fn = n && !sperret[r + B];
+		const auto til = [&](int k, int pris) { if (d + pris < lengde[k]) { if (lengde[k] == UENDELIG) rort.push_back(k); lengde[k] = d + pris; koe[(d + pris) & 7].push_back(k); ++iKoe; } };
+		const bool fv = v && !stengt[r - 1], fh = h && !stengt[r + 1], fo = o && !stengt[r - B], fn = n && !stengt[r + B];
@@ -146,4 +147,4 @@ void Bygd::Utover() const
-		if (fh && fn && !sperret[r + B + 1]) til(r + B + 1, 7);
-		if (fh && fo && !sperret[r - B + 1]) til(r - B + 1, 7);
-		if (fv && fn && !sperret[r + B - 1]) til(r + B - 1, 7);
-		if (fv && fo && !sperret[r - B - 1]) til(r - B - 1, 7);
+		if (fh && fn && !stengt[r + B + 1]) til(r + B + 1, 7);
+		if (fh && fo && !stengt[r - B + 1]) til(r - B + 1, 7);
+		if (fv && fn && !stengt[r + B - 1]) til(r + B - 1, 7);
+		if (fv && fo && !stengt[r - B - 1]) til(r - B - 1, 7);
@@ -150,0 +152,3 @@ void Bygd::Utover() const
+	};
+	if (Flis<int>::Skift(avst.size())) utvid(avst, sperret);
+	else { auto a = avst.begin(); utvid(a, sperret.begin()); }
```

### 2. Vent med fordelingen av hus til noen kan dele et hus

`Hjemmene` lager normalt tabeller over familier og ledige senger. Løkka fordeler bare boliger til grupper med minst to personer. Uten barn og partnere blir alle grupper på én. Da kan funksjonen straks gi tomt svar. `storbygd.h` starter med voksne uten partnere, så effekten blir mindre når folk har stiftet familie.

```diff
--- a/Source/Gardsspill/Kjerne/Bygd.cpp
+++ b/Source/Gardsspill/Kjerne/Bygd.cpp
@@ -366,0 +367,2 @@ std::map<int, int> Bygd::Hjemmene() const
+	// Bare husstander på minst to kan få tildelt et eget hus.
+	if (std::none_of(folk.begin(), folk.end(), [](const Folk& f) { return f.barn || f.partner >= 0; })) return {};
```

### 3. Sjekk varen før hytta

I `Plass` kan en annen person bare oppta plass for varen de har med eller varen i planen. Utelukk de andre før oppslag i `ting`. Personer uten hytte har negativ id for hytta. Resten av regnestykket står som før. Her er signalet svakest. I første serie ga ett tregt kart (frø 8, 1,560 mot 0,941 ms) høyere gjennomsnitt over alle ti selv om medianen av endringene var negativ.

```diff
--- a/Source/Gardsspill/Kjerne/Bygd.cpp
+++ b/Source/Gardsspill/Kjerne/Bygd.cpp
@@ -327,2 +327,2 @@ int Bygd::Plass(const Folk& f, int v) const
-		if (a.id == f.id) continue;
-		if (const auto h = ting.find(a.hytte); h != ting.end()) if (const Arbeidsplass* p = Plassen(h->second.slag); p && p->Gir(v)) continue; // det skal i hytta
+		if (a.id == f.id || (a.vare != v && a.plan.vare != v)) continue;
+		if (a.hytte >= 0) if (const auto h = ting.find(a.hytte); h != ting.end()) if (const Arbeidsplass* p = Plassen(h->second.slag); p && p->Gir(v)) continue; // det skal i hytta
```

## Slik kan prøven gjentas

Bruk en separat kopi av `0091a61` med `Verktoy/fart200.cpp` fra denne PR-en, eller `ac0d9eb` for kontrollen. Følgende er tilsvarende kommandoer i Bash. Jeg bygde på Windows med gjenbruk av uendrede objektfiler. Bruk samme kompilator og flagg før og etter.

```bash
k=Source/Gardsspill/Kjerne
d=$(mktemp -d)
clang++ -std=c++20 -O2 Verktoy/fart200.cpp "$k"/*.cpp -o "$d/ren"
"$d/ren"
```

Kommandoene under setter inn samme slags målere som `Tester/vekst.sh` i åtte midlertidige kopier. Bare funksjoner i `Bygd` med åpningsklamme på egen linje får måler. Øvrige kall inngår i nærmeste målte funksjon. Funksjoner med samme navn er slått sammen.

```bash
node - "$k" "$d" <<'JS'
const fs = require('fs');
const [k,d] = process.argv.slice(2);
for (const f of ['Bygd','Vei','Dagligliv','Land','Arbeidsplass','Husarbeid','Livsgang','Innbyggere']) {
  const s = fs.readFileSync(k+'/'+f+'.cpp','utf8');
  const t = s.replace(/^[\w :*&<>]+ Bygd::(\w+)\([^\n]*\r?\n\{/gm, (rad,navn) =>
    rad+' static double& sumTid = vekst::tid["'+f+':'+navn+'"]; vekst::Maal tidsbruk(sumTid);');
  fs.writeFileSync(d+'/'+f+'.cpp','#define VEKST_DEL\n#include "vekst.cpp"\n'+t);
}
JS
filer=()
for f in "$k"/*.cpp; do
  kopi="$d/${f##*/}"
  if [[ -f $kopi ]]; then filer+=("$kopi"); else filer+=("$f"); fi
done
clang++ -std=c++20 -O2 -I "$k" -I Verktoy Verktoy/fart200.cpp "${filer[@]}" -o "$d/deler"
"$d/deler"
```

For sammenlikningen beholdt jeg `Prov`, `Avtrykk` og minnetelleren i `Tester/ytelse_test.cpp`. I en kopi, sett `static int fro;` foran inkluderingen av `storbygd.h` og bytt `LagKart(7, b, h)` til `LagKart(fro, b, h)` i kopien av `Tester/storbygd.h`. Erstatt `main` i prøven med dette.

```cpp
int main(int argc, char** argv)
{
	for (int i = 2; i < argc; ++i)
	{
		fro = atoi(argv[i]);
		auto a = Prov(argv[i],432,306,432,306,atoi(argv[1]),DOGN);
		if (a.last < 0) return 1;
	}
}
```

Bygg med `clang++ -std=c++20 -O2 Tester/ytelse_test.cpp "$k"/*.cpp -o "$d/prov"`. Kjør `"$d/prov" 200 {1..10}` for å kontrollere alle ti avtrykkene. For tidsmålingene brukte jeg én prosess per frø og variant. Kopier hver diff til en fil med LF og bruk `git apply --unidiff-zero fil.diff` i en egen kopi per variant. For samlet kontroll legger du på forslag 2 før forslag 3, så første innsetting ikke forskyver den andre. Ingen av endringene under `Kjerne` ligger i denne PR-en.
