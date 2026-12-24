# C193 – Gamle lagringer i 0.10

**Alle 16 filene åpnet på [a15d7e41](https://github.com/matfelhau/Town/tree/a15d7e41).** Alle opprinnelige innbyggere var der etter tre døgn. Ingen vareavvik, og en kopi lagret på nytt i GARD17 fortsatte likt i alle 16 tilfellene. Den påbegynte hustomta beholdt veden. De femten små bygdene brukte opp all maten innen tredje døgn uten spillerhjelp.

## Hva spilleren kommer tilbake til

Tallene for mat er `Mat()` ved åpning og etter hvert hele døgn. Alder måles i døgn. Ingen fikk nye ordre.

| Filer | Antall | Starttikk i 0.10 | Alder på Ida og Bo ved åpning | Innbyggere før og etter | Mat ved åpning og etter 1, 2 og 3 døgn |
| --- | ---: | ---: | ---: | --- | --- |
| GARD2–3 | 2 | 578 | 36 | 2 → 3 | 24 → 18 → 9 → 0 |
| GARD4–6 | 3 | 578 | 24 | 2 → 3 | 24 → 18 → 9 → 0 |
| GARD7–11 | 5 | 180 | 24 | 2 → 3 | 24 → 18 → 10 → 0 |
| GARD12–16 | 5 | 180 | 24 | 2 → 3 | 24 → 18 → 10 → 0 |
| GARD12-tomt | 1 | 51 | 24 | 8 → 11 | 120 → 99 → 72 → 43 |

I de femten små bygdene sto bålet, huset og lageret på de samme rutene som i [oppskriften](../../Tester/lagringer/README.md). Alle åpnet med 11 ved, 7 stein, 9 fisk, 15 kål og fire senger. Etter ett døgn hadde en tredje person kommet til. Ved og stein sto uendret etter tre døgn. Maten forsvant under spill, med tilsvarende forbruk i regnskapet.

**Huset på tomt 13.** I [GARD12-tomt](../../Tester/lagringer/GARD12-tomt.txt) var to hus og åtte senger i bruk som utgangspunkt. Ida hadde fortsatt byggejobben. Ti av seksten ved lå på tomta og ingen stein var levert. Prisen var fortsatt seks stein og 80 000 arbeidspoeng, slik [Husarbeid.cpp](../../Source/Gardsspill/Kjerne/Husarbeid.cpp#L26) angir for gamle tomter. Huset sto ferdig på tikk 502, altså 451 tikk etter åpning. Nå var det tolv senger. Regnskapet viste 16 brukt ved og fem brukt stein. [Byggere kan spare materiale](../../Source/Gardsspill/Kjerne/Bonus.cpp#L51) før forbruket føres. Ved første døgnkontroll lå det 44 ved og 15 stein på lager mot 50 og 20 ved åpning.

## Hva som begynner på nytt

- **Klokka og alderen.** GARD2–6 står på tikk 180 av en dag med 1 400 lyse tikk. [Last](../../Source/Gardsspill/Kjerne/Bygd.cpp#L1301) regner det om til 578 av 4 500. Alle er fortsatt på dag én. GARD2–3 lagret ingen alder. De får voksenalderen 36 fra [Familie.h](../../Source/Gardsspill/Kjerne/Familie.h#L23). Fra GARD4 beholdt begge 24. GARD2 starter året om våren. Før GARD11 velges vanlig vanskelighet.
- **Folk og minner.** Før GARD10 mangler dagens person- og utseendedata. [Kjennetegn](../../Source/Gardsspill/Kjerne/Innbyggere.cpp#L69) fyller ut det som mangler. Før GARD12 starter behov etter personnummer, og gamle positive bekjentskaper kan bli til forhold. Se [innlesingen](../../Source/Gardsspill/Kjerne/Bygd.cpp#L1369) og [omregningen](../../Source/Gardsspill/Kjerne/Bygd.cpp#L1408). De eldste formatene kan ikke gjenskape en full historie som aldri ble skrevet.
- **Byen.** Ingen av de 16 filene inneholdt navngitte DEL-poster. Alle startet som leir med null kvalifiserende dager, ingen registrerte eiere, ingen meninger og tom markedstilstand. Etter første døgn hadde markedstilstanden endret seg og det fantes to eller åtte meninger. Etter tre døgn var tallene tre eller ti. Ingen bygd nådde de tolv innbyggerne som [landsby krever](../../Source/Gardsspill/Kjerne/Bytrinn.cpp#L12).
- **Hus og handel.** Ingen fikk registrerte eiere i løpet av prøven. [Hjem](../../Source/Gardsspill/Kjerne/Bygd.cpp#L364) tildeles familiegrupper på minst to. Sengeplasser alene gir ingen eier eller markedsbod. At MARKED blir lagret, viser derfor ikke at noen har byttet varer. Alle kart hadde null nabobyer. [Ryktet](../../Source/Gardsspill/Kjerne/Samfunn.cpp#L234) sto på dag null, og ingen samling var registrert etter tre døgn.

Ved første lagring i 0.10 skrev [Deler.cpp](../../Source/Gardsspill/Kjerne/Deler.cpp) GRUVE, ULV, LEGE, VANER, DRAP, MINNER og FEBER i alle bygdene. Etter tre døgn var også STIER, AAND, MENING, MARKED og KUNNEN med. At en del skrives, forteller hvilke data spillet tar med videre. Det sier i seg selv ingenting om noen har fått feber eller bygget en gruve.

## Slik ble fortsettelsen kontrollert

[lagring_test.cpp](../../Tester/lagring_test.cpp) besto for GARD2–16. I en egen midlertidig prøve med Clang 20 og C++20 kjørte jeg i tillegg alle 16 filene, også tomta. Åpne hver fil med `g.Last`, lagre straks og åpne resultatet i en annen bygd med `kopi.Last(g.Lagre())`. Kjør deretter `Tikk()` i begge, 16 200 ganger. Sammenlign `Lagre()` ved start og hvert hundrede tikk, og sjekk `Juks::Avvik` per vare i originalen samtidig. Det ga 2 608 like sammenligninger og null vareavvik. Ved start og etter hvert døgn kunne lagringen leses og skrives uendret igjen, 64 av 64 ganger.

Prøven sammenligner to fortsettelser i 0.10. Den dekker ingen eldre bygd med nabobyer, skoleklasse eller privat eierskap og kan ikke vise hvordan de samme døgnene ville gått i hver opprinnelig utgave.
