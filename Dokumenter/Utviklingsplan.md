# Utviklingsplan

Plan for det Mathias har bestilt. Navn på felter, funksjoner og figurer står i [Kontrakt.md](Kontrakt.md). Planen ble skrevet om 23. desember om kvelden, da Mathias bestilte utforsking, flere jobber, arbeidsplasser, husutbygging, lengre dager, dypere karakterer og ryddigere UI. Beskrivelsen av ferdige oppgaver finnes i historikken til denne filen.

## Målet med spillet

Med ordene til Mathias (24. desember): «basically bygg en by, overlev, ta over verden eller skap allianser osv. alle innebyggerne lever dynamiske liv».

- **Spilleren er byens ånd.** «Vi er byens ånd, altså innebyggerne har det endelig valge.» Det gjelder alle systemer.
- **Samfunnet vokser fram.** «Tenk at samfunnet og byen skal utvikles mens den er der.» Et system dukker opp når byen trenger det, etter størrelse og hendelser. Politi kommer ikke før det finnes kriminalitet.
- **Et livssimulerende spill med dype regler.** «Tenk stardew valley men med sykt avanserte mekanismer i bakgrunn.» Med åpen krig, forbrytelser, politi, dommere og fengsler, og en styreform som kan endre seg over tid.
- Koordinatorens tolkning: ingen fast slutt, spilleren velger veien.

**Rekkefølgen:** utgave 4, så utgave 5 (gruve og smie, andre byer, mord og resten som er i gang), så krig og allianser, så styreform og lov og rett. Deretter de fem Mathias sa ja til 24. desember, som er til senere: minner og rykter, byens historie, livsdrømmer, familier med makt, og egne skikker. Høydeforskjeller og oppgradering av flere bygninger står der de er planlagt. **Ingen begynner på styreform, lov og rett eller de fem før koordinatoren sier fra.** Tråden «Ordne godkjente idéer i utgaver» bestemmer rekkefølgen etter utgave 5 og finner idéer som er like. Planteamet eier denne filen, fordeler arbeidet og slår sammen.

## Retning

Mathias ser for seg et spill med elementer fra Minecraft, Stardew Valley, Banished og Stonehearth: en verden som blir til når man utforsker, forråd som teller, folk man blir glad i, og en bygd man former selv. Vi kopierer ikke grafikk, navn eller figurer derfra.

**Mer Banished enn Stardew Valley, men med dype karakterer** (Mathias, 23. desember). Knapphet, arbeidsplasser, frakt og planlegging går foran koselige småting. Folk skal være noen man kjenner, og hvem de er, skal virkelig bety noe for arbeidet og valgene deres.

**Folkene styrer livene sine selv** (Mathias, 24. desember): «NPC gjør dette dynamisk, spiller skal ha lite kontroll i hvordan livene til folkene utvikler seg, det eneste de kan overstyre er jobben». Dette går foran eldre tekst i planen og i de godkjente idéene. Skjermen skal fortsatt vise behov, humør, venner og grunner, men ingen knapper for å sove, spise, prate, gå et sted eller holde folk fra hverandre. Spilleren former bygda med jobber, bygninger, mat, veier og hytter. Valg som gjelder hele bygda, som matrasjoner, handel og alarm ved angrep, er fortsatt spillerens.

## Oversikt

**Ferdig og slått sammen:** klikk på folk og større lager (P1), lagerstrek og kartkant (O1), tryggere meny (O2), figurer (F1), vinterbilder og omriss (F2), vinterregler (R1), familieregler (R2, R3), replikker (C2), kart på 144 x 102 i reglene (B1, B2), bakkebilder (B3), vinteren på skjermen (S1), lyd, og en fast prøve med en tenkt spiller.

| Oppgave | Hva | Gren | Venter på | Hvem |
| --- | --- | --- | --- | --- |
| **S2** | Familier og nye figurer på skjermen | `familie-paa-skjermen` | ferdig, PR 25 | utvikler på PC-en |
| **R5** | Ingen skal bli stengt inne av hus | `ikke-steng-inne` | ferdig, PR 28 | Claude i skyen |
| **R4** | Sultne folk kan avbryte arbeidet for å spise | `spis-foerst` | ferdig, PR 32 | samme som R5 |
| **T1** | Lengre dager og år | `claude/project-thread-m8f77i` | ferdig, PR 41 | balanseteamet |
| **O3** | Nye mål før vinteren, og selvtesten tåler lengre dager | `maal` | ferdig, PR 51 | utvikler på PC-en |
| **T2** | Utviklerverktøy for enklere testing, **høy prioritet** | `utviklerverktoy` | ferdig, PR 46 og 52 | utvikler på PC-en |
| **L1** | Del skjermkoden i to filer | `del-skjermen` | ferdig, PR 35 | utvikler på PC-en |
| **L2** | Ryddig UI i kategorier | `ryddig-ui` | ferdig, PR 49, 65 og 90. Må prøves med resten i Unreal | egen tråd på PC-en |
| **U1** | Land som lages felt for felt, med nye biomer | `land-i-felt` | ferdig, PR 33 | Claude i skyen (kart) |
| **U2** | Utforsking og voksende verden i reglene | `utforsking` | ferdig, PR 48 | Claude i skyen (kart) |
| **B5** | Bakkebilder og trær for de nye biomene | `nye-biomer` | ferdig, PR 29 | Claude i skyen (bilder) |
| **B4** | Stort, voksende kart på skjermen | `kart-paa-skjermen` | slått sammen, PR 67. Må prøves i Unreal sammen med resten | optimaliseringsteamet, på PC-en |
| **W1** | Arbeidsplasser: sankerhytte, skogvokterhytte og bud | `arbeidsplasser` | ferdig, PR 44 | Claude i skyen (regler) |
| **W2** | Bilder til hyttene, bær og de nye jobbene | `hyttebilder` | ferdig, PR 27 | Claude i skyen (figurer) |
| **W3** | Arbeidsplassene på skjermen | `arbeidsplasser-paa-skjermen` | kan starte nå | utvikler på PC-en |
| **H1** | Husutbygging i reglene | `husutbygging` | K2 | Claude i skyen (regler) |
| **H7** | Trykk på en bygning og oppgrader den, lageret først, bestilt av Mathias. Bygningen ser litt annerledes ut etterpå | `oppgraderinger` | H1 og H3 | regler: balanse. Bilder: figurer. Panel: skjerm |
| **E8** | Flere avlinger, og ferdigheter i jobben som gir fordeler, som raskere vanning, bedre kvalitet og mer av hver plante. Bestilt av Mathias. Folk velger bonusene selv. Bygger på C74 og C94. `Folk::evne` og `Person::ferdighet` må være ett sett først | `avlinger-og-ferdigheter` | 0.9 er låst. Avtal med behovstråden, som lager jobblisten med hva folk liker og er flinke til | klar til 0.10 |
| **E9** | Stier som blir til der folk går mye, og gror igjen når de ikke brukes. Bestilt av Mathias | `stier` | ingen | ferdig i 0.9 |
| **U11** | Høydeforskjeller: platåer med klippekant, trapper, ramper, foss og hule. Godkjent av Mathias 24. desember. Små trinn: høyde i kartet, gange og rampe, bygging, tåke og utsikt, så forsvar. Gamle bygder forblir flate, og folk bak en klippekant må kunne ses. Skisser i `ideer/hoyder/` i prosjektmappen | `hoyder` | etter utgave 5 | regler: kart. Klipper: figurer, i samme berg som bergknausene. **Ikke start ennå** |
| **H2** | Bilder av alle husdelene | `husbilder` | ferdig, PR 30 | Claude i skyen (figurer) |
| **H3** | Husutbygging på skjermen | `husutbygging-paa-skjermen` | H1, H2 og W3 | utvikler på PC-en |
| **K1** | Hvem folk er: personlighet, humør, ferdigheter og livshistorie i egen modul | `person` | ferdig, PR 31 | Claude i skyen |
| **K2** | Karakterene koblet inn i bygda | `person-i-bygda` | del 1 er inne, PR 103. Del 2 er fart, kraft og vaner | Claude i skyen (behov) |
| **K3** | Personkortet på skjermen | `personkort` | PR 108 | Claude i skyen (behov) |
| **F1** | Død av alder, sult og kulde, med grav og sorg | `liv-og-doed` | første del ferdig, PR 39. Koblingen kommer etter K12 og K2 | Claude i skyen (regler) |
| **F2** | Graver, sorg og varsler på skjermen | `graver` | F1 og L2 | utvikler på PC-en |
| **F3** | Sykdom, urter og legehytte | `sykdom` | hytta, legen og sårene er koblet til oppå PR 136 (delen `LEGE`). Feberen (delen `FEBER`) kommer etter PR 251. Urter gjenstår | håndverk (hytta), liv og død (feberen) |
| **F4** | Uvennskap som kan ende i mord, **flyttet fram** | `uvennskap` | modulen er ferdig, PR 55, 56 og 66 (sorg og hevn). Koblingen kommer rett etter F1 | Claude i skyen (regler) |
| **W4** | Gruve, smie og verktøy | `gruve-og-smie` | modulen `Smie` er ferdig, PR 83. Koblingen kommer etter F4 | Claude i skyen (håndverk) |
| **W5** | Ulver, vakt, vakttårn og fakler | `ulver` | modulen er ferdig, PR 86. Koblingen kommer etter W4 | bestemmes senere |
| **D1** | Høner og sauer | `husdyr` | W4 | bestemmes senere |
| **V1** | Uvær, lyn, brann og brønn | `uvaer` | H3 | bestemmes senere |
| **G1** | Stier der folk går mye | `stier` | B4 og U2 | bestemmes senere |
| **E1** | Barna plukker bær og sopp, kokk og jeger | `barna-plukker` | W3 | bestemmes senere |
| **R6** | Matrasjoner når det er lite igjen | `matrasjoner` | modulen er ferdig, PR 82. Kobles sammen med F1 | bestemmes senere |
| **W6** | Steinveier og bruer | `veier-og-bruer` | regler og skjerm er laget oppå PR 136 og PR 295. Ikke bygget i Unreal | «Lag gruve, smie og håndverk» |
| **N1** | Fremmede som vil flytte inn | `fremmede` | K2 og L2 | bestemmes senere |
| **U3** | Ekspedisjoner | `ekspedisjoner` | U2, B4 og K2 | bestemmes senere |
| **U4** | Funn og varer i hvert biom | `biomfunn` | U2 og W3 | bestemmes senere |
| **K4** | Skole og lærer | `skole` | modulen `Skole` er skrevet, og koblingen lages som utkast oppå PR 92 | Claude i skyen (utseende) |
| **P1** | Bygdeboka | `bygdebok` | F2 | bestemmes senere |
| **S3** | Ta vare på flere forrige bygder | `flere-bygder` | ferdig, PR 37 | utvikler på PC-en |
| **B6** | Bakke og trær til blomsterlund, rød kløft, askeland og kjempeskog | `flere-biomer` | ferdig, PR 34 og 36 | Claude i skyen (bilder) |
| **U5** | Rød kløft, askeland og kjempeskog i kartet | `biomer-i-kartet` | ferdig, PR 45 | Claude i skyen (kart) |
| **W7** | Bilder: grav, smie, gruveinngang, vakttårn, fakkel, legehytte og ulv | `bygningsbilder` | ferdig, PR 38 og 40 | Claude i skyen (figurer) |
| **R7** | Raske regler: veifinning og jobbvalg som ikke leter gjennom hele kartet | `raske-regler` | ferdig, PR 42 | optimaliseringsteamet, på PC-en |
| **R8** | Rask tegning, og et bildeark som kan være høyere | `rask-tegning` | ferdig, PR 50 | optimaliseringsteamet, på PC-en |
| **A1** | Utseende som arves, frisyrer og klær, i egen modul | `claude/project-thread-hje77m` | ferdig, PR 43 | Claude i skyen (utseende) |
| **A2** | Utseende og klær koblet inn i bygda og på skjermen | `claude/project-thread-hje77m` | reglene er inne, PR 64. Tegningen er PR 92, og skal bygges i Unreal | Claude i skyen (utseende), prøves på PC-en |
| **A4** | Ansikter av løse deler, og slank, fyldig og rund kropp | `claude/project-thread-03cu0q` | ferdig, PR 57 og 60 | Claude i skyen (figurer) |
| **A3** | Folk som genereres: startfolk, innflyttere, fremmede og folk i andre byer | `claude/project-thread-hje77m` | modulen og koblingen er ferdig, PR 61 og 64 | Claude i skyen (utseende) |
| **R9** | Den tenkte spilleren prøver også det store kartet | `spiller-paa-stort-kart` | ferdig, PR 71 | balanseteamet |
| **M1** | Zoom mot musa, navn med Alt, pek på ting, følg en person, og mål som peker | `mus-og-oversikt` | M2 | «Bygg ryddigere skjerm med kategorier», på PC-en |
| **M2** | Pluss og minus på jobber, hvorfor folk står stille, byggeplassen, og én jobb til flere | `jobber-og-bygg` | kan starte nå | «Bygg ryddigere skjerm med kategorier», på PC-en |
| **M3** | Merk skog for hogst, og tegn opp jorder | `dra-ut-omraader` | U2 og M1 | bestemmes senere |
| **S4** | Forsidemeny, lagring med flere navngitte bygder, og versjonshistorikk | `forsidemeny` | ferdig, PR 89. Må prøves med resten i Unreal | «Lag forsidemeny med lagring», på PC-en |
| **S5** | Statistikk med levende grafer | `statistikk` | ferdig, PR 96 og 116 | «Lag statistikk med levende grafer», i skyen |
| **M4** | Innstillinger og vanskelighet | `nytt-spill-og-valg` | vinteren er laget i reglene, PR 84. Valget på forsiden kan lages nå | «Lag forsidemeny med lagring», og tallene fra balanseteamet |
| **T3** | Natta går fort når alle sover | `rask-natt` | T1 og L2 | utvikler på PC-en |
| **W8** | Skog med årstider, og soveplasser rundt bålet | `aarstider` | bildene er ferdige, PR 85. Skjermen kan lages nå | Claude i skyen (figurer) |
| **Y1** | Folk har hver sin stemme | `stemmer` | ferdig, PR 47 | lydteamet |
| **K5** | Livsønsker | `livsoensker` | K3 og U3 | bestemmes senere |
| **D2** | Rotter og katt | `rotter-og-katt` | W3. Feberen venter på F3 | bestemmes senere |
| **D3** | Ville hester og hunder | `hest-og-hund` | U3, W5 og D1 | bestemmes senere |
| **E2** | Frukthage | `frukthage` | U2 og K2 | bestemmes senere |
| **E3** | Isfiske | `isfiske` | U2 og F2 | bestemmes senere |
| **N2** | Andre byer med eget liv: modul som vokser og krymper av seg selv | `claude/project-thread-l0repx` | ferdig, PR 53. Byer i alle retninger, PR 58 | Claude i skyen (andre byer) |
| **N3** | Andre byer koblet inn i verdenen og lagringen, med forhold og handel i reglene | `byer-i-bygda` | bygges nå | Claude i skyen (andre byer) |
| **N4** | Andre byer på kartet, og panel for handel | `byer-paa-kartet` | ferdig i egne filer, PR 94. Koblingen venter på N3 | Claude i skyen (andre byer) |
| **N5** | Angrep og krig på kartet, med brann og plyndring | `krig` | modulen er ferdig, PR 63 og 69. Koblingen venter på N4 og W5, ikke på W9 | Claude i skyen (andre byer) |
| **U6** | Tåke i to trinn: ukjent land, og land man ikke ser akkurat nå | `taake-i-to-trinn` | reglene er inne, PR 93. Skjermen gjenstår | Claude i skyen (kart) |
| **U8** | Verden så stor at man kan dra kameraet i fem minutter én vei | `stor-verden` | reglene er inne, PR 93. Skjermen gjenstår | Claude i skyen (kart) |
| **U9** | Biomer som følger klimaet, laget prosedyremessig | `klimabiomer` | reglene er klare, PR 109 | Claude i skyen (kart) |
| **B7** | Trær og malm skal ikke stå oppå hverandre, meldt av Mathias | patch fra karttråden | ferdig på samlegrenen. Må prøves i Unreal | Claude i skyen (kart), og optimaliseringsteamet |
| **U7** | Båt og seilas til øyer | `oyer` | U3 og U4 | bestemmes senere |
| **W9** | Mur og port | `mur-og-port` | W5 | bestemmes senere |
| **K6** | Flere trekk: 34 godkjente idéer om personlighet | `trekk` | de ti første er i modulen, PR 59. Merkes i spillet med K2 | Claude i skyen (regler) |
| **K7** | Kjærlighet og bryllup | `kjaerlighet` | K2 og K3 | bestemmes senere |
| **K8** | Vennskap og uvennskap | `vennskap` | K2 og K3 | bestemmes senere |
| **K9** | Alderdom, sorg og minner | `minner` | F2 og K3 | bestemmes senere |
| **E4** | Kjøkken og matlagring | `kjokken` | E1 | bestemmes senere |
| **V2** | Levende natur | `levende-natur` | R8 og B4 | Claude i skyen (figurer) |
| **F6** | Mord og etterforskning | `etterforskning` | modulen er ferdig, PR 74. Kobles sammen med F4 | bestemmes senere |
| **K10** | Barndom og oppvekst | `barndom` | K3 og K4 | bestemmes senere |
| **K11** | Oppdagelser og kunnskap | `kunnskap` | K4 og P1 | bestemmes senere |
| **K12** | Behov, vennskap og uvennskap for alle, bestilt av Mathias | `Behov`-modulen først, så koblingen sammen med K2 | ferdig, PR 79 og 103 | «Gi folk behov og vennskap», i skyen |
| **E5** | Åker og jord | `aaker-og-jord` | M3 og balanseteamet | bestemmes senere |
| **E6** | Fiske, jakt og sanking | `fiske-og-jakt` | E1 og U4 | bestemmes senere |
| **W10** | Farlige og plagsomme dyr | `plagsomme-dyr` | W5 | bestemmes senere |
| **W11** | Håndverk | `haandverk` | W4 og U4 | bestemmes senere |
| **W12** | Vakt og forsvar | `vakt-og-forsvar` | W5 og W9 | bestemmes senere |
| **F5** | Sykdom og ulykker | `ulykker` | F3 | bestemmes senere |
| **D4** | Dyrehold | `dyrehold` | D1 | bestemmes senere |
| **D5** | Arbeidsdyr | `arbeidsdyr` | D3 | bestemmes senere |
| **H4** | Langhuset | `langhus` | H3 | bestemmes senere |
| **H5** | Når bygda blir by | `by` | H3 og W6 | bestemmes senere |
| **N6** | Mer handel og samarbeid med andre byer | `byhandel` | N4 | bestemmes senere |
| **N7** | Folk i krig | `folk-i-krig` | modulen er inne, PR 107. Koblingen venter på N5 | Claude i skyen (andre byer) |
| **U10** | Livet på sjøen | `sjoen` | U7 | bestemmes senere |
| **V3** | Vær og naturkrefter: 22 godkjente idéer | `naturkrefter` | V1 og F1 | bestemmes senere |
| **H6** | Hus og hjem: 17 godkjente idéer | `hus-og-hjem` | H3 | bestemmes senere |
| **F7** | Når maten tar slutt: 12 godkjente idéer | `hungersnoed` | F2 og R6 | bestemmes senere |
| **V4** | Naturen i balanse: 12 godkjente idéer | `natur-i-balanse` | V2 og W5 | bestemmes senere |
| **K13** | Slekter og ry: 12 godkjente idéer | `slekter` | K3 og F1 | bestemmes senere |
| **E7** | Uvanlige yrker: 12 godkjente idéer | `uvanlige-yrker` | K2 og W3 | bestemmes senere |
| **K14** | Makt og opprør: 12 godkjente idéer | `makt-og-opproer` | K8 | bestemmes senere |
| **K15** | Rykter, løgner og spioner: 12 godkjente idéer | `rykter` | K8 og N4 | bestemmes senere |
| **V5** | Når det brenner: 12 godkjente idéer | `naar-det-brenner` | V1 | bestemmes senere |
| **F8** | Rett og straff: 12 godkjente idéer | `rett-og-straff` | F6 | bestemmes senere |
| **N8** | Nye folk i bygda: 12 godkjente idéer | `nye-folk` | N1 | bestemmes senere |
| **W13** | Smedens arbeid: 12 godkjente idéer | `smedens-arbeid` | W4 | bestemmes senere |
| **C1** | Regelprøver som kjører av seg selv på GitHub | `codex/regelproever` | ferdig, PR 54 | **Codex** |
| **C3** | Prøve som finner norsk i spillteksten | `codex/spilltekst` | ferdig, PR 68 | **Codex** |
| **C4** | Prøve som laster gamle lagringer | `codex/gamle-lagringer` | ferdig, PR 70 | **Codex** |
| **C5** | Sjekk av at alle bilder koden bruker, finnes | `codex/bildenavn` | ferdig, PR 73 | **Codex** |
| **C6** | Prøve som laster ødelagte lagringer | `codex/oedelagte-lagringer` | C4 | **Codex** |
| **C7** | Prøve av teksten i «What's new» | `codex/versjonstekst` | S4 | **Codex** |

