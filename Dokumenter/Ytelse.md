# Ytelse i en verden som vokser

Undersøkt 23. desember 2026. Tallene er fra PC-en til Mathias (Ryzen 9 9950X3D, RTX 5090). Andre prøver gikk ofte samtidig, så enkelttopper er usikre.

## Løsningen
Hele landet holdes levende i flate tabeller, og ingen løkke går over hele kartet. Felt på 48 x 34 ruter brukes bare til å lage og lagre land. Biter som lastes inn og ut, passer ikke: folk bor og arbeider utenfor skjermen, og ville stoppet når biten ble tatt ut.

| Søk over 130 000 ruter | Tid |
| --- | --- |
| Flat tabell | 1,0 ms |
| Felt bak en sidetabell | 2,0 ms |
| Felt i en hashtabell | 8,1 ms |

Minnet er ikke problemet: en bygd med 81 felt bruker 7 MB, og 51 MB i en ramme på 41 x 41 felt.

**Dette holder opp til en ramme på rundt 41 x 41 felt.** Skal kameraet kunne dras i fem minutter én vei, trengs rundt 7200 ruter hver vei, altså omtrent 300 x 300 felt. Målt med U2, 4 folk og 1200 tikk:

| Ramme | Ruter | Minne | Verste tikk |
| --- | --- | --- | --- |
| 41 | 1968 x 1394 | 48 MB | 1,7 ms |
| 81 | 3888 x 2754 | 185 MB | 5,3 ms |
| 161 | 7728 x 5474 | 729 MB | 20 ms |
| 321 | 15408 x 10914 | 2,9 GB | 103 ms |

Da må tabellene ligge felt for felt, og bare finnes der landet er laget (U8). Landet som er laget, koster lite: 432 felt på rad ga 7,7 MB lagring og 56 ms å lagre. Ett felt tar 3 til 4 ms å lage, så lag høyst ett per bilde.

## Regler for ny kode
- Trenger du alle hus, lagre, åkrer og så videre, bruk `Bygd::Alle(slag)`, ikke `for (... : ting)`. Trær og berg er ikke med der. Finn dem fra ruten med `Paa(x, y)`.
- Etter `Vandre(f)` er avstandene bare regnet så langt ut som noen har spurt. Bruk `Avstand(r)` eller `Naa(t)`, ikke `avst[r]` rett fra tabellen.
- `KanNaa` svarer med en gang på om det finnes en vei, uten å lete.
- Den som vil vite hva som er nytt, borte eller endret, bruker `Bygd::Endret` og sammenligner ikke alle ting selv.

## Det store kartet på skjermen
- All tegning av land går gjennom `ASkog::Landet(x, y)`. Den svarer med biom, vann, vad og ukjent i ett tall. Bytter reglene måten landet lagres på, er det bare den som må endres. Les ikke `vann`, `vad` og `biom` rett fra tabellene når du tegner.
- `FBakke` setter sammen bakken i biter på 16 x 16 ruter og beholder de 160 siste. En bit lages på nytt når landet under den er endret. Biter der alt er ukjent, lages aldri.
- Skygger og tåke ligger i `FVindu`, som bare har plass til rutene rundt utsnittet. Ingenting på skjermen har én plass per rute i hele rammen.
- Tåken har tre svar, fra `ASkog::Sikt(x, y)`: `Ukjent` er tett tåke, `Husket` er et mørkt slør, og `Synlig` er klart. Reglene skiller ikke mellom `Husket` og `Synlig` ennå, så bare selvtesten viser sløret.
- Kameraet stopper ved kanten av rammen, ikke ved kanten av kjent land. M åpner oversiktskartet, og H eller Home går hjem.

## Mål
- Reglene: under 1 ms per tikk i snitt og 4 ms på det verste, med 81 felt og 30 folk.
- Bildet: under 8,3 ms nær og på vanlig avstand, under 16,7 ms helt zoomet ut.

## Målt på reglene
600 tikk med samme frø, før og etter R7. Avtrykket av hele bygda er likt i alle verdenene, også når folk bygger hus underveis.

| Verden | Snitt før | Snitt etter | Verste før | Verste etter |
| --- | --- | --- | --- | --- |
| 9 felt, 30 folk | 0,18 ms | 0,007 ms | 5,5 ms | 0,8 ms |
| 81 felt, 30 folk | 3,3 ms | 0,009 ms | 60 ms | 1,7 ms |
| 81 felt, 100 folk | 8,9 ms | 0,05 ms | 345 ms | 7,9 ms |
| 81 felt i ramme 41 x 41, 30 folk | 3,3 ms | 0,02 ms | 89 ms | 5,8 ms |

## Målt på skjermen
Tid per bilde i snitt med 81 felt. «Etter» er med R7 og R8, og ett spill om gangen. «Før» ble målt mens andre prøver gikk.

| Utsnitt | 1920 x 1080 før | etter | 5120 x 1440 før | etter |
| --- | --- | --- | --- | --- |
| 30 folk, vanlig | 28,5 ms | 2,7 ms | 29,6 ms | 3,7 ms |
| 30 folk, langt ute om vinteren | 32,2 ms | 6,1 ms | 44,5 ms | 9,6 ms |
| 100 folk, vanlig | 78,9 ms | 3,2 ms | 97,0 ms | 4,9 ms |
| 100 folk, langt ute om vinteren | 88,8 ms | 7,1 ms | 107,0 ms | 12,0 ms |

Skjermkortet bruker under 1 ms. Tiden går til å regne ut hva som skal tegnes.

## Det som gjenstår
- `Flate.cpp` går fortsatt gjennom alle ting i hvert bilde to steder. Bruk `Bygd.Alle(...)`.
- **Lagring** tar 120 til 200 ms med 81 felt og 0,7 til 1,1 sekund med hele rammen, og skjer hver ny dag. Lagre bare kjente felt, og skriv i bakgrunnen fra en kopi. Kopien tar 4 til 8 ms (7 til 13 i rammen).
- `Last` avviser kart over 512 x 512, så rammen på 41 x 41 kan ikke lastes ennå.
- Med hele rammen er den verste tikken over målet.
- Å lage et nytt felt tar 1,9 ms i snitt og 3,3 ms på det verste på PC-en. Å sette det inn i bygda er ikke målt.

## Slik prøver du
- `Verktoy/regler.sh` kjører alle regelprøvene samtidig, og folk med de to kjente feilene. Det tar rundt ett minutt.
- `Verktoy/ytelse.sh` måler selve spillet i to skjermstørrelser, uten synlig vindu. Med `-Krav` feiler den når målene ikke holdes.
- `Verktoy/spill.sh` kjører et spill uten vindu og lyd. `Verktoy/laas.sh` deler ut tre plasser på maskinen, og målinger tar alle tre.
- `Tester/ytelse.bat kort` måler reglene. Med `krav` feiler den når målet ikke holdes. Er avtrykket likt før og etter en endring, spiller folk helt likt.
