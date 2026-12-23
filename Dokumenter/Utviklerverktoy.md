# Utviklerverktøyet (T2)

Trykk **F1** i spillet. Panelet har sju faner: People, Needs, Goods, Time, Build, Town og Test.

- **Den vanlige bygda er trygg.** Første endring lagrer bygda, leser filen tilbake og går over i en prøvebygd. Et lilla merke øverst viser det. Prøvebygda bruker `test_skogen.txt` og `test_skogen_forrige.txt`, og kopiene heter `test_slot_1.txt` til `3`. «Back to my town» åpner den vanlige bygda slik den var. Starter man spillet på nytt, kommer man også dit.
- **Hvem det gjelder:** er en person valgt, gjelder People og Needs bare den. Ellers gjelder de alle.
- **Ready-made** og **New forest** lager samme slags store, ukjente verden som et nytt spill. Landet rundt en ferdig bygd er avdekket. «Unknown land» under Build avdekker mer rundt midten av skjermen.
- **Make it happen** under Test starter ting som ellers skjer av seg selv, med samme beskjed som i spillet: fødsel, innflytter og noen som reiser. Mord, brann og angrep får knapper når reglene for dem er koblet inn i bygda.
- **Let the computer play** lar en tenkt spiller styre bygda med de samme grepene som en vanlig spiller, uten gratis varer. Den ser til bygda hvert 10. sekund, hvert minutt eller en gang i døgnet, og virker også sammen med Play fast. Den bruker reglene i `Kjerne/Provespiller.h`, som er de samme som i `Tester/spiller_test.cpp`.
- **Show on the map** farger rutene folk kan gå til blått og dem som er stengt av rødt, regnet fra den valgte personen eller bålet. «What people do» viser hva alle gjør og hvorfor.
- **Skip** hopper i tid uten å spille dagene imellom. **Play fast** spiller dem med alle reglene.
- **F3** viser bildetid, hvor tiden går, minne, folk og kartstørrelse. Tallene er fra de siste 600 bildene, og streken i søylene er 60 bilder i sekundet.
- **F2** lager en feilrapport i `BugReports` ved siden av lagringene: bygda, skjermbilde, utgave, hva alle gjør, og testdataene.
- **Check this town** sjekker at varene går opp og at bygda er lik etter lagring og lasting. Varene sjekkes også av seg selv når et døgn er over, og en feil vises i panelet.
- Spillet skriver tall om hver økt, se [Testdata.md](Testdata.md).

## Fra kommandolinjen

Spillet starter på forsiden. `-Play` går rett inn i den siste bygda, og det gjør `-Dev` og `-DevRun` også. `-Dev` åpner panelet ved start, og `-Perf` viser ytelsen. `-DevRun` trykker på knappene i tur og orden, skrevet som `gruppe: knapp`, og `@Navn` velger en person. Hvert trykk gir `DEVRUN OK` eller `DEVRUN FEIL` i loggen. Bruk `-saveddirsuffix=navn` ved siden av, så brukes ikke de vanlige lagringene.

`-DevRun="Ready-made: Big town;Skip to season: Winter;@Bo;Food: Hungry;Play fast: 1 day"`

## Ny knapp

1. Trengs det en ny endring i reglene, legg en funksjon i `Kjerne/Juks.*` og prøv den i `Tester/juks_test.cpp`. Varer skal føres i `laget` og `brukt`.
2. Legg til én linje i `LagValg()` i `Utvikler.cpp`. Selvtesten trykker på alle knappene av seg selv.

Nye varer og jobber kommer med uten endringer. Gi nye varer navn i `Varenavn`.

## Prøver

`Tester/juks.sh` prøver endringene i reglene. `Verktoy/prov.sh` kjører selvtesten `-Selvtest -Utvikler` sammen med de andre.
