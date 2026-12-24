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
