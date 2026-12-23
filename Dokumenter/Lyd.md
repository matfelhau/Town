# Lyd og musikk

All lyd regnes ut av spillet selv og er laget for dette spillet. Det finnes ingen lydfiler og ingen lisenser å holde styr på.

| Hva | Hvor |
| --- | --- |
| De 20 lydene, naturen, melodiene og det som lytter til bygda | `Source/Gardsspill/Kjerne/Klang.*` |
| Stemmene til folk | `Source/Gardsspill/Kjerne/Stemme.*` |
| Avspillingen i Unreal | `Source/Gardsspill/Lyd.*` |
| Prøven, som også skriver lydene som WAV | `Tester\lyd.bat Saved\Lyd` |

- **Natur:** vind i løvet, fugler om dagen, gresshopper og ugle om natten, bekk nær vann og knitring nær bål. Styrken følger kameraet.
- **Musikk:** en melodi for dagen og en for natten, begge i tretakt, med stille pauser mellom. I rask fart går dagens melodi videre, for natten er så kort.
- **Av seg selv:** `Lytter` leser bygda og melder fra om fottrinn, spising, trær som begynner å falle, kvelden og nye innbyggere.
- **Stemmer:** når folk prater, bytter de på å si korte lyder uten ord. Tone, klang, tempo og svingninger regnes ut fra id, kjønn og alder, så de lagres ikke. Sultne snakker mørkere, saktere og svakere. Høyst to stemmer høres om gangen, og bare nær kameraet.

## Kobling i Spill.cpp

`Lyd->Folg(...)` nederst i `Oppdater` styrer natur, døgn, musikk og det `Lytter` hører. Slagene i arbeidet spilles sammen med flisene og sprutet, med `Lyd->Spill(...)`.

Den siste verdien i `Folg` er `Tid`. Den styrer også munnen og boblen i `TegnFolk`, der hver får snakke i 2,4 sekunder. Endres det tallet, må `Lytter::TUR` i `Klang.h` endres likt.
