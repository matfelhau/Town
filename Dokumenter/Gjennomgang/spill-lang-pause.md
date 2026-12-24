# Fire døgn på 4× uten klikk

Alle tre bygdene hadde flere folk og mer mat da jeg kom tilbake. I én bygd var fristen for å avverge et angrep allerede ute.

| Frø | Dag fra og til | Folk ved retur / med styring | Senger ved retur / med styring | Mat før → lavest etter et helt døgn → ved retur | Mat med styring | Folk etter tre år |
|---|---|---|---|---|---:|---:|
| 7919 | 28–32 | 22 / 24 | 22 / 26 | 673 → 720 → 817 | 854 | 24 |
| 1234 | 25–29 | 22 / 24 | 22 / 26 | 189 → 156 → 198 | 775 | 27 |
| 4567 | 25–29 | 21 / 23 | 22 / 24 | 463 → 448 → 576 | 605 | 24 |

Alle startet med 20 folk og 22 senger. Mat er summen av kål, fisk og bær i `Bygd::Mat()`. Minsteverdien er fra fire avlesninger med ett døgns mellomrom.

## Hva spilleren merker

1. På frø 4567 krevde Whitemere 12 mat, 12 ved og 12 stein etter 2 minutter og 15 sekunder. To døgn senere, etter 6 minutter og 45 sekunder, meldte byen at krigerne var på vei. Spilleren hadde altså bare 4 minutter og 30 sekunder til å svare. Ved retur var ingen kamp i gang, og farten sto fortsatt på 4×. Et krav kan løpe ut uten at farten senkes.
2. Ved retur var alle sengene opptatt på to frø. To barn ble født på 7919. På 1234 kom Robin fra Reedwater, og deretter ble Vidar født. På 4567 ble ett barn født. Ingen døde. Spilleren som vil ha flere folk, har null eller én ledig seng, mot én eller to med fortsatt styring.
3. På 1234 var det 577 mindre mat ved retur enn med fortsatt styring. På de andre frøene var forskjellen bare 37 og 29. Den som bare ser at matmengden på 1234 gikk opp med ni, ser verken fallet til 156 etter første døgn eller hvor mye større lageret kunne vært.
4. Ulvene varslet seg og snudde på både 7919 og 4567. Mellom de to hendelsene gikk det 199 bilder, knapt ti sekunder på denne farten. Begge besøkene var over lenge før spilleren kom tilbake.

## Slik gjentas prøven

Bruk spilltre `184bee12` fra #557 med `a15d7e41`. Les `Content/Bilder/folk.txt` inn i `Bygd::Deler`, start `NyVerden(frø, 41)` på vanlig vanskelighetsgrad og kjør `Provespiller::Tikk(g, 200)` før hvert `g.Tikk()` til 20 folk. Lagre da. La bygda gå fire døgn uten flere ordrer. Fortsett deretter med en ny prøvespiller til 36 døgn fra spillstart. Siste kolonne gjelder denne fortsettelsen.

Høyeste valg i `Flate.cpp:102` er 4×. Jeg etterlignet klokka i `Spill.cpp:120–122` med 0,05 sekund per bilde og 10 tikk per sekund ved vanlig fart. Det gir to kall til `Tikk()` per bilde, med `Statistikk::Folg` etter hvert kall. Fire døgn à 5 400 tikk tok 10 800 bilder, altså ni beregnede minutter. Ingen angrepsflokk utløste nedbremsingen i `Nabolag.cpp:104`. Jeg leste hendelser og bynytt etter hvert bilde. Prøven kjørte i Kjerne uten Unreal. Den måler verken faktisk bildefart eller hva som blir stående på skjermen.

Fra samme lagring gikk én kontroll uten ordrer ett tikk om gangen og én med fortsatt styring fra samme prøvespiller. Etter 21 600 tikk var lagringene uten ordrer byte for byte like ved begge hastigheter på alle tre frø. `Juks::Avvik` ga null for hver vare ved alle tolv døgnkontrollene på 4×.
