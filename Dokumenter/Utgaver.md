# Utgavene i rekkefølge

Rekkefølgen for det Mathias har godkjent, bestilt 24. desember: «slik at versjonene blir naturlig. Slik at vi ikke holder på med politi før det er noe kriminalitet». Dette dokumentet bestemmer hva som kommer når. [Utviklingsplan.md](Utviklingsplan.md) bestemmer hvem som gjør det, og hvordan. Hvor hver enkelt idé hører hjemme, står i [Utgaver-ideliste.md](Utgaver-ideliste.md).

## Reglene bak rekkefølgen

1. **Grunnlaget først.** Et system kommer ikke før det det svarer på, finnes i spillet: forbrytelser før politi, sår før lege, eiendom før tyver, en leder før skatt.
2. **Ett tema per utgave,** med noe nytt spilleren merker med en gang.
3. **Det som er i gang, gjøres ferdig.** Utgave 4 og 5 er ikke endret her.
4. **Systemene vokser fram i spillet også.** De dukker opp etter størrelse og hendelser, ikke ferdig fra start.
5. **Spilleren er byens ånd.** Innbyggerne har det endelige valget. Spilleren gir jobber, bygger og gir råd.
6. **De korte idéene er et lager.** En utgave tar noen få som passer temaet, ikke alle.
7. **Grunnsystemene på plass langs hele linja** (Mathias, 24. desember). En enkel utgave av hvert grunnsystem kommer før noe bygges dypt.

Utgave 6 til 10 er en fast rekkefølge. Fra 11 og utover er det et utkast som ses på igjen når Mathias har spilt mer.

## Oversikt

| Utgave | Det spilleren merker | Bygger på |
| --- | --- | --- |
| **4 og 5** | Som avtalt i utviklingsplanen: personkort, husutbygging, død, og så gruve, smie, ulver, andre byer, drap og skole | i gang |
| **6. Krig og allianser** | Fiender går inn i bygda, stjeler og brenner. Mur, port og vaktlag. Sendebud, fred og forbund. Legehytte til sårede og syke. Folk husker det som skjedde, og sier ja eller nei til krig | andre byer, våpen fra smia og vakt fra utgave 5 |
| **7. Fra leir til by** | Leir, landsby, by og storby, der hvert trinn åpner noe nytt. Familier eier huset sitt. Flere avlinger og ferdigheter i jobbene, veier, bruer, kro, markedsdag og innflyttere | andre byer som reisende kommer fra, og husutbygging |
| **8. En leder styrer byen** | De eldste, høvding, ordfører, råd eller krone. Lederen tar hverdagsvalgene. Byen får lover, og i et demokrati stemmer innbyggerne over dem. Folk kan protestere eller gjøre opprør | avgjørelser (6), bytrinn og meninger om byen (7), og krigen gir høvdingen en grunn |
| **9. Forbrytelser** | Tyveri, ran, svindel, smugling og bestikkelser, alltid med en grunn: sult, gjeld, sjalusi eller urett. Rykter og vitner | minner (6), folk som eier og handler (7), en leder å bestikke (8), og drap (5) |
| **10. Politi, dommer og fengsel** | Politiet etterforsker og kan ta feil, dommeren dømmer, og straffen følger byens lover. Noen angrer og får en ny sjanse | forbrytelser og vitner (9), og lovene fra utgave 8 |
| **11. Minner, slekter og skikker** | Byens historie, livsdrømmer, familier med makt og egne skikker | flere generasjoner og hendelser å huske, og en leder å få makt over |
| **12. Ta over verden** | Beleiring, spioner, svik og erkefiender. Styre en by dere har tatt, eller leve under en mektig herre | krig (6), leder (8), rykter (9) og minner (11) |
| **13. Sykdom og gjenreising** | Smitte som sprer seg i trange byer, sykehus, tunge tider, og bygder som krymper og reiser seg | legehytta (6) og bytrinnene (7) |
| **14. Åker, mat og dyr** | Høner, sauer, hest og hund, frukthage, tørket mat, rotter og katt | flere avlinger (7) |
| **15. Vær og natur** | Uvær, lyn, tørke og flom, og dyr og skog i balanse | brann og bøttekjede (6), og åker og dyr som kan rammes (14) |
| **16. Ut i verden** | Ekspedisjoner, båt til øyene, utposter, og funn i hvert landskap | veier (7), og vær som gjør turen farlig (15) |
| **17. Håndverk og arbeidsliv** | Nye fag, lærlinger, mesterstykker, rivaler og oppfinnelser | smia (5), og råvarer fra andre land (16) |
| **18. Familie og hverdagsliv** | Bryllup, søsken, skolehverdag, barnestreker, naboer og gjester | skolen (5) og slektene (11) |