### Neste utgaver

Mathias sa 23. desember at ting kommer til å endre seg når han har fått spilt. Derfor går det som alt er bygget, foran nye regler: **koble det inn, gjør det synlig, og gi ham det å spille.** Hver utgave har noen få nyheter. Tall som kan tenkes endret, ligger som navngitte tall øverst i filen, så de er lette å skru på.

| Utgave | Det Mathias merker | Oppgaver |
| --- | --- | --- |
| **1, den neste** | Lengre dager og år. Sankerhytte, skogvokterhytte og bud, i en ryddig byggemeny. Kartet vokser når folk utforsker. Trær og malm står ikke oppå hverandre. Spillet går raskere, og folk har stemmer | O3, T1, R8, W1, W2, W3, L2, B7, Y1, T2, U2, B4 |
| **2** | Forsidemeny, flere lagrede bygder, versjonshistorikk, innstillinger, statistikk med grafer, og lyd i hvert landskap. Ligger i `Ferdig` | S4, S5, W3, lyd |
| **3** | Nye folk laget av løse deler, dyr og løv. Den store verdenen med tåke. Jobber med pluss og minus, zoom mot musa og pek på ting. Skjermene følger stilguiden | A2, V2, U6, U8, M2, M1 (PR 139) |
| **4** | Klær og alder, folk som viser hva de gjør når de dekker behovene sine, og hus av deler. Dødsfall og matrasjoner med varsler man kan klikke på. Hus som bygges ut. Valg av vanskelighet. Personkortet | A5, K12, F1, F2, R6, H1, H3, M4, K3 |
| **5** | Gruve og smie. Andre byer, reisende og handelsfolk. Folk jobber etter hvem de er | W4, W5, N3, N4, K2 |
| **6** | Uvennskap som kan ende i mord. Angrep og krig. Skolen | F4, F6, N5, K4 |
| **Senere** | De store grepene Mathias godkjente 24. desember, se under | se under |

### Først ferdig, så nytt

Koordinatoren foreslo 24. desember at det som er laget, gjøres ferdig før nye systemer, og at færre team jobber samtidig. **Ingen begynner på nye systemer før alt dette kan spilles:** hus med utbygging, klær og alder, behov, dødsfall og matrasjoner, vanskelighet, personkortet, gruve og smie, andre byer, mord, krig og skole.

- Et team uten arbeid på listen hjelper den som står først: prøver, ser over pull requester, retter feil eller lager bildene som mangler. Finnes det ikke noe slikt, venter det.
- «Kan spilles» betyr at det er på samlegrenen, bygget i Unreal, synes på skjermen, og står i «What's new».
- Nye godkjente idéer skrives bare opp, så langt `fridag-for-familien`, `det-en-person-etterlater`, `sove-i-hytta` og `hvorfor-gjorde-du-det`.

- Etter hver utgave leses det Mathias sier, før neste utgave låses.
- De godkjente gruppene fra idébanken tas litt etter litt etter utgave 6.

### De store grepene fra 24. desember

Mathias har svart på alle forslagene. 19 nye er godkjent, og 520 korte idéer til, så det er 999 i alt. De korte ligger i [Godkjent-fra-idebanken-2.md](Godkjent-fra-idebanken-2.md) som et lager å hente fra. Disse grepene kommer først når listen i «Først ferdig, så nytt» er spillbar, i denne rekkefølgen:

| Grep | Forslag i panelet | Oppgave | Hva vi tar først |
| --- | --- | --- | --- |
| **Fra leir til by** | `fra-leir-til-by` | H5 | Fire trinn: leir, landsby, by og storby. Hvert trinn krever folk, gode hus og mat til vinteren, og åpner nye bygninger. Dette blir ryggraden i spillet, så nye bygninger får et trinn når de lages |
| **Liv langs veien** | `kro-for-reisende`, `marked-pa-torget`, `handelsbaat` | N1, N6 | Kroa gir reisende en grunn til å stoppe, og nyheter fra andre byer. Så markedsdagen, og så båten. Alt handler med de samme byene som N3 |
| **Mat som må tas vare på** | `torkestativ`, `fugleskremsel` | E4, E5 | Fersk fisk og grønt blir dårlig, tørket mat holder vinteren. Balanseteamet setter tallene |
| **Naturen slår tilbake** | `torke-og-flom` | V3 | Tørke og flom oppå `Vaer`-modulen |
| **Utpost i nytt land** | `utpost-i-nytt-land` | U3 | En liten bosetting som sender hjem varer og trenger mat |
| **Livet i bygda** | `badstue`, `forsvunnet-barn`, `fyrtarn` | K12, K10, U10 | Badstua dekker varme og humør. Leteaksjonen går av seg selv, foreldrene først |

**Skjermen**, også godkjent: `beskjeder-synes-alltid` og `beskjeder-du-kan-klikke` kommer først og hører til utgave 3. Så `like-paneler`, `knapp-til-kartet`, `saker-som-venter` og `byer-i-grupper` hos skjermteamet, `faerre-faner-i-statistikken` hos statistikkteamet, og til slutt `kart-med-forklaring`.

