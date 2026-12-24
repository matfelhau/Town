# C194 – Ett døgn i samlet 0.10

**Ved 100 folk tok valget av neste handling 76 % av tiden i kjernen.** Tiden per tikk var lavere i median i 0.10 enn i 0.9, men forskjellen var mindre enn spredningen mellom løpene. Lagringene etter ett døgn skilte mindre enn 0,04 %.

| Folk ved start | µs per tikk 0.9 | µs per tikk 0.10 | Endring i median | Byte etter døgnet 0.9 | Byte etter døgnet 0.10 | Forskjell |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 30 | 19,156 | 17,743 | −7,4 % | 1 695 564 | 1 696 214 | +650 |
| 100 | 144,138 | 131,624 | −8,7 % | 1 767 863 | 1 767 650 | −213 |

Ved start var forskjellen bare to byte for 30 og én byte for 100. Alle løp sluttet med henholdsvis 31 og 100 folk. Ved 100 var 0.10 raskere i fem av seks par. Ved 30 var den raskere i fire. Dette er samme startoppsett, men reglene kan gi ulike forløp.

## Hva tar tiden?

Jeg la egne klokker rundt delene av [Bygd::Tikk](../../Source/Gardsspill/Kjerne/Bygd.cpp) i en separat kopi av 0.10. Tallene er medianer fra seks nye løp, i mikrosekunder per tikk.

| Del | 30 | 100 |
| --- | ---: | ---: |
| Hele tikket med målere | 19,87 | 134,50 |
| Løkken over folk, inkludert de neste tre radene | 17,14 | 125,58 |
| Velg, med søk etter mat, seng, arbeid og veier | 11,32 | 101,73 |
| Lev | 1,36 | 6,49 |
| Utfor | 1,22 | 4,82 |
| Vekst og døgnskifte til og med Skolemorgen | 2,44 | 8,66 |

`Velg` står for 56,5 % og 75,8 % når andelen beregnes i hvert løp før medianen tas. Ved 100 folk brukte den alene omtrent ni ganger så lang tid som ved 30. Den omfatter også funksjonene den kaller. Målingen skiller ikke veisøk fra de øvrige delene av valget. For å finne en forbedring ville jeg først målt hvor ofte folk uten en ledig jobb søker på nytt. `Velg` setter neste forsøk fem tikk fram.

## Gjenskaping

Bruk Clang 20 med C++20 og `-O2` på Windows, én kjerne og lav prioritet. Sammenlign `c2085a10` og `a15d7e41` med [samme start](../../Tester/storbygd.h) som C237. Kall `storbygd::Verden(432,306,432,306,folk,7)` med 30 og 100. Kjør først 300 tikk for kontroll. Lag så ny verden per måling, kjør 5 400 tikk uten spiller, mål bare hvert `Tikk()` med steady_clock og tøm hendelser etter hvert kall. Bruk `Lagre().size()` før og etter, utenfor klokken. Bytt hvilken utgave som starter i hvert par. Mål delene i en tredje kjøring etter hvert par. Lagringene fra vanlig og instrumentert 0.10 var byte for byte like ved begge størrelser i alle par. Klokkene har en kostnad, derfor kommer sammenligningen mellom utgavene fra vanlige løp.

| Par | 30 i 0.9 | 30 i 0.10 | 100 i 0.9 | 100 i 0.10 |
| --- | ---: | ---: | ---: | ---: |
| 1 | 18,869 | 26,409 | 145,209 | 132,497 |
| 2 | 18,296 | 18,497 | 146,601 | 129,982 |
| 3 | 19,269 | 19,122 | 143,503 | 130,750 |
| 4 | 24,043 | 16,821 | 144,773 | 141,592 |
| 5 | 19,043 | 16,989 | 142,502 | 166,282 |
| 6 | 22,444 | 15,362 | 127,772 | 115,974 |

Prøven dekker et fast kart i ett døgn. Den måler verken skjermtegning, store angrep eller en hel vinter.
