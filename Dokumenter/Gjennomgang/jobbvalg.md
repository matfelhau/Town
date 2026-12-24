# C230 · Jobbene folk liker, og arbeidet de gjør

Prøvd i reglene på `c1202333` med Clang 20, C++20 og `-O2`. Skjermen er ikke prøvd. Den tydeligste forskjellen gjelder **hvilke jobber som foreslås**. I ti av ti nye bygder kunne folk hakke stein uten gruve og holde vakt uten tårn. Ingen av de to jobbene ble foreslått uten bygning.

## 1. En person med tre stjerner får ikke foreslått jobben hen utfører

`Jobbvalg.h` beskriver `Finnes` som om jobben kan gjøres nå. `Jobbvalg.cpp:24–34` krever en bygning for alle jobbene i `Arbeidsplass.cpp:8–15`. Det stemmer med bygningsfilteret i `Kontrakt.md:562`. Men `Bygd.cpp:477,549,1086` lar både vakter og gruvearbeidere jobbe ute. Resultatet er en forskjell mellom et bygningskrav og det som er mulig.

| Jobb | Begynte uten bygning | Likte jobben ved start | I topp tre etter arbeid uten bygning | I topp tre etter at bare bygningen ble lagt til |
|---|---:|---:|---:|---:|
| Gruve | 10/10 | 5/10 | 0/10 | 10/10 |
| Vakt | 10/10 | 6/10 | 0/10 | 9/10 |

Les `Content/Bilder/folk.txt` med `katalog::Katalog::Les`, sett `Bygd::Deler` og start en ny `NyVerden(frø,5)` for hver jobb og hvert frø 1–10. Velg første voksne med høyest `Se(f,j).poeng` blant dem med `smak >= 0`. Gi bare denne personen jobben med `GiJobb`. Tell tikk der `plan.gjor == Gjor::Arbeid`, `plan.jobb == j` og `plan.begynt`. Etter `DOGN - 1` tikk, sammenlign `Beste(g,f,3)` før og etter `NyTing(Bygd::Plassen(j)->slag,x,0)` på første rute fra venstre uten ting. Ingen tikk mellom avlesningene. Den siste kontrollen måler bare filteret.

- Gruve, frø 9, id 2646. Personen liker jobben og begynner med 175 poeng. Arbeidet startet på tikk 26 og pågikk i 3 486 tikk. Bygda laget 88 stein. Etterpå hadde personen 191 poeng og tre stjerner. Først da gruvebygningen ble lagt til kom jobben i topp tre.
- Vakt, frø 2, id 3028. Personen liker jobben og begynner med 132 poeng. Arbeidet startet på tikk 4 518 og pågikk i 849 tikk. Etterpå ga samme forsøk med tårn utslag ved 142 poeng.

Skill mellom manglende bygning og utilgjengelig jobb. For eksempel kan vakt foreslås på bakken og gruvearbeid ved et tilgjengelig berg.

## 2. Sanking foreslås også om vinteren

`Jobbvalg.cpp:24–34` sjekker sankerhytta. `Arbeidsplass.cpp:71–73` avviser derimot alltid sanking om vinteren. Samme person fikk «Likes this. Expert, +73% speed» og sanking blant de tre beste både dag 1 og dag 10.

| Første 4 000 tikk | Arbeidstikk med sanking | Tikk med grunnen IngenBaer | Bær laget |
|---|---:|---:|---:|
| Dag 1 | 3 735 | 0 | 10 |
| Dag 10, vinter | 0 | 3 666 | 0 |

Bruk fast kart uten frø. Kall `Start(48,40)`, sett bål på (10,12), lager 3 × 2 på (6,5) med 40 kål og 30 ved, og `fare = 0`. Sett sankerhytte 3 × 2 på (12,8) og ett tre på hver rute med x fra 16 til 20 og y fra 6 til 11. Legg til Ada på (11,11), sett `person = {}`, `liker[0] = int(person::Fag::Sank)` og ferdighet og topp i dette faget til 6 500. Kall `Bygd::Vis`. I vinterkopien, øk `tikk` med `DOGN` til første vinterdag før avlesning og `GiJobb`. Tell arbeid som i første forsøk. Behold gjerne smaken og stjernene, men la sesongen påvirke forslaget.

## 3. Leger steller like godt, men bruker ulik tid

`Jobbvalg.cpp:16` svarer «Everyone does this equally well». Selve stellet har samme virkning. Arbeidsfarten avhenger likevel av døgnrytmen, også uten eget fag. Se `Person.cpp:135`, `Dagligliv.cpp:32` og `Bygd.cpp:760–767`.

