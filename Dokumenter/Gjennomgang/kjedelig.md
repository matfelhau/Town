# Hvor lenge venter spilleren? C150

**Frø 4 gikk 76 minutter og 38 sekunder uten en ny valgsituasjon eller en av hendelsene nedenfor.** Den stille perioden startet andre høstdag i år 2 og brøt først da noe skjedde mellom folk første sommerdag i år 3. Hele vinteren og våren lå imellom. På 19 av 20 kart varte minst én slik periode en halvtime.

## De lengste pausene

Tidene er i normal fart uten pauser. Ett døgn varer ni minutter. Dagene er nummerert innen hver årstid. Tallene etter dagen er minutter og sekunder etter soloppgang.

| Hva manglet | Frø | Fra | Til | Varighet |
| --- | ---: | --- | --- | ---: |
| Nytt valg | 14 | År 1, vår 3, handel og alliansetegn | År 3, høst 3, sykdom | 270 min |
| Nytt valg | 1 | År 1, vår 3, alliansetegn | År 2, høst 3, handel | 162 min |
| Både valg og hendelse | 4 | År 2, høst 2, varsel | År 3, sommer 1 + 4:37, forhold | 76,63 min |
| Både valg og hendelse | 18 | År 2, vinter 1 + 8:09, fare | År 3, sommer 2 + 7:30, fare | 62,35 min |
| Både valg og hendelse | 15 | År 2, vår 2 + 0:40, framgang | År 2, høst 2 + 7:30, fare | 60,82 min |
| Hendelse | 7 | År 2, vår 2 + 0:52, framgang | År 2, høst 3 + 7:30, fare | 69,63 min |

Frø 4 har også lengst tid mellom hendelser. På frø 18 kom siste nye valg allerede tredje sommerdag i år 2. Derfra til målingen sluttet gikk det 171 minutter. Det er en nedre grense fordi vi ikke vet når neste valg ville kommet.

| Mellom to registreringer | Intervaller | Median | 90-persentil |
| --- | ---: | ---: | ---: |
| Nye valg | 144 | 27 min | 73,33 min |
| Hendelser | 1 039 | 12,1 s | 18 min |
| Begge typer samlet | 1 171 | 14,4 s | 17,35 min |

Medianen kan gi feil inntrykk av hvor jevnt ting skjer. Av 687 samlede intervaller under ett minutt var 651 fra fare til fare. Når ulv og varsler kommer tett, flytter de medianen, men hjelper lite i resten av året. 41 pauser varte minst 30 minutter, inkludert ytterkantene av målingen.

## Hvor passer godkjente ideer?

For hvert opphold trekkes det første døgnet fra. Resten deles ved årstidsskiftene. Det gir antall minutter spilleren allerede har ventet minst et døgn på noe nytt. Hver årstid dekker 1 620 minutter på tvers av de 60 årene.

| Årstid | Ventet på nytt valg | Ventet på noe å se | Ventet på begge | Idé som passer |
| --- | ---: | ---: | ---: | --- |
| Vår | 1 050 | 786 | 577 | Tidlig eller sen såing (`r5-040`) gir et valg mellom frostfare og kort vekstsesong. |
| Sommer | 1 358 | 820 | 636 | Bytte arbeidskraft (`r2-114`) lar naboene tilby to byggere mot hjelp om høsten. |
| Høst | 1 242 | 847 | 741 | Såkorn må spares (`r1-028`) gir en grunn til å vurdere vinterlageret før den første snøen. |
| Vinter | 1 520 | 900 | 853 | Vinterkål under snøen (`r1-176`) lar spilleren huske et jorde som fortsatt kan gi mat. |

Start med vinteren. Den hadde både flest registreringer samlet og mest ventetid etter første stille døgn. Det kom 450 nye tidspunkter om vinteren mot 227 om våren, men bare 12 vintertidspunkter ga nye valg mot 60 om våren, utenom startøyeblikket. På frø 4 ville vinterkål og deretter valget av såtid gitt to ulike grunner til å se til den samme åkeren. Ideene står i [den godkjente listen](../Godkjent-fra-idebanken.md). Virkningen av dem er ikke målt.

## Hva teller?

- **Ny valgsituasjon** måles hvert tiende sekund. Vi ser etter råd om å spare når det fortsatt finnes mat og halv rasjon kan velges, sykdom der spilleren kan velge om voksne skal arbeide eller hvile, betalbare krav eller handelsbud og en sak der minst ett tegn kan sendes. Handel og krav prøves på en kopi av nabobyene. Kategorien må forsvinne før den kan telle igjen. Tegn skilles på sak og by, handel og krav på by. Den samme saken kan dukke opp igjen når folk våkner.
- **Noe å se** måles hvert tikk fra `Bygd::hendelser`. Vi tar med familieforandringer, endrede forhold, krangel, delte måltider, oppdagelser, utbygging, talent, mesterskap, endrede vaner, ulv, dødsfare og annen tekst med alvor minst 1. Vi tar ikke med ordinær produksjon, årstidsskifte alene eller hverdagslige meldinger.
- **Begrensninger.** Vi måler nye anledninger, ikke hvor mye spilleren morer seg. Bygging og jobbskifte er ofte tilgjengelig hele tiden. De gir derfor ingen ny registrering. Vanlig arbeid og samtaler kan også være interessante å følge. Prøven sier ingenting om hvor ofte en spiller som utvider bygda, velger å gjøre det. På 58 av 60 årsslutter hadde denne forsiktige bygda fortsatt fire innbyggere. På de to andre hadde den fem.

## Gjenta prøven

Kjør fra roten med kjernen fra `afc035df`. Verktøyet bruker vanlig vanskelighetsgrad, `NyVerden(frø, 41)`, to forsøk på hus og fire på åker ved bålet. De voksne får bygging, hogst, dyrking og fiske i rekkefølge. Resten går av seg selv. Ingen svar sendes og ingen varer tilføres.

```sh
g++ -std=c++20 -O2 -pthread Verktoy/kjedelig.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/kjedelig
/tmp/kjedelig 1 4 3 | grep '^4,begge,102600,148578,45978,'
/tmp/kjedelig 20 1 3 > kjedelig.csv
```

Argumentene er antall frø, første frø og antall år. Første kommando etter bygg viser den lengste felles pausen. Del tikk på 600 for minutter. Samtidige treff gir ett tidspunkt per serie. Kolonnen `til` viser første treff, `fra` siste treff på forrige tidspunkt. Bruk alle rader til årstidsfordelingen, også fra start og til slutt. Fjern rader med `fra=start` eller `til=slutt` for tabellen med intervaller. Sorter stigende og bruk plassen avrundet opp fra antall ganger 0,5 eller 0,9.

Målt lokalt med Clang 20 og C++20. Den første kjøringen på `a7eed45` ga samme lengste pauser. Ingen av de 144 nye valgsituasjonene etter start ble først registrert som et betalbart krav. Vi fant ingen kart uten en pause på mer enn ett døgn. Skjerm, lyd og faktisk spilleratferd er ikke prøvd.
