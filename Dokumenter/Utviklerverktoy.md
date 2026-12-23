# Utviklerverktøyet (T2)

Trykk **F1** i spillet. Panelet har seks faner: People, Needs, Goods, Time, Build og Town.

- **Den vanlige bygda er trygg.** Første endring lagrer bygda, leser filen tilbake og går over i en prøvebygd. Et lilla merke øverst viser det. Prøvebygda bruker `test_skogen.txt` og `test_skogen_forrige.txt`, og kopiene heter `test_slot_1.txt` til `3`. «Back to my town» åpner den vanlige bygda slik den var. Starter man spillet på nytt, kommer man også dit.
- **Hvem det gjelder:** er en person valgt, gjelder People og Needs bare den. Ellers gjelder de alle.
- **Skip** hopper i tid uten å spille dagene imellom. **Play fast** spiller dem med alle reglene.

## Fra kommandolinjen

Spillet starter på forsiden. `-Play` går rett inn i den siste bygda, og det gjør `-Dev` og `-DevRun` også. `-Dev` åpner panelet ved start. `-DevRun` trykker på knappene i tur og orden, skrevet som `gruppe: knapp`, og `@Navn` velger en person. Hvert trykk gir `DEVRUN OK` eller `DEVRUN FEIL` i loggen. Bruk `-saveddirsuffix=navn` ved siden av, så brukes ikke de vanlige lagringene.

`-DevRun="Ready-made: Big town;Skip to season: Winter;@Bo;Food: Hungry;Play fast: 1 day"`

## Ny knapp

1. Trengs det en ny endring i reglene, legg en funksjon i `Kjerne/Juks.*` og prøv den i `Tester/juks_test.cpp`. Varer skal føres i `laget` og `brukt`.
2. Legg til én linje i `LagValg()` i `Utvikler.cpp`. Selvtesten trykker på alle knappene av seg selv.

Nye varer og jobber kommer med uten endringer. Gi nye varer navn i `Varenavn`.

## Prøver

`Tester/juks.sh` prøver endringene i reglene. `Verktoy/prov.sh` kjører selvtesten `-Selvtest -Utvikler` sammen med de andre.
