# C238 – NyVerden gjennom tjue år

Alle fem frø fullførte med 10 av 10 like lagringer ved lasting og 700 av 700 like døgn etterpå. Varebeholdningen stemte i alle 1 910 kontroller (1 200 døgn i originalen, 700 i den lastede bygda og 10 rett etter lasting). Ingen bygd ble tom. Prøven dekker bygder på opptil 20 folk over hele perioden.

Samlegren `c1202333`. Prøven bruker standardkartet i `NyVerden(frø)`. Ett år varer 12 døgn, så 20 år er 240 døgn eller 1 296 000 tikk.

## Slik prøves fortsettelsen

Én bygd går uavbrutt. Etter 100 og 200 hele døgn lastes lagringen inn i en ny, tom `Bygd`. Den eksterne prøvespilleren kopieres på samme tidspunkt. De første to årene bruker spilleren `Tikk(bygd,100)` før hvert spilltikk. De neste 18 årene går bygda videre uten nye spillerinngrep. Hendelsene tømmes etter hvert tikk. Prøven gir ingen gratis varer.

Hele strengen fra `Lagre()` må være lik straks etter lasting og ved slutten av hvert påfølgende døgn. Etter 200 døgn sammenlignes fortsettelsen fra døgn 100 før en ny bygd lastes. Det gir 2 kontroller ved lasting og 140 døgn med sammenligning per fullført frø. Prøven sjekker også antall tikk, registrerer laveste og høyeste folketall og teller beholdningen i alle ting og hos folk etter hvert døgn og hver lasting. For hver vare skal summen være laget minus brukt. Den kan overse et avvik som forsvinner før døgnskiftet, eller data som aldri påvirker lagringen.

## Resultater

| Frø | Folk etter 100 / 200 / 240 døgn | Lavest–høyest | Byte etter 100 / 200 / 240 døgn | Like døgn | Sekunder |
|---:|---:|---:|---:|---:|---:|
| 1 | 20 / 20 / 20 | 4–20 | 130546 / 118024 / 110069 | 140 | 23,76 |
| 2 | 20 / 20 / 20 | 4–20 | 140342 / 122292 / 116346 | 140 | 24,54 |
| 3 | 20 / 20 / 19 | 4–20 | 134892 / 112961 / 110056 | 140 | 20,47 |
| 4 | 20 / 20 / 20 | 4–20 | 140258 / 106044 / 99262 | 140 | 21,97 |
| 5 | 18 / 18 / 17 | 4–18 | 201044 / 186125 / 173777 | 140 | 17,14 |

## Gjenta

Bygg fra roten med `g++ -std=c++20 -O2 -pthread Tester/lange_lagringer_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/lange`. Uten argumenter går prøven i 12 døgn og laster etter 5 og 10. Argumentene er første frø, antall frø, døgn og intervall. Et valgfritt femte argument angir antall døgn med aktiv spiller (standard 24). Kjør ett frø om gangen med lav prioritet og tidsgrense, for eksempel `timeout 240s nice -n 19 /tmp/lange 1 1 240 100`. Bytt første argument til 2, 3, 4 og 5.

Lokalt ble prøven bygget med Clang 20, C++20 og `-O2` på Windows. Hver kjøring brukte én kjerne med laveste prioritet. Kortprøven tok 1,57 sekunder. En pilot på 101 døgn tok 6,96 sekunder. De fem fulle løpene tok til sammen 107,88 sekunder med en tidsgrense på 240 sekunder per frø.

### Forprøve med aktiv spiller hele veien

Frø 1 med aktiv spiller gjennom hele forsøket tok 23,65 sekunder til døgn 101. Bygda vokste fra 4 til 65 folk. I et lengre forsøk på samme frø viste siste utskrift 108 folk etter 175 døgn. Ingen avvik var meldt før tidsgrensen på 240 sekunder stoppet forsøket. Disse to forprøvene ble gjort før varekontrollen ble lagt til. Gjenta med `/tmp/lange 1 1 240 100 240` for samme spilleropplegg med varekontroll.
