# C195 – Hva blir igjen av dagen til mat?

**Alle ti nye bygder tålte utbygging og vei gjennom første år.** Matlageret gikk aldri under 20, ingen fikk tom mage og ingen døde. I en egen prøve med to samlinger på samme dag ble det laget 15,7 % mindre mat den dagen. Høyeste belastning var på frø 7. Nesten en fjerdedel av tiden til folk hjemme gikk til utbygging på dag 2, før veien ble bestilt.

## Første år, ti par

I hvert par fikk begge bygdene bygge nye hus og følge startmålene. Bare den ene fikk bygge ut eksisterende hus, oppgradere lager og legge vei. Begge hadde automatisk marked og samlinger.

| Hva folk gjorde i bygdene med ekstraarbeid | Persontikk i dagslys | Andel av 3 928 500 | Av disse tikkene hos folk med matjobb |
| --- | ---: | ---: | ---: |
| Bygge ut og oppgradere | 162 893 | 4,15 % | 47 517 |
| Hente og legge stein til vei | 23 462 | 0,60 % | 13 978 |
| Stå på marked eller i begravelse | 0 | 0 % | 0 |
| Til sammen | 186 355 | 4,74 % | 61 495 |

De 61 495 tikkene utgjorde 1,57 % av all dagslystiden. Det er tiden som gikk til prosjektene hos fiskere, bønder og sankere. Andre folk kunne samtidig lage mat. Samlet hadde bygdene med ekstraarbeid 664 550 tikk i matarbeid (16,92 %), mot 489 679 av 4 302 000 (11,38 %) i sammenligningen.

Noe av utbyggingen erstattet nybygg. Tid på tomter falt fra 123 544 til 29 970 persontikk. Det ble også færre folk å mette, 106 mot 117 ved årets slutt. Spillerens valg av jobber og resten av hendelsene endret seg underveis. Forskjellen i mat kan derfor ikke tilskrives veien alene.

| Frø | Laget mat uten / med | Mat igjen uten / med | Folk ved årsslutt uten / med | Veiruter lagt av 8 | Største andel av dagen med ekstraarbeid |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 388 / 361 | 122 / 129 | 12 / 11 | 8 | 20,56 % på dag 2 |
| 2 | 381 / 539 | 143 / 279 | 11 / 12 | 4 | 21,14 % på dag 7 |
| 3 | 404 / 376 | 146 / 142 | 12 / 10 | 6 | 18,42 % på dag 2 |
| 4 | 391 / 588 | 128 / 355 | 11 / 11 | 8 | 19,31 % på dag 6 |
| 5 | 399 / 586 | 155 / 375 | 12 / 10 | 8 | 21,43 % på dag 2 |
| 6 | 394 / 577 | 140 / 342 | 12 / 11 | 6 | 21,18 % på dag 2 |
| 7 | 397 / 559 | 129 / 310 | 12 / 10 | 7 | 24,51 % på dag 2 |
| 8 | 386 / 571 | 137 / 340 | 11 / 10 | 8 | 21,78 % på dag 2 |
| 9 | 392 / 377 | 131 / 142 | 12 / 10 | 8 | 19,11 % på dag 2 |
| 10 | 399 / 645 | 138 / 403 | 12 / 11 | 8 | 21,33 % på dag 2 |

På frø 1, 3 og 9 ble det laget mindre mat med ekstraarbeid. Største fall var 28 måltider på frø 3. På de øvrige sju økte produksjonen. I alt ble det laget 5 179 mot 3 931. Av de 80 bestilte veirutene var 71 lagt ved årsslutt.

## Når alle blir bedt om å komme

