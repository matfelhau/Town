# Lagringer fra ferdige utgaver

Hver fil er en hel lagringsfil (`TOWNSAVE`) laget av reglene i utgaven, med `lag.cpp`. Bygda er laget til prøven, og er ikke fra en spiller.

| Fil | Utgave | Commit | Merke |
| --- | --- | --- | --- |
| 0.6.town | 0.5 og 0.6 (helt like filer) | 009744d og c4d154f | GARD12 |
| 0.7.1.town | 0.7 og 0.7.1 (helt like filer) | 5826de9 og 1642081 | GARD15 |

Slik lages de: hent `Source/Gardsspill/Kjerne` fra committen med `git archive`, bygg `lag.cpp` mot den, og skriv utdata til filen.

**Halvferdig:** prøven som åpner filene, `Tester/utgaver_test.cpp`, er ikke skrevet ennå. Den skal også kunne kjøres på en mappe med kopier av ekte lagringer. De skal aldri ligge i repoet.