**Sagt nei til**, og skal ikke bygges: bygdefest, bygdemøte, kjempen som sover, fart som går ned når noe er galt, bilde av bygda uten skjerm, velkommen tilbake, årstidskort, piler på varene, lakseåret, hulemalerier, den stille byen, klokketårnet, snøskred, kullmile, og lyd fra riktig sted. **Tipsene til nye spillere er også ute:** «Man trenger ikke støttehjul». `Kjerne/Veiledning.*` kobles ikke inn.

### Køen til hvert team

**Uten avtale med planteamet endrer ingen** `Bygd.*`, `Spill.*`, `Verden.*`, `Flate.*` eller `ark.*`. Alt her er koblinger av det som er laget. Nye moduler venter.

| Team | Nå | Så | Etter det |
| --- | --- | --- | --- |
| Skjerm på PC-en | F2: varsler og dødsfall med PR 115, sammen med `beskjeder-synes-alltid` og `beskjeder-du-kan-klikke` | H3: skjermen til husutbyggingen, med PR 145, og så panelet til H7 | personkortet (PR 108), så de andre godkjente skjermforslagene |
| Forsiden på PC-en | M4: valget av vanskelighet (`vanskelighet`) flettet med utgave 3 | linjer i «What's new» for utgave 4 | hjelper skjermteamet |
| Optimalisering på PC-en | bygge klær, alder, behov og hus i Unreal | måle utgave 4 med 100 folk | `VelgJobb` og `Tatt` i `Bygd.cpp`, uten at bygda endres |
| Utvikler på PC-en | slekten som huskes når noen drar, oppå PR 115 | `Fjern` og hytter som ikke kan nås, uten nytt merke | hjelper med å bygge W4 og N3 i Unreal |
| Testpanelet på PC-en | knapper som gjenskaper feil dypt i spillet | knapper for dødsfall, husutbygging og gruve | hjelper testteamet |
| Test på PC-en | utgave 3 | utgave 4 | utgave 5 |
| Liv og død | det skjermen trenger for F1. De døde skal ikke gjøre lagringen større for alltid (`langtid_test`) | F4 med hevn og etterforskning | mord på skjermen |
| Balanse | H1, PR 145 | H7: reglene for å oppgradere bygninger, lageret først | tall for utgave 4 med dødsfall, rasjoner og hus samlet, så gruve og smie |
| Behov | rette det som finnes i PR 108 og 138 | K2 del 2 som egen pull request, når PR 108 er inne | ser over pull requester |
| Figurer | husene i `Verden.cpp`, og så bilder til H7: lageret i flere trinn | årstider i skogen og levende natur | bilder som mangler for gruve, smie og skole |
| Utseende | rette det PC-en finner i PR 92 | skolen (K4) på skjermen | klær til folk fra andre byer |
| Håndverk | W4 og W5 på skjermen, oppå PR 136 | rette det PC-en finner | ser over pull requester |
| Andre byer | N3 i `Bygd.*` | N4 koblet til kartet | N5: angrep og krig på kartet |
| Kart | de sjeldne stedene (U4 og U7, `5d0eccd`), flettet med utgave 3 når PR 139 er inne, som én pull request | båten er på vent. Hjelper andre byer med veier og steder på kartet | U9 på skjermen |
| Statistikk | feilen Codex fant når to leverer på lager i samme tikk (PR 150). Så slektstreet og livshistorien for hver person, bestilt av Mathias: `Kjerne/Slektsbok.*` og `Slektflate.cpp`, og en liten knapp i `Folkeflate.cpp`, `Spill.h` og `Spill.cpp` | Nabo får vinterlengden, så andre byer tåler hard vinter | ser over pull requester |
| Lyd | nye stemmeprøver som Mathias velger mellom | dyrelydene (PR 140) | lyd til det nye i utgave 4 |
| Codex | prøver grenene som venter på å slås sammen, og skriver bare feil som er gjenskapt: PR 158, 155, 154, 145, 136, 156 og 108 | retter engelsk tekst etter PR 149 når skjermene til utgave 4 er inne | C7 |
| Idéer og forbedringer | se over utgave 3 | se over utgave 4 | ingen nye idéer før listen er spillbar |

### Byoversikten, godkjent av Mathias 24. desember

Mathias: «Ja de ser greie ut, legg dem i utviklingskøen». Skissene ligger i `forbedringer/byoversikt/` i prosjektmappen, med tegnekoden i `kode/c1.py`.

| Fane | Når | Hva |
| --- | --- | --- |
| **Now** | 0.9 | Det som venter på et valg, folk og humør, mat og ved til våren, og naboene. Listen øverst er den samme som `saker-som-venter`. Enkel innflytelse |
| **Chronicle** | 0.10, sammen med bytrinnene | Byens historie år for år, i enkel form. «Town story» fra statistikklisten går inn her |
| **Byens råd** | 0.11, sammen med ledere og lover | Hvem som har makt, hva folk mener, og saken de avgjør. Spilleren kan overtale, men de kan si nei. Fanen må ikke hete «Council», for det er navnet på en styreform |

Grafene blir i Statistics.

### Svar 24. desember, etter samlingen av 0.7

- **Ledige finner på noe selv (`Kjerne/Paafunn.cpp`, 0.8):** beskrivelsen er grei. Bygg på samlegrenen når 0.7 ligger der, ikke på 539ee93, for `Velg` er endret siden: den som venter på at andre åpner veien ut, velger arbeid mens hen venter (`venter`). Kall `FinnPaa` før `f.grunn` settes til slutt. Legg også fram en prøve som viser at bygda ikke går tom oftere enn før.
- **Like paneler:** `mat-og-ved-ett-sted` er i 0.7. Så følger `like-paneler` (abeb48f) og `like-paneler-2` (fe46013), i den rekkefølgen, i 0.8.
- **PR 145:** oppveksten på to år og reglene for oppgradering av lager og hytter venter til balansetråden vet hvorfor bygda går tom oftere. Husutbyggingen til og med 6ccb419 er med i 0.7.

- **Drap (F4) og feber (F3):** ingen av dem trenger et eget GARD-nummer. Vent til O4 er inne, og lagre som egne navngitte deler, `DRAP` og `FEBER`. Da spiller rekkefølgen ingen rolle, og begge kan gå inn i 0.8, drap først. Bytt grunnlag fra PR 163 til samlegrenen, der 163 er med fra 0.7. PC-tråden bygger dem i Unreal før de slås sammen.
- **Åkeren (0.8):** Mathias valgte A, «Rolig åker»: én sammenhengende åker med plogfurer og myk gresskant, og rosa hode bare på moden kål. Forbedringstråden bygger den i egne filer (`Verktoy/aker.js` og `Aakertegn.*`) med små endringer i `Verden.cpp`. Ingen andre endrer tegningen av jorda og planten så lenge. Den må virke om vinteren, og våt og tørr jord må være lett å skille.
- **Andre byer (PR 162), neste inn:** flett samlegrenen inn i grenen. Konfliktene er i `Flate`, `Bygd`, `Menytest`, `Spill`, `Tegning`, `Verden` og tre prøver. Ta ut `dece754` (oppveksten på to år), for den venter på balansetråden. `KnappUnder` 6 og T er holdt av til byene. Slagene (N5) kommer som egen pull request etterpå, så 162 ikke vokser.
- **Ryddingen O4** starter når 162 er inne. **O5** og **O6** kan starte nå, for beskjedene som kan klikkes på, er flettet.
- **Regelmodulene til Codex (C68 til C81):** ingen av dem er gitt til andre. De kobles inn når utgaven deres kommer.
- **Graver på skjermen (0.8):** ferdig i `Gravflate.cpp`, med egen selvtest (`Graver`). Et klikk viser livet til den som ligger der, og det ligger en krans der det første året.
- **Oppgradering av lager og hytter (`oppgrader-lager-og-hytter`, 3eaef04):** skjermen er ferdig, og bildene (PR 208) er inne. Den har PR 145 i seg, og venter derfor på balansetråden.
- **Nye hus og lagre (0.8, godkjent av Mathias):** utseendet lagres som den navngitte delen `UTSEENDE` i `Kjerne/Deler.cpp`, med ett tall per bygning. Mangler den, regnes utseendet ut fra id. Tegningen går inn når `Verden.cpp` er delt (O7). Lampene i `Spill.cpp` tennes bare når varmen er over 0, og er svakere. Lys fra ild og stearinlys, og røyk bare når det fyres.
- **Allianser (`andre-byer/allianser-og-erobring.md`):** trinn 1, allianse med nytt og handel, i 0.9. Trinn 2, hjelp i slag, i 0.9 bare hvis slagene i bygda er inne og prøvd, ellers 0.10. Trinn 3 og 4 kommer sammen med ledere og uro, tidligst 0.11. Slagene kan bruke delen `KRIG` under samme merke som PR 162.

### Hvem gjør hva fra 24. desember kl. 06.30

0.8 gjøres ferdig før 0.9 slås sammen. Nye systemer får egne filer og en egen navngitt del i `Kjerne/Deler.cpp`. `ark.png` endres av én om gangen: kartteamet først, så figurteamet.

| Team | Oppgave | Utgave |
| --- | --- | --- |
| Skjerm | Byoversikten «Now» i `Byflate.cpp`, først uten innflytelse | 0.9 |
| Figurer | Krigstegningen, så fugl, drøm og bål, så mur og port | 0.9 |
| Andre byer | Allianse trinn 1, delen `ALLIANSE` | 0.9 |
| Gruve og smie | PR 136 på nytt, med delene `GRUVE` og `ULV` i stedet for `GARD17` og `GARD18` | 0.9, først inn |
| Optimalisering | Raskere jobbvalg etter `Gjennomgang/jobbvalg.md`. Bare `VelgJobb` og `Tatt` i `Bygd.cpp` | 0.8 eller 0.9 |
| Testpanel | Knapper for angrep, handelsbesøk, brann og graver | 0.8 |
| Forsidemeny | Prøve som åpner lagringer fra 0.5 til 0.7.1, og «What's new» for 0.8 | 0.8 |
| Klikk på folk | Oppgradering av lager og hytter, oppå PR 145 | etter PR 145 |
| Behov | M3, så K2 del 2, så tolkningen av tegnene | 0.8 og 0.9 |
| Liv og død | PR 251 (drap), så feber | etter 0.8 |
| Statistikk | Handel, angrep og hjelpere som egne tall | 0.9 |
| Kart | PR 253, knausene, så regnskog, kildeland og saltslette | 0.8 og videre |
| Balanse | PR 145, så hvordan 0.8 vokser med andre byer og angrep | 0.8 |

### Rydding rett etter 0.7, før de store tingene i 0.8

Utgavene heter det samme som i spillet: utgave 3 er 0.6, utgave 4 er 0.7, utgave 5 er 0.8, utgave 6 er 0.9 og utgave 7 er 0.10.

«Bare husk å bygg/utvikle slik at vi kan enkelt videreutvikle uten at det er et mareritt» (Mathias, 24. desember). `Selvtest.cpp`, `Verden.cpp`, `Spill.*`, `Flate.cpp` og `Bygd.cpp` endres av nesten alle, og det er der grenene kolliderer. Ingen omskriving av alt på én gang. Hvert trinn er én liten pull request, uten nye regler, og `lik_test` og `avtrykk` i `ytelse_test` skal gi det samme før og etter.

| Trinn | Hva | Når | Hvem |
| --- | --- | --- | --- |
| **O4** | Lagringen i navngitte deler: et nytt system får én linje i `Kjerne/Deler.cpp`, og ikke et nytt GARD-nummer. `KRIG` er den første. Oppskriften står i Kontrakt.md | **ferdig**, rett etter PR 162 | planteamet |
| **O5** | Én fil for hver selvtest (`Selvtest<navn>.cpp`), og hjelperne i `Selvtest.inl`. En ny test er en egen fil, én linje i `Prover` i `Selvtest.cpp`, én i `Spill.h` og én i `Tester/skjerm.sh` | **ferdig** | planteamet |
| **O6** | Hendelser og beskjeder i `Hendelsesflate.cpp`. En vanlig hendelse er én linje i tabellen `Vanlig` | **ferdig** | planteamet |
| **O7** | Trærne i `Trebilde.cpp`, tingene i `Tingbilde.cpp` og folkene i `Folkebilde.cpp`. `Verden.cpp` har bakken og rekkefølgen | **ferdig** | planteamet |

Når O4 er inne, får gruve og smie, ulver, vaner, mord og skole hver sin navngitte del i stedet for merkene `GARD17` og oppover. **Andre byer (PR 162) beholder `GARD16`** og går inn først av alt i 0.8.

**Svar til teamene 24. desember kl. 04:**

