# Utviklerverktøyet (T2)

Trykk **F1** i spillet. Panelet har tretten faner: People, Needs, Mind, Life, Goods, Time, Build, World, Town, Test, Events, Story og Saved. Knappen for feilrapport står øverst i alle.

- **Den vanlige bygda er trygg.** Første endring lagrer bygda, leser filen tilbake og går over i en prøvebygd. Et lilla merke øverst viser det. Prøvebygda bruker `test_skogen.txt` og `test_skogen_forrige.txt`. «Back to my town» åpner den vanlige bygda slik den var. Starter man spillet på nytt, kommer man også dit.
- **Hvem det gjelder:** er en person valgt, gjelder People, Needs, Mind og Life bare den. Ellers gjelder de alle.
- **Ready-made** og **New forest** lager samme slags store, ukjente verden som et nytt spill. Landet rundt en ferdig bygd er avdekket. «Unknown land» under World avdekker mer rundt midten av skjermen.
- **Make it happen** under Test starter ting som ellers skjer av seg selv, med samme beskjed som i spillet: fødsel, innflytter og noen som reiser.
- **Let the computer play** lar en tenkt spiller styre bygda med de samme grepene som en vanlig spiller, uten gratis varer. Den ser til bygda hvert 10. sekund, hvert minutt eller en gang i døgnet, og virker også sammen med Play fast. Den bruker reglene i `Kjerne/Provespiller.h`, som er de samme som i `Tester/spiller_test.cpp`.
- **Show on the map** farger rutene folk kan gå til blått og dem som er stengt av rødt, regnet fra den valgte personen eller bålet. «What people do» viser hva alle gjør og hvorfor.
- **Needs** setter søvn, toalett, vask, prat og moro til et tall: velg behovet under «Other needs», og så «Set it to». Her er også helse, og «Nearly next age», som setter alderen til dagen før personen blir voksen, gammel eller skrøpelig.
- **Mind** viser humøret og grunnene til det. «Mood» fjerner det som plager personen selv, og legger på et savn til humøret er så lavt som bestilt. Høyere enn det livet ellers tilsier, blir det ikke. «Feelings» gjelder begge veier, mot alle, eller mot én: velg den ene, trykk «Pick the other person», og klikk så på den andre. «Dangerous hatred» er hatet som må til før noen kan drepe.
- **In storage, exactly** under Goods legger nøyaktig så mye mat eller ved på lager som bygda bruker på så mange dager eller vinternetter.
- **Life** er for liv og død. «Dies now» gir et dødsfall med grav, beskjed og sorg som ellers. «First warning» og «Last day» setter hvor nær noen er å sulte eller fryse i hjel. På siste dag dør den neste morgen hvis døgnet ikke blir bedre. «Meals for everyone» bytter matrasjon uten å vente til dagen etter.
- **Graves** under Life legger til graver uten at noen i bygda dør: folk kommer til og dør med en gang, like mange av hver årsak.
- **Events** starter det som ellers tar mange dager. Folk kommer fra den nærmeste byen som har nok.
  - «Attack on the town» setter i gang et angrep nå eller neste morgen. «Play it to the end» spiller slaget ferdig. Et slag spilles også ferdig av seg selv før noen dør, drar eller tiden hoppes fram.
  - «Visitors» er handelsfolk med et tilbud, eller hjelp med mat. «Traders on their way» sender handelsfolk hjemmefra, så de går hele veien, og «Find the travellers» flytter kameraet dit de er nå. De tegnes da hele veien, også der ingen i bygda ser dem. «The nearest town» flytter kameraet dit og setter hva byen synes om bygda.
  - Husknappene gjelder huset nærmest midten av skjermen. «Set on fire» virker bare under et angrep, for ellers finnes det ikke brann i reglene. Et hus som blir reparert, kan ikke settes mer eller mindre slitt.
- **Story** er for det som kom i 0.9. Er ingen by nær nok, sier panelet fra.
  - «Fever» setter hvor syk den valgte er, eller alle. «Immune» er frisk med vern mot ny smitte. «The sick rest» og «The sick work» er spillerens valg for de syke.
  - «Murder»: den valgte er den skyldige, og offeret er den som er plukket ut, eller nærmeste voksne som ikke er familie. Reglene i `Feide` prøves til natten går slik knappen sier, så mistanke, vitner og oppgjør blir ekte. Bare én sak om gangen. Panelet viser hvem som gjorde det.
  - «Alliance with the nearest town» gjør oss allierte, lar dem spørre, eller avslutter alliansen. «New prisoner» gir en fange derfra.
  - «Signs from the spirit» fyller innflytelsen og sender tegnene. «Next topic» bytter hva de handler om.
