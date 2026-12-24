# Status 24. desember 2026

Les denne først når arbeidet tas opp igjen. Hele ideen står i [Konsept.md](Konsept.md), rekkefølgen i [Utgaver.md](Utgaver.md) og oppgavene i [Utviklingsplan.md](Utviklingsplan.md).

## Målet

Bygg en by, overlev, ta over verden eller skap allianser. Alle innbyggerne lever dynamiske liv. Spilleren er byens ånd: innbyggerne har det endelige valget, og jobben er det eneste spilleren kan overstyre.

- Håndtegnet pikselkunst i 2D med dype farger og glød. Ikke 3D-figurer.
- Spilltekst på engelsk. Folk klikkes på, de dras ikke.
- Stemmene er av til Mathias sier noe annet.

## Utgavene

| Utgave | Hva | Stand |
| --- | --- | --- |
| **0.7** | Husutbygging, behov, personkort, dødsfall, matrasjoner, slektstre | pakket og spilt av Mathias |
| **0.7.1** | Mindre musepeker, arbeidspekere bare når noen er valgt, mat fra start og hus som går fortere, tryggere rekkefølge på lagringer | samlet, prøves |
| **0.8** | Andre byer og angrep, vadesteder, nye hus og lagre med røyk og lys, rolig åker, graver, folk som finner på noe selv, bakgrunnslyd etter sted | på samlegrenen, prøves i Unreal |
| **0.9** | Krig og allianser, byoversikten «Now», tegn fra byens ånd, gruve, smie og ulver | delt ut til teamene |

## Kjente feil i 0.8

- `ark.png` er for høyt. Spillet legger til 1600 rader og gjør det tre ganger så stort, og Unreal tåler høyst 16 384 piksler, altså 3861 rader i filen. Da vises trær, hus, folk og skrift som ensfargede firkanter. Rettelsen er grenen `bredere-ark` (4096 bredt), som må prøves på PC-en. Alt som gjør arket større, bygges oppå den.

## Slik prøves en utgave

1. Alle regelprøvene, `Tester/uekte.sh` og `Tester/skjerm.sh` på det som er samlet.
2. Bygg i Unreal på PC-en, og kjør alle selvtestene der. Les linjene `SELVTEST FEIL` i loggen. Et pakket spill svarer 0 også når noe feiler.
3. Åpne lagringer fra eldre utgaver.
4. Skriv «What's new», og pakk.

## Filer

| Hva | Hvor |
| --- | --- |
| Regler | `Source/Gardsspill/Kjerne/Bygd.*` |
| Styring, mål og åpning | `Source/Gardsspill/Spill.*` |
| Tegning av verden | `Source/Gardsspill/Verden.cpp`, `Pensel.*` |
| Knapper, paneler og beskjeder | `Source/Gardsspill/Flate.cpp` |
| Selvtest i spillet | `Source/Gardsspill/Selvtest*.cpp` |
| Regelprøve | `Tester/folk_test.cpp` |
| Tegner bildene | `node Verktoy/skog.js` |
| Pakker spillet og prøver pakken | `bash Verktoy/pakk.sh` (lukk spillet først, ca. 4 minutter) |
| Bygger og prøver alt | `bash Verktoy/prov.sh` (bilder i `Saved/Bilder`) |

Forkastet: `Dal.*`, `Verktoy/dal*.js`, `Verktoy/b_*.py` og konseptbildene i 2.5D. De er ikke slettet.