- **Lagringsmerkene er endret:** andre byer (PR 162) har `GARD16` og går inn etter PR 145. PR 136 har de navngitte delene `GRUVE` og `ULV` i stedet for egne merker.
- **M3 er til 0.8.** PR 108 er erstattet og lukkes når 0.7 er inne. Da kan M3 komme som vanlig pull request oppå samlegrenen.
- **Gravene i lagringen:** «Liv og død» lagrer gamle graver kortere, så `langtid_test` går hundre år (funn fra Codex, C28).
- **Minnene (0.9):** det «andre byer» trenger, er minner som også kan gjelde en by eller en fremmed, og oppslag på hva mange voksne husker. `nabo::By::tillit`, `hat` og `fred` får stå.
- **M3, verktøylinjen:** egen del i lagringen uten merke er riktig, som i U4. Bygg oppå samlegrenen når utgave 4 er inne, for den har PR 163 i seg.
- **Balanse:** husutbyggingen går inn først. Oppveksten og oppgraderingen av lager og hytter kommer som egne pull requester etterpå.
- **Pull requester skriver hvilken sak de løser**, for eksempel «Løser #173».
- **Bergknausene** er til utgave 5.

### Skjermen: hvem som fletter når

Mange grener endrer `Spill.*`, `Flate.cpp` og `Verden.cpp`. Derfor går de inn én om gangen, i denne rekkefølgen. Eieren fletter inn den nyeste samlegrenen selv, PC-en bygger og kjører selvtestene, og så slår planteamet sammen.

1. **Utgave 3** (PR 139): folk, dyr, den store verdenen, M2 og M1.
2. **F1, F2 og personkortet** (PR 163, med PR 108 og 115 i seg): dødsfall og matrasjoner, med varslene på skjermen. Så slekten som huskes (PR 155).
3. **M4** (PR 156), valget av vanskelighet, og tryggere lagring.
4. **Bygg bare der folk kan gå** (PR 154).
5. **Lyd** (PR 140 og 148) og **sjeldne steder** (PR 152).
6. **Husene og kamerakanten** (PR 164), testpanelet (PR 165), snakkebobler som betyr noe, vannkanten og arvet utseende (PR 159). Steinknausene er ikke med.
7. **H1 og H3** (PR 145): husutbygging, med skjermen. Så **H7**, oppgradering av bygninger med lageret først.
8. **Andre byer** (PR 162), så gruve, smie og ulver (PR 136). Slektstreet (PR 161) og husfargene (PR 157) går inn rett etter utgave 4.

Klærne, behovene og statistikken er inne. Punkt 2 til 6 er utgave 4, og husutbyggingen hvis den rekker det.

Er en av dem ikke klar når det er dens tur, går den neste foran. Kjør `Tester/uekte.sh` etter hver fletting. Den finner de fleste byggefeilene på noen sekunder. `Tester/skjerm.sh <mappe>` kjører selvtestene uten Unreal og lagrer skjermbilder.

### Rekkefølgen

| Runde | Hva Mathias får | Oppgaver |
| --- | --- | --- |
| 1 | Utviklerverktøy, familier på skjermen, lengre dager, ingen stengt inne, trygge lagringer | T2, S2, R5, R4, T1, S3, O3, R7 |
| 2 | Arbeidsplasser og frakt, ryddig UI | L1, L2, W1, W2, W3 |
| 3 | Utforsking av ukjent land, løvskog, blomsterlund, kyst og isvidde, roligere gress | U1, U2, U5, B5, B6, B4 |
| 4 | Dype karakterer, utseende som arves, klær, folk som kan dø, mord, og matrasjoner | K1, F1, A1, A4, A2, A3, K2, F4, K3, F2, R6 |
| 5 | Husutbygging, hus som ikke er like, veier og bruer, og fremmede som vil inn | H1, H2, H3, W6, N1 |
| 6 | Gruve, smie og verktøy. Ekspedisjoner, rød kløft, askeland og kjempeskog | W4, U3, U4 |
| 7 | Ulver, vakt og vakttårn. Sykdom, urter og legehytte | W5, F3 |
| 8 | Skole, bygdebok, høner og sauer | K4, P1, D1 |
| 9 | Styring med musa, jobber med pluss og minus, innstillinger, vanskelighet, rask natt, årstider i skogen, soveplasser og stemmer. Disse kan komme tidligere, etter hvert som det de venter på er inne | M1, M2, M3, M4, T3, W8, Y1 |
| 10 | Frukthage, isfiske, rotter og katt, livsønsker, hest og hund | E2, E3, D2, K5, D3 |
| 11 | Uvær og brann, stier, kokk, jeger og bær til barna | V1, G1, E1 |
| 12 | Andre byer med handel, og så angrep og krig. Mur og port, og båt til øyene. Modulen for byene bygges nå, så de kan komme tidligere | N2, N3, N4, U6, W9, N5, U7 |
| 13 | Gruppene fra idébanken, litt etter litt når karakterene er på skjermen. F6 først | F6, F7, F8, K6 til K11, K13 til K15, V3 til V5, H6, E7, N8, W13, E4, E5, E6, V2, W10, W11, W12, F5, D4, D5, H4, H5, N6, N7, U10 |

Rundene viser rekkefølgen for det som kommer etter utgavene over. Det som kan bygges nå, står i køen.

**Rekkefølgen i `Bygd.*`, og merket i lagringen:** alt til og med K12 `GARD12` er inne. Merkene er delt ut slik: F1 med matrasjoner `GARD13` (PR 163), slekten som huskes `GARD14` (PR 155), H1 `GARD15` (PR 145), N3 andre byer `GARD16` (PR 162, etter PR 145), W4 og W5 har delene `GRUVE` og `ULV` (PR 136), K2 del 2 `GARD19`, F4 med hevn `GARD20`, K4 skolen `GARD21` og arbeid for barna `GARD22`. Ingen bruker et annet merke enn sitt eget. **Merkene må komme på samlegrenen i stigende rekkefølge.** Er en senere ferdig før sin tur, bytter planteamet merkene her, og den som skal inn, endrer tallet rett før flettingen. U4 har sin egen del i lagringen og trenger ikke noe merke. Er den første ikke klar, går den neste foran og tar merket. Den som øker merket, legger også en ekte lagring med det forrige merket i `Tester/lagringer/`. Endringer uten nytt merke kan gå imellom. **Den som tar `GARD13`, legger også en kontrollsum til slutt i filen**, og avviser filen når summen ikke stemmer. Da fanges skadde filer på én gang (funn i PR 118). Forsiden viser at lagringen er skadet, og tilbyr den forrige. Bare én om gangen kobles inn.

## Hvem eier hvilke filer

Bare eieren endrer filen. Trenger du noe i en annens fil, skriv det i pull requesten din.

| Filer | Eier |
| --- | --- |
| `Kjerne/Bygd.*` | se rekkefølgen over |
| `Kjerne/Vei.cpp` | optimaliseringsteamet |
| `Kjerne/Utseende.*`, `Kjerne/Drakt.*`, `Verktoy/deler.js`, `Content/Bilder/deler.bin`, `Tester/utseende_test.cpp` (nye), `Verktoy/figurer.js` | A1 |
| `Kjerne/Kart.*`, `Tester/kart_test.cpp` | karttråden: B7, så U6, U8 og U9 |
| `Kjerne/Land.cpp` (ny) | U2 |
| `Kjerne/Arbeidsplass.cpp` (ny) | W1 |
| `Kjerne/Livslop.*`, `Tester/livslop_test.cpp` | F1 |
| `Utvikler.*`, `Kjerne/Juks.*`, `Tester/juks_test.cpp` (nye) | T2. Får også korte kall i `Spill.*` og `Tegn()` i `Tegning.cpp` |
| `Kjerne/Person.*`, `Tester/person_test.cpp` | K6 |
| `Verktoy/ansiktsdeler.js` | A4 |
| `Kjerne/Folkelag.*`, `Kjerne/Katalog.*`, `Content/Bilder/folk.txt`, `Tester/folkelag_test.cpp` | A3. Arbeidsklær til nye jobber skrives i `folk.txt` |
| Egen ny fil for forsiden og lagrede bygder | S4. Eier også hvordan lagringsfiler får navn, listes og slettes |
| `Kjerne/Statistikk.*`, `Tester/statistikk_test.cpp`, `Statistikkflate.cpp` (nye) | S5 |
| `Kjerne/Feide.*`, `Tester/feide_test.cpp` | F4 |
| `Kjerne/Nabo.*`, `Kjerne/Herjing.*`, og prøvene deres | andre byer |
| `Kjerne/Byplan.*`, `Kjerne/Byskjerm.*`, og tegnefilen for byene (nye) | N4 |
| `Kjerne/Hevn.*`, `Tester/hevn_test.cpp` | F4 |
| `Kjerne/Behov.*`, `Kjerne/Dagligliv.cpp`, `Tester/behov_test.cpp` (nye) | K12 |
| `Kjerne/Smie.*`, `Tester/smie_test.cpp` (nye) | W4 |
| `Kjerne/Rasjon.*`, `Tester/rasjon_test.cpp` | R6 |
| `Kjerne/Ulv.*`, `Tester/ulv_test.cpp` | W5 |
| `Kjerne/Innbyggere.cpp`, `Tester/innbyggere_test.cpp` | A2 |
| `Kjerne/Tellere.h` | S5. Den som kobler inn død, drap, handel, krig eller vær, øker tallene der |
| `Kjerne/Arkiv.*`, `Kjerne/Nyheter.*`, `Lagring.*`, `Meny.*`, `Menytest.cpp`, `Content/Bilder/whatsnew.txt` | S4 |
| `Vareflate.cpp` | L2 |
| `Kjerne/Sykdom.*`, `Tester/sykdom_test.cpp` | F3 |
| `Kjerne/Krigsfolk.*`, `Tester/krigsfolk_test.cpp` (nye) | N7 |
| `Kjerne/Steder.*` (ny) | U4 |
| `Kjerne/Veiledning.*`, `Tester/veiledning_test.cpp`, `Sprak.md` | lydteamet |
| W8 i `Verden.cpp`, etter PR 92 | W8, figurteamet |
| `Testdata.*` | T2 |
| `Hytteflate.cpp` (ny) | W3 |
| `Pekeflate.cpp` (ny) | M1 |
| `Folkeflate.cpp` | L2 |
| `Kjerne/Tall.h`, tallene øverst i `Kjerne/Familie.h`, `Tester/spiller_test.cpp` | balanseteamet. Andre får legge til egne nye tall |
| `Spill.*`, `Tegning.cpp`, `Selvtest.cpp` | delt: hold endringene korte, og flett ofte |
| `Flate.cpp`, `Tegnehjelp.h` | L2. Andre kan legge til nye linjer i `Tegnehjelp.h` |
| `Verden.cpp`, `Pensel.*` | R8, så B4 |
| `Verktoy/skog.js`, `kunst.js`, `vinter.js`, `bygninger.js`, `Content/Bilder/ark.*` | W7 (tråden for figurer). Bare én pull request om gangen endrer arket |
| `Verktoy/bakke.js`, `Verktoy/biomtraer.js`, `Content/Bilder/bakke_*.png` | ledig |
| `Lyd.*`, `Kjerne/Klang.*`, `Tester/lyd_test.cpp` | lydteamet |
| `Tester/bygg.sh`, `.github/workflows/regler.yml` (nye) | C1 |
| `Tester/spilltekst.js` (ny) | C3 |
| `Tester/lagring_test.cpp`, `Tester/lagringer/` (nye) | C4 |
| `Tester/bildenavn.js` (ny) | C5 |

**Nye regler i bygda** legges i en egen fil, som `Arbeidsplass.cpp`, som medlemmer av `Bygd`. Endringene i `Bygd.cpp` er korte kall.

**Lagringen** øker med ett for hver oppgave som endrer den, i rekkefølgen over. På grenen nå: `GARD12`. Blir rekkefølgen en annen, bytter dere tall, for merkene må komme på samlegrenen i stigende rekkefølge. Alle eldre merker fra `GARD2` skal fortsatt kunne lastes.

`ark.png` kan ikke flettes. Kommer det konflikt, kjør `node Verktoy/skog.js` på nytt.

**Arket er nesten fullt:** 1821 av 1848 rader er brukt, og resten er skrift. Ingen legger til bilder før R8 lar arket være høyere. Ett høyt ark er valgt framfor to, så alt fortsatt kan sorteres og tegnes i ett kall. R8 kan velge noe annet hvis målingene taler for det.

## Felles krav

- **Samlegrenen er `claude/project-thread-fu2nlc`.** Start fra den, og send pull requesten dit, ikke til `main`. En gren og en pull request per oppgave.
- Planteamet går gjennom pull requestene og slår dem sammen til samlegrenen når prøvene er grønne. `main` står urørt til Mathias har sett på arbeidet.
- Kommentarer og navn på norsk, i samme stil som koden rundt.
- **All tekst i spillet er på engelsk:** menyer, jobber, varer, bygninger, biomnavn, beskjeder, replikker, grunner, livshistorier og karakterark, også når teksten lages i `Kjerne/`. Skissene i panelet har norsk tekst, så oversett den.
- Navn på biomene: Forest, Meadow, Mountains, Marsh, Flower Grove, Coast, Ice Plains, Red Canyon, Ashlands og Giant Forest.
- Regelkoden i `Kjerne` bruker ikke noe fra Unreal. Den bygges og prøves på Linux:
  `g++ -std=c++20 -O2 -pthread Tester/folk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/folk && /tmp/folk`