## Grunnsystemene

Sett i koden på samlegrenen (`c0a50ec`) og i de åpne pull requestene 24. desember. Det er lest, ikke spilt.

- **Synes** betyr at det er på samlegrenen og vises i spillet.
- **I reglene** betyr at koden er skrevet, men at spillet ikke bruker den ennå.
- **Mangler** betyr at ingen har skrevet det.

| Grunnsystem | Hvor det står | Hva som mangler | Trengs av |
| --- | --- | --- | --- |
| Mat og lager | **Synes** | Bare én avling, og ingen mat blir dårlig. Matrasjoner ligger i PR 163 | 7, 9, 14 |
| Arbeid og ferdigheter | **Synes**, delvis **i reglene** | Det finnes to sett ferdigheter: `Folk::evne` styrer farten, mens `Person::ferdighet` ikke påvirker arbeidet. De må bli ett (K2, utgave 5) | 7, 17 |
| Behov og helse | **Synes**, delvis **i reglene** | Helse regnes ut, men virker ikke på arbeidet. Personkort og død er i PR 108, 115 og 163. `Sykdom` er ikke koblet til | 6, 13 |
| Familie og arv | **Synes** | Slekt som huskes, er i PR 155 og 161. Bare verktøy kan arves (PR 136) | 9, 11, 18 |
| Minner og meninger | **Synes** for eget liv og vennskap | Hvem som så eller hørte hva, og hva folk mener om lederen, lovene og byen. Drap, hevn og nabobyer har hver sin egen løsning | 6, 8, 9, 10, 11, 12 |
| Eierskap og verdier | **Mangler** | Ingen eier hus, mat eller penger. Bare byer regner verdi, og bare for mat, ved og stein (`nabo::Verdi`) | 7, 8, 9, 11, 12 |
| Bygging og oppgradering | **Synes**, utbygging i PR 145 | Et felles nivå for bygninger som ikke er hus (H7, lageret først) | 7 |
| Kart og utforsking | **Synes** | Høydeforskjeller, og veier | 6, 7, 16 |
| Andre byer og handel | **I reglene**, kobling i PR 162 | Forbund. I dag finnes bare tillit, fred og skatt | 6, 7, 12 |
| Kamp | **I reglene** | `Herjing`, `Krigsfolk` og `Hevn` er ikke koblet til (N5) | 6, 12 |
| Lover og styre | **Mangler** | Leder, lover, bytrinn og en felles måte å avgjøre noe på. Drap og flyktninger har hver sin avstemning | 6, 7, 8, 10 |
| Lagring | **Synes** | Lagring hver dag tar 0,1 til 0,2 sekund, og opptil 1 sekund i en stor verden, ifølge [Ytelse.md](Ytelse.md) | alle |
| Ytelse | **Synes** | Målt med 100 folk. Krone kommer ved 50, men en storby er ikke målt | 7, 12 |

### Enkle første versjoner som kommer tidligere

Hver får sin egen fil, sin egen del i lagringen og sin egen prøve, så den kan bygges ut uten at resten må skrives om. Bare det som står her, er med i første versjon.

| Grunnsystem | Første versjon | Utgave | Bygges dypt i |
| --- | --- | --- | --- |
| **Minner og kunnskap** | Én felles liste over viktige hendelser: hva, hvem, hvor og når. Hver person husker om hen så det selv eller hørte det, og av hvem. Drap og angrep skriver til listen | først i **6** (før: 9) | 9 og 11 |
| **Avgjørelser** | Én felles måte folk sier ja eller nei på, med en grunn hver. Brukes til hvem som går til krig, fred og flyktninger. Hva byen har bestemt, lagres på ett sted, med matrasjonene som første regel | **6** (før: 8) | 8 og 10 |
| **Bytrinn** | Hvilket trinn byen er på, og hva det åpner | først i **7** (som før) | 8 |
| **Eierskap og verdi** | En husstand eier huset sitt og det som er i det. Lageret er felles. Hver vare har én verdi, bygget på `nabo::Verdi`. Ingen mynter eller gjeld ennå. Huset går i arv | **7**, før kro og marked (nytt) | 9 og 11 |
| **Meninger om byen** | Ett tall per voksen for hvor fornøyd hen er med måten byen styres på, med grunnene | **7** (nytt) | 8 og 11 |
| **Stor by** | Mål reglene, skjermen og lagringen med 200 folk, og rett det som er for tregt | **7**, før innflytterne (nytt) | 12 |

Gjeld kommer i utgave 9, sammen med svindel. Skatt kommer i utgave 8.

## Innenfor utgavene

