# Slik lagres en bygd

Gjelder 0.9 på `22a3a6ed`. Skal du koble inn en regel, legg den i [Deler.cpp](../Source/Gardsspill/Kjerne/Deler.cpp). [Fremgangsmåten](#legg-til-en-del) står nederst.

## Hvilket versjonstall gjelder?

| Lag | Skrives nå | Hvor tallet brukes |
| --- | --- | --- |
| Filen på disk | `TOWNSAVE 1` | [Arkiv.h](../Source/Gardsspill/Kjerne/Arkiv.h) og [Arkiv.cpp](../Source/Gardsspill/Kjerne/Arkiv.cpp). Hodet angir navn, lengde og kontrollsum for hver arkivdel. [Lagring.cpp](../Source/Gardsspill/Lagring.cpp) legger selve bygda i `bygd` og tar med `tall` hvis funksjonen `Tall` er satt. |
| Selve bygda | `GARD17` | [Bygd.cpp](../Source/Gardsspill/Kjerne/Bygd.cpp), fra `VERSJON` til `Bygd::Last`. Nummeret økes én gang per spillutgave, også når bare navngitte deler er nye. Dermed kan eldre spill vise at bygda er fra en nyere utgave. |
| Én regel i bygda | `DEL navn 1 lengde innhold` | [Deler.h](../Source/Gardsspill/Kjerne/Deler.h) og `Deler::Alle()`. Hver rad har eget versjonstall. En ny rad trenger ingen egen økning av GARD-nummeret. |
| Innholdet i en del | Avhenger av modulen | For eksempel skriver `DEL STIER 1` et kart med innvendig versjon **2**. [Sti.cpp](../Source/Gardsspill/Kjerne/Sti.cpp) leser også versjon 1, sjekker det gamle feltet `fersk` og regner om slitasjen. |

`Bygd::Lagre()` skriver grunnfeltene, så `BYER`, ferdene, `LIV` og ved kart med `ramme` også `LANGT`. Deretter kommer de navngitte delene og til slutt `SUM <kontrollsum> KNAUS SLUTT`. Summen dekker bygda fram til `SUM`. `BYER`, `LIV` og `LANGT` har faste plasser uten eget DEL-nummer.

## Alle 22 deler i leserekkefølge

«Alltid» gjelder når spillet skriver. Når en del mangler ved lasting, kalles aldri leseren for den delen. Verdiene kommer da fra en ny `Bygd` og omregningene i `Last`. Se også [startverdiene i Bygd.h](../Source/Gardsspill/Kjerne/Bygd.h).

| Del | Versjon | Skrives når | Innhold og særregler |
| --- | ---: | --- | --- |
| `KRIG` | 1 | Det finnes nabobyer | Slag, hevn, krigsfolk, fanger og branntomter. |
| `FODEBY` | 1 | Noen hjemme eller på ferd har `bynr` ulik null | Personnummer, fødeby og nummer i byen. Uten delen er `bynr` null. |
| `SKOLE` | 1 | Noen hjemme eller på ferd har skolegang eller skoledag å huske | Blant annet dager, lærer, gjøremål og ønsker. |
| `GRUVE` | 1 | Alltid | Regnskap og beholdning for håndverksvarene, smievne, gruver og verksted. |
| `ULV` | 1 | Alltid | Vaktevne, fare og ulver. Fare starter på 100 prosent. |
| `LEGE` | 1 | Alltid | Legeevne, stell og sår hjemme og på ferd. |
| `VANER` | 1 | Det finnes folk hjemme eller ferder | Personnummer og fart. Uten delen kalles `Husker` og `Vis`, og farten settes til 100. |
| `ALLIANSE` | 1 | `!allianser.Tom()` | Tilbud, frist, pakter, bytter, svik og forespørsler. |
| `STIER` | 1 | Kartet har spor | Ruter, slitasje og bruk i dag. Se versjonene over. |
| `DRAP` | 1 | Alltid | Sist hver person så noen, savnede, uvenner og feidetall. Uten delen settes `saaNoen` til bygdens tikk ved lasting. |
| `GRAVPLASS` | 1 | Det finnes gravplasser | Plassering, bredde og høyde. Selve gravene står i `LIV`. |
| `MINNER` | 1 | Alltid | Minnebok og listen `sultet`. |
| `FEBER` | 1 | Alltid | Sykdom hjemme og på ferd, og valget for syke. Standardvalget er `Hjemme`. |
| `MERKET` | 1 | Spilleren har merket noe | Numrene på trær og berg. |
| `MUR` | 1 | `rives` har oppføringer | Numrene på murer og porter som skal rives. |
| `ORKEN` | 1 | `ramme > 0` | Grense for nytt land og feltene `bok` og `tegnet` for ørken. |
| `NIVAA` | 1 | `trinn` har oppføringer | Nivå, byggearbeid, ved, stein og arbeid som gjenstår. Uten delen starter bygningene på nivå 1. |
| `AAND` | 1 | Tilstanden avviker fra `aand::Aand()` | Innflytelse, gravtall og sendte tegn med sak og dag. |
| `NYLAND` | 1 | `ramme > 0` | Antall biomer etter ørken og samme tre felt som i `ORKEN` for hvert av dem. |
| `DODE` | 1 | En dødsteller etter de første seks er positiv | Antall ekstra tellere og verdiene. De første seks står i `LIV`. |
| `VILLMARK` | 1 | `!villmark.Tom()` | Felt med sankesteder, bod og oppføringer i `kropper`. |
| `TEGN` | 1 | Tegnboka har oppføringer | Hvem som tolket tegnet, motiv, tanke, sak, hvem det gjelder, dag og poeng. |

## Når en gammel bygd åpnes

`Bygd::Last` leser GARD2 til GARD17 inn i en midlertidig bygd. Først etter kontrollene og oppdatering av bygda flyttes den inn i spillet. Ved avvisning beholder den eksisterende bygda verdiene sine.

- Før GARD7 bruker leseren 1800 tikk per døgn, natt fra tikk 1400 og tre dager per årstid. Den skalerer dag og natt hver for seg. En GARD2-bygd begynner om våren på dagen den åpnes.
- Før GARD11 er vanskeligheten vanlig. Før GARD12 omgjøres gamle positive bekjentskaper mellom folk i bygda med `FraKjent`.
- Fra GARD13 leses `LIV`, fra GARD14 også listen `dratt`. Før GARD15 får eldre boliger `husbygg::Gammelt()` med fire senger.
- Fra GARD16 kreves `BYER` og riktig kontrollsum. Eldre bygder med `ramme` får naboer ved lasting.
- Uten `ORKEN` og `NYLAND` bruker kart med `ramme` grensen fra `Nyttfra()` for ørken og senere biomer. Slik unngår spillet å legge et nytt biom tett inntil kjent land.
- Sluttmerket avgjør om gamle kart må ryddes. Uten noe merke før `SLUTT` kjøres `Luft`, `Bredd` og `Samle`. Etter `LUFT` gjenstår de to siste, etter `BREDD` bare `Samle`, og etter `KNAUS` ingen.

### Hva avvises?

`Deler::Les` tar først inn alle DEL-blokkene i en tabell. Rekkefølgen i filen er fri. Leserne kalles deretter i rekkefølgen i `Deler::Alle()`. Hvert navn må være kjent og forekomme høyst én gang. Versjonen må være minst 1 og høyst radens versjon.

Lengden er antall byte i innholdet, inkludert eventuelle avsluttende mellomrom fra skriveren. Etter lengden forventes ett vanlig mellomrom før innholdet. Leserens grense er 0 til 100 000 000 byte per del. Avkortet innhold, feil fra delens leser eller annet enn blanktegn igjen i delens strøm gir avvisning. Et ukjent DEL-navn med kjent GARD-nummer gjør at `Bygd::Last` feiler. Meldingen om nyere utgave i `FLagring` bygger på arkivformatet eller GARD-nummeret.

## Legg til en del

1. Gi feltene i `Bygd` startverdier som også fungerer i gamle bygder. Nullstill dem ved ny start. Ta med alle felt som påvirker fortsettelsen.
2. Velg et ledig navn i store bokstaver uten mellomrom. Unngå `DEL`. Behold navnet etter utgivelse. Legg raden i `Deler::Alle()` etter delene den trenger. Her er den eksisterende raden for stier.

```cpp
{"STIER", 1, [](const Bygd& g) { return g.stier.Antall() > 0; }, [](const Bygd& g, std::ostream& o) { sti::Skriv(o, g.stier); }, [](Bygd& g, std::istream& i, int) { return sti::Les(i, g.stier); }},
```

3. La `med` returnere sann med mindre utelatelse gir nøyaktig samme fortsettelse. Skriv bare innholdet. `Deler::Skriv` legger til navn, versjon og lengde.
4. Sjekk grenser, duplikater og henvisninger i leseren. Øk delens versjon når delens format endres, og bruk versjonen fra filen til å lese eldre innhold med riktige startverdier. [deler_test.cpp](../Tester/deler_test.cpp) viser dette med en egen prøvetabell der SKOLE har to versjoner.
5. Prøv en gammel bygd uten delen, en ny med delen og en skadet del. Sjekk både ny lagring rett etter lasting og lik utvikling videre. [lagring_test.cpp](../Tester/lagring_test.cpp) bruker [bygder fra GARD2 til GARD16](../Tester/lagringer/README.md), kontrollerer vareregnskapet og sammenligner et døgn etter ny lasting.