- Alle prøvene i `Tester/` skal være grønne på samlegrenen. `spiller_test` tar noen minutter.
- Bildene tegnes med `node Verktoy/skog.js`, som også er prøvd på Linux.
- Forbedringsteamet har laget et verktøy som kjører spillets tegnekode og selvtest på Linux: `/mnt/project-files/forbedringer/tegneverktoy/LES.md`. Bruk det gjerne til å se på bilder underveis. Det erstatter ikke prøving i Unreal.
- **Lyd** ligger klar for krig, brann, sorg, gruve, smie, forside, dyr og uvær. Tabellen i [Lyd.md](Lyd.md) sier hvilket kall S4, N5, F2, W4, W5, V1 og D1 til D5 skal legge inn. Bilder til krig, mur, behov og arbeidsdyr ligger på arket (PR 78).
- **Tekst i spillet** følger [Sprak.md](Sprak.md): samme ord for samme ting overalt.
- **Skjermer** følger [Stilguide.md](Stilguide.md): farger, plasser, knapper og taster. Tastene J, B og F er holdt av til folkelisten, byggemenyen og «følg person».
- MSVC stopper på ting g++ godtar: skriv `!= nullptr` når en peker blir til en `bool`, og ikke la en lokal variabel hete det samme som et medlem.
- Spillet starter på forsiden. Prøver som skal rett inn i bygda, bruker `-Play`.
- Bare PC-en kan bygge Unreal. Skriv i pull requesten hva som ikke er prøvd i selve spillet.

## Retting og balanse

### R7 og R8: raskt nok for en stor verden
Målt av optimaliseringsteamet på PC-en med en prototype på 81 felt.
- **Hele landet holdes levende i flate tabeller.** Vi laster ikke biter inn og ut slik Minecraft gjør, for folk arbeider også utenfor skjermen, og minnet er ikke et problem: 51 MB for hele rammen på 41 x 41 felt. Felt på 48 x 34 ruter brukes bare til å lage og lagre land.
- **Ingen løkke går over hele kartet.** Veifinningen søker utover fra personen og stopper ved målet. Jobbvalg bruker lister per slag. Gjelder også `Herfra`, `Stenger` og `NaermesteUte` fra R5, som R7 bytter til sammenhengende områder.
- **R7** er bare regler: `Bygd.*`, `Vei.cpp`, og korte endringer i `Klang.*` og `Spill.*` der det trengs. Bygda skal bli lik på tallet før og etter.
- **R8** er bare tegning, i `Verden.cpp` og `Pensel.*`. `Skjult()` skal ikke gå gjennom alle ting per person. Skygge regnes om bare rundt endrede trær, og trefigurer slås opp én gang. `Pensel` leser høyden på arket fra bildet i stedet for et fast tall, så arket kan bli høyere. Skriften skal fortsatt finnes gjennom linjene som begynner med # i `ark.txt`, for den flyttes ned når arket vokser.
- R8 viser også hvorfor et hus ikke kan stå der: når `Hindring` sier at det stenger veien, skal rutene være røde og teksten «This would block the way» vises. I dag er rutene grønne.
- **Mål:** under 8,3 ms per bilde nær og på vanlig avstand, 16,7 ms helt zoomet ut. Regler under 1 ms i snitt og 4 ms på det verste, med 81 felt og 30 folk.
- **Nytt slag** i `Slag` må ligge før `Baal`, ellers må listene i `Alle(slag)` bli lengre.
- **Til U2:** omtrent ett av 750 felt kan ikke nås til fots, og det må reglene tåle. Utvid områdene bare for det nye feltet. Lagre bare felt som er kjent, og skriv i bakgrunnen fra en kopi. Å lagre 81 felt tar 130 til 200 ms i dag, og det skjer hver nye dag. `Last()` avviser over 512 x 512 ruter, og det må bli større.

### R9: veien til vann, og balansen på det store kartet
I noen få daler sulter folk det første året fordi veien til vann er stengt av trær og stein. Balanseteamet har undersøkt det: 120 av 150 av de gamle, små dalene har ingen åpen vei til vann på dag 1. På det store kartet (`NyVerden`) har alle 150 det.
- Vi retter ikke den gamle dalen, for den byttes ut. **B4 tar `NyVerden` i bruk for nye bygder, og det skal skje før folk kan dø i spillet** (koblingen av F1).
- `spiller_test` spiller også på `NyVerden`, og tallene settes på nytt om det trengs.

### A1 og A2: utseende som arves, og klær
Bestilt av Mathias 23. desember.
- 100 folk i alle ti stillinger trenger omtrent 1300 rader på arket. Tegn bildene først når de trengs, og kast de eldste. De gamle `f_`-bildene tas ut når A2 er inne. Nye jobber får arbeidstøy i `Arbeidstoy` i `Utseende.cpp`.
- Hud, hår og øyne arves fra foreldrene, så barna ligner på dem. De som er her fra før, og de som flytter inn, får egne farger.
- Folk har egne klær med jobbplagg oppå, vinterklær når det er kaldt, og egne klær for barn. Gamle får grått hår. Bare voksne får jobbplagg.
- Et ferdig bilde settes sammen én gang og legges på arket, så det tegnes like raskt som i dag. **Det trenger plass, så A2 venter på R8.**
- Gamle bygder skal kunne lastes. Folk beholder figuren sin så langt det går, og barn av kjente foreldre får arvede farger.

### A3: folk som genereres
- Mathias, 23. desember kl. 20.47: «Folk skal også genereres».
- Modulen `Kjerne/Folkelag.*` lager hele mennesker fra et frø: navn, kjønn, alder, utseende, klær, trekk, ferdigheter og kort forhistorie, og hele familier når det trengs. Samme frø gir samme folk. Den bruker `Utseende`, `Person` og `Familie`. Barn som fødes i bygda, arver som før.
- Navn skal ikke gjentas i samme bygd, og folk skal være ulike nok til at man kjenner dem igjen.
- Koblingen i `Bygd` tas sammen med A2, i samme lagringsmerke. Gamle bygder beholder folkene sine. K2, N1 og N3 bruker den samme modulen.

### A4: ansikter av løse deler
- Mathias, 23. desember kl. 20.47: «lag heller modeller osv litt som the sims 4». Folk settes sammen av løse deler i stedet for å være ferdig tegnet.
- `Verktoy/ansiktsdeler.js` har fem utgaver av hver del for kvinne, mann og barn. Samme nummer er samme trekk hos alle tre, så det kan arves.
- Tråden for utseende tar delene inn i `deler.js` og `Utseende.*`, og lager rynkene på nytt, siden brynene blir eget lag.

### R5: ingen skal bli stengt inne
- Hus tett i tett kan stenge folk inne, så de sulter med fullt lager. Se `Tester/Feil/innestengt-mellom-hus.md`.
- `KanBygge` skal si nei når bygget gjør at noen, et lager eller et annet hus ikke lenger kan nås fra bålet. Det må gå fort nok til å spørres hvert bilde mens spilleren peker. Et bygg som allerede stenger i en gammel lagring, må folk kunne komme seg ut av: la dem hogge seg mot lageret.
- Gi en grunn skjermen kan vise, for eksempel «This would block the way».
- **Ferdig når:** `spiller_test` uten `Trangt` ikke lenger finner noen som sulter innestengt, og alle prøvene er grønne.

### R4: spis først
- Folk avbryter ikke et arbeid for å spise. Et fiskekast om vinteren tar 440 tikk, og den som er kald, jobber i halv fart og blir sulten dobbelt så fort. Da kan noen bli helt sultne med mat på lageret. Balanseteamet har regnet det ut, men ikke gjenskapt det.
- Lag først en prøve som viser det. La så den som er under `SULT_SPISER`, avbryte og spise når det finnes mat å nå. Arbeid som er gjort på en ting, skal ikke gå tapt hvis det kan unngås, og ingen skal bli gående fram og tilbake.
- **Ferdig når:** den nye prøven og alle de gamle går uten feil.

### T1: lengre dager og år
- Mathias vil at en dag skal vare relativt lenge, så et år tar litt tid. Balanseteamet setter tallene for `DOGN`, `NATT` og `AARSDAGER`, og det som må følge med: sult, vekst, arbeid, ved, oppvekst og hvor ofte nye kommer.
- **Gamle lagringer:** dagen regnes fra `tikk / DOGN`. Endres `DOGN`, havner en gammel bygd på en tidligere dag, og `Last` kan avvise den. Regn om `tikk`, `nullDag` og `sistKom` ved lasting, så dagen og klokkeslettet er som før. Lagre `DOGN` og `AARSDAGER` i filen, så tallene kan endres igjen.
- `Bygd.cpp` eies av R5 og R4 nå. T1 endrer bare `Lagre` og `Last` der.
- Tre hastigheter finnes alt. Er det for lite å gjøre om natten med vanlig fart, foreslå at natten går fortere.
- **Ferdig når:** alle regelprøvene er grønne, også lasting av en bygd fra hvert eldre merke. Slås sammen rett etter S2.

### T2: utviklerverktøy
Mathias vil ha et verktøy som gjør det enklere å teste: sette inn folk, endre ting og så videre.
- All koden ligger i `Utvikler.*`, `Kjerne/Juks.*` og `Tester/juks_test.cpp`. `Bygd.h` får bare linjen `friend struct Juks;`. Andre steder får det bare korte kall: tast og klikk i `Spill.cpp`, og tegning i `Tegn()` i `Tegning.cpp`, ikke i `TegnFlate` eller `TegnVerden`. Da kolliderer det ikke med L1.
- Endre bygda gjennom offentlige funksjoner i `Bygd`, som `NyFolk`, `GiVarer` og `NyTing`, så regnskapet for varer stemmer. `Juks` skal også føre alt i `laget` og `brukt`.
- Er av til vanlig, også i den pakkede utgaven, og slås på med en tast eller et startvalg. Teksten er på engelsk.
- Lag knappene fra en liste, så hver ny oppgave kan legge til sine egne: hopp til årstid, utløs hendelse, avdekk kart, gi sykdom.
- **Ferdig når:** selvtesten prøver hver knapp, og bygda kan lagres og lastes etter hver av dem.

### S3: flere forrige bygder
- I dag er det bare én plass, så «New forest» to ganger sletter den forrige bygda for godt, og knappen sier ikke fra. Ta vare på de fem siste, la spilleren velge i menyen med dag og antall folk, og slett aldri en bygd uten å spørre.

### O3: mål før vinteren, og selvtesten
- Vinduet skal hete «Clockwork Acres», ikke `Gardsspill`. Sett `ProjectDisplayedTitle` i `Config/DefaultGame.ini`.
- «Spare beds and food bring new people» (6 folk) flyttes foran «Store food and wood for winter», og regnes også som ferdig når høsten kommer. Vinterlageret kan tidligst bli ferdig når høsten begynner, men fremdriften vises hele tiden.
- `maalnr` er nytt på skjermen med S2, så rekkefølgen bør endres før Mathias får en utgave. Endre målene i `spiller_test.cpp` samtidig.
- Vedforbruket er doblet. `-Vinter` legger inn 60 ved, øk til 150 hvis den feiler. Ventetidene må tåle dagene fra T1.
- **Ferdig når:** selvtesten går uten feil med alle fire valgene.

### S4: forsidemeny og lagring
- Bestilt av Mathias 23. desember: et ordentlig lagringssystem med «Save» og «Load», og en ordentlig forsidemeny.
- Flere lagrede bygder med navn. Listen viser navn, dag og antall folk. Ingen lagring slettes eller skrives over uten at spilleren får spørsmål. De fem forrige bygdene fra S3 skal fortsatt være der.
- Navn og annet som hører til listen, lagres utenfor teksten fra `Bygd::Lagre()`. Oppgaven trenger da ikke eget `GARD`-merke.
- Dette dekker lagringsdelen av `innstillinger-og-lagringer` i panelet. Resten er M4.

**Versjonshistorikk** (bestilt av Mathias): «What's new» på forsiden. Teksten ligger som data i en egen fil, så hver utgave bare legger til noen linjer. Den fylles ut før hver pakking.

### S5: statistikk med levende grafer
- Bestilt av Mathias 23. desember, etter inspirasjon fra Factorio: grafer over alt som kan telles.
- Egen modul som bare leser bygda etter hvert `Tikk()`. `Bygd.*` røres ikke. Den skal ikke endre reglene eller bruke `Slump()`.
- Historikken legges etter `SLUTT` i lagringsfilen. Mangler den, starter grafene tomme. Den må ha en fast øvre grense, så filen ikke vokser i det uendelige. S4 må ta med hele filen når den kopierer eller gir nytt navn.
- Skjermdelen flettes etter O3 og S4, fordi alle tre endrer `Spill.*` og `Flate.cpp`.

### B7: trær og malm oppå hverandre
- Ingen trær i de åtte rutene rundt en stein, ingen steiner side ved side, og ingen plantede trær inntil stein. Gjelder den gamle dalen, startkartet og feltene utenfor.
- I `Verden.cpp` skal et tre foran en stein bli delvis gjennomsiktig, slik det alt blir foran jorder og tomter. Det hjelper også gamle bygder. Styrken må sees på skjermen.

## Verden som vokser

Mathias: «et kart som er stort og generer nye biomes ved å kunne explore», og «ikke blindt kopier hvordan minecraft har gjort det. Undersøk hva som er best for spillet». Undersøkelsen til karttråden ligger i `/mnt/project-files/kart/land-som-vokser.md`.

