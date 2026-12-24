# Tre år med matgaver og allianser

På c1202333 fikk alle tre bygdene én alliert før tredje år. Ingen døde. Selv med 96 matvarer sendt i gave fra hver bygd hadde alle mat igjen ved slutten av tredje vinter.

| Frø | Godtatte bytter | Betalte krav | Sendte bud dag | Allierte etter 36 døgn | Hjemme + på reise | Mat igjen |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8 | 0 | 22 | 1 | 14 + 2 | 695 |
| 2 | 10 | 1 | 17 | 1 | 12 + 2 | 693 |
| 3 | 6 | 0 | 23 | 1 | 12 + 2 | 203 |

## Hva spilleren merker

1. **Å gi noe tidlig var mulig på alle tre kart.** Første kjente nabo og første gave kom dag 3, før jeg begynte å sette folk til å utforske. Tilliten til by 0 før gavene på dag 3 og 15 steg fra 4 til 27, 2 til 38 og −2 til 20. Handel skjedde også underveis. Målingen skiller ikke virkningen av handel fra gavene.
2. **Et bud på vei hindret ikke en ny gave.** På frø 2 sendte jeg bud dag 17. Dag 18 viste alliansesiden at budet var på vei. To til kunne likevel dra til samme by med åtte mat. Det samme skjedde dag 23–24 på frø 3. Begge avtalene kom i stand. På frø 2 var det bare 65 mat igjen etter 24 døgn. Spilleren kan binde opp tre personer samtidig mens svaret er på vei.
3. **Deling hjemme og gaver til naboer er to forskjellige handlinger.** På frø 3 ga en innbygger fra seg et måltid i løpet av de siste seks døgnene. Ingen slik hendelse kom på frø 1 og 2. Alle 36 gavereiser tok åtte mat og to reisende hver. Det kom ingen ja-klikk på innkommende alliansetilbud. Alle tre avtalene fulgte våre egne bud.
4. **Regnskapet stemte alle 108 morgener.** Etter hvert døgn var `Juks::Avvik` null for alle åtte varetypene, også mens to personer fortsatt var på vei etter siste gave.

## Gjenskaping

Kjør `NyVerden(frø,41)` som i Meny.cpp, vanlig vanskelighet og `Provespiller::Tikk(g,100)` før hvert spilltikk. Fra dag 4, ved første tikk i døgnet med minst sju hjemme og ingen utforsker, gi første voksne som kan ta jobben `Jobb::Utforsk`. Gjenta ved behov.

Etter første tikk, så hver 100. tikk og ved døgnets slutt, trykk ja til tilgjengelig handel, krav og allianse i den rekkefølgen. Bruk `byskjerm::Lag`, `Klikk` og `Bygd::Gjennomfor` med vanlige sperrer. Etter svarene ved dagens første tikk, gå gjennom `byskjerm::Kjente` med nærmeste først. Send ett bud hvis knappen er aktiv. Hver tredje dag send inntil åtte mat med standard antall folk til første ikke-allierte by som kan få gave. Tell delte måltider og dødsfall i `hendelser` før listen tømmes hvert tikk.

Dette var en simulering av knappene i reglene. Skjermbildet og musestyringen i Unreal ble ikke prøvd.
