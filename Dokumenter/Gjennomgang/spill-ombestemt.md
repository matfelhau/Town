# Tre år med ombestemmelser

På 6eeac9f8 stemte beholdningen av alle åtte varer på samtlige 108 morgener. Heller ikke villvarene hadde avvik. Det gjaldt også når byggerne allerede hadde levert materialer, eller en arbeider skiftet jobb på vei til tomta.

| Resultat etter 36 døgn | Frø 1 | Frø 2 | Frø 3 |
| --- | ---: | ---: | ---: |
| Jobbskifter | 216 | 216 | 216 |
| Husplaner fjernet av 36 bestilte | 35 | 36 | 36 |
| Herav med varer på stedet | 14 | 21 | 17 |
| Ferdige murbiter merket, angret og merket på nytt | 18 | 18 | 18 |
| Stansede lageroppgraderinger | 2 | 9 | 9 |
| Ved tilbakeført ved lagerstans | 20 | 30 | 53 |
| Stansede husutvidelser | 67 | 71 | 71 |
| Innbyggere hjemme ved slutt | 25 | 22 | 22 |
| Dødsfall | 0 | 0 | 0 |

## Funn

- **Retur av ved kan se ut som ny produksjon.** Ved 20 avbrudd sank `brukt[VED]` med totalt 103. `StansOpp` i Oppgradering.cpp trekker tilbake det som allerede er ført som brukt og legger varene på lager eller bakken. Det er riktig i beholdningen. En måling av forbruk må derfor tåle at telleren går ned.
- **Riveordrer og revne murer er ulike tall.** Hvert frø ga 36 godkjente riveordrer på 18 ferdige murbiter. Den første ordren på hver ble trukket tilbake. Tallene viser hva spilleren bestilte, ikke hvor mange murbiter byggerne rakk å rive.
- **Én av 108 husplaner lot seg ikke fjerne etter 600 tikk.** Det skjedde på frø 1. Prøven registrerte bare svaret fra `Fjern`. Den skiller ikke mellom en ferdig bygning og en tomt som allerede var borte. Ingen vareforskjell oppsto.

## Slik ble det prøvd

Bruk `NyVerden(frø,41)` på vanlig vanskelighet. Kjør `Provespiller::Tikk(g,100)` før hvert spilltikk. Den bestiller også utvidelser, så antall avbrudd kan overstige ett per døgn.

1. Fra tikk 0 og hver 900. tikk går du gjennom voksne i rekkefølge til et jobbskifte lykkes. Prøv bygg, fiske, hogst og gruve på omgang. Gå videre i listen av jobber også når den voksne allerede har jobben.
2. Hver morgen bestiller du et hus på første lovlige rute i firkantede ringer 3–18 rundt bålet. Gå fra lav til høy y, så x. På dag 1, 5, 9 og videre bestiller du også to murbiter på samme måte. Merk dem for riving to døgn senere og angre med en gang. Merk på nytt neste morgen.
3. Bestill én lageroppgradering og én etasje hvis mulig. Etter 600 tikk prøver du å fjerne dagens hustomt. Etter 2 400 tikk stanser du alle pågående lageroppgraderinger og husutvidelser.
4. Kontroller `Juks::Avvik` og `villmark.bod.Stemmer()` etter jobbskifter, byggeordrer, avbrudd og ved hvert døgnskifte. Kjør 36 døgn per frø. Ingen varer ble gitt med utviklerverktøyene.