**Optimaliseringsteamet undersøker nå hvilken løsning som passer best.** Tallene under er et utgangspunkt, ikke avgjort. U1 kan lages nå, fordi terrenget bare er en funksjon av frø og sted. Hvordan landet deles, holdes i minnet, lagres og tegnes, avgjøres før U2 og B4.

**Verden må bli mye større (Mathias, 23. desember kl. 20.43):** «man skal kunne dra musa 5 minutter i retning nord og f.eks. finne en by». Rammen på 41 x 41 felt gir bare rundt ett minutt, ifølge bytråden. Derfor gjelder dette foran det som står under:

- Verden må bli minst fem ganger så lang hver vei, og flate tabeller for hele rammen holder trolig ikke. Karttråden og optimaliseringsteamet avklarer størrelse, lagring i minnet og fart. Optimaliseringsteamet målte 161 x 161 felt med flate tabeller til 729 MB og 20 ms i verste tikk. **U8:** ett sammenhengende land på rundt 300 x 300 felt, der reglene lagrer landet i sider som bare finnes der det er laget land. Karttråden prøver dette nå.
- B4 kan slås sammen før U8, med 41 x 41 felt.
- Kameraet skal kunne dras fritt over ukjent land. B4 skal ikke stoppe det ved kanten av det kjente.
- Byene må ligge spredt over hele den nye verdenen, også langt ute.

**Utgangspunktet:**
- Land lages i **felt på 48 x 34 ruter**, fra frøet og feltets plass, når noen kommer nær. Rekkefølgen har ingenting å si.
- Verden ligger i en fast ramme på **41 x 41 felt (1968 x 1394 ruter)**, med startområdet på 3 x 3 felt i midten. Det er omtrent 20 felt til hver side. Ingen koordinater flyttes når landet vokser. I praksis når man ikke enden. Rammen lagres i filen, så den kan gjøres større senere.
- Bare felt som finnes, koster tid og plass i filen. Derfor kan ingen regler eller tegning gå over hele rammen.
- **Tåke:** ved start ser man bare området rundt bålet, omtrent 24 ruter. Resten av startområdet finnes, men er ukjent. Folk avdekker land rundt seg når de går. Ukjent land er stengt for andre enn den som utforsker.
- **Å utforske:** en egen jobb, Explore. Klikk en person og så i tåken, eller velg jobben, så går personen til nærmeste kant av det kjente og videre. Utforskeren går hjem i tide til mat og seng, så rekkevidden er omtrent en halv dagsreise. Nye hus lenger ute gjør at man når lenger.
- **Biomene lenger ute**, alle godkjent av Mathias: blomsterlunden først, som et trygt funn, så kysten, så isvidda og den røde kløften, og kjempeskogen og askelandet ytterst. Jo lenger ut, desto farligere og mer verdt.

Skisser: `/mnt/project-files/ideer/utforsking/` for tåken og verdenskartet, og `ideer/biomer/biom-*.jpg` for biomene. Teksten i panelet sier hva hvert biom har.

### U1: land i felt (ferdig)
- `LagFelt(fro, fx, fy)` i `Kjerne/Kart.*`, uten `Bygd.h`. Startområdet lages som i dag, og feltene utenfor passer til det.
- Biomer, elver og passasjer passer sammen over alle kanter, uten rette skjøter. Hvert felt kan nås til fots fra naboene, om nødvendig ved å hogge.
- `enum class Biom : int { Skog, Eng, Fjell, Myr, Lauvskog, Kyst, Tundra, Blomst, Kloft, Aske, Kjempe };` Nye legges alltid til sist. `Tundra` er isvidda i panelet. Lauvskog, Kyst, Tundra og Blomst skal være på plass i første pull request. De tre siste kan komme etterpå.
- **Ferdig når:** prøven viser at samme felt blir likt i enhver rekkefølge, at kantene passer på mange hundre felt, og at et bilde av 11 x 11 felt ligger i pull requesten.

### U2: utforsking i reglene
- Rammen, tåken, `bool Kjent(int x, int y) const`, `Jobb::Utforsk`, nye felt som lages når noen er omtrent 20 ruter unna, og `Hendelse::Land` med biomet når et nytt biom blir sett.
- Lagre frøet og bare feltene som finnes, med rutene deres, så gamle bygder ikke endres når kartkoden endres. **`GARD5` lagrer biom og vadested som ett tall med `BIOMER` lik 4.** Les det slik også etter at det er flere biomer. `GARD5` har ikke frøet, så de bygdene vokser ikke.
- **Fart:** `Vandre` skal ikke nullstille hele rammen hver gang, og skal stoppe ved en grense. Bare mat, seng og lager kan letes etter uten grense. Hold lister over strender, trær, åkrer og stubber per felt. Høyst noen få folk velger ny jobb i samme tikk.
- `Bygd::Herfra`, `Stenger` og `NaermesteUte` fra R5 går over hele rammen. Det må de slutte med her.
- **Ferdig når:** 30 folk med 80 åpne felt bruker under 3 ms i snitt per tikk og aldri over 12 ms på Linux, og alle prøvene er grønne.

### B5: roligere gress, og bilder av løvskog, kyst og isvidde (ferdig)
- Navnene på trærne, og hvilke som tegnes i lag, står i pull request 29. `bakke.png` har fortsatt krøllene, så det rolige gresset synes først når B4 bytter bakken.

### B6: flere biomer (kan starte nå)
- `bakke_blomst`, `bakke_kloft`, `bakke_aske` og `bakke_kjempe`, med `_v`, og trær, busker og småting til hvert, laget som i B5. Blomsterlunden først, i egen pull request.
- Følg skissene i `/mnt/project-files/ideer/biomer/`. Vrak, skip, skjelett og andre funn kommer i U4.

### U5: flere biomer i kartet (kan starte nå)
- Legg til Kloft, Aske og Kjempe i `LagFelt`, langt ute. Blomsterlunden er alt med. Feltene som finnes i prøvene, får gjerne endre seg, for ingen bygder bruker dem ennå.

### U3: ekspedisjoner
- Velg et sted på verdenskartet, og send et lag med mat og fakler. De er borte noen dager og kommer hjem med funn, en ny innbygger eller en skade. Hvem man sender, betyr noe. Laget følger reglene i «Liv og død»: varsel før noen dør.

### U4: funn i biomene
- Hvert biom får det som står i panelet: honning og bier, skjell og vrak, moskus og frosset skip, leire, gull og knokler, obsidian, varm jord og varme kilder, krystaller, kjempesopp og fremmede. Hele listen står under hvert biom i panelet. Del opp i én pull request per biom. En ny vare skal ha minst én bruk når den kommer.

### B4: stort, voksende kart på skjermen
- **Skjermen skal aldri gå over hele kartet**, bare over rutene som vises. Det gjelder også skyggekartet, elven, glitteret og `SeEtterEndringer`. Ingen bilder eller lister får ha én plass per rute i hele rammen.
- Bygg det mot `Bygd::Kjent(x, y)`. Den finnes alt og svarer ja for hele kartet til U2 er inne, så B4 kan bli ferdig med `NyVerden` først.
- Kameraet kan dras fritt over ukjent land. Oversiktskartet tegnes av det som er kjent, og kan være grovere enn én piksel per rute.
- Når U2 er inne: klikk i tåken, beskjed om nytt land, og tåken som letter mykt.
- Bakkebildene fra B3 må ha `TA_Wrap` i `Pensel.cpp` for å kunne gjentas. Oppskriften på strand og overganger står nederst i `Verktoy/bakke.js`.
- `KANT` i `Spill.h` sier hvor mange ruter skog som tegnes utenfor kartet, og kameraet stopper der. Sørg for at vannet passer med reglene også utenfor kartkanten; i dag synes en stripe strand øverst og nederst.
- Tegn bakken etter biom med myke overganger, og bytt til vinterbildene om vinteren. Bytt til `NyVerden` i nytt spill.
- Faste ruter i `Spill.cpp` og `Selvtest.cpp`, for eksempel rundt (21, 17), må regnes fra bålet. På det store kartet ligger det et annet sted. Samme feil lå i `spiller_test`.
- Lag oversiktskartet og hjemtasten. Selvtesten har faste steder på det gamle kartet og må finne startstedet selv.
- **Ferdig når:** selvtesten går uten feil på det store kartet og holder kravet om 17 ms per bilde, med bilde av hvert biom.

## Flere jobber og arbeidsplasser

Mathias vil ha vakt, sanker, fisker, tømmerhogger, bonde, smed, byggmester, bud «osv», og bygninger i skogen som en sankerhytte og en skogvokterhytte, der varene fraktes tilbake til bygda.

| Jobb | Hva den gjør | Hva den trenger | Når |
| --- | --- | --- | --- |
| Tømmerhogger, gruvearbeider, fisker, bonde, byggmester | finnes i dag som Chop, Mine, Fish, Farm og Build | | finnes |
| Bud (Courier) | frakter varer fra hyttene og bakken til lageret | utvider Haul | W1 |
| Sanker (Gatherer) | plukker bær og sopp i skogen rundt hytta | sankerhytte og tett skog | W1 |
| Skogvokter (Forester) | hogger gamle trær og planter nye rundt hytta | skogvokterhytte | W1 |
| Utforsker (Explorer) | finner nytt land | ingenting | U2 |
| Smed (Smith) | lager verktøy av malm og ved, så folk jobber raskere | smie, og malm fra fjellet | W4 |
| Kokk (Cook) | lager måltider som metter mer enn råvarene | kjøkken | E1 |
| Jeger (Hunter) | skaffer mat om vinteren | jakthytte, og dyr i skogen | E1 |
| Vakt (Guard) | ser ulvene tidlig og varsler | vakttårn og fakler | W5 |
| Lege (Doctor) | steller syke | legehytte, og urter som sankerne finner | F3 |
| Lærer (Teacher) | underviser barna | skole | K4 |
| Gjeter (Herder) | steller høner og sauer | hønsehus, gjerde og fôr | D1 |

Skisser av hyttene, frakten og jobbene som figurer: `/mnt/project-files/ideer/jobber/`. Tallene i bildene er eksempler.

### W1: arbeidsplasser (første pakke)
- Hytter og plantede trær kan stenge veien. Bruk `Stenger` fra R5.
- En arbeidsplass er en bygning med en slags jobb, plass til noen få arbeidere, en sirkel den virker i, og et lite lager. Lag det generelt, i en tabell, så jakthytte, fiskebrygge, gruve og smie kan bruke det samme.
- **Sankerhytte:** to arbeidere. Gir den nye varen `BAER` (Berries), som er mat. Mengden følger hvor mange trær som står i sirkelen. Ingenting om vinteren.
- **Skogvokterhytte:** to arbeidere. Hogger modne trær og planter nye, så skogen i sirkelen holder seg. Et plantet tre er lite og må vokse før det kan hogges.
- **Bud:** Haul tar også varer fra hyttene, den fulleste først. **Er hytta full, stopper arbeidet**, slik Mathias godkjente i panelet. Hytta viser da at den venter på bud, og arbeiderne får en egen grunn (`Grunn`) på engelsk.
- Gi jobb ved å klikke på personen og så på hytta. Velges jobben i panelet, går personen til nærmeste ledige hytte. `Bygd` sier hvem som jobber hvor.
- `BAER` er en ny vare, så gå gjennom alt som bruker `VARER`, også lagring av gamle bygder og maten i `MatPerDag`, råd og mål. Alt som plukkes, telles i `laget`.
- **Ferdig når:** prøver viser at varene stemmer i regnskapet, at skogen holder seg i fem år rundt en skogvokter, og at arbeidet stopper når hytta er full, og starter igjen når et bud har hentet.

### W6: steinveier og bruer
- Vei legges rute for rute og koster stein. Folk går raskere der, så budene rekker flere turer. Bru gir vei over elven. Veifinningen må ta hensyn til farten. De nedslitte stiene i G1 er fortsatt bare pynt. Reglene er laget, se Kontrakt.md.

### W2: bilder til hytter og jobber (ferdig)
- Navnene, og hvor varene skal ligge på benken, står i pull request 27. Tegnene er `r_kurv`, `r_plante`, `r_kikkert`, `r_ambolt`, `r_gryte`, `r_bue` og `r_skjold`.
- `sankerhytte` og `skogvokterhytte`, 3 x 2 ruter som lageret, med `_v` og med plass til å vise varer utenfor. `plante` for et lite, plantet tre, i to størrelser. `i_4` for bær.
- Ikoner til Gather, Forest og Explore i samme stil som de sju jobbene i dag, og Smith, Cook, Hunt og Guard samtidig, så UI-et kan planlegges.
- **Ferdig når:** `skog.js` går uten feil, og et bilde viser alt sammen i en skog, sommer og vinter.

### W3: arbeidsplassene på skjermen
- Hyttene i byggemenyen fra L2, sirkelen vises når man plasserer eller velger en hytte, med antall trær i den. Panelet på hytta viser arbeidere, varer og om den venter på bud.

## Godkjent i idékontrollpanelet

