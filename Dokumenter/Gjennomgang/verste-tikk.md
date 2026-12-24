# C114 · Hvorfor stopper bygda opp i ett tikk?

Det tregeste tikket i målingen var det siste i døgnet. **Ingen søkte vei da.** Av 132,50 ms gikk 132,14 ms til `NyMorgen`. I de andre 19 toppene tok valg av arbeid eller seng mest tid. Verdiene er fra én bestemt bygd på `dd0f2bf`. Det er samme oppsett som i C85. Vi kan ikke fastslå hva som skjedde i akkurat det eldre tikket på 182 ms uten en sporing fra den kjøringen.

**Ny kontroll på `a7eed45`.** Mellom måling og levering endret samlegrenen hvordan `Hjemmene` gjenbruker fordelingen. På denne versjonen var tikk 1 størst (95,24 ms, 90,49 i `VelgJobb`), mens tikk 5 400 tok 21,35 ms. Uten målere ble det henholdsvis 95,18 og 30,49 ms. Alle kjøringer med 300 personer i ett døgn ga samme avtrykk `a2dcc816`. Den tredje diffen gjelder derfor den eldre versjonen.

## De tjue tregeste tikkene

`storbygd::Verden(432,306,432,306,300)`, frø 7. Ingen oppvarming. Tiden er for `Tikk()`, uten utskrift og tømming av hendelser. Med målere tok døgnet 5 761 ms. Uten målere tok det 5 740 ms med samme to største topper, på tikk 5 400 (111,06 ms) og tikk 1 (63,50 ms). Klokkene måler medgått tid. Annet arbeid på PC-en kan flytte enkeltmålinger.

| Tikk | ms | Nye søk | Kall til Naa | Undersøkte ruter | Mest tid | ms i den delen |
|---:|---:|---:|---:|---:|---|---:|
| 5400 | 132,5 | 0 | 0 | 0 | NyMorgen | 132,139 |
| 1 | 62,533 | 300 | 52686 | 857469 | VelgJobb | 59,406 |
| 4502 | 8,265 | 46 | 3225 | 155655 | VelgSeng | 7,791 |
| 4500 | 8,016 | 42 | 2850 | 126970 | VelgSeng | 7,341 |
| 4501 | 7,639 | 47 | 3450 | 147322 | VelgSeng | 7,371 |
| 3776 | 5,926 | 39 | 7757 | 95578 | VelgJobb | 5,681 |
| 3175 | 5,86 | 36 | 4494 | 71028 | VelgJobb | 5,481 |
| 3726 | 5,401 | 36 | 6672 | 81378 | VelgJobb | 5,046 |
| 3884 | 5,12 | 21 | 2781 | 45662 | VelgJobb | 4,878 |
| 1000 | 5,06 | 22 | 5665 | 76244 | VelgJobb | 4,719 |
| 2232 | 4,851 | 44 | 4986 | 69815 | VelgJobb | 4,412 |
| 4503 | 4,838 | 29 | 2175 | 102253 | VelgSeng | 4,673 |
| 2382 | 4,827 | 35 | 5588 | 66018 | VelgJobb | 4,552 |
| 3242 | 4,804 | 59 | 3707 | 62912 | VelgJobb | 2,17 |
| 3066 | 4,569 | 47 | 6916 | 69928 | VelgJobb | 3,739 |
| 3068 | 4,499 | 32 | 4659 | 57412 | VelgJobb | 3,815 |
| 3236 | 4,489 | 37 | 5323 | 70174 | VelgJobb | 4,198 |
| 2912 | 4,392 | 38 | 6585 | 65765 | VelgJobb | 4,185 |
| 3960 | 4,362 | 33 | 4379 | 62475 | VelgJobb | 4,015 |
| 3747 | 4,288 | 44 | 5262 | 64488 | VelgJobb | 3,741 |

Arbeidsvalg dominerte 15 av toppene. Sengevalg dominerte fire, akkurat da natten begynte. Resten var morgenoppgjøret. Klokkene fordeler tiden på den innerste målte funksjonen, så `Velg` får bare den tiden som ikke allerede er målt i et underkall.

