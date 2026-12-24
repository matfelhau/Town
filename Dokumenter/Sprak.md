# Språket i spillet

All tekst spilleren ser, er på engelsk. Denne lista gjør at det høres ut som ett spill, uansett hvem som skrev teksten. Regler for selve skjermen står i [Stilguide.md](Stilguide.md).

## Tone

- Enkle ord og korte setninger. Britisk skrivemåte: autumn, travellers, neighbour.
- Stor bokstav bare først, og i navn: «Build a house», ikke «Build a House».
- Hjelp og mål snakker til spilleren med det hen kan gjøre: «Click someone, then a tree».
- Det som skjer i bygda, fortelles med navn: «Ida moved in». Når det gjelder hele byen utad, sier teksten «we»: «We drove off the attack». Aldri «you» om noe folkene gjorde.
- Det folkene sier selv, kan være muntlig og morsomt. Det gjelder ikke meldinger. Det skal være sant når det sies, og høyst 22 tegn, se `Kjerne/Replikk.cpp`.
- «Can't» og «don't» er greit. Skriv aldri «can not».
- Ingen punktum etter én setning alene. Er det to eller flere, skilles de med punktum, og den siste står uten.
- Bruk «they» om en person når kjønnet ikke betyr noe.

### Mørke hendelser

- Si hva som skjedde, og stopp der: «Bo was killed by wolves». Ingen utropstegn, ingen vitser, ingen detaljer om skader.
- Er det noe spilleren kan gjøre, skal det stå til slutt: «Ida is dying of hunger. Get food to the storage today».
- Blir et barn eller en gammel rammet, sies det rolig og uten navn på det som ble gjort.
- Utropstegn er for glade ting, som våren og en fødsel.

## Ordliste

| Norsk | Bruk | Ikke |
| --- | --- | --- |
| Bygda, og andre byer | town | village, settlement |
| Der noen kom fra før de flyttet inn (`folk.txt`) | village er greit | |
| Voksne, barn, gamle | adults, children, elders | grown-ups, kids, old people |
| Ingen | no one | nobody |
| Uten jobb | Free | idle, unemployed |
| Bær varer | carry, og jobben er Courier | haul, hauler |
| Tømmerhogger | Woodcutter, og arbeidet er chop | lumberjack, logger |
| Sanker, skogvokter | Gatherer, Forester | forager |
| Bonde, fisker, gruvearbeider | Farmer, Fisher, Miner | fisherman |
| Byggmester, utforsker | Builder, Explorer | scout, bortsett fra i krig |
| Ved og tømmer | wood. Det som brennes, er firewood | lumber, logs |
| Kål | cabbage | vegetables |
| Mat | food | meals, bortsett fra når noen spiser |
| Varer | goods | items, resources, wares |
| Lager | storage. Flere: storage buildings | storages, warehouse |
| Hytter i skogen | Gatherer's hut, Forester's hut | cabin, lodge |
| Et hus noen bor i | house. «Homes» er fanen | cottage |
| Tomt | building site, eller site | construction |
| Jorde, rute i jordet | field, plot | farm |
| Rute på kartet | tile | square, cell |
| Sulten, sulter | hungry, starving | famished |
| Kald | cold. «Freezing» når det er farlig | |
| Syk | sick, sickness | ill, illness, disease |
| Død | died of, was killed by, was murdered by | passed away, perished |
| Sørger | mourns | grieves |
| Noen angriper byen for å ta varer | raid, raiders | |
| Slag og andre angrep | attack | |
| Folk som ikke liker hverandre | rival. Verre: enemy | foe |
| Lagret spill | saved game, save | file, slot |
| Klikk med høyre knapp | right-click | right click |

Mangler et ord, legg det til her i samme pull request som teksten.

## Lagrede navn

Teksten kan endres fritt, men ikke det som lagres: første felt i `Statistikk.cpp` (`"felt"`, `"kjopt0"`), navnene foran `:` i `folk.txt`, merkene i `Lagre()` og kolonnene i `Testdata.cpp`.

## Gjenstår på skjermen

Disse filene har åpne grener, så planteamet tar rettingene når det passer.

| Fil | Nå | Bør være | Hvorfor |
| --- | --- | --- | --- |
| Flate.cpp | %s froze last night | %s was cold last night | «Froze» leses som at noen døde |
| Flate.cpp | Build a Field on open ground | Build a field on open ground | Stor bokstav |
| Flate.cpp | Place a House, then click %s and the site | Build a house, then click %s and the site | Stor bokstav, og «build» som ellers |
| Flate.cpp | Click Bo / Click Ned / let Ada | Navnet på en som bor der | Faste navn. Tas i PR 92 |
| Flate.cpp | Grow into a town | Grow to 12 people | Stedet heter «town» fra første dag, og tallet sier hva som skal til |
| Flate.cpp | under 1 day | less than 1 day | Samme som i panelet |
| Folkeflate.cpp | Click a face to change the job | Click a face to change their job | |
| Byggflate.cpp | right click to cancel | right-click to cancel | |
| Tegnehjelp.h | Room for 150 more of every good | Room for 150 more of each kind of goods | «Every good» er feil engelsk |
| Utvikler.cpp | Vegetables, Old person, squares | Cabbage, Elder, tiles | Ordlista. Bare i testpanelet |

Jobbnavnene i `Bygd::Tekst(Jobb)` (Haul, Forest) vises bare i testpanelet, og de er også kolonnenavn i testdataene. La dem stå.
