# C89 · 200 folk fra start

Målingen dekker **fem hele år og seks døgn** på alle tre frø. Lengste løp var sju år og fem døgn. Et år er tolv døgn. Dette er kortere enn målet på 20 år. De første kjøringene gikk samtidig. Fire ble stanset og frø 2 fortsatte alene ved lav prioritet til den nye regelen om 20 minutter kom. Det tok 41 minutter til døgn 89. Med samme gjennomsnitt ville 240 døgn tatt 111 minutter. Ingen hundreårsprøve ble gjennomført.

| Frø | Siste døgn | Folk | Født | Graver | Startslekter igjen | Største årskull | Eldst i døgn | Ledige voksne | Mat | Ved |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 66 | 200 | 2 | 2 | 198 | 57 | 125 | 0 | 3455 | 0 |
| 2 | 89 | 173 | 3 | 30 | 170 | 53 | 148 | 3 | 3287 | 0 |
| 3 | 70 | 195 | 2 | 7 | 193 | 53 | 128 | 0 | 3544 | 0 |

Sammenlignet på **samme døgn 66** hadde byene 200, 198 og 197 folk. På frø 2 var det da fem graver. Ved døgn 89 var det 30, uten nye fødsler i mellomtiden. Regnskapet går opp med 200 + 3 − 30 = 173. Verktøyet teller en startslekt så lenge grunnleggeren eller en etterkommer lever. Det arver begge foreldrenes merker. Et årskull er her et tolvdagers aldersintervall. Det største omfattet 67 på frø 2 etter ett år og 53 til slutt. Det er ikke nok til å fastslå hvordan neste generasjon fordeler seg.

Veden nådde null første gang på døgn 58 på alle tre frø. Årsaken til det sene underskuddet er ikke fastslått. Alle 225 fullførte døgn hadde ny mat. På frø 2 var det fortsatt 40 dyrkere, 48 fiskere og 40 hoggere på døgn 89. Disse tre jobbene forsvant ikke. Oppsettet med faste jobber sier lite om hva folk velger fritt. Lagringen på frø 2 var størst på døgn 59 med 1 128 944 byte og sank til 944 398 byte innen døgn 89. Ingen av de tre løpene viser vedvarende vekst gjennom hele målingen.

## Slik kan prøven gjentas

Tall og kodelinjer gjelder `ac0d9eb`, før endringen av voksenalder. Nyere samlegren bruker en annen startalder. Kjør fra rota med samme Kjerne og Tester/storbygd.h som målingen. Bruk et kort forsøk først. Ett døgn er 5 400 tikk.

```bash
d=$(mktemp -d)
timeout 60s nice -n 19 "$d/storby" 1 1 1 > "$d/kort.txt"
```

Bygg først `Verktoy/storby.cpp` med C++20 og de ferdige Kjerne-objektene til `$d/storby`. Argumentene er første frø, antall frø og døgn. Velg ett frø om gangen og sett tidsgrense. Kort ned ved anslag over 20 minutter. Stopp ved ti minutter uten ny linje. Frø 1 med argumentene `1 1 12 1` gir detaljene om lagringsstørrelse. Tidskolonnen `ms` varierer med maskinen.

Prøven bruker `Tester/storbygd.h:11–26` som ytelsesprøven. Alle starter på samme utforskede kart (kartfrø 7, 144 × 102), med samme fordeling av jobber og de samme åtte navnene gjentatt. De tre frøene trekker på måleversjonen **startalder** 12–59 dager med `std::mt19937` i verktøyet. De gir ikke tre forskjellige landskap. Gammelmerket fra startnavnet er uendret. Her måles alder i dager, som i `Person.cpp:331–332`. Etter start kjører bare vanlige tikk. Ingen nye hus, jobber eller forsyninger gis utenfra.

De tre kontrollene nedenfor gjelder første år på frø 1.

## 1. Mange par hjelper lite når alle sengene er tatt

På dag 9 var det 49 par og på dag 12 var det 71. Det ble ingen fødsler eller innflyttinger. Alle 200 beholdt plassen sin. Fra første til siste dag var det 200 senger i 50 gamle hus. Matlageret falt aldri under 1 740 ved døgnmålingene, over kravet på 6 × 200. `Bygd.cpp:910` trekker folk og bortreiste fra sengene. `Familie.cpp:78–87` krever minst én ledig seng og tillater ikke fødsler om vinteren. `Bygd.cpp:932` holder dessuten av senger for par ved innflytting.

`slekter` teller hvor mange av de 200 startpersonene som selv lever i byen eller har minst én levende etterkommer der. Det er 200 etter første år. Foreldre følges med id-er, uavhengig av navn. `kull` er antallet i den største aldersgruppen målt i hele år, ikke alle med samme fødselsdag. Det gikk fra 59 til 59, med 62 på dag 3. Eldste person gikk fra 59 til 71 dager. Grensen for gammel er 72 (`Familie.h:18`).

## 2. Veden stanser to enheter før fullt lager

Lageret steg fra 1 060 til 2 548 ved første dag. I de neste ni døgnene ble det produsert nøyaktig null ved, selv med 50 faste hoggere. Første vinternatt sank lageret til 1 678. Dag 11 og 12 kom henholdsvis 872 og 868 nye ved.

De 17 lagrene tar 150 hver, i alt 2 550. En hogst gir fire (`Tall.h:40,44`). `Bygd.cpp:321–330,474–479` trekker fra varer på vei og krever plass til hele fangsten. Arbeidet startet igjen da veden ble brukt. I samme tidsrom ble det produsert mat hver dag. `lengst` måler sammenhengende døgn helt uten ny mat **og** ved. Det var null her. Stillstand i én vare alene er ikke tegn på at byen har låst seg.

`ledig` teller voksne uten fast jobb. Dyrking, fiske og hogst hadde 50 hver ved alle de tolv døgnsluttene. Det er faste tildelinger. Når noen hjelper andre, blir jobben stående (`Bygd.cpp:635–638`, `Paafunn.cpp:47–59`). Hjelperne velger mellom bygging, dyrking, fiske og gruve. Det kan ikke leses ut av disse tallene hvilke av de andre jobbene folk ville foretrukket.

## 3. Bekjentskaper tar plass selv med uendret folketall

Lagringen vokste fra 255 193 til 786 974 byte på tolv døgn, uten nye innbyggere eller graver. Ved å tømme bare `person.kjente` i en separat kopi etter at møtedataene var målt, fant jeg 21 252 retningsbestemte poster som kostet 486 921 byte. Det forklarer **91,6 % av veksten** på 531 781 byte. De fire feltene `kjent`, `naer`, `pratet` og `unna` i `Folk` kostet til sammen 10 804 byte. Ved start var alle fem tomme. To kjøringer med og uten målingen ga like ordinære kolonner utenom tid for dag 0–12.

`Person.cpp:264` oppretter en post per bekjent. `Bygd.cpp:1178` skriver både data om møter og personopplysningene, og `Person.cpp:480` skriver alle bekjentskap med navn og verdier. Målingen sletter bare felter i en midlertidig kopi for å sammenlikne størrelsen. Ingen slik kopi går videre i spillet. Veksten det første året alene beviser ikke at noen tabell vokser uten grense. Følg også graver, savnede, utflyttede og hendelser i minneboka når de første generasjonene er borte.
