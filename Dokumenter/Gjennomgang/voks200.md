# Hvor stor kan en vanlig by bli på ti år?

**Gjennomsnittet ble 62,2 innbyggere etter ti år.** Den største samtidige befolkningen var 68. Selv med nok mat og ferdige hus kan ikke denne spilleren nå 200 på ti år.

I [Bygd::NyMorgen](../../Source/Gardsspill/Kjerne/Bygd.cpp#L954) får en fødsel avslutte veksten for dagen. Ellers kan én innflytter komme. Om vinteren skjer ingen av delene. Med fire ved start, tolv dager i året og tre vinterdager er taket for disse to veiene inn **4 + 10 × 9 = 94** før dødsfall og utflytting. Skal bygda vokse til 200 gjennom disse to reglene alene, må den minst inn i år 22. Prøven med 200 voksne i ferdige hus måler derfor en belastning som ligger langt over vanlig vekst med disse reglene.

## Hva bremser veksten?

1. I de tre første årene kom 134 innflyttere og 94 barn i de ti bygdene til sammen. På 19 morgener uten tilvekst var det ingen ledig seng, og på 23 var de ledige sengene holdt av til barn. Her er dager med samtidig matmangel skilt ut.
2. I de tre siste årene kom 14 innflyttere og 150 barn. På 96 morgener var det ledige senger, men alle var holdt av. [Fodsel](../../Source/Gardsspill/Kjerne/Bygd.cpp#L932) teller én seng per par som ikke nylig har fått barn. Den sengen holdes av også når paret ikke får barn denne morgenen.
3. I de tre første årene døde 2, i de tre siste døde 60. Over ti år gikk folketallet opp fra 40 til 622 med 214 innflyttere, 443 fødsler, 75 dødsfall og 0 utflyttere. Mat alene stengte for innflytting i 0 observerte tilfeller. Både mat og plass manglet i 0.

Fra år 6 til 10 fødtes fem barn i hver bygd hvert år. Med ni morgener utenom vinteren og minst to dager mellom fødsler i hele bygda er fem også grensen når de ni morgenene følger hverandre. Årsradene her går fra dag 2 til dag 13 og så videre. Siste morgen i hver rad er første vårdag året etter. De andre vekstdagene krever innflytting.

## Morgener i alle ti bygder

Folk er gjennomsnittet ved årets slutt. Resten er summer. Vinter, fullt hus, avsatte senger, lite mat, begge mangler og annet teller bare morgener uten fødsel eller innflytting. Sammen med fødsler og innflyttinger summerer disse til 120 per rad. «Annet» betyr at målingen etter morgenoppgjøret ikke viser hva som hindret tilvekst. Den er ingen sikker årsaksdiagnose.

| År | Folk | Inn | Født | Døde | Dro | Vinter | Fullt | Avsatt | Mat | Begge | Annet |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 10,1 | 40 | 21 | 0 | 0 | 30 | 19 | 10 | 0 | 0 | 0 |
| 2 | 18,4 | 53 | 31 | 1 | 0 | 30 | 0 | 6 | 0 | 0 | 0 |
| 3 | 26,6 | 41 | 42 | 1 | 0 | 30 | 0 | 7 | 0 | 0 | 0 |
| 4 | 34,6 | 32 | 50 | 2 | 0 | 30 | 0 | 8 | 0 | 0 | 0 |
| 5 | 41,1 | 24 | 49 | 8 | 0 | 30 | 0 | 15 | 0 | 0 | 2 |
| 6 | 46,8 | 9 | 50 | 2 | 0 | 30 | 0 | 28 | 0 | 0 | 3 |
| 7 | 51,8 | 1 | 50 | 1 | 0 | 30 | 0 | 31 | 0 | 0 | 8 |
| 8 | 56,7 | 1 | 50 | 2 | 0 | 30 | 0 | 31 | 0 | 0 | 8 |
| 9 | 59,4 | 3 | 50 | 26 | 0 | 30 | 0 | 35 | 0 | 0 | 2 |
| 10 | 62,2 | 10 | 50 | 32 | 0 | 30 | 0 | 30 | 0 | 0 | 0 |

## Hver bygd

Toppdag er første dag toppen ble nådd. Spillet starter på dag 1. Etter 120 hele døgn leses siste morgen på dag 121. Senger og mat er siste beholdning.

| Frø | Folk | Topp | Toppdag | Inn | Født | Døde | Dro | Senger | Mat |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 7919 | 59 | 60 | 115 | 21 | 44 | 10 | 0 | 76 | 658 |
| 15838 | 62 | 63 | 117 | 24 | 44 | 10 | 0 | 82 | 573 |
| 23757 | 64 | 65 | 115 | 23 | 44 | 7 | 0 | 86 | 523 |
| 31676 | 61 | 61 | 117 | 23 | 46 | 12 | 0 | 78 | 510 |
| 39595 | 62 | 62 | 117 | 20 | 44 | 6 | 0 | 80 | 621 |
| 47514 | 61 | 61 | 121 | 22 | 44 | 9 | 0 | 72 | 569 |
| 55433 | 61 | 62 | 117 | 19 | 44 | 6 | 0 | 80 | 612 |
| 63352 | 66 | 66 | 117 | 21 | 44 | 3 | 0 | 84 | 568 |
| 71271 | 58 | 59 | 113 | 18 | 44 | 8 | 0 | 74 | 492 |
| 79190 | 68 | 68 | 117 | 23 | 45 | 4 | 0 | 90 | 512 |

## Slik kan målingen gjentas

Bygg [voks200.cpp](../../Verktoy/voks200.cpp) med Kjerne og C++20. Kjør `voks200 10 10` for alle frø i rekkefølge, eller `voks200 1 10 4` for det fjerde. Uten argumenter kjøres ett frø i ett år.

Målt på afc035df med Clang 20 og -O2. NyVerden bruker standard vanskelighet. Provespiller ser til bygda omtrent hvert hundrede tikk. Fra mål 9 planlegger spilleren også utvidelser daglig ut fra sengene par holder av, før det blir helt fullt. Dette er én aktiv spillestil. Ingen gratis varer eller ferdige hus. Et fjerde argument slår av den ekstra planleggingen. Ingen sammenligning med andre spillestiler inngår i tallene.

Mat og senger måles like etter morgenoppgjøret, med fire måltider per hjemmeværende som grense for innflytting. Folk ute på reise er med i folketallet. Jeg kontrollerte hver årsrad ved å legge innflytting og fødsler til forrige folketall og trekke fra døde og utflyttede. Folketall og antall morgener stemte i alle 100 årsradene.
