# Feiljakt i 0.9

Prøvd på `afc035df` med frø 1 og `Juks::Lag(g, Juks::Oppsett::Stor, 1, 41)`. Dette starter med NyVerden og setter opp en stor bygd uten lang ventetid. Prøven undersøker kombinasjoner av reglene som kom etter 0.8. Alle linjenumre nedenfor gjelder denne versjonen.

| Hendelse | Målt resultat |
|---|---|
| Kritisk feber og bud om allianse | Én sengeliggende reist, 22 friske voksne i arbeidsalder igjen |
| Drap på et halvsøsken med felles forelder i samme felt | Ett drapsminne og 22 i sorg |
| Samme familie med felles forelder i motsatt felt | 0 drapsminner og 0 i sorg |
| Savnet murer med feber og to ved, mur erstattet med port | Én grav etter fire morgener, ingen vareavvik |

## 1. Bygda sender en sengeliggende som bud

I `Bud()` gir vi en voksen en venn i by 0 med tillit 60. Vennen her i bygda får kritisk feber. `Sengeliggende` er sann. Med 20 poeng sender vi tegnet `IldTre` om allianse. 24 tolker tegnet, 19 stemmer ja og 5 nei. Vi klikker på knappen for å sende bud. Prøven velger ingen budbringer.

Bud 2922 reiser mens hen er sengeliggende, selv med 22 andre friske voksne i arbeidsalder. Spilleren får dermed sendt bort en person som ifølge reglene skal holde sengen. Budet er hjemme igjen etter to morgener. Ingen forsvant permanent.

`Naboskap.cpp` linje 229–230 foretrekker bekjentskapet. Linje 120–121 hopper bare over barn og gamle. Feber legger til 200, mens vennskap trekker fra 10 000 når den laveste summen vinner. `Legevakt.cpp` linje 14 har allerede en sjekk for hvem som må holde sengen.

Forslag til retting er å avgrense både tilgjengelig mannskap og valget i `SendUt` til dem som ikke er sengeliggende. Velg et friskt bud eller utsett reisen før en flokk opprettes hvis ingen kan dra.

## 2. Barnet får ikke vite at halvsøskenet ble drept

I `Familie()` får A og B et barn. Barnet vokser opp. A og B skiller lag og A får et nytt barn med C. Alle tre voksne er kvinner. I kontrollen oppgis A først for begge barn. I den andre prøven står C først for det yngste. `Familie.cpp` linje 118–120 lar rekkefølgen avgjøre hvem som føres som mor og far når foreldrene har samme kjønn. Begge prøvene bruker `Juks::NyttBarn`, med samme forelder 3011 felles.

Det eldste barnet får kritisk feber og bærer to ved når det blir drept foran vitner. Etter lagring og lasting regnes det yngste barnet som familie bare når 3011 står i samme felt hos begge. Med motsatte felt uteblir både drapsminnet og sorgen.

`Husker.cpp` linje 24 sammenligner bare mor med mor og far med far. På linje 51–52 får barn drapsminnet bare når de er familie. `Livsgang.cpp` linje 13 og 65 gjør samme sammenligning ved gravlegging. `Person.cpp` linje 370–371 gir familien 18 ganger 5 delt på 4, avrundet ned til 22. Uten det båndet og uten vennskap er tapet 0.

Forslag til retting er å bruke én felles sjekk for kjent forelder på tvers av begge felt, også ved gravlegging. To ukjente foreldre med id −1 skal aldri regnes som den samme.

## Kontroller uten funn

- Prøven lagret med budet på vei og fortsatte original og kopi. Lagringene var like etter hver morgen til budet kom tilbake.
- Ved begge kjente drap sank antallet i bygda med én. Grav og id stemte. De to vedkubbene ble værende i regnskapet.
- I `Mur()` la vi én ved i hver av to murtomter ved (975, 689). Offeret hadde feber, bar to ved mot den ene tomten og ble drept uten vitner. Mens personen var savnet, erstattet vi tomtene med en port, lagret, lastet og avbrøt porten. Begge tomtenes ved fulgte med til porten. Offeret ble funnet etter fire morgener og fikk nøyaktig én grav. Lagringene var like etter hver morgen.
- Alle åtte vareslag gikk opp i kontrollene med `Juks::Avvik`. I en kopi uten `LeggNed(f)` i `Bygd::Bort` stoppet prøven på det første vareavviket.
- `Juks::Fram(g, 1)` kjører én morgen om gangen. Prøven dekker ikke alle tikk mellom morgenene, lange spill eller alle kombinasjoner av hendelser.

## Gjenskaping

```bash
g++ -std=c++20 -O2 -pthread Tester/feiljakt2_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/feiljakt2
/tmp/feiljakt2
/tmp/feiljakt2 krav
```

Vanlig kjøring skriver ut de to kjente feilene og stopper hvis en av dem forsvinner. Fjern da den rettede feilen fra listen og krev riktig oppførsel. Med `krav` gir også kjente feil status 1. På Windows med Clang 20 tok vanlig kjøring 1,45 sekunder. Resultatene var de samme på `a7eed45` før siste innfletting.
