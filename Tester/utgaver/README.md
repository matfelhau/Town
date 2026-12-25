# Lagringer fra ferdige utgaver

Hver fil er en hel lagringsfil (`TOWNSAVE`) laget av reglene i utgaven, med `lag.cpp`. Bygdene er laget til prøven, og er ikke fra en spiller. `Tester/utgaver_test.cpp` åpner dem, ser at alt er med, og spiller fire dager videre.

| Fil | Utgave | Commit | Merke |
| --- | --- | --- | --- |
| 0.6.town | 0.5 og 0.6 (helt like filer) | 009744d og c4d154f | GARD12 |
| 0.7.1.town | 0.7 og 0.7.1 (helt like filer) | 5826de9 og 1642081 | GARD15 |
| 0.7.1-bygger.town | 0.7.1, med `-DBYGGER`: en etasje, et rom og et nytt hus er akkurat satt i gang | 1642081 | GARD15 |
| 0.8.town | 0.8 | 7d9b8d3 | GARD16 |
| 0.8-bygger.town | 0.8, med `-DBYGGER` | 7d9b8d3 | GARD16 |
| 0.9.town | 0.9 | 9f87ccea | GARD17 |
| 0.9-bygger.town | 0.9, med `-DBYGGER` | 9f87ccea | GARD17 |

Den 0.7.1 som ble gitt ut, er pakket fra 08c3362. Den har samme merke, men mindre arbeid på rom, etasjer og hus enn 1642081, som er en tidligere 0.7.1. Filene her er fra 1642081 fordi de har mest arbeid igjen.

Slik lages de: hent `Source/Gardsspill/Kjerne` fra committen med `git archive`, bygg `lag.cpp` mot den, og skriv utdata til filen.

Når en utgave er ute, lages to filer fra committen den ble pakket fra: `<utgave>.town` og `<utgave>-bygger.town` (med `-DBYGGER`). Prøven feiler hvis de mangler når neste utgave er kommet øverst i `whatsnew.txt`. Gamle filer fjernes aldri.

Dette må en endring av reglene tåle:

- Senkes arbeid, pris eller en annen grense, kan en gammel lagring ha mer enn det nye tallet. Sett det ned når bygda åpnes, og ikke avvis den. Avvis bare det som aldri har vært mulig.
- `Nabo`, `Steder`, `Seilas`, `Herjing`, `Minner` og `Avgjorelse` leser bare sin egen siste `UTGAVE` eller `VERSJON`. Økes tallet, må den forrige fortsatt leses.

Prøven kan også kjøres på en mappe med kopier av ekte lagringer: `utgaver_test Saved/Ekte/kopi`. De skal aldri ligge i repoet.