- **World** er for den store verdenen. «Go to the nearest» finner det nærmeste området med et biom, også de sjeldne langt ute, gjør landet der kjent og flytter kameraet dit. Trykk igjen for det neste. «Bring to the middle of the screen» setter den valgte personen der. Andre byer får en knapp når de er koblet inn i bygda. «Find the nearest rare place» gjør det samme for de sjeldne stedene, som skuten i isen og de varme kildene, og viser dem på kartet med beskjeden utforskerne ellers får.
- **Skip** hopper i tid uten å spille dagene imellom. **Play fast** spiller dem med alle reglene.
- **Skip years** hopper til samme dag i et senere år. Folk blir ikke eldre av å hoppe.
- **F3** viser bildetid, hvor tiden går, minne, folk og kartstørrelse. Tallene er fra de siste 600 bildene, og streken i søylene er 60 bilder i sekundet.
- **F2** lager en feilrapport i `BugReports` ved siden av lagringene: bygda, skjermbilde, utgave, hva alle gjør, og testdataene. Den kan åpnes rett i spillet, se under.
- **Check this town** sjekker at varene går opp og at bygda er lik etter lagring og lasting. Varene sjekkes også av seg selv når et døgn er over, og en feil vises i panelet.
- Spillet skriver tall om hver økt, se [Testdata.md](Testdata.md).

## Gjenskape en feil

1. Trykk F2 når feilen skjer. Åpne så rapporten under Saved, «Bug reports». Spillet står på pause der feilen var, med samme person valgt og kameraet på samme sted.
2. Eller lag situasjonen med knappene, og lagre den med navn under Saved. Den ligger i `Saved/Moments` som en vanlig tekstfil, og kan legges ved en feil eller åpnes på en annen maskin. Et navn som er brukt, får et tall bak, så ingenting skrives over.
3. Samme øyeblikk går likt hver gang, for tilfeldighetene lagres med bygda. Spill fram, rett feilen, åpne på nytt og se.
4. Gjelder feilen selve landet, holder det med kartet. «Map seed» under Town viser frøet til kartet. **F4** kopierer én linje med frøet, ruten musa peker på, dagen og utgaven, mens panelet er åpent. «Copy map line» gjør det samme for ruten som sist ble klikket på. «Open copied line» lager samme kart i en prøvebygd og går til stedet. Et frø alene virker også. Linjen husker bare landet, og bare den samme utgaven gir helt likt land. Har det skjedd mye i bygda, er en feilrapport bedre. Den har også linjen, i `info.txt`.
5. «Undo last change» går tilbake til før siste knapp eller penselstrøk, også til før «Play fast».

Fra kommandolinjen: `-DevRun="Open: navnet;Play fast: 1 day"`, eller `-DevRun="Map: seed 1234 map 341 tile 8190,8203"`. «Open» leter først blant øyeblikkene og så blant feilrapportene, og «Save: navnet» lagrer.

## Fra kommandolinjen

Spillet starter på forsiden. `-Play` går rett inn i den siste bygda, og det gjør `-Dev` og `-DevRun` også. `-Dev` åpner panelet ved start, og `-Perf` viser ytelsen. `-DevRun` trykker på knappene i tur og orden, skrevet som `gruppe: knapp`, og `@Navn` velger en person. Hvert trykk gir `DEVRUN OK` eller `DEVRUN FEIL` i loggen. Bruk `-saveddirsuffix=navn` ved siden av, så brukes ikke de vanlige lagringene.

`-DevRun="Ready-made: Big town;Skip to season: Winter;@Bo;Food: Hungry;Play fast: 1 day"`

## Ny knapp

1. Trengs det en ny endring i reglene, legg en funksjon i `Kjerne/Juks.*` og prøv den i `Tester/juks_test.cpp`. Varer skal føres i `laget` og `brukt`.
2. Legg til én linje i `LagValg()` i `Utvikler.cpp`. Selvtesten trykker på alle knappene av seg selv.

Nye varer og jobber kommer med uten endringer. Gi nye varer navn i `Varenavn`.

## Prøver

`Tester/juks.sh` prøver endringene i reglene. `Verktoy/prov.sh` kjører selvtesten `-Selvtest -Utvikler` sammen med de andre.
