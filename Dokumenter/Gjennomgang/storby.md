# C89 · 200 folk fra start

**Foreløpig måling på `ac0d9eb`.** Målet er 20 år per frø, ett om gangen. Før omlegging til lav prioritet ble 66 døgn målt på frø 1 og 70 på frø 3. Begge har fem hele år. På frø 3 sank folketallet fra 200 til 199 på dag 60 og 195 på dag 70. Da var sju døde og to barn født. Antall gjenværende startslekter var 193. Veden var tom ved begge døgnsluttene, men det ble fortsatt laget mat. Det er for tidlig å si hvor dette ender.

De tre kontrollene nedenfor gjelder første år med frø 1. Etter at målingen startet, endret samlegrenen voksenalderen. Bruk samme kodeversjon for alle frø når tallene sammenlignes.

## Slik kan prøven gjentas

Bygg fra rota. Hvert døgn er 5 400 tikk. Kjør kun ett frø av gangen, med lav prioritet og uten andre tunge prøver.

```bash
d=$(mktemp -d)
clang++ -std=c++20 -O2 Verktoy/storby.cpp Source/Gardsspill/Kjerne/*.cpp -o "$d/storby"
for f in 1 2 3; do
  nice -n 19 "$d/storby" "$f" 1 240 > "$d/$f.txt" || break
done
awk 'NF==28 && $2==240 {print}' "$d"/[1-3].txt
```

Hver fil skal ha overskrift, dag 0 og én linje per døgn. Siste kommando skal vise tre linjer. Stopp ved ti minutter uten ny linje og noter frø og siste døgn. Mål lagring særskilt med `"$d/storby" 1 1 12 1`. Tiden i siste ordinære kolonne, `ms`, avhenger av maskinen.

Prøven bruker `Tester/storbygd.h:11–26` som ytelsesprøven. Alle starter på samme utforskede kart (kartfrø 7, 144 × 102), med samme fordeling av jobber og de samme åtte navnene gjentatt. De tre frøene trekker **startalder** 12–59 dager med `std::mt19937` i verktøyet. De gir ikke tre forskjellige landskap. Gammelmerket fra startnavnet er uendret. Her måles alder i dager, som i `Person.cpp:331–332`. Etter start kjører bare vanlige tikk. Ingen nye hus, jobber eller forsyninger gis utenfra.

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
