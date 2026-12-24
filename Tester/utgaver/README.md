# Lagringer fra ferdige utgaver

Hver fil er en hel lagringsfil (`TOWNSAVE`) laget av reglene i utgaven, med `lag.cpp`. Bygdene er laget til prøven, og er ikke fra en spiller. `Tester/utgaver_test.cpp` åpner dem, ser at alt er med, og spiller fire dager videre.

| Fil | Utgave | Commit | Merke |
| --- | --- | --- | --- |
| 0.6.town | 0.5 og 0.6 (helt like filer) | 009744d og c4d154f | GARD12 |
| 0.7.1.town | 0.7 og 0.7.1 (helt like filer) | 5826de9 og 1642081 | GARD15 |
| 0.7.1-bygger.town | 0.7.1, med `-DBYGGER`: en etasje, et rom og et nytt hus er akkurat satt i gang | 1642081 | GARD15 |

Slik lages de: hent `Source/Gardsspill/Kjerne` fra committen med `git archive`, bygg `lag.cpp` mot den, og skriv utdata til filen. Legg til en fil her for hver ny utgave.

Prøven kan også kjøres på en mappe med kopier av ekte lagringer: `utgaver_test Saved/Ekte/kopi`. De skal aldri ligge i repoet.
