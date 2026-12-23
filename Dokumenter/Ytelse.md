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

## Regler for ny kode
- Trenger du alle hus, lagre, åkrer og så videre, bruk `Bygd::Alle(slag)`, ikke `for (... : ting)`. Trær og berg er ikke med der. Finn dem fra ruten med `Paa(x, y)`.
- Etter `Vandre(f)` er avstandene bare regnet så langt ut som noen har spurt. Bruk `Avstand(r)` eller `Naa(t)`, ikke `avst[r]` rett fra tabellen.
- `KanNaa` svarer med en gang på om det finnes en vei, uten å lete.
- Den som vil vite hva som er nytt, borte eller endret, bruker `Bygd::Endret` og sammenligner ikke alle ting selv.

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

## Det som gjenstår
- **Lagring** tar 120 til 200 ms med 81 felt og 0,7 til 1,1 sekund med hele rammen, og skjer hver ny dag. Lagre bare kjente felt, og skriv i bakgrunnen fra en kopi. Kopien tar 4 til 8 ms (7 til 13 i rammen).
- `Last` avviser kart over 512 x 512, så rammen på 41 x 41 kan ikke lastes ennå.
- Med hele rammen er den verste tikken over målet.
- Å lage et nytt felt er ikke målt.

## Slik prøver du
- `Verktoy/regler.sh` kjører alle regelprøvene samtidig, og folk med de to kjente feilene. Det tar rundt ett minutt.
- `Tester/ytelse.bat kort` måler reglene. Med `krav` feiler den når målet ikke holdes. Er avtrykket likt før og etter en endring, spiller folk helt likt.
