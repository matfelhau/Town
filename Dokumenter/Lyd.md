# Lyd og musikk

All lyd regnes ut av spillet selv og er laget for dette spillet. Det finnes ingen lydfiler og ingen lisenser å holde styr på.

| Hva | Hvor |
| --- | --- |
| De 38 lydene, og det som lytter til bygda og til et angrep | `Source/Gardsspill/Kjerne/Klang.*` |
| Naturen og melodiene | `Source/Gardsspill/Kjerne/Lydbilde.cpp` |
| Stemmene til folk | `Source/Gardsspill/Kjerne/Stemme.*` |
| Avspillingen i Unreal | `Source/Gardsspill/Lyd.*` |
| Prøven, som også skriver lydene som WAV | `Tester\lyd.bat Saved\Lyd` |

- **Natur:** følger kameraet, og hvert biom har sin egen stemning: måker og bølger ved kysten, frosker i myra, bier i blomsterlunden, ulende vind på tundraen, i fjellet og i kløften, og tung rumling i askelandet. Om vinteren er det nesten bare vind igjen.
- **Musikk:** dag, natt, forside, sorg og fare. Bare forsiden og fare spilles uten lang pause. I rask fart går dagens melodi videre om natten, for natten er så kort.
- **Av seg selv:** `Lytter` leser bygda og melder fra om fottrinn, spising, trær som begynner å falle, kvelden, nye innbyggere og arbeidet i sankerhytta og skogvokterhytta.
- **Stemmer:** når folk prater, bytter de på å si korte lyder uten ord. Tone, klang, tempo og svingninger regnes ut fra id, kjønn og alder, så de lagres ikke. Sultne snakker mørkere, saktere og svakere. Høyst to stemmer høres om gangen, og bare nær kameraet.

## Kobling i Spill.cpp

`Lyd->Folg(...)` nederst i `Oppdater` styrer natur, døgn, musikk og det `Lytter` hører. Slagene i arbeidet spilles sammen med flisene og sprutet, med `Lyd->Spill(...)`.

Den siste verdien i `Folg` er `Tid`. Den styrer også munnen og boblen i `TegnFolk`, der hver får snakke i 2,4 sekunder. Endres det tallet, må `Lytter::TUR` i `Klang.h` endres likt.

## Klart til bruk

Dette er laget og prøvd, men ingen kaller det ennå. Den som bygger oppgaven, legger inn kallet.

| Oppgave | Kall |
| --- | --- |
| S4, forsiden | `Lyd->Forside()` hvert bilde mens forsiden vises, i stedet for `Lyd->Folg(...)` |
| N5, angrep | `Lyd->Angrep(Slaget, Hjorne, Kamera / R, Dt)` hvert bilde slaget varer, rett før `Lyd->Folg(...)`. Alarm, slag, port, brann og musikk kommer av seg selv. `herjing::Slag::hendelser` trengs ikke |
| F2, død | `Lyd->Spill(ELyd::Farvel)` når beskjeden vises, og `Lyd->Sorg()` én gang når noen begraves |
| W4, gruve og smie | `ELyd::Gruvehakke`, `Ambolt` og `Blasebelg` på hvert slag, ganget med `Naer` som de andre jobbene |
| W5, ulver | `ELyd::Ulvehyl`, gjerne litt før de kommer. `Klinge`, `Stoet` og `Falt` passer også der |
| V1, brann | `ELyd::Tent`, `Boette` og `Raser`. Skal ilden høres hele tiden uten et angrep, må `Omgivelser::brann` fylles i `Lytter::Se` |

Kommer det et nytt biom, stopper byggingen til det har fått en kolonne i tabellen i `Lydbilde::Sett`.
