# C243 – Vakttårn på plass, men ingen får dra i krig

På `c1202333` kunne jeg ruste opp hjemme. Jeg kunne verken kreve varer av nabobyene eller sende folk til angrep. Alle tre bygdene hadde ett ferdig vakttårn og to vakter ved slutten av tredje vinter.

| Frø | Folk etter år 1, 2 og 3 | Mat og ved etter år 3 | Kjente bebodde byer til slutt | Forsøk på «Attack» |
| --- | --- | --- | ---: | ---: |
| 7919 | 9, 16, 21 | 235 og 367 | 1 | 35 |
| 1234 | 9, 15, 20 | 182 og 618 | 1 | 31 |
| 4567 | 6, 12, 17 | 277 og 597 | 3 | 93 |

## Tre funn

1. **«Attack» var sperret ved alle 159 klikk.** Med frø 7919 tilbød Stonegarth 24 ved for 8 mat på dag 2. På bysiden sto det «We can't attack. No one here is ready for war yet». Selv med 16 voksne hjemme etter tredje vinter var knappen sperret. `Naboskap.cpp:24` setter alltid `Vi().angrep` til `false`. `Byskjerm.cpp:195–196` sjekker dette når knappen tegnes, og `Nabo.cpp:494` sjekker det igjen ved avreise. Kommentaren i koden sier at angrep kommer senere. Ordet «yet» får det til å høres ut som om mer opprustning vil hjelpe.
2. **Vakter hjemme teller ikke i bysamtalen.** Ved 87 av 108 døgnskifter hadde noen jobben Vakt (32, 32 og 23 døgn). `Vi().vakter` var null ved alle 108. `Bygd::Vi` teller folk og voksne, men fyller aldri inn vaktene som angrepssiden ville brukt. Dette er en egen begrensning dersom knappen åpnes senere. Prøven sier ingenting om hvor godt vaktene forsvarer bygda hjemme.
3. **Ingen knapp lar spilleren kreve varer.** Byens handlingsrad tilbyr handel, gave, fred eller allianse, angrep og kart. `Ark::Krav` i `Byskjerm.cpp` svarer på andres krav. I `Nabo.cpp` er det nabobyen som setter kravet, og skatt følger av seier. Ingen av de tre bygdene fikk et krav å svare på. Det ble derfor ingen prøve av avslag, plyndring eller skatt.

## Slik spilte jeg

Midlertidig C++20-prøve i Kjerne med `Content/Bilder/folk.txt`, `NyVerden(frø, 41)`, Hard og fem vinterdager per år. Hvert frø fikk 36 døgn à 5400 tikk. Jeg kjørte `Provespiller::Tikk(g, 100)` før hvert `g.Tikk()`. Fra dag 5 bestilte jeg ett vakttårn. Ved dagens start prøvde jeg å holde én utforsker fra fem voksne, én vakt fra seks og to fra ti. Jeg valgte bakfra i folkelisten og lot byggere, dyrkere, hoggere, utforskere og vakter beholde jobben.

Etter hvert døgn åpnet jeg `Ark::Byer` for hver kjent by som ifølge siste nytt var bebodd, og brukte `byskjerm::Klikk` midt på knapp 9. Ingen åpnet angrepssiden. Varekontrollen `Juks::Avvik` viste null for alle varer ved alle døgnskifter. Ingen gratis varer eller endrede krigsregler. Selve Unreal-vinduet er ikke prøvd.