- På tikk 1 begynte alle 300 å velge samtidig. Id 694 sto for 784 kall til `Naa`, undersøkte 44 222 ruter fra én start, nådde søkekostnad 986 og valgte til slutt en vei på 101 skritt.
- På tikk 4 502 undersøkte id 646 19 276 ruter fra én start, med 75 kall til `Naa`, søkekostnad 639 og 54 skritt på valgt vei. De 75 husene sammenliknes ett og ett.
- På tikk 5 400 delte jeg i tillegg `NyMorgen` ved hver setning med en egen klokke i en kopi. `NyttDoegn` tok 61,26 ms, `Naboer` 27,26 ms, `Uvennskap` 15,51 ms og `Aandsmorgen` 12,94 ms. Flere av dem spør om humøret til mange personer. `Grunner` regnet da ut hele fordelingen av hjem for hver person.

## Tre forsøk i hver sin kopi

Hver kopi er bygget fra `dd0f2bf` med målerne og bare én endring. Tidene her er fra en ny sammenlikning med samme prosessorkjerne og lav prioritet. De gjelder hele tikket. Søk og ruter lar seg sammenlikne selv når Windows fordeler tiden ulikt. Ett døgn med samme avtrykk er en kontroll for denne bygda, ingen garanti for alle kart.

| Forsøk | Tikk | Kontroll, ms | Kopi, ms | Kall til Naa før → etter | Undersøkte ruter før → etter |
|---|---:|---:|---:|---:|---:|
| Åker | 1 | 92,50 | 90,03 | 52 686 → 32 754 | 857 469 → 807 010 |
| Seng | 4 502 | 8,72 | 6,28 | 3 225 → 618 | 155 655 → 68 128 |
| Humør | 5 400 | 139,19 | 26,08 | 0 → 0 | 0 → 0 |

### 1. Hopp over åkre som ikke kan vinne

I `VelgJobb` undersøkes veien til hver åker før neste kandidat sammenliknes med den beste. En ettfelts åker har bare én målrute. Uten hindringer må vi minst betale fem for hvert rett skritt og sju for hvert diagonalt. Legg til samme avstand fra arbeidsstedet og samme fradrag for påbegynt arbeid som i `prov`. Bare når en tidligere kandidat er strengt bedre, kan vi hoppe over søket. Det kuttet antall kall med 38 %, men tidsforskjellen er for liten til å konkludere.

```diff
--- a/Source/Gardsspill/Kjerne/Bygd.cpp
+++ b/Source/Gardsspill/Kjerne/Bygd.cpp
@@ -497,1 +497,8 @@
-		const Ting& t = ting.at(id); const int r = Naa(t); if (r < 0) continue;
+		const Ting& t = ting.at(id);
+		if (best.rute >= 0 && t.b == 1 && t.h == 1)
+		{
+			const int x = std::abs(t.x - f.tx), y = std::abs(t.y - f.ty);
+			const int tillegg = mer || bare ? 0 : 3 * (std::abs(t.x - f.ox) + std::abs(t.y - f.oy));
+			if (5 * std::max(x, y) + 2 * std::min(x, y) + tillegg - (t.arbeid ? 100 : 0) > bd) continue;
+		}
+		const int r = Naa(t); if (r < 0) continue;
```

### 2. Regn ut minste mulige vei til en seng

`VelgSeng` undersøker ledige senger i alle hus. Bruk korteste mulige vei til rektangelet rundt huset og den laveste mulige ulempen ved å sove borte. Eget hus og bål går som før. Ved lik kostnad må vi sjekke huset fordi id avgjør. På tikk 4 502 falt antall undersøkte ruter med 56 %, og lengste valgte vei var fortsatt 54 skritt.

```diff
--- a/Source/Gardsspill/Kjerne/Bygd.cpp
+++ b/Source/Gardsspill/Kjerne/Bygd.cpp
@@ -575,1 +575,7 @@
-		const int r = t.slag == Slag::Baal ? Leie(t, f) : Naa(t); if (r < 0) return;
+		if (t.slag == Slag::Hus && id != mitt)
+		{
+			const int x = std::max({0, t.x - 1 - f.tx, f.tx - t.x - t.b});
+			const int y = std::max({0, t.y - 1 - f.ty, f.ty - t.y - t.h});
+			if (5 * std::max(x, y) + 2 * std::min(x, y) + (mitt >= 0 ? 100000 : 10000) > bd) return;
+		}
+		const int r = t.slag == Slag::Baal ? Leie(t, f) : Naa(t); if (r < 0) return;
```

