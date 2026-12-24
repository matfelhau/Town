# Vinterfare i 0.10

Gjennomgang av b0b335d3 med Clang 20 på Windows. To avvik i konstruerte tilfeller. Ingen av dem ga feil i vareregnskapet.

## Brann dag to uten røykvarsel

En skadet lagring med brann fra dag 20 til 21 ble godtatt av `Bygd::Last`. Vanlig trekning gir bare én branndag på alle vanskelighetsgrader.

| Dag | Kjent ved SKJER | Mat før | Mat etter | Tap |
| --- | --- | ---: | ---: | ---: |
| 20 | Ja | 120 | 45 | 75 |
| 21 | Nei | 45 | 30 | 15 |

For å gjenskape, bruk `Start(40,30)` på Hard med bål på (20,15), Bo og Ada på (18,17) og (19,17), ingen vakter eller bud. Lag to lagre på 3 × 2 ruter. Gi det på (12,10) 100 kål og 40 ved, det på (12,14) 20 kål og 100 ved. Sett tikk til `(8*AARSDAGER-g.Vinterdager())*DOGN+vinterfare::ROYK-1`. Sett bare `g.farer.f[int(vinterfare::Slag::Brann)] = {20,21}`. Last resultatet av `g.Lagre()` i en ny bygd. For hver dag i tabellen, sett tikk til `(dag-1)*DOGN+vinterfare::SKJER-1` og kjør én `Tikk()`. Dette isolerer tapet fra vanlig forbruk.

`Les` i Vinterfare.cpp tillater et spenn på opptil to år for alle farer. `Naa` bruker hele intervallet, mens `Varsles` og `Kjent` bare dekker første branndag. Avvis brann med ulik start- og sluttdag ved lesing. Ta med en prøve som fremdeles godtar eldre lagringer med færre fareslag.

## Varsel om brann uten lager

Bruk samme start uten de to lagrene. Kall `vinterfare::Trekk(g.farer,g.Dag(),g.Vinterdager(),int(g.vanskelighet),2)` og kjør én tikk. Trekkverdien 2 gir røykvarsel på dag 20 med null lagre. I kontrollen med alle tre farene under kom også melding om at brannen i lageret var slukket, uten tap. `Faretikk` sender varselet ut fra dato alene. Sjekk at et lager finnes både ved varsel og ved brann. Hvor ofte en bygd mangler lager så sent, er ikke målt.

## Rotter, storm og brann samtidig

Sett rotter til dag 20–22, storm til 20–21 og brann til 20. Kjør røykvarselet og lagre én tikk før SKJER. Lagringene var bytevis like både rett etter lasting og etter neste tikk i begge bygder.

Rottene tok 72 kål. Etterpå hadde første lager 40 kål og 40 ved, andre 8 kål og 100 ved. Brannen rammet dermed det andre lageret og tok 6 kål og 75 ved. Av 120 kål og 140 ved var 42 og 65 igjen. `brukt` økte med 78 og 75. Begge beholdningene stemte med `laget - brukt`.

`Tester/vinterfare_test.cpp` ga 1 145 455 kontroller uten feil på 29,19 sekunder. Av 75 vintre hadde 37 rotter, 31 storm, 32 brann og 20 ingen fare. Flere farer kan falle samme vinter. Hele bygg.sh og Unreal ble ikke kjørt.