Bruk samme faste kart med bål og lager som i forsøk 2. Erstatt sankerhytta med legehytte og utelat trærne. Legg til Ada på (11,8) og Bo på (11,9). Gi Ada jobben Lege og kall `Juks::Saar(g,bo,80)`. Endre bare Adas `person.rytme` før jobbvalget. Begge begynte stellet på tikk 21. Med −1 var farten 96 og Bo stelt på tikk 334. Med +1 var farten 106 og Bo stelt på tikk 305, **29 tikk tidligere**. «No special training needed» beskriver fraværet av eget fag mer presist.

## Kontroller som besto

- `Tester/jobbvalg_test.cpp` besto 2 744 sjekker. 29 av 192 voksne manglet forslag. Prøven sjekker smak, stjerner, skjulte talenter og rangering, men bruker selv `Finnes` til å filtrere bort jobber.
- I alle 20 kjøringene med katalog ble bygda lagret ved første arbeidstikk. Den lastede kopien fikk samme forslag, poeng, smak, stjerner og begrunnelser. Ved dagens slutt var også de nye lagringene identiske.
- Uten lastet katalog ble `Tester/lagringer/GARD2.txt` til `GARD16.txt` åpnet. Avlesning endret ingen lagring og ga samme svar etter ny lagring og lasting.
- `NyVerden(67,5)` uten katalog. Gi de to første personene Gruve og Vakt. Kall `Juks::Do` med alder på den første og `Juks::Fjern` på den andre i samme tikk. Begge var borte. Forslagene for dem som var igjen var like etter lasting, og etter 300 tikk var også lagringene like.

# C62 · Raskere jobbvalg

I `Bygd.cpp:466–495` kan én person vurdere mange åkre, trær, berg eller strandruter. For hvert sted leser `Tatt` (linje 297–304) eller fiskeløkka hele eller deler av `folk` på nytt. **Samle reservasjonene én gang per kall til `VelgJobb`.** Med 300 folk sank tiden per tikk med 21,7 % i denne prøven. Forslaget er bare prøvd i en kopi av `7c5c612`.

## Målinger

Før og etter er gjennomsnittlig tid per tikk i mikrosekunder for hele simuleringen. P99 er snittet av 99-persentilene fra de enkelte kjøringene. Lavere er bedre.

| Folk | Før | Etter | Endring | P99 før → etter | Raskere i antall par |
|---:|---:|---:|---:|---:|---:|
| 30 | 26,00 | 26,15 | +0,6 % | 132,5 → 135,0 | 7/20 |
| 100 | 180,30 | 169,00 | -6,3 % | 1275,0 → 1234,5 | 18/20 |
| 300 | 1349,60 | 1057,40 | -21,7 % | 4649,5 → 3898,0 | 20/20 |

For 30 folk er forskjellen liten sammenliknet med variasjonen mellom kjøringene. Jeg ville prioritert endringen for store bygder. Hvert par brukte samme kart og samme antall folk. Alle 60 par ga identisk `Avtrykk(g.Lagre())`. Et likt avtrykk er en kontroll av sluttlagringen. Det sier ikke om alle mellomliggende valg er like. Den uendrede prøven med argumentet `kort` ga også samme avtrykk før og etter i alle tilfeller, inkludert byggeprøvene.

| Kartfrø | 30 folk | 100 folk | 300 folk |
|---:|---|---|---|
| 1 | `1ac2f618` | `6c0d374f` | `bf88a5d3` |
| 2 | `eddb6ace` | `0d11be40` | `0dff9248` |
| 3 | `dc731394` | `9e749231` | `7b9dab5c` |
| 4 | `a3f3b0ca` | `7a4c96d0` | `98e60f96` |
| 5 | `03fa3a7a` | `af83553d` | `1655459d` |
| 6 | `d71f1592` | `dcc7522c` | `a908d921` |
| 7 | `1918812b` | `2a9400f9` | `8e20061e` |
| 8 | `072d57d0` | `75012ce0` | `964f5270` |
| 9 | `4546f4bd` | `1e62ad58` | `f8cc6432` |
| 10 | `ae04e054` | `4263e780` | `4fbf3fac` |

## Hvorfor det gir samme valg

