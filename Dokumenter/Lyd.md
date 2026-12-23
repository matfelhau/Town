# Lyd og musikk

All lyd regnes ut av spillet selv og er laget for dette spillet. Det finnes ingen lydfiler og ingen lisenser å holde styr på.

| Hva | Hvor |
| --- | --- |
| De 20 lydene, naturen, melodiene og det som lytter til bygda | `Source/Gardsspill/Kjerne/Klang.*` |
| Avspillingen i Unreal | `Source/Gardsspill/Lyd.*` |
| Prøven, som også skriver lydene som WAV | `Tester\lyd.bat Saved\Lyd` |

- **Natur:** vind i løvet, fugler om dagen, gresshopper og ugle om natten, bekk nær vann og knitring nær bål. Styrken følger kameraet.
- **Musikk:** en melodi for dagen og en for natten, begge i tretakt, med stille pauser mellom. I rask fart går dagens melodi videre, for natten er så kort.
- **Av seg selv:** `Lytter` leser bygda og melder fra om fottrinn, spising, trær som begynner å falle, kvelden og nye innbyggere.

## Kobling i Spill.cpp

`Lyd->Folg(...)` nederst i `Oppdater` styrer natur, døgn, musikk og det `Lytter` hører. Slagene i arbeidet spilles sammen med flisene og sprutet, med `Lyd->Spill(...)`.