Mathias godkjente disse 23. desember. Forslagene med bilder ligger i panelet, og det er teksten der som gjelder. Hver oppgave deles i regler, bilder og skjerm når runden nærmer seg.

- **W4, gruve og smie:** en stige fører ned til en gruve i flere nivåer med stein, jern og krystaller. Jo dypere, desto flere fakler og støttebjelker. Smeden gjør jern og ved til bedre økser, hakker og hammere. Folk får verktøyet jobben deres trenger, og den som har det, jobber raskere. Folkene fordeler det selv. Begge er arbeidsplasser fra W1. Første utgave av gruven er en inngang med dybde og regnskap, uten eget kart under bakken.
- **W5, ulver:** noen netter kommer ulver. De holder seg unna lys fra bål og fakler. Er det mørkt, tar de mat og skremmer folk fra arbeidet. En vakt i et vakttårn ser dem tidlig. Angrep kan skade og drepe, se «Liv og død». Første ulvenatt tar de bare mat, så spilleren lærer hva lyset gjør.
- **D1, høner og sauer:** gjerde, hønsehus og en gjeter. Høner gir egg, og sauer gir ull til varme klær. Dyrene må ha fôr, også om vinteren.
- **V1, uvær og brann:** regn vanner jordene. Lyn kan tenne et tak, og folk lager en kjede med bøtter fra brønnen. Ligger brønnen langt unna, kan huset gå tapt.
- **G1, stier:** gresset slites ned der mange går, og gror igjen etter noen dager. Bare til pynt.
- **Roligere gress:** tas i B5 og B4, som likevel bytter ut bakken.
- **Hus som ikke er like:** tas i H2 og H3. Rødt, blått, grønt eller gult tak, noen speilvendt, røyk fra pipa, og lys i vinduene bare om kvelden og natten. Er huset uten ved, er de mørke.
- **Tørr jord** er ferdig med S1, og **barna plukker bær** er E1.

**Godkjent mellom kl. 20.02 og 20.10 samme kveld.** Navnet i parentes er forslaget i panelet:

- **M1, mus og oversikt:** bildet zoomer mot det musa peker på (`zoom-mot-musen`). Hold Alt for navn og jobb over alle (`hold-for-navn`). Pek på hus, jorder, trær, stein og lager og få vite det viktigste (`pek-pa-ting`). Følg en person til man trykker Esc (`folg-person`). Klikk på målet og se nummererte merker der man skal klikke (`mal-peker`).
- **M2, jobber og bygg:** pluss og minus på hver jobb, der den som passer best tar plassen (`antall-i-hver-jobb`). En liste over dem som står stille, med grunn og en knapp som hjelper (`stille-folk`). Panel på byggeplassen med det som mangler, hvem som kommer, og «bygg dette først» (`byggeplass-panel`). Velg flere folk med en firkant eller Shift, og gi dem samme jobb (`velg-flere-folk`). «Bygg først» er en regel og må lagres.
- **M3, dra ut områder:** merk trær og stein som skal tas (`marker-traer`), og tegn opp jorder i valgfri størrelse (`mal-opp-jorder`). Begge må lagres. Jorder er i dag alltid 3 x 2 ruter, også i eldre lagringer. Et stort jorde skal ikke stenge noen inne, og kravene til fart i `Ytelse.md` gjelder.
- **M4, nytt spill og innstillinger:** tekststørrelse, taster og lagringer med navn (`innstillinger-og-lagringer`), bygger på S3. Rolig, vanlig eller hard vinter, og navn på bygda (`velg-vanskelighet`). Vanskeligheten lagres. Eldre bygder er «vanlig». Balanseteamet setter tallene og prøver alle tre.
- **T3, rask natt** (`rask-natt`): tiden går fortere når alle sover, og i vanlig fart med en gang noe farlig skjer eller man trykker mellomrom. Bare farten endres, så reglene gir samme resultat.
- **W8, bilder:** trærne skifter farge med årstidene (`arstider-i-skogen`), og de uten hus får matte, pute og teppe rundt bålet i sin egen farge (`soveplasser`).
- **Y1, stemmer** (`folk-har-stemme`): korte lyder uten ord når folk prater. Tonen bestemmes av personen, barn er lysere, og sultne høres slitne ut.
- **E2, frukthage** (`frukthage`): trær som gir lite først og mye etter noen år. De trenger vann som unge, tåler hard frost dårlig, og husker hvem som plantet dem.
- **E3, isfiske** (`isfiske`): fisk gjennom hull i isen. Tynn is er synlig og farlig. Vernet i «Liv og død» gjelder, også varselet.
- **D2, rotter og katt** (`rotter-og-katter`): et fullt, rotete lager trekker til seg rotter som spiser. Katt, tønner og rydding hjelper. Det rottene spiser, føres som `brukt`.
- **D3, hest og hund** (`hest-og-hund`): speidere temmer ville dyr. Hesten bærer mer for budene, og hunden varsler om ulver.
- **K5, livsønsker** (`livsonsker`): én drøm per person, noen ganger hemmelig. Oppfylt drøm gir varig glede.

**Godkjent mellom kl. 20.12 og 20.25:**

- **Foreldreløse barn** (`foreldrelose-barn`) er godkjent på nytt. Folkene bestemmer selv hvem som tar imot barna, ut fra plass, personlighet og hvor godt de kjenner dem. Søsken holdes helst sammen. Tas i K2, som bygger videre på F1. **Bygdemøtet** (`bygdemote`) venter fortsatt på ny godkjenning.
- **Tyveri** (`tyv-i-bygda`): folkene avgjør selv om tyven tilgis, jobber det av seg eller sendes bort. Tas sammen med F4.
- **K6:** morgenfugl og nattugle (`morgenfugl-eller-nattugle`).
- **K7:** forelsket på avstand (`forelsket-pa-avstand`), bryllup på tunet (`bryllup-pa-tunet`) og tvillinger (`tvillinger`).
- **K4:** lek som blir ferdighet (`lek-som-blir-ferdighet`), i tillegg til skolen.
- **H1:** bygge sammen (`bygge-sammen`). Hver ekstra bygger hjelper litt mindre enn den forrige.
- **L2, trinn 2:** klikk for å bygge, og hold Shift for flere (`klikk-for-a-bygge`). **M1:** en rute med planter må høyreklikkes to ganger før den fjernes (`sikker-fjerning`).
- **V2:** lange skygger (`lange-skygger`) og liv i elva (`levende-elv`).
- **W9:** mur av stokker og en port noen må passe (`mur-og-port`). Muren må følge regelen fra R5 om å ikke stenge noen inne. **U7:** båt og øyer (`seil-til-oyer`).

**Godkjent i idébanken:** 120 idéer i seks grupper. De står i [Godkjent-fra-idebanken.md](Godkjent-fra-idebanken.md), med én oppgave per gruppe: K6, K7, K8, K9, E4 og V2.

## Andre byer

Mathias, kl. 20.31: «andre byer med folk i seg. de kan vi gå til krig med, de kan angripe oss, de kan trades med, osv. de må simuleres på egen hånd så byen er i naturlig vekst / krympe og det lever sitt eget liv». Og: «Det må nok være Fog of war».

- **N2, modulen:** `Kjerne/Nabo.*` og `Tester/nabo_test.cpp`, uten `Bygd.h`. Folketall, mat, ved og naturlig vekst og krymping. Den skiller mellom det som er sant om en by, og det spilleren sist fikk vite.
- **N3, koblingen:** byene får plass i verdenen og lagres. Forhold, hjelp, giftemål og handel i reglene. Dette tar også med `nabobygder` i panelet. Varer som handles, føres i regnskapet som `laget` og `brukt`.
- **N4, skjermen:** byene på kartet, og et panel for forhold og handel. Handelsbåten er en måte å handle med de samme byene på, ikke et eget system.
- **N5, angrep og krig:** Mathias vil at angriperne går inn i byen, brenner hus og stjeler som vikinger, på liv og død. Slaget skjer derfor på kartet med `Kjerne/Herjing.*`. Bare slag ingen ser, regnes ut. Vernet i «Liv og død» gjelder til Mathias svarer på det i panelet.
  - **Brann** er felles med V1: samme brann, slukking og kjede med bøtter. Et nedbrent hus blir en ruin som må ryddes eller bygges opp igjen, og tapet av materialer føres som `brukt`.
  - **Folk uten hus** finner seg ledig seng, ellers sover de ved bålet og fryser som andre uten seng.
  - **Varene** i slaget er en kopi av lagrene. Når slaget slutter, føres bare det som ble båret ut av kartet, som `brukt`. Det som ligger igjen i `hauger`, må også føres tilbake, også når det ikke finnes noe lager.
  - Koblingen må virke både med og uten mur.
- **Ekspedisjonene i U3** er måten man finner og besøker byene på.

### U6: tåke i to trinn
- `Kjent(x, y)` er som i U2. En ny `Synlig(x, y)` sier om noen av våre folk eller bygninger ser stedet nå. Den regnes i grove ruter på 8 x 8, noen ganger i sekundet.
- Land som er sett før, men ikke synes nå, vises dempet. Bare det andre eier, trenger et minne om hvordan det så ut sist.
- B4 tegner tåken så begge trinnene får plass.

## Dype karakterer

Skisser av personkortet, sorg og forhold, og livsløpet: `/mnt/project-files/ideer/karakterer/`.

### K1: hvem folk er, i egen modul (ferdig)
- Lag `Kjerne/Person.h` og `.cpp` uten `Bygd.h`, slik `Familie` er laget: enkle verdier og et tilfeldig tall inn, svar ut.
- **Personlighet:** to eller tre trekk per person, i motsetninger man merker, for eksempel flittig og bedagelig, modig og forsiktig, sosial og rolig, frilufts og hjemmekjær. Hvert trekk skal endre minst én ting i arbeidet eller et valg. De 24 voksne har faste trekk som passer figuren og replikkene. Barn arver litt og får litt eget.
- **Ferdigheter:** en per jobb, fra nybegynner til mester, som vokser med arbeidet og kan falle litt når de ikke brukes. Folk liker noen jobber bedre enn andre. `evne` i `Bygd` er starten på dette, så lag overgangen fra den.
- **Humør:** summen av noen få grunner man kan lese: mett, varm, seng, venner, likt arbeid, tap av noen. Humøret påvirker farten litt og hvor lett man drar. Hver grunn har en kort tekst på engelsk.
- **Forhold:** venner og uvenner, i tillegg til par og familie. Bruk `kjent` som grunnlag.
- **Livshistorie:** en kort liste over det viktigste: kom hit, ble venn med, giftet seg, fikk barn, klarte den harde vinteren, ble mester. Høyst rundt 20 linjer per person. Ta med plass til dødsfall: at man mistet noen, og hvordan personen selv døde.
- **Sorg og uvennskap:** sorg etter partner, barn, foreldre og nære venner, som går over med tiden. Uvennskap har et tall og en årsak man kan lese, for eksempel sjalusi, sult eller en krangel, og kan bli bedre igjen. F1 og F4 bygger på dette, men ingen skader noen i K1.
- **Banished først:** den som plasserer folk godt, skal merke det i mat og ved. Ingen trekk skal gjøre en person ubrukelig.
- **Ferdig når:** `person_test` prøver hver regel, og viser at et godt plassert arbeidslag gjør omtrent 15 til 30 prosent mer enn et dårlig.

### K2: karakterene i bygda
- Fra panelet (`karakterark`): uvenner jobber saktere sammen, sorg gjør folk trege, og gamle lærer opp de unge.
- Koble modulen inn i `Bygd` og lagre det. Gamle bygder får trekk ut fra figuren. Balanseteamet prøver tallene med den tenkte spilleren.

### K3: personkortet
- Klikk på en person viser jobb og ferdighet først, så humør med grunner, trekk, familie og venner, og livshistorien. I en stor by må man kunne finne den som er best til en jobb.

### K12: behov og vennskap

Bestilt av Mathias 23. desember: behov som i The Sims 4 for alle, blant annet mat, søvn, sosialt, hygiene og toalett. Folk dekker dem selv. Spilleren kunne først overstyre hver person, men det er tatt bort: bare jobben kan overstyres. Noen jobber påvirker behovene, for eksempel når noen er langt unna byen. Folk får vennskap og uvennskap av seg selv.

1. `Kjerne/Behov.*` med egen prøve, uten å endre `Bygd.*`. Egen pull request.
2. Koblingen, sammen med K2 og etter A2, i `Kjerne/Dagligliv.cpp`. Lagres som `GARD12`.
3. Behov og forhold på personkortet, uten knapper for å overstyre, i en egen flatefil. Sammen med K3.

Utedo, brønn og badehus kommer etterpå, som egne bygninger. Prøven med den tenkte spilleren skal fortsatt klare vinteren.

### K4: skole og lærer
- Barn som går på skole, begynner å jobbe senere, men lærer dobbelt så fort. Uten skole hjelper de til tidligere og blir ikke like flinke.

### N1: fremmede som vil flytte inn
- Av og til kommer en gruppe. Spilleren ser hva de kan, hva de har med, og hvor lenge maten rekker med dem, og sier ja eller nei. Den stille innflyttingen i dag blir igjen for små bygder, så de kan komme seg etter en dårlig vinter.