- Listen bygges etter spesialtilfellene for bær, utforsking, hytter og bygging. Egne planer og planer som ikke gjelder arbeid, teller aldri.
- Fiskere konkurrerer om ruten med andre fiskere. For øvrige jobber teller målet til alle i arbeid, uansett jobb. `GARD_FEIL=1` skal fortsatt slå av målsjekken, slik `Tatt` gjør. Fiskesjekken er uavhengig av den feilen.
- Ingen plan endres mens kandidatene vurderes. Først etter søket kaller funksjonen `Sett`. Neste person får en ny liste, også i samme tikk. Rekkefølgen, avstandene, `Unngaas` og valget ved lik avstand er uendret. `Tatt` brukes fortsatt når noen er innestengt.
- En lokal vektor krever én reservasjon av minne per kall når bygda har folk. Oppslaget er fortsatt lineært i antall reserverte steder. Gevinsten er å søke i sammenhengende heltall og slippe gjentatte lesinger av store personobjekter. Ingen ny tilstand må lagres.

## Forslag i en kopi

Lagre blokken med LF og bruk `git apply --unidiff-zero forslag.diff` på `7c5c612`.

```diff
--- a/Source/Gardsspill/Kjerne/Bygd.cpp
+++ b/Source/Gardsspill/Kjerne/Bygd.cpp
@@ -466,0 +467,8 @@ bool Bygd::VelgJobb(Folk& f, Jobb j, bool mer)
+	std::vector<int> tatt;
+	tatt.reserve(folk.size());
+	for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Arbeid)
+	{
+		if (j == Jobb::Fiske) { if (a.plan.jobb == j) tatt.push_back(a.plan.rute); }
+		else if (GARD_FEIL != 1) tatt.push_back(a.plan.maal);
+	}
+	const auto reservert = [&](int sted) { return std::find(tatt.begin(), tatt.end(), sted) != tatt.end(); };
@@ -470 +478 @@ bool Bygd::VelgJobb(Folk& f, Jobb j, bool mer)
-		finnes = true; if (Tatt(id, f) || Unngaas(f, id)) { opptatt = true; continue; }
+		finnes = true; if (reservert(id) || Unngaas(f, id)) { opptatt = true; continue; }
@@ -486,2 +494,2 @@ bool Bygd::VelgJobb(Folk& f, Jobb j, bool mer)
-				finnes = true; bool tatt = false; for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == j && a.plan.rute == r) tatt = true;
-				if (tatt) opptatt = true; else { prov(-1, r, Tid() == Aarstid::Vinter ? tall::ARBEID_FISK_VINTER : tall::ARBEID_FISK, gir); fullt |= !rom; }
+				finnes = true;
+				if (reservert(r)) opptatt = true; else { prov(-1, r, Tid() == Aarstid::Vinter ? tall::ARBEID_FISK_VINTER : tall::ARBEID_FISK, gir); fullt |= !rom; }
@@ -494 +502 @@ bool Bygd::VelgJobb(Folk& f, Jobb j, bool mer)
-				finnes = true; if (Tatt(t.id, f) || Unngaas(f, t.id)) { opptatt = true; continue; }
+				finnes = true; if (reservert(t.id) || Unngaas(f, t.id)) { opptatt = true; continue; }
```

## Gjenta

Jeg brukte Clang 20.1.8 på Windows, C++20 og `-O2`. Jeg bygde to utgaver utenfor repoet, med og uten diffen. Kjør dem én om gangen. Hver måling bruker 432 × 306 ruter (81 felt), et helt døgn på 5 400 tikk uten oppvarming og én tråd. Kartbygging, lagring og lasting ligger utenfor tiden per tikk. Tallene er regnet fra utskriften til `Prov`, som runder snittet til 0,001 ms.

I begge kopier beholdes `Prov` og `Avtrykk` i `Tester/ytelse_test.cpp`. Legg `static int fro;` foran inkluderingen av `storbygd.h`, bytt `LagKart(7, b, h)` til `LagKart(fro, b, h)` i den lokale kopien av `Tester/storbygd.h` og erstatt bare `main` i prøven med dette.

```cpp
int main(int argc,char** argv)
{
 fro=atoi(argv[1]); int folk=atoi(argv[2]),tikk=atoi(argv[3]);
 Prov(argv[1],432,306,432,306,folk,tikk);
}
```

Bygg hver kopi med `clang++ -std=c++20 -O2 Tester/ytelse_test.cpp Source/Gardsspill/Kjerne/*.cpp -o prov`. Kjør `prov FRØ FOLK 5400` med frø 1–10 og 30, 100 og 300 folk per frø. Kjør først originalen på oddetallsfrø og forslaget på partallsfrø. Gjenta hele serien i motsatt rekkefølge innen hvert par.