- **6:** Minner og kunnskap, avgjørelser og høydeforskjellene legges først. Murer og angrep må følge klippene, og krigen skal huskes. Så angrep med brann og bøttekjede, så forsvar, og til slutt fred og forbund. Feberen er i arbeid og kan komme før hvis den er klar.
- **7:** Trinnene først, siden alt annet får et trinn. Så eierskap og verdi, og målingen med 200 folk, før kro, marked og innflyttere.
- **8:** Følger forslaget Mathias sa ja til 24. desember. Der det står at spilleren bestemmer, gir spilleren råd.
  - **Lover og avstemninger** (Mathias, 24. desember): i et demokrati stemmer innbyggerne over politikken, som dødsstraff, om par av samme kjønn kan gifte seg, matpolitikken og hvem som skal gå til krig. Under en konge eller en annen enehersker bestemmer lederen alene.
  - Matrasjonene er byens første regel fra utgave 6. Her blir de en lov som lederen eller avstemningen kan endre.
  - Til byen har en lov om ekteskap, kan par gifte seg uansett kjønn, som i dag.
  - Straffelover, også dødsstraff, kommer til avstemning først i utgave 10, når det finnes politi, dommer og fengsel.
- **9:** Bygger på minnene fra utgave 6. Nytt her er rykter som sprer seg og kan bli feil, vitner som tier eller lyver, og gjeld. Resten av de fem nye idéene kommer i utgave 11. Før politiet finnes, reagerer folk selv med avstand, sinne eller tilgivelse.
- **10:** Drap og tyveri først, så de andre forbrytelsene. Straffelovene legges til blant lovene fra utgave 8.

## De fem nye idéene og det som alt var godkjent

| Ny idé | Bygges sammen med | Utgave |
| --- | --- | --- |
| Minner og rykter | gruppen «Rykter, løgner og spioner» | minnene i 6, ryktene i 9, spionene i 12 |
| Byens historie | `bygdebok`, og Town story i statistikken. Én bok, ikke tre | 11 |
| Livsdrømmer | `livsonsker` og gruppen «Livsdrømmer» | 11 |
| Familier med makt | gruppen «Slekter og ry» | 11 |
| Egne skikker | gruppen «Tro og tvil» | 11 |

## Like idéer som er slått sammen

Bygges én gang, med det beste fra begge. Ingenting er endret i idékontrollpanelet, og alle beholder godkjenningen sin. Idéer som lignet nesten helt, var alt slått sammen i idébanken og er ikke tatt med her.

