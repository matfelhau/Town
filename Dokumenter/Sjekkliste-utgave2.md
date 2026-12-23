# Sjekkliste for utgave 2

Forsidemeny, statistikk, mat og ved, og lyd. Ingenting legges i Ferdig før alle punktene er krysset av, eller avviket er meldt.

## Før bygget

- [ ] Alle grenene som skal med, er inne i samlegrenen, også `test-dobbel-forester`.
- [ ] `whatsnew.txt` har en ny utgave øverst (utkast nederst her). Den må også ta med det som kom i utgave 1, for den står ikke der. Ta bort linjer om det som ikke ble med.
- [ ] Hver jobb og hver bygning står én gang i `Tegnehjelp.h`.
- [ ] «Follow» og statistikknappen i jobbpanelet ligger ikke oppå hverandre.

## Bygg og selvtester, i Unreal og i pakken

- [ ] Vanlig, `-Ekstra`, `-Vinter`, `-Familie`, `-Utvikler`, `-Hytter` og `-Forside`: 0 feil.
- [ ] `-Ytelse` to ganger på 81 felt med alle tre plassene, uten bygg i gang.
- [ ] Oppstartstiden med de nye lydene, mot utgave 1.

## Gamle bygder i menyen, i pakken og med kopier

- [ ] `skogen.txt` fra dag 5 dukker opp som «My town», med riktig dag og antall folk.
- [ ] `skogen.txt` fra dag 25 og `skogen_forrige.txt` fra dag 5 dukker opp hver for seg, som «My town» og «Older town».
- [ ] Begge kan åpnes fra «Load game», og «Continue» åpner den nyeste.
- [ ] Det samme når filene er skrevet av utgave 1 (GARD9), og ikke bare i det gamle formatet.
- [ ] Originalene har samme sha256 etterpå. En ny start gir ikke doble rader.
- [ ] Bygda fra dag 25 beholder folk, hus, jorder og varer, og kan lagres, lukkes og åpnes igjen.
- [ ] En ødelagt fil gir en melding, og de andre bygdene kan fortsatt åpnes.
- [ ] Brå stopp under spill: «Continue» åpner den siste automatiske lagringen.
- [ ] Testbygda i testpanelet rører ikke lagringene, og kommer ikke i listen.

## Skjermen, sett på bilder

- [ ] Forsiden, «Load game» med null, én og mange bygder, «What's new» øverst og rullet ned.
- [ ] Mat og ved: tallet på dager stemmer med reglene om sommeren og om vinteren.
- [ ] Alle fanene i statistikken med 5 og med 100 folk, og på en bygd som nettopp er hentet inn og ikke har noen historie.
- [ ] Jobbpanelet for én, for flere valgte og for et barn.
- [ ] Panelene i små vinduer og med lange navn: ingen tekst utenfor eller oppå noe.

## Folkene

- [ ] Folkene i en gammel bygd kan kjennes igjen når de tegnes på den nye måten. Sammenlign bilder fra utgave 1 og 2.
- [ ] Det første bildet når en bygd med 100 folk åpnes, tar ikke merkbart lang tid.
- [ ] Med flere valgte: ansikt, faner og ordrer på personkortet gjelder dem man tror.

## Lyd

- [ ] Spillet kaller de nye lydene (`Dyr`, `Vaer`, `Hverdag`, `Svar`, `Fest`, `Sorg`, `Forside`, `Angrep`). Først da kan «What's new» nevne dem.
- [ ] Fest, sorg, vær og folkeliv nullstilles når en annen bygd åpnes.
- [ ] Antall samtidige lyder og bildetiden med 100 folk.
- [ ] Hver lyd stopper når spillet pauses, når man går til forsiden og når man åpner en annen bygd.
- [ ] Hvordan det høres ut, må et menneske høre på.

## Utkast til «What's new»

Ta bare med det som er i pakken.

```
0.4 2026-12-24
new: A front page where you can continue, start a new game or load any of your towns.
new: Save as many towns as you like. Your old towns are in the list.
new: Statistics with graphs, and a page for every person.
new: See how many days your food and firewood will last.
new: A much bigger map with new lands to explore.
new: Huts for gatherers and foresters.
new: Longer days, and a new job panel and build menu.
fix: Trees no longer stand on top of rocks.
```
