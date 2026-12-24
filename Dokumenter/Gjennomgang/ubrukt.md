# Navn i Kjerne uten brukere

Sjekket på `27877f9`. Ti navn mangler bruk utenfor sin egen erklæring eller definisjon. Ingen spillfiler er endret.

## Rester fra tidligere regler

- `Husbygg.h:16` har `ARBEID_HUS_07` fra det gamle prisnivået. De to nabotallene for rom og etasje brukes fortsatt i `Tester/husbygg_test.cpp:104`. Grunnprisen brukes ikke der.
- `Villfare.h:23` har `GEYSIR_VIDDE` for trygg avstand. `Villfare.cpp:27–29` regner tidspunkt for utbrudd. Jeg finner ingen avstandssjekk som leser dette tallet. Endrer man verdien alene, flytter det ingen grense.

## Funksjoner og navn som kan trenges ved innkobling

| Fil under Source/Gardsspill/Kjerne | Navn uten kall eller oppslag | Hva som mangler |
|---|---|---|
| Avling.h:9 | SOMMER, HOST | To årstidsnavn i en tabell med fire. De gir mening som del av hele rekken selv om ingen slår dem opp ved navn. |
| Smie.h:56,132 og Smie.cpp:51,283 | Fakler, Stoffnavn | Antall fakler til skjermen og engelske navn på funn. |
| Feide.h:108 og Feide.cpp:315 | Domnavn | Engelsk tekst til tre utfall. |
| Minner.h:59 og Minner.cpp:120 | Naerhet | Oversetter slektskap og vennskap til hvor nær en person sto offeret. |
| Utseende.h:66–67 og Utseende.cpp:32–33 | Haarnavn, Oyenavn | Engelske beskrivelser. Selve fargene brukes. |

At et navn mangler kall, sier ikke at hele modulen er ubrukt. Jeg fant ingen sikkert ubrukte datafelt. For eksempel settes `Hjemkomst::skadd` i Seilas.cpp selv om jeg ikke fant en leser. Felter kan dessuten fylles etter plass i en struktur og inngå i lagring uten at navnet nevnes.

## Kontroll

Søk fra rota med `git grep -nwE 'ARBEID_HUS_07|GEYSIR_VIDDE|SOMMER|HOST|Fakler|Stoffnavn|Domnavn|Naerhet|Haarnavn|Oyenavn' -- Source Tester Verktoy`.

Jeg fjernet de fire konstantene og begge sidene av de seks funksjonene i en separat kopi. Clang 20 med C++20 bygget de sju berørte cpp-filene én om gangen. Jeg koblet dem sammen med de 89 øvrige objektfilene og et tomt hovedprogram. Alle 96 ble lenket uten manglende symboler. De gjenbrukte objektene kom fra `5d54eec`, med samme Kjerne. Navnesøket dekker også skjerm og prøver. De ble ikke bygget med endringene. Dette er en kontroll av konkrete navn, ikke av alle mulige kall gjennom makroer eller stillingsbasert initialisering.
