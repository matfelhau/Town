# C274 – To utforskere i tre år

**På frø 2 godtok spillet alle 47 pek i tåken. De to kom lenger fra bålet, men spilleren så 75 303 færre ruter enn da de valgte retning selv.** I begge forsøkene oppdaget de fem nye biomer.

## Hva spilleren merker

| Frø | Retning | Kjente ruter etter tre år | Lengst fra bålet | Nye biomer | Steder sett / undersøkelser | Karttips | Lengste opphold i døgn |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | Pekt | 127 525 | 348 | 7 | 3 / 3 | 4 | 16,8 |
| 1 | Selvvalgt | 135 777 | 319 | 5 | 4 / 4 | 5 | 15,1 |
| 2 | Pekt | 89 014 | 348 | 5 | 3 / 3 | 3 | 17,0 |
| 2 | Selvvalgt | 164 317 | 274 | 5 | 1 / 2 | 1 | 21,0 |
| 3 | Pekt | 140 136 | 341 | 5 | 5 / 4 | 3 | 9,0 |
| 3 | Selvvalgt | 143 608 | 306 | 5 | 5 / 5 | 4 | 16,8 |

1. **Å peke langt gir retning, ingen garanti for ankomst.** Alle 101 pek ble godkjent. Ingen av utforskerne sto 350 ruter fra bålet. I [Land.cpp](../../Source/Gardsspill/Kjerne/Land.cpp) velger `VelgUtforsk` en kant de rekker med maten og tiden de har. Den vekter avstand til peket når den velger mellom kantene. Kjent land kan gå lenger enn personen ser ut til å ha gått.
2. **Lang tid uten nytt selv mens kartet vokser.** På frø 1 med pek vokste kartet med 32 486 ruter siste år uten nye meldinger om biomer, steder, undersøkelser, kart eller bøker. På frø 2 uten pek var lengste opphold 113 387 tikk, nesten to år. Andre meldinger og selve avdekkingen av kartet teller ikke i denne målingen.
3. **Et karttips kan bli stående i årevis.** Uten pek på frø 1 var skuta fra dag 13 fortsatt usett etter dag 36. En annen skute fikk tips dag 6, ble sett dag 9 og undersøkt først dag 28. Med pek på frø 3 ble skuta fra dag 17 sett dag 20, men aldri undersøkt. Tips, syn og funn bør vises som tre forskjellige ting.
4. **Samme sted gir flere funn.** På frø 2 uten pek var det ett sted med bier. Dag 6 og 30 ga fire honning hver. Med pek ga tre undersøkelser fire honning og åtte gamle verktøy til sammen. Ingen av de seks bygdene fikk melding om en ferdig bok.
5. **Hjemreisen holdt som regel.** Ved natt pluss 60 tikk var det bare én registrering mer enn 14 ruter fra bålet i løpet av 216 bygdedøgn, på frø 3 uten pek. Ingen av de seks løpene hadde tomt matlager ved måling etter et tikk. Med pek kom det 2, 2 og 0 dødsfall, uten pek 3, 4 og 3. Tallene gjelder hele bygda og sier ikke at utforskingen var årsaken.

## Gjenskaping

Kjernen fra #557 ved `9a4a34bc` med samlegrenen `a15d7e41` flettet inn, tre `184bee12`. Kjør `NyVerden(frø,41)` med frø 1–3 i 36 døgn à 5 400 tikk. Starten var 1 793 kjente ruter i alle seks løp. Gi de to første voksne i folk-listen utforsking hver morgen og resten fiske. Sjekk hver 100. tikk om en ny voksen må overta. Det manglet to fullt besatte utforskerjobber i til sammen 55 av 1 166 400 tikk.

I forsøket med pek får den første `GiOppgave` 350 ruter øst for bålet og den andre 350 vest, samme y som bålet, hver morgen så lenge den aktuelle målruten er ukjent. Kontrollene får bare yrket. Ingen ekstra varer eller avdekking. Les hendelser etter hvert tikk og tøm listen. Mål avstand som største forskjell i x eller y. Oppholdet inkluderer tiden før første og etter siste utforskingsmelding. Dette er kjerneløp med spillerens ordre, uten skjermprøve i Unreal.
