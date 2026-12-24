# Status 23. desember 2026

Les denne først når arbeidet tas opp igjen. Hele ideen står i [Konsept.md](Konsept.md).

## Retningen

- Fire folk blir satt av og våkner i en tykk skog. De rydder plass og bygger en by.
- Håndtegnet pikselkunst i 2D med dype farger og glød («balatro grafikk»). Ingen gammel skjerm-effekt.
- Alt fokus er på folk man kan gi oppgaver til. **Automatisering venter** til brukeren ber om det.
- Ikke 3D-figurer og ikke Meshy.
- Spilltekst på engelsk, få knapper. **Folk klikkes på, de dras ikke.** Bygninger dras fortsatt ut på bakken.
- Brukeren sier at dette spillet ser best ut, men at det trenger forbedringer. Vi tar én ting om gangen.

## Laget

- **Regler:** hogge, gruve, fiske, dyrke, bygge og bære, sult, søvn, hus, lager, jorder og nye innbyggere.
- **Kunst:** trær i lag som svaier, tolv figurer, hus, lager, redskap og bakke.
- **Spillet i Unreal:** åpning, kamera, jobbpanel, folkekort og byggekort, snakkebobler, mål, dag og natt, pause og fart.
- **Forside og lagring (S4):** «Continue», «New game», «Load game», «Settings» og «Quit». Flere lagrede bygder med navn, bilde, dag og folk, i tillegg til en automatisk lagring for hvert spill.

## Prøvd

- Reglene: 0 feil i 48 tilfeldige daler à 10 dager. Prøven finner også to feil som er lagt inn med vilje.
- Selvtesten spiller tre dager med en liksommus uten feil: våkne, sitte, prate, hogge, dyrke, gruve, bygge to hus, sove, høste, og en ny innbygger kommer. Omtrent 5 ms per bilde med hele skogen synlig.
- Lagring og lasting gir samme bygd. `Tester/arkiv_test.cpp` stopper lagringen på hvert steg og ødelegger filen på hver plass, og det finnes alltid en hel bygd å åpne.

- **Pakket utgave** (`Ferdig/Windows/Gardsspill.exe`): selvtesten gikk uten feil i den, og spillet ble startet, lukket og startet igjen uten å miste bygda. Lagringene ligger i `%LOCALAPPDATA%/Gardsspill/Saved/Saves/`. Testen skriver ikke lenger over spillerens lagring.

## Ikke prøvd

- Fiske i selve spillet (bare i regelprøven), lyden og ekte mus.
- Soving rundt bålet er prøvd i reglene, men ikke sett på bilde.

## Neste steg

1. Brukeren prøver den pakkede utgaven.
2. Neste ting på ønskelisten: fiender.

Senere: barn og familier, matlaging, reparasjon og flere mål.

## Ønskelisten

Ønsket av brukeren. Brukeren vil ta én ting om gangen. Rekkefølgen er mitt forslag:

1. **Mer liv i folkene:** laget, venter på hva brukeren synes.
2. **Størrelser og luft:** laget, venter på hva brukeren synes.
   - folk er 70 % av før, og trærne er mer enn dobbelt så høye som folk; huset er forstørret så døra er omtrent like høy som en person (`FS`, `HS` og `UTSIKT` i `Spill.h`)
   - brukeren syntes bildet var klaustrofobisk: lysningen er nesten dobbelt så stor, skogen er lysere med små glenner, kameraet står lenger unna, og de mørke skjermkantene er dempet
   - hus blir gjennomsiktige når noen står bak dem
3. **Ryddigere grensesnitt:** laget, venter på hva brukeren synes. Ett panel for varer og mål, ett for dag og fart, små portretter med jobbmerke og små byggeikoner. Navn, pris og forklaring kommer når man peker. Alle mål står samlet i `Spill.h` (`MARG`, `KB`, `KH`).
4. **Fiender.**
5. **Større kart med flere biomer.**
6. **Dyr.**

### Slik virker livet i folkene

- **På egen hånd:** ledige folk rusler, sitter ved bålet, går bort til noen og prater, eller gjør noe bare de gjør (Ned skvetter, Ida trener, Bo koser med fuglen, Ada rister på hodet). Det er aldri en plan, så de slipper alt straks det finnes arbeid (`HaFri` i `Bygd.cpp`).
- **Animasjoner:** gå, blunke, snakke, arm fram, arm opp og sitte for alle tolv, tegnet av `Verktoy/skog.js`. Når de våkner, strekker de seg, og redskapen følger hånden.
- **Gi jobb:** klikk på en person i verden eller på kortet, og velg jobben fra ikonene (`GiJobb`). Mens panelet er åpent, kan man klikke rett på et tre, en stein, et jorde, vannet, en tomt eller et lager (`GiOppgave`). Klikk på bar bakke, høyreklikk eller Esc lukker panelet. Klikk på kortet en gang til flytter kameraet til personen.
- **Lager:** 150 plasser til hver vare, så ved og stein aldri stenger maten ute.

### Mine forslag

Ikke godkjent av brukeren.

- Natten er farlig: fiender skyr lys, så bål og fakler betyr noe.
- Vennskap og krangler påvirker hvem som jobber godt sammen.
- Send folk på utforsking for å finne ruiner, dyr og nye innbyggere.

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
