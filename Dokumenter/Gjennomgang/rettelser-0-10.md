# C231 – Fem funn fra første bolk av 0.10

**Alle fem feilene kunne gjenskapes på `c1202333`.** Jeg fant ingen rettelse av disse fem i samlegrenen. Dermed kan jeg heller ikke fastslå om selve rettelsene påvirker noe annet. Kontrollene med lagring, dødsfall og flytting nedenfor gjelder koden som lå der.

| Opprinnelig gjennomgang | Målt igjen på samlegrenen |
|---|---|
| [C187, #329](https://github.com/matfelhau/Town/pull/329#issuecomment-8039244073) | Alle tre skolefeilene står igjen. `Skole.cpp` og `Skoledag.cpp` er identiske med `e291d4e9`. |
| [C188, #330](https://github.com/matfelhau/Town/pull/330#issuecomment-8039294718) | Feilen i steinbehov står igjen. Den eneste forskjellen i `Paafunn.cpp` fra `e112b2cc` er en sperre ved storm. |
| [C190, #302](https://github.com/matfelhau/Town/pull/302#issuecomment-8039526659) | Samme falske sandstormvarsel. `Villmarken.cpp` er identisk med `e6b623b0`. |

## 1. Hogst gir øvelse i gruvedrift

Bruk hjelperne i [skoledag_test.cpp](../../Tester/skoledag_test.cpp). Kjør `NyVerden(14)`, `Mett(g)` og `b = Barn(g,17)`. Sett barnets `skolegang.prover = person::Fag::Hogg`. Kjør `Juks::Ta(g,VED,100)`, `Morgen(g)`, `Mett(g)`, ta 100 ved igjen og gå til `Fram(g,DOGN-1)`.

Etter 2 333 tikk hogst ga `GiJobb(b,Jobb::Gruve)` og ett tikk **160 poeng i gruve**, fra 0. Uten byttet forble ferdigheten 0. Lagring etter jobbvalget og lasting før siste tikk ga identisk fortsettelse i begge tilfeller. [Skoledag.cpp, linje 162](../../Source/Gardsspill/Kjerne/Skoledag.cpp#L162) sammenligner aktivitet, og begge fagene er `Prover`.

## 2. En elev fra 0.9 mister skoleavslutningen

Jeg brukte samme SKOLE 1-lagring som i C187. Lag den på 0.9 med `NyVerden(14)`, `Mett`, `Skolen` og `Barn(g,17)`. Velg andre innbygger som lærer og skole for barnet med `VelgDag`. Kjør `Morgen`, `Mett`, `Fram(g,1200)` og lagre.

På samlegrenen var elev 3294 allerede 18 døgn ved lasting, med én skoledag. Etter seks runder med `Mett` og `Morgen` var personen 24 døgn, voksen og registrert med to skoledager. Ingen avslutning kom. Referansen fra C187 på 0.9 var sju skoledager med avslutning. [Bygd.cpp, linje 925](../../Source/Gardsspill/Kjerne/Bygd.cpp#L925) kaller avslutningen bare ved overgangen til 18 døgn. En elev som har fylt 18 før lasting passerer aldri grensen igjen.

## 3. En innlært favoritt velges igjen uten arbeid

På `NyVerden(14)` etter `Mett` og `Barn(g,17)`, nullstill `person.misliker` og `person.talent`. Sett `skolegang.prover = person::Fag::Baer`. I forsøksgrenen settes også `passer = prover`, `provd = 1 << int(Jobb::Baer)` og `provdager = 2`. Kjør `Morgen`, deretter tre ganger `Mett`, `Fram(g,DOGN-1)` og ett tikk.

Med favoritten valgte ungdommen bæring etter alle tre døgn, selv med 0 tikk arbeid hver dag. Kontrollpersonen byttet til fiske, hogst og gruve. [Skole.cpp, linje 72](../../Source/Gardsspill/Kjerne/Skole.cpp#L72) prioriterer favoritten før vurderingen av hvilke fag som alt er prøvd.

## 4. Steinbehovet er omvendt ved utbygging av lager

Fast kart, standardfrø 1. Bruk `Start(40,24)`, bål på (18,14), lager 3 × 2 på (20,9), 20 ved, 140 kål og stein som angitt. Ida bygger fra (17,12), Bo er ledig på (17,13). Kall `Oppgrader(lager)` og mål `Savnes(Jobb::Gruve, Bo)`. Prisen er seks stein. Leser den private funksjonen med Clangs `-fno-access-control` i den midlertidige prøven.

| Stein ved start | Behov før levering | Levert | Tikk | Behov etter levering |
|---:|---:|---:|---:|---:|
| 0 | 100 % | 0 | 3 000 | 100 % |
| 2 | 50 % | 2 | 3 000 | 100 % |
| 3 | 0 % | 3 | 3 000 | 100 % |
| 4 | 0 % | 4 | 3 000 | 100 % |
| 6 | 0 % | 6 | 20 | 100 % |

Tre stein dekker bare halvparten. Ved seks leverte er ingenting igjen å hente. [Paafunn.cpp, linje 37](../../Source/Gardsspill/Kjerne/Paafunn.cpp#L37) trekker lagerbeholdningen fra prisen selv om den allerede er med i `Antall`. Bruk `Kommet(q, STEIN)` for det som faktisk er levert.

## 5. Én sandstormmelding uten kjent ørken

`NyVerden(1, Bygd::STOR)`. Finn regnskogen ved (−99,388) med `FinnBiom` som i [villmark_test.cpp](../../Tester/villmark_test.cpp). Kjør `Juks::Avdekk(g,8013,8514,80)`. Flytt andre innbyggers posisjon og mål dit, sett steg til null og tøm banen. Sett `tikk = 31` og kjør ett tikk. Eneste registrerte felt er (−4,10).

Sett `tikk = 394199`, tøm hendelsene og kjør ett tikk. På dag 74 kom én `villfare::Stormvarsel()`. Gjennomgang av kartet ga null kjente ørkenruter og null kjente ruter med `Stormer(x,y,75)`. [Villmarken.cpp, linje 133](../../Source/Gardsspill/Kjerne/Villmarken.cpp#L133) sjekker alle registrerte felt, mens selve stormen krever ørken på linje 25.

## Kontroller

Tre avgrensede prøver i midlertidige filer, Clang 20 C++20 -O2 med 130 felles objekter. Ingen endringer i kjernen. Unreal og full prøveserie er ikke kjørt.

- Skole, 0,92 s. Tom klasse gikk fint. En forelder døde like før barnet ble 18 døgn. Lagring ved døgnskiftet og 700 tikk videre ga identiske bygder.
- Utbygging, 0,62 s. Lasting etter målingen ga lik fortsettelse i 100 tikk for alle fem steinmengder. Lagring etter at byggeren dro lot seg lese. GARD2–16 ga også lik fortsettelse i 100 tikk.
- Villmark, 1,83 s. GARD12-tomt og GARD15 kunne lastes og lagres igjen. På frø 3 døde en slangebitt bærer og en annen dro i samme tikk. De hadde tre dadler hver. Seks ble ført som råtnet, ingen ble igjen og fortsettelsen var identisk etter mellomlasting.