| Idéen som bygges | Like idéer som følger med | Utgave |
| --- | --- | --- |
| Leteaksjon etter et barn (`forsvunnet-barn`) | Leteaksjon (`r13-054`), Snusehunden finner folk (`r7-047`) | 18 |
| Bygda blir grønn igjen (`r2-134`) | Naturen tar over (`r11-040`) | 15 |
| Gjenbruk av gamle hus (`r1-051`) | Rive for å bruke igjen (`r11-044`) | 18 |
| Suppe på bark (`r8-016`) | Nødmat (`r1-043`) | 9 |
| Spise såkornet (`r8-021`) | Såkorn må spares (`r1-028`) | 9 |
| Sekken som ble gjemt (`r8-014`) | Hemmelig matlager (`r4-020`) | 9 |
| Mørke måneder (`r18-031`) | Mørketid i sinnet (`r3-067`) | 13 |
| Skilte veier (`r2-010`) | To hus igjen (`r13-041`) | 18 |
| Forelsket på avstand (`forelsket-pa-avstand`) | En hemmelig beundrer (`r4-014`) | 18 |
| Forbildet (`r14-031`) | Selvvalgt forbilde (`r4-005`) | 18 |
| Voksendagen (`r14-035`) | Første dag i jobb (`r3-003`) | 18 |
| Hva skal barnet hete? (`r14-051`) | Navnet går videre (`r2-019`) | 18 |
| Et ekstra rom (`r14-059`) | Et rom til det nye barnet (`r5-030`) | 18 |
| Kuren som ikke virker (`r12-046`) | Kvakksalveren (`r9-035`) | 9 |
| Urt til riktig sykdom (`r9-025`) | Feil medisin (`r3-059`) | 13 |
| Skrevet ned eller glemt (`r6-051`) | Papir og bøker (`r1-126`) | 17 |
| Lærling hos mesteren (`r5-051`) | Smedens hemmelighet (`r10-053`) | 17 |
| Navn på en stein (`r7-024`) | Minnestein over grunnleggerne (`r1-065`), Minnesmerket etterpå (`r16-012`) | 6 |
| Samleren (`r5-001`) | Samle på noe rart (`r15-045`) | 11 |
| Hemmelige talenter (`r1-006`) | Evnen ingen spurte om (`r10-028`) | 4 eller 5 |
| Egen stil (`r14-027`) | Bygdas motedronning (`r4-017`) | 18 |
| Harde år gir sparsomme folk (`r4-025`) | Lærdommen etterpå (`r8-023`) | 4 eller 5 |
| Mat på døren (`r10-035`) | Den nye i bygda (`r2-005`) | 7 |
| Bøttekjeden (`r10-001`) | Kjede av folk (`r5-026`) | 6 |
| Et sted å sove (`r10-005`) | Hus står åpne (`r12-007`) | 6 |
| Det stengte huset (`r16-002`) | Holde syke for seg (`r9-027`) | 13 |
| Hammeren gjennom fire ledd (`r8-038`) | Øksen med navn (`r11-025`) | 11 |
| Feil mann (`r7-004`) | Mistanken mot feil person (`r17-057`) | 4 eller 5 |
| Skyldfølelse (`r7-005`) | Sover ikke (`r15-006`) | 4 eller 5 |
| Tillit som brister (`r9-017`) | Hemmeligheter mellom to (`r5-018`), Betrodd til feil person (`r15-007`) | 9 |
| Den som flyttet (`r13-016`) | Søsken som skilles (`r2-026`) | 18 |
| Krigsminner (`r7-019`) | Våkenetter (`r12-003`) | 6 |
| Helt eller ikke (`r7-021`) | Helten som ikke vil feires (`r12-010`) | 6 |
| Den som løp (`r11-018`) | Den som gjemte seg (`r12-011`) | 6 |
| Ingen får sove (`r14-052`) | Vuggesang (`r1-019`) | 18 |
| Humler i åkeren (`r1-178`) | Bier gir frukt (`r8-032`) | 14 |
| En fridag (`fridag-for-familien`) | Folk lager egne planer (`r4-008`) | 18 |
| Rotter i lageret, og en katt som hjelper (`rotter-og-katter`) | Rottefangeren (`r8-054`), Kattene styrer gatene (`r7-026`) | 14 |
| Alle har et livsønske (`livsonsker`) | Se havet (`r17-038`) | 11 |
| Arvede uvenner (`r1-150`) | Hatet går i arv (`r11-004`) | 11 |
| Tem ville hester og hunder (`hest-og-hund`) | Hest foran plogen (`r7-037`) | 14 |
| Når noen stjeler mat (`tyv-i-bygda`) | Gårsdagens brød (`r14-014`) | 9 |
| Steinveier og bruer (`veier-og-bruer`) | Snarveier folk vil ha (`r4-028`) | 7 |
| Valgets kveld (`r1-152`) | Løfter før valget (`r9-011`) | 8 |
| Familiens faste plass (`r3-016`) | Fast plass ved bålet (`r5-016`) | 11 |
| Sjanse nummer to (`r13-042`) | Gammel kjærlighet (`r4-018`) | 18 |

## Idéer som sier imot noe nyere

Det nyeste Mathias har sagt, gjelder. Idéene bygges slik:

| Idé | Sier | Bygges slik |
| --- | --- | --- |
| `smie-og-verktoy` | spilleren velger hvem som får verktøyet | smeden og folkene avgjør |
| `sykdom-og-lege`, `r3-059` | spilleren bestemmer om syke jobber, og om man venter på hjelp | den syke, familien og legen velger |
| `torke-og-flom` | spilleren velger hvem som får vannet | spilleren gir råd, lederen eller folkene velger |
| `r2-012` Bygdas dommer | spilleren velger dommer | styreformen avgjør. Jobben kan spilleren fortsatt foreslå |
| `r3-017` Hvem stoler du på | spilleren avgjør hvem som har rett | dommeren avgjør, og kan ta feil |
| `r2-123` Felleslager eller privat | spilleren bestemmer | en lov spilleren kan foreslå |
| `r1-020`, `r1-104`, `r1-114`, `r3-008`, `r12-015`, `r12-025` | spilleren griper inn i en persons valg, eller svarer for byen | folkene eller lederen velger, spilleren kan gi råd |
| `r14-030` Vil bli hørt, `r5-007` Første dans | foregår på bygdemøte og fest, som er avvist | rådet i utgave 8, og bryllup i utgave 18 |
| `r10-058` Kull eller ved | trenger kullmile, som er avvist | lagt til side |
| `folk-har-stemme` | stemmer på folk | lagt til side, siden stemmene skal være av |

## Når noe nytt blir godkjent

1. Se etter en lik idé i idélisten, og slå dem sammen.
2. Finn hva den bygger på. Den kan tidligst komme i utgaven etter, eller senere i samme utgave.
3. Legg den i utgaven med samme tema. Den flytter ikke noe som er i gang.