### P1: bygdeboka
- Om maten rekker, barn, arbeidere og gamle, hva bygda lager og bruker, og hva man bør gjøre nå, med en knapp som viser stedet. Tellerne må lagres i reglene.

## Liv og død

Mathias bestemte 23. desember at folk skal kunne dø: av alder, sult, kulde, sykdom, angrep og drap. Det kommer i trinn, F1 til F4, og angrep kommer med ulvene i W5.

**Dette gjelder alle dødsfall:**

- **Varsel først.** Sult, kulde, sykdom og sår går gjennom tydelige trinn på minst ett døgn, og spilleren kan redde personen i hvert trinn. Alderdom varsles med at personen blir svak. Beskjeden sier hvem det gjelder, og hva som hjelper.
- **Ett dødsfall av sult eller kulde om dagen, høyst.** De andre blir svake, så spilleren rekker å gjøre noe.
- **Bygda dør ikke ut.** Når det bare er to voksne igjen, som `MINST_FOLK` i dag, blir de svake, men dør ikke. Er bygda liten, kommer det nye folk om våren, også etter en dårlig vinter.
- **Grav, sorg og minne.** Den døde får en grav på en ledig rute ved bygda. Familie og nære venner sørger noen dager og jobber litt saktere. Dødsfallet står i livshistorien til dem som var glad i personen, og graven husker navn, alder og årsak.
- **Rolig fremstilling.** Ingen blod og ingen døde kropper på skjermen. Personen legger seg eller blir borte, og så står graven der.
- **Barn** får mat og varme først og er de siste som rammes. Dør et barn, vises bare beskjeden og graven. Ulver og drap rammer aldri barn.

**Barn og gamle i krig** (Mathias, 23. desember): de kan bli rammet når bygda blir angrepet, for det skaper sinne, historier og erkerivaler. To voksne overlever alltid. Skjermen viser aldri at et barn blir rammet. Figuren blir borte, og beskjeden, sorgen og graven forteller det. Når krigen kobles inn, går `Utfall::drap` både til `hevn` og til `nabo::Avgjort`. Dette gjelder krig. Mord på barn er ikke avklart og skal ikke lages.

### F1: alder, sult og kulde
- Bytt ut regelen om at folk drar fra sult og kulde. `Hendelse::Dro` blir igjen for eldre lagringer og for dem som er misfornøyde. Legg reglene i ny fil `Kjerne/Livslop.cpp`.
- Høy alder gir en økende sjanse for å dø hver morgen, etter at personen er blitt gammel. Den som var gammel ved start, må få en rimelig tid i bygda.
- Alt den døde bar, legges ned, og regnskapet for varer stemmer. Jobb, partner, seng, arbeidsplass og reservasjoner ryddes. Enker og enkemenn kan finne en ny partner etter sorgen. Barn uten foreldre får en voksen som passer på seg.
- Graver, årsaker og sorg lagres. En gammel bygd skal ikke miste noen med det samme den lastes: tellerne for sult og kulde starter på nytt.
- **Ferdig når:** prøvene viser at ingen dør uten varsel, at mat eller varme i tide redder personen, at en vanlig spiller klarer den første vinteren uten dødsfall av sult og kulde, og at bygda lever videre etter en dårlig vinter. Bygda skal også holde seg i live i mange år når de gamle dør, altså at det fødes og kommer nok nye. Balanseteamet prøver det med den tenkte spilleren.

### R6: matrasjoner
- Når det er lite mat om vinteren, velger spilleren full porsjon, halv porsjon eller barna først. Panelet viser hvor lenge maten varer. Mindre mat gir dårligere humør, saktere arbeid og senere mer sykdom.

### F2: på skjermen
- Graver man kan peke på og lese, varsler i to trinn, sørgende med eget ikon, og en stille beskjed når noen dør. Lydteamet lager en rolig lyd.

### F3: sykdom og legehytte
- Følg `sykdom-og-lege` i panelet: feber om høsten, legehytte, og syke går hjem selv når de er dårlige nok.
- Sykdom smitter mellom folk som bor eller jobber tett, og kommer oftere om vinteren og hos kalde og sultne. En lege steller syke i en egen hytte og bruker urter fra skogen. De fleste blir friske av hvile. Urter og pleie avgjør for de svake.

### F4: uvennskap og mord
- Mathias minnet om mord 23. desember kl. 20.36. Modulen lages nå uten `Bygd.h`, og kobles inn rett etter F1 og K2. Personkortet (K3), vakter (W5) og tyveri kommer til etterpå, og skal ikke holde den tilbake. Til K3 er inne, må beskjedene alene vise forhistorien.
- **Sjeldent, og aldri ut av ingenting.** Et drap krever en lang forhistorie spilleren kan se: uvennskap, sjalusi eller desperasjon som øker over mange dager, med beskjeder og grunner på personkortet.
- **Spilleren kan påvirke:** gi dem ulike jobber, nok hus og nok mat. Venner og senere vakter griper inn selv. De fleste konflikter skal ende godt eller i en krangel.
- **Hvor ofte:** `HYPPIGHET` i `Feide.h`. Nå blir det omtrent ett mord på sju år i en bygd med dårlige hus og sult, og svært sjelden i gode år.
- Etterpå reagerer bygda. Folkene avgjør selv hva som skjer med den skyldige, ut fra personlighet og forhold.
- Bare voksne kan være med. Ingen detaljer vises.

## Husutbygging

Mathias har valgt en mellomting: Man setter ned et lite ferdig hus og bygger det ut etterpå. Mathias godkjente skissene 23. desember (`bygg-ut-huset` i panelet, og `/mnt/project-files/ideer/husbygging/`).

### H1: regler
- Et hus kan få et rom på hver side og en etasje oppå, og vegger av tømmer, puss eller stein. Rom og etasje gir flere senger, og stein bruker mindre ved. Takfarge, dørfarge og pynt er bare utseende, men lagres.
- En byggmester utfører jobben, og folk kan bo der imens. Rom krever ledig plass ved siden av. Regelen fra R5 om å ikke stenge noen inne gjelder også utbygging.
- Hus fra gamle lagringer beholder de fire sengene sine. Balanseteamet setter pris og senger for hvert trinn.
- `Hjemmene` og `Senger()` går ut fra at alle hus er like store. Det må endres.

### H2: bilder
- Figurene lages av én funksjon i `/mnt/project-files/ideer/kilde/nye.js`. Flytt den til `skog.js`, og lag vinterutgaver. Bygg huset av deler på skjermen hvis alle kombinasjonene ikke får plass på arket.

### H3: skjermen
- Klikk på et hus: hvit kant, stiplede felt med pluss der det er plass, og et panel med det samme og pris. Se `klikk.jpg`.

## Ryddig UI

### L1: del skjermkoden (liten, rett etter S2)
- Flytt `TegnFlate` og det som hører til knapper, paneler og beskjeder, til `Flate.cpp`, og `TegnVerden`, `Lys` og trærne til `Verden.cpp`. Ingenting skal endre seg i spillet. Da kan L2 og B4 lages samtidig.
- **Ferdig når:** selvtesten er uten feil, og bildene er like før og etter.

### L2: UI i kategorier
- **Følg planen til forbedringsteamet:** «Plan: ryddigere skjerm med kategorier», https://claude.ai/artifact/Dc5MmAphRJjgikZA5FAtcr. Før- og etterbilder ligger i `/mnt/project-files/forbedringer/ui-kategorier/`, og skissekoden i `forbedringer/tegneverktoy/ui/ny.inl`. Se etter justeringer fra Mathias på `ui-i-kategorier` i idékontrollpanelet før du bygger.
- Fire trinn, gjerne en pull request for hvert: folk og jobber først, så byggemenyen, varene, og mat og ved under dagen. W3 kan starte når de to første er inne.
- **Haul og Courier er samme jobb, og heter Courier.** Den ligger under Materials, i stedet for Hauler. `Jobb::Baer` i koden er som før.
- **Nye jobber i denne rekkefølgen:** Gatherer og Forester (W1), Explorer (U2), Miner i gruven og Smith (W4), Guard (W5), Doctor (F3), Herder (D1), Cook og Hunter (E1). Forester ligger under Materials, Doctor under Safety & travel, Cook under Building & crafts og Hunter under Food. En jobb vises først når den finnes i reglene.
- Hyttene ligger i byggemenyen: sankerhytta under Food og skogvokterhytta under Crafts.
- Lag knapper og kategorier av lister, så en ny jobb eller bygning er én linje.

## Codex

### C1: regelprøver på GitHub (Codex)
- Lag `Tester/bygg.sh`, som bygger og kjører alle `Tester/*_test.cpp` på Linux, og en arbeidsflyt som kjører den på hver pull request.
- Kjør også med `-DGARD_FEIL=1` og `2`. Da skal `folk_test` feile, ellers er prøven ødelagt.
- **Ferdig når:** en pull request viser grønt eller rødt av seg selv.

### C3: spilltekst på engelsk (Codex)
- Lag `Tester/spilltekst.js`, som finner tekst spilleren kan se i `Source/`, og feiler hvis noe er norsk. Hopp over filnavn, bildenavn, logg, `static_assert`, `Selvtest.cpp` og nøkler. Skriv ut listen over all tekst, så den er lett å lese gjennom. Ikke endre teksten i andres filer. Skriv funnene i pull requesten.
- **Ferdig når:** prøven er grønn på samlegrenen, og feiler når man legger inn en norsk beskjed.

### C4: gamle lagringer (Codex)
- Lag `Tester/lagring_test.cpp` og mappen `Tester/lagringer/` med én liten, ekte lagring for hvert merke fra `GARD2` til det nyeste. Lag dem ved å bygge `Kjerne/` fra den committen som hadde merket, og skriv i en `README.md` i mappen hvilken commit hver fil kommer fra.
- Prøven laster hver fil, sjekker folk, varer, regnskap, dag og bygninger, spiller noen døgn videre, og lagrer og laster på nytt med samme resultat. Skriv ikke tall som endres med døgnlengden, inn som fasit.
- Bruk stien til filene som argument, eller finn dem ut fra mappen prøven kjøres i. Prøv også en avkortet og en ødelagt fil. De skal avvises uten krasj.
- **Ferdig når:** alle merkene lastes, og prøven feiler når ett av dem ikke lenger godtas. Nye merker legges til etter hvert som de kommer på samlegrenen.

### C5: bildenavn (Codex)
- Lag `Tester/bildenavn.js`, uten pakker, som finner alle bildenavn `Source/` ber om, og sjekker at de finnes i `Content/Bilder/ark.txt`. Navn som settes sammen, for eksempel `gran%d` og `f_` med figurnavn, må regnes ut fra tallene i koden, eller stå i en kort, forklart liste i skriptet.
- Skriv også ut bilder i arket som ingen bruker, men la det ikke være en feil. Mange er tegnet før de er koblet inn.
- **Ferdig når:** skriptet er grønt på samlegrenen, og feiler når et navn i koden er skrevet feil.

### C6: ødelagte lagringer (Codex)

Egen prøve, `Tester/oedelagt_test.cpp`. Ta lagringene fra C4 og en ny lagring, kutt dem av på ulike steder, og bytt ut enkelte tall. `Last()` skal enten si nei eller gi en bygd som kan gå noen dager. Den skal aldri krasje, henge eller lese utenfor minnet, så kjør også med `-fsanitize=address,undefined`. Finner du feil i `Kjerne/`, skriv dem i pull requesten.

### C7: teksten i «What's new» (Codex)

Starter når S4 er slått sammen. Prøven skal se at hver utgave har dato og minst én linje, at nyeste står først, og at teksten er på engelsk.

## Venter på Mathias

- Forslag i panelet som ikke er godkjent. Alt som var godkjent 23. desember kl. 21.13, står i planen.
- Ny skisse av krig. Mathias vil at angripere går inn i byen, brenner hus og stjeler som vikinger, på liv og død.
- Arket med genererte folk. Koblingen venter ikke på svaret, for utseendet styres av `folk.txt` og er lett å endre.

## Valg som er tatt i planen

Mathias kan endre alle disse senere:

- Til F1 er ferdig, drar folk som sulter eller fryser lenge. Deretter kan de dø, med vernet som står i «Liv og død»: varsel først, høyst ett dødsfall av sult eller kulde om dagen, og aldri de to siste voksne.
- Folkene avgjør selv straffen etter et drap, slik Mathias har bestemt for foreldreløse barn.
- Hver person har en fast legning (`familie::Legningen`, regnet ut fra `Utseende::fro`, ikke lagret). De fleste blir glade i det andre kjønnet, og rundt ett av tjue par er av samme kjønn (ønsket av Mathias 24. desember). Flørt og sjalusi følger samme regel. Par som alt finnes, består, og alle par kan få barn. Barn blir voksne etter ett år.
- Vedforbruket er doblet, så et fullt lager holder til tre hus gjennom vinteren.
- Man utforsker med en egen jobb og ved å klikke i tåken. De første nye biomene er blomsterlund, kyst og isvidde.
- Startområdet ligger i tåke til noen har vært der. Bygder på det gamle, lille kartet får ikke tåke og vokser ikke.
- Sanker, skogvokter og bud kommer først av de nye jobbene, så gruve og smie.