Det ble 30 markedsdager i hver gruppe, men ingen bytter og ingen registrerte samlinger i noen av de 20 spillene. [Samlingsmorgen](../../Source/Gardsspill/Kjerne/Samfunn.cpp#L163) inviterer bare husstander som faktisk byttet noe. Ingen døde, så heller ingen ble kalt inn til begravelse.

**Egen prøve av dag 2.** Jeg startet de samme ti frøene på nytt med utbygging og flyttet veibestillingen fram til dag 2. Rett etter daggry prøvde jeg tre varianter. Først dagens vanlige plan. Så la jeg til en markedssamling ved bålet med alle hjemme på deltakerlisten. Til slutt prøvde jeg både marked og begravelse der. Hver variant hadde 180 000 persontikk i dagslys. Jeg la bare til invitasjonene i `samlinger.liste` med sorterte personnumre. Ingen varer ble lagt til og ingen måtte dø. Reglene avgjorde selv om folk gikk. Dette måler virkningen av oppmøte på en travel dag, ikke hvor ofte en slik dag oppstår.

| Invitasjoner | Tid på markedet | Tid i begravelse | Utbygging og vei | Tid i matarbeid | Mat laget | Veiruter lagt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ingen | 0 % | 0 % | 20,95 % | 41,14 % | 490 | 32 |
| Marked | 13,07 % | 0 % | 16,05 % | 37,34 % | 461 | 23 |
| Begge | 13,07 % | 9,68 % | 13,20 % | 33,21 % | 413 | 20 |

Med begge samlinger brukte folk med matjobb 14 973 tikk på markedet og 12 198 i begravelse. Selve matarbeidet gikk ned med 14 257 tikk. Det ble laget mindre mat på alle ti frø enn uten invitasjoner. Også utbygging og vei måtte vente. På frø 10 gikk 42,30 % av dagen til de fire aktivitetene samlet, og matproduksjonen gikk fra 36 til 31. Ingen av de tre variantene gikk under 22 på matlageret den dagen.

## Slik målte jeg

Bruk [a15d7e41](https://github.com/matfelhau/Town/tree/a15d7e41), vanlig vanskelighet, `NyVerden(fro,41)` og frø 1–10. Kjør hvert spill i 12 døgn. La [Provespiller](../../Source/Gardsspill/Kjerne/Provespiller.h) velge med `p.Tikk(g,100)` på tikk 0 og deretter hvert 101. tikk. Ingen gratis varer.

- **Med ekstraarbeid** følger spilleren alle vanlige valg. Ved starten av dag 3 bestilles åtte steinruter nær bålet. Søk i kvadrater med radius 1–12, i rekkefølgen y og så x. Bruk første vannrette strekning mot høyre der alle åtte er tillatt.
- **Uten ekstraarbeid** hopper en lokal kopi av prøvespilleren over ByggUt og Oppgrader. Den kan fortsatt bygge nye hus når det mangler senger. Ingen vei bestilles. Samme regler for marked og samlinger. Samme startfrø gir ikke samme hendelser etter ulike valg.
- Tell ett persontikk for hver som er hjemme før hvert Tikk i de 4 500 lyse tikkene. Mat er arbeidsplan for fiske, dyrking eller sanking. Vei er byggarbeid med satt sted eller henting til bygg uten tomt. Utbygging er arbeid, henting eller levering til hus under utvidelse eller bygg med pågående oppgradering. Hold nybygg og reparasjon utenfor. Arbeidsplanen omfatter også reisen til oppgaven.
- Bruk [Samlingen](../../Source/Gardsspill/Kjerne/Samfunn.cpp) for faktisk tid på stedet. Gange til samlingen kommer i tillegg. Selve byttene skjer i Markedsmorgen uten egne arbeidstikk. [Marked og begravelse](../../Source/Gardsspill/Kjerne/Samling.cpp) har hver sitt tidsrom. Matjobb viser hvilket yrke personen hadde i måleøyeblikket, også utenfor vekstsesongen. Det sier ikke at hvert slikt tikk ellers ville gitt mat.
- Sum ny mat er endringen i laget for kål, fisk og bær. Les Mat og sult etter hvert tikk. Kontroller Juks::Avvik per vare ved hvert daggry. Ingen avvik i årsparene eller på den ekstra prøvedagen.
