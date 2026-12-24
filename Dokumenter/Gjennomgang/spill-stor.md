# C246 – Tre år med stor bygd

På `6eeac9f8` ble alle tre leirene til landsbyer etter tre døgn. **En ekstra etasje gir sengeplasser, men teller ikke som et nytt hus.** Det avgjorde om bygda kom videre til by.

| Frø | Folk ved start | Etter år 1, 2 og 3 | Mat og ved til slutt | Handler, derav faste |
| --- | ---: | --- | --- | --- |
| 7919 | 29 | 38, 42, 42 | 701 og 297 | 12, ingen faste |
| 1234 | 30 | 39, 42, 42 | 431 og 153 | 3, ingen faste |
| 4567 | 29 | 38, 42, 42 | 684 og 292 | 23, derav 10 faste |

## Hva som skjedde

1. **Ni hus holder bygda på «Village».** Tre nye etasjer økte antall senger fra 36 til 42 i hver bygd. Alle ni hus hadde eiere ved slutten. «Town» krever 40 folk, 40 senger, 10 hus og mat til 4 dager i tre morgener på rad (`Bytrinn.cpp`, `Samfunn.cpp`). Jeg spilte frø 4567 på nytt med én endring. Jeg bestilte det tiende huset på dag 15. Ved døgnslutt hadde bygda 40 folk, 44 senger og mat til 7 dager. Etter dag 18 sto det «Town». Ved slutten hadde bygda 44 folk og 10 fødsler, mot 42 og 8 i første forsøk.
2. **Én på reise gir to folketall.** Etter dag 34 på frø 4567 viste byoversikten 41, mens bytrinnet regnet med 42. Budet hos Haymoor teller med i `TilTrinn()`, men `Byoversikt.cpp:88` teller bare de hjemme. `Byflate.cpp:136` viser tallet som «people». Det samme skjedde etter dag 5 på dette frøet og dag 3 på 7919. En merknad om antall på reise kunne forklart forskjellen.
3. **Faste og løse handler kan skje samme vinter.** Haymoor sa ja på dag 6. Fra dag 9 til 36 fikk vi 1 mat for 4 ved hver tredje dag. På dag 32 meldte de at de ikke fant noe å bytte til seg ved et vanlig besøk. Den faste leveransen kom likevel på dag 33. På dag 35 ble vi allierte. Stonegarth på frø 7919 avslo allerede dag 4 fordi de ikke kunne avse 1 mat. Av 28 vanlige bytter på de tre frøene skjedde 9 om vinteren.
4. **Frostholm fulgte opp trusselen.** På frø 1234 krevde de 12 hver av mat, ved og stein dag 28. Jeg lot fristen gå ut. Varsel om avreise kom dag 30, angriperne dag 32. Dag 33 var angrepet slått tilbake med én død og én såret. Forsøk på å plassere en mur på gravruten ga `Byggfeil::Grav`.
5. **To farer falt sammen.** På frø 1234 var det rotter dag 34–36 og storm dag 36. Mat og ved gikk fra 832 og 449 etter dag 33 til 431 og 153 etter dag 36. Tallene inkluderer vanlig forbruk og ny produksjon. De andre bygdene fikk brann dag 22 (7919) og dag 34 (4567).
6. **Skole, familie og arbeid.** Hver bygd fikk skole, 8 fødsler og 5 innflyttere. Det var på det meste henholdsvis 6, 8 og 5 nesten voksne ved morgenopptelling. Ingen av 9 041 jobbforslag til voksne gjaldt arbeid personen mislikte. Samme person kan få samme råd flere dager. Utforskerne undersøkte til sammen 5 steder.
7. **Meningene skilte lite mellom byene.** Alle tre endte med 38 registrerte meninger. Ingen var under grensen for misfornøyd ved noen av de 108 døgnskiftene, heller ikke etter angrepet. Krøniken viste henholdsvis 13, 14 og 12 familier ved slutt. Ingen tvist var åpen ved avlesning, og drapstellerne ble stående på null.

## Slik ble det prøvd

Midlertidig C++20-prøve med `folk.txt` og `Juks::Lag(g, Juks::Oppsett::Stor, frø, 41)`, som starter med `NyVerden`. Vanlig vinter. Ingen flere gaver fra prøveverktøyet. Hvert løp varte 36 døgn à 5400 tikk. Dag 1–3 bestilte jeg én etasje per dag på første hus som tok imot bestillingen. Jeg satte opp skole og sendte ut en utforsker dag 1, prøvde å gi en bygger lærerjobben dag 4, brukte jobbvalgene for ledige voksne og tilbød de nesten voksne å være bud. Ved mindre enn fire dagers forråd flyttet jeg folk til fiske eller hogst. Hvert hundrede tikk svarte jeg på vintervarsler med `Provespiller::Varslene` og tok imot mulige bytter. Jeg prøvde fast handel og allianse med kjente byer til første bud var sendt for hver sak.

Ved hvert døgnskifte leste jeg byoversikt, krønike og meninger og kontrollerte alle varer med `Juks::Avvik`. Ingen avvik. Alle ni årslagringer i hovedløpene kunne lastes og lagres på nytt byte for byte likt. Videre spill etter lasting er ikke målt.

Prøven dekker reglene og klikk i byskjermen. Unreal, personkort, husklikk, kartpiler, grafikk, lyder og testpanelet er ikke prøvd. De vanlige åkrene var i bruk. Jeg fant ingen kall fra spillet til `Avlingkobling` i denne revisjonen. Egne avlingsslag, tvisteløsning, hjelp i alliert kamp og farer i fjerne områder er ikke bekreftet i disse løpene.