### 3. Unngå boligfordeling for enslige når bygda er uten barn

`NyttDoegn` og `Naboer` kan starte mange samtaler. `Samtale` spør om humøret til begge, og `Grunner` ba om boligfordelingen også når en person var alene. Hvis det ikke finnes barn i bygda og personen verken har partner eller er oppgitt som en annens partner, kan personen ikke være i en familie som tildeles hus. Denne avgrensede prøven ble gjort før samlegrenen fikk gjenbruk av hele svaret.

```diff
--- a/Source/Gardsspill/Kjerne/Dagligliv.cpp
+++ b/Source/Gardsspill/Kjerne/Dagligliv.cpp
@@ -270,1 +270,2 @@
-	person::Tilstand t; t.mett = f.sult; t.kald = f.kald(); t.vinter = Tid() == Aarstid::Vinter; const auto hjem = Hjemmene(); const auto mitt = hjem.find(f.id); t.eget = mitt != hjem.end(); t.seng = t.eget || Sengene() >= int(folk.size());
+	person::Tilstand t; t.mett = f.sult; t.kald = f.kald(); t.vinter = Tid() == Aarstid::Vinter; const bool mulig = f.barn || f.partner >= 0 || std::any_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.barn || a.partner == f.id; });
+	const auto hjem = mulig ? Hjemmene() : std::map<int, int>{}; const auto mitt = hjem.find(f.id); t.eget = mitt != hjem.end(); t.seng = t.eget || Sengene() >= int(folk.size());
```

## Slik gjentas målingen

Kjør fra roten med en C++20-kompilator. `--kopi` oppretter en ny mappe med tre kildefiler. Den stopper hvis mappen finnes fra før eller et innsettingspunkt ikke lenger er entydig. Originalene ligger urørt. Her er en Bash-oppskrift som bygger én fil om gangen. Ved gjentakelse av forsøksdiffene brukes kjernen fra `dd0f2bf` med dette verktøyet, og hver diff legges inn før kopiene lages.

```bash
set -eu
k=Source/Gardsspill/Kjerne
d=$(mktemp -d)
for f in "$k"/*.cpp; do
    g++ -std=c++20 -O2 -pthread -c "$f" -o "$d/$(basename "$f" .cpp).o"
done
g++ -std=c++20 -O2 -pthread -c Verktoy/verstetikk.cpp -o "$d/maal.o"
g++ -pthread "$d"/*.o -o "$d/vanlig"
"$d/vanlig" 300 5400 kort
"$d/vanlig" --kopi "$d/spor"
for f in "$d"/spor/*.cpp; do
    g++ -std=c++20 -O2 -pthread -I"$k" -IVerktoy -c "$f" -o "$d/$(basename "$f" .cpp).o"
done
g++ -pthread "$d"/*.o -o "$d/med"
"$d/med" 300 5400
```

Uten argumenter brukes 300 folk og 5 400 tikk. `kort` skjuler personradene. Bruk `300 100 kort` for en kort prøve. Her ble det brukt Clang 20.1.8 på Windows, C++20 og `-O2`, én kjerne og lav prioritet. Kjerneobjektene ble gjenbrukt der kildekoden var uendret.

- Raden `alle` summerer tikket. De neste radene viser personens id og tallene i samme rekkefølge. `start` teller nye avstandstabeller i `Vandre`. Når to står på samme rute kan den siste gjenbruke tabellen.
- `naa` og `avstand` teller kall til `Naa` og `Avstand`, også når svaret allerede finnes. `ruter` teller ruter ferdig behandlet i `Utover`, og `radius` er høyeste søkekostnad der. Disse tallene gjelder det faste kartet i denne prøven. Langdistansesøk på voksende kart må måles separat.
- `baner` teller vellykkede kall til `Bane`. `lengst` er flest skritt i en valgt vei. Søket kan være mye større. De siste kolonnene viser millisekunder per funksjon, og `Annet` er resten.
