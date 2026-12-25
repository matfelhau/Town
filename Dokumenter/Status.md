# Status 25. desember 2026

Les denne først når arbeidet tas opp igjen. Hele ideen står i [Konsept.md](Konsept.md), rekkefølgen i [Utgaver.md](Utgaver.md) og oppgavene i [Utviklingsplan.md](Utviklingsplan.md).

## På pause fra 25. desember

Mathias har satt spillet på pause. Ingen starter nytt arbeid før det tas opp igjen.

- **Siste ferdige utgave:** 0.10, låst på `34ae9c76`.
- **Inne til 0.11 på samlegrenen:** punktene 1 til 10, 12 og angrepet i 15 i [Rekkefolge-0.11.md](Rekkefolge-0.11.md). Loggen nederst viser hver sammenslåing. 0.11 er prøvd uten Unreal, men **ikke bygget i Unreal ennå**: 260 regelprøver og 43 selvtester mot den uekte motoren, uten feil.
- **Ligger som utkast og venter:** PR 619 (brolagte gater og lykter), PR 615 (folk samler støtte fra dør til dør), PR 587 og 588 (taler og opprørsplan fra Codex), og resten av PR 610: skatt med uro (`77a777fd`) og oppsigelse av allianser (`62600e56` og `dc942595`). Angrepet i PR 610, til og med `498007b5`, er flettet.
- **Ferdig, men ikke flettet:** familier som mister hjemmet når de får barn. Målt på 45 bygder i ti år på hard: 13 fikk hungersnød både med og uten rettelsen, og 16 mot 11 døde av sult. Vanlig er ikke målt. Rotter og brann samme natt kan ta 80 prosent av maten. Rettelsen er `81b8cd79` på grenen `claude/project-thread-m8f77i`, og bare `vinterfare_test` er kjørt på den.
- **Ikke begynt:** «Folkene vil styre det selv», og at innkalte soldater synes hos folkene i krigen.
- **Det Mathias sa etter å ha spilt 0.10:** verden og designet er veldig bra, men det går for tregt.

Neste steg når arbeidet tas opp igjen:

1. Bygg samlegrenen i Unreal på PC-en og kjør alle selvtestene.
2. Avgjør tempoet før nye systemer. Et forslag er skrevet: kortere år, alltid et mål i sikte, ett valg om dagen og spoling til neste hendelse. Det er ikke godkjent.
3. Flett det som venter over, prøv alt samlet, og lås 0.11.

## Målet

Bygg en by, overlev, ta over verden eller skap allianser. Alle innbyggerne lever dynamiske liv. Spilleren er byens ånd: innbyggerne har det endelige valget, og jobben er det eneste spilleren kan overstyre.

- Håndtegnet pikselkunst i 2D med dype farger og glød. Ikke 3D-figurer.
- Spilltekst på engelsk. Folk klikkes på, de dras ikke.
- Stemmene er av til Mathias sier noe annet.

## Utgavene

| Utgave | Hva | Stand |
| --- | --- | --- |
| **0.7** | Husutbygging, behov, personkort, dødsfall, matrasjoner, slektstre | pakket og spilt av Mathias |
| **0.7.1** | Mindre musepeker, arbeidspekere bare når noen er valgt, mat fra start og hus som går fortere, tryggere rekkefølge på lagringer | erstattet av 0.8, for den kunne ikke åpne bygder fra 0.7 med et bygg i gang |
| **0.8** | Andre byer og angrep, vadesteder, ørken og steinknauser, verktøylinje, nye hus og lagre med røyk og lys, rolig åker, graver, folk som finner på noe selv, bakgrunnslyd etter sted | **ferdig**: `7d9b8d3` på grenen `utgave-0.8`, pakket og prøvd i Unreal 24. desember (15 selvtester, 1078 sjekker, 0 feil) |
| **0.9** | Krig og allianser, byoversikten «Now», tegn fra byens ånd, mur og port, gruve, smie, ulver, lege, skole, feber, drap, stier og hard vinter | **0.9 låst** på `9f87ccea` (grenen `claude/gul-peker-0.9`): `c2085a10` pluss gul musepeker. Pakket og prøvd i Unreal |
| **0.10** | Fra leir til by, se [Rekkefolge-0.10.md](Rekkefolge-0.10.md) | **0.10 låst** på `34ae9c76`. Bygget i Unreal med 38 selvtester i to størrelser og 0 feil. Farten er målt på nytt og er ikke dårligere. Pakkes fra `9b6c9923` på grenen `utgave-0.10`, som bare retter datoen. Rettelser til 0.10 går dit og flettes også hit |
| **0.11** | En leder styrer byen, se [Rekkefolge-0.11.md](Rekkefolge-0.11.md) | på pause, ikke låst |

## Logg over sammenslåinger fra 24. desember kl. 07

Én del om gangen, så en feil er lett å spore. Ingenting her er bygget i Unreal før det står.

| Commit | Hva | Utgave |
| --- | --- | --- |
| `c385fc8` | PR 256 og 253: ørken, isflak og bredere bildeark (4096). Det brede arket er **ikke sett i Unreal** | 0.8 |
| `4aeeb29` | PR 273, 257 og 278: forbedringsrunde 1, lyd for andre byer, lydmiks | 0.8 |
| `eaff649` | PR 281 og 280: steinknauser og verktøylinje, og raskere `bygg.sh`. **0.8 er låst her** | 0.8 |
| `3c252cf` | PR 279: tolv regelmoduler fra Codex, uten kobling til spillet | 0.9 |
| `e4cd9e0` | PR 282: innflytelsen til byens ånd (delen `AAND`), uten skjerm | 0.9 |
| `ef407e6` | PR 274: bilder av mur, port, fugl, drøm og bål | 0.9 |
| `25dd74f` | PR 275: lydene til tegnene | 0.9 |
| `4dd9d27` | PR 272: bakgrunnslyd for de nye biomene | 0.9 |
| `007affc` | PR 277: allianser med andre byer, trinn 1 (delen `ALLIANSE`) | 0.9 |
| `a2096f8` | PR 284: stier og tun (delen `STIER`), vinterlys og detaljert kart | 0.9 |
| `4d21fd8` | PR 276: statistikk med forklaringer, dødsårsaker, byer og handel | 0.9 |
| `c60ac9e` | PR 251: drap med synlig forhistorie (delen `DRAP`) | 0.9 |
| `f53bd13` | `GARD17` for hele 0.9 | 0.9 |
| `c058bf6` | PR 288: reglene for mur og port (delen `MUR`) | 0.9 |
| `413b492` | PR 290: lyder til allianser, port, mur og legehytte | 0.9 |
| `8944c6c` | PR 292: fangene synes på skjermen | 0.9 |
| `d7688e1` | Raskere jobbvalg (744e257). Fem bygder gikk helt likt med og uten, og snittet med 100 folk gikk ned rundt 5 %. **Må måles på nytt på PC-en.** cf2b4f4 fra samme gren er tatt ut igjen, for den er halvferdig og var litt tregere | 0.9 |
| `cba6b7f` | PR 289: personligheten merkes i arbeidet (delen `VANER`) | 0.9 |
| `1b2ab26` | PR 145: lager og hytter i tre nivåer (delen `NIVAA`) | 0.9 |
| `6e54629` | PR 294: feber som smitter (delen `FEBER`) | 0.9 |
| `7f98a27` | PR 299: regnskog, kildeland og saltslette (delene `NYLAND` og `DODE`). Reglene for varer og farer langt ute (`VILLMARK`) er med, men ikke koblet til spillet | 0.9 |
| `181f20c` | PR 296: muren og porten på skjermen, med selvtesten `-Mur` | 0.9 |
| `742a6cc` | Rettelse: PR 296 og 299 brukte de samme tallene i tegnekøen, så spillet krasjet når begge var inne. Tallene har fått navn | 0.9 |
| `ff90c91` | PR 295: tegne mur og port med verktøylinjen, med selvtesten `-Tegnmur` | 0.9 |
| `1a2eac6` | PR 300: husene i de andre byene stenger for den som går | 0.9 |
| `309d5ab` | Rettelse fra testpanelet (2da8ea2): etter et slag blir ikke lageret fullere enn det er plass til | 0.9 |
| `8c1cff0` | PR 308: oppgradere lager og hytter på skjermen. Bygget i Unreal av lagertråden før flettingen | 0.9 |
| `4f9aaad` | PR 306: forbedringsrunde 6 til 9, kartzoom, slaget og bilde av byen i Other towns | 0.9 |
| `85825dd` | Bygder fra 0.7 med et rom, en etasje eller et hus i gang kan åpnes (0553c68 og b4c4332). `Tester/utgaver/` har lagringer fra ferdige utgaver | 0.9 |
| `675f4d9` | PR 303: folk husker det som skjer (delen `MINNER`) | 0.9 |
| `6fcee2d` | PR 310: rettet prøve i «Vanlig» | 0.9 |
| `bf7334f` | PR 311: fanen Events i testpanelet | 0.9 |
| `20f1d2a` | PR 304: hard vinter, mer ved og færre fisk | 0.9 |
| `4071090` | PR 309: folk tolker tegnene fra byens ånd (delen `TEGN`). Leser minnene i `minnebok` | 0.9 |
| `30fb4f2` | Den ferdige 0.8 (7d9b8d3) flettet tilbake. Plassen til folk på bildearket er halvert | 0.9 |
| `3184471` | Porten i siden av muren henger sammen med muren, og døde trær i fem former (figurer, de04e97) | 0.9 |
| `97255b4` | PR 314: fire funn fra Unreal. Handelsfolk bytter ikke mens byen deres angriper | 0.9 |
| `cc7d6f5` | PR 315: byoversikten «Now», med selvtesten `-Byen` | 0.9 |
| `10770e9` | Teksten under en venn på personkortet klippes ikke lenger (kortfiks, cb64d1c) | 0.9 |
| `8422508` | PR 212: skolen, læreren, elevene og lett arbeid for barn (delen `SKOLE`) | 0.9 |
| `4b75980` | Lagringer fra 0.8 i `Tester/utgaver/`, og prøven krever dem for hver ny utgave | 0.9 |
| `5fa4eba` | Trærne i regnskogen holder seg unna elva (kart, 164f372) | 0.9 |
| `1a9a44a` | PR 136: gruve, smie, verktøy, ulver, vakt, fakler, sår og legehytte (delene `GRUVE`, `ULV` og `LEGE`). Slagene står etter `Skole` | 0.9 |
| `8e9b7b2` | PR 316: gamle graver tar mindre plass i lagringen | 0.9 |
| `f8fae00` | Nye graver får egne plasser utenfor husene og åkrene. Gamle flyttes ikke | 0.9 |
| `005cb17` | En side med alle tastene under Settings (taster, 35c424c) | 0.9 |
| `44a635b` | Fanen Story i testpanelet får feber, drap, allianse, fanger, innflytelse og tegn (panel-nytt-09, 0e26218) | 0.9 |
| `1836be1` | Bildearket er en tredel mindre, og prøven stopper over 2048 rader (tett-ark, figurer) | 0.9 |
| `17c60be` | PR 317: panelet for tegnene fra ånden, med selvtesten `-Tegn` | 0.9 |
| `4c2abdd` | Ingen beskjed når to bare ikke kommer overens. Nag, hat og fare meldes fortsatt (stille) | 0.9 |
| `f9df988` | PR 320: rødt omriss på ulvene, ledige plasser i legehytta, og syke med feber bruker den | 0.9 |
| `8e9ae74` | Tasten O står på siden med taster (taster-oversikt) | 0.9 |
| `05bf1f0` | Nye trær i regnskogen og askelandet, og mørkt glass i vinduene (nye-land, figurer) | 0.9 |
| `38a92b2` | PR 320, siste del: smia viser at skjoldet trenger ett kull | 0.9 |
| `439abc5` | PR 321: folk fra andre byer beholder fødeby, navn og utseende når de flytter inn | 0.9 |
| `52c9267` | PR 291: lyder og pekere til gruva, smia, legehytta og ulvene | 0.9 |
| `834097a` | Alle tastene står på siden Controls, og `Tester/taster.js` passer på (taster-jn) | 0.9 |
| `8e14eb1` | To krasj i lange bygder: mens en smed arbeider, og når noen bygger en lang mur (langtid, kart) | 0.9 |
| `ecbe5bb` | PR 326: statistikk for skole, helse, smie og ulver, og slektsboken går ikke tapt i bygder med lærer | 0.9 |
| `4f09f3f` | PR 325: tegnene teller når byen blir truet, og de voksne stemmer om folk på flukt | 0.9 |
| `a51af60` | Selvtesten Sjeldent: hard vinter, et angrep der ingen dør, og 300 folk | 0.9 |
| `bffcfe9` | PR 322: små vinduer, like topplinjer, tekst ved musa og beskjeder etter slag (jobbpanel-i-smalt-vindu) | 0.9 |
| `02715db` | Testpanelet: hver feilrapport får sin egen mappe (panel-rapport) | 0.9 |
| `a79b515` | PR 324: ingen handel rett etter et angrep, og alle de voksne kan ses på siden om en allianse | 0.9 |
| `497c0c6` | PR 323: egne navn på nye innbyggere, retninger for byen etter målene i starten, og familier som kort | 0.9 |
| `03de87d` | Den nederste beskjeden viker for et panel som står høyt, for eksempel smia | 0.9 |
| `b3e221d` | Lagringer der læreren er på vei til lageret, kan åpnes igjen (langtid, kart) | 0.9 |
| `1f21f0d` | PR 333: en drapsmann på reise slipper ikke unna, og feider glemmes ikke mens den ene er borte | 0.9 |
| `cd1b6de` | Prøvefilene med gamle lagringer beholder linjeskiftet på Windows (gamle-lagringer-linjeskift) | 0.9 |
| `4b64d01` | Barn blir voksne etter to år, og skolen begynner ved 14 dager (toaar) | 0.9 |
| `bce0ecf` | Barn hjelper ikke til med tungt byggearbeid (fra PR 330) | 0.9 |
| `27877f9` | PR 370: Codex kjører én tung prøve om gangen på PC-en | 0.9 |
| `a207a22` | PR 383: 45 nye oppgaver til Codex, og utkast fra Codex prøves først når de er klare | 0.9 |
| `d1034dd` | PR 343: varselet stikker ikke fram bak statistikkpanelet | 0.9 |
| `6968c43` | Prøven glemsk: den som glemmer vinteren, fryser på hard | 0.9 |
| `d8537a6` | PR 353: mindre minne til bilder, og ingen hakk når alle våkner (mindre-minne og morgentikket) | 0.9 |
| `842cc9e` | Forsideprøven venter til lagringen i bakgrunnen er ferdig (selvtest-lagring) | 0.9 |
| `6ec0b3e` | Sak 337, 338 og 339: skoleklasser og innflytelse, og skolen gir ferdigheten til riktig fag (smaafeil) | 0.9 |
| `90950a9` | Noen kan fødes eller flytte inn også dagen noen dør (dodsmorgen) | 0.9 |
| `8694bb2` | PR 399: større musepeker i en farge som er lett å se | 0.9 |
| `105ca61` | PR 412: folk på reise går rundt dypt vann eller over vadesteder | 0.9 |
| `72c1670` | Byoversikten har plass til 300 folk i et lite vindu, og beskjeder flytter seg for høye paneler | 0.9 |
| `4a4ccb7` | PR 399: musepekeren er gul med mørk kant | 0.9 |
| `dcb3220` | Folk leter ikke gjennom landet på nytt når lageret er fullt (fullt-lager-leting) | 0.9 |
| `8fa8e50` | Bare de faste rutene blir stier, og ubrukte stier gror igjen på omtrent et år (stier, uten steinveiene) | 0.9 |
| `a90876c` | Kartet står stille mens det er åpent, og tegnes litt om gangen (kart-uten-hakk) | 0.9 |
| `36d3c72` | Rettelse så spillet bygger med MSVC og i Unreal igjen (msvc-ledig) | 0.9 |
| `a852f2a` | PR 447: testpanelet setter folk der det pekes, også langt fra bygda | 0.9 |
| `828e83a` | What's new for 0.9. **0.9 er låst** på commiten rett etter denne. Rettelser til 0.9 går på grenen `utgave-0.9`, og alt annet følger Rekkefolge-0.10.md | 0.9 |
| `b0e9857` | PR 388: 35 leveranser fra Codex, uten kobling til spillet | 0.10 |
| `1794ac8` | To feil fra gjennomgangen til Codex (PR 432): sengeliggende sendes ikke som bud, og halvsøsken får sorg og minner | 0.10 |
| `4655ef6` | legning: de fleste par er mann og kvinne | 0.10 |
| `d975c95` | PR 451: reisende går utenom trær, stein og hus på skjermen | 0.10 |
| `145e54e` | gravvern: ingen bygger på en grav | 0.10 |
| `8f24738` | PR 302: varer og farer langt ute (delen VILLMARK) | 0.10 |
| `9efd4fb` | vinterfare: rotter, storm og brann i lageret, med varsel (delen VINTERFARE). Brannen mangler flammer | 0.10 |
| `25c9463` | PR 329: nesten voksne barn kan prøve de fleste jobbene | 0.10 |
| `03fd1a9` | flerefodsler: fødslene følger størrelsen på bygda, så store bygder vokser videre | 0.10 |
| `ebdbbdd` | raskere-leting: letingen etter vei slår opp naboene rett i siden sin, med samme svar | 0.10 |
| `2814474` | PR 465: bytrinn, avlinger, eierskap, meninger, marked, samlinger, kallenavn og innflyttere fra byene | 0.10 |
| `8964035` | Kartet: byer utenfor er piler, navnet står under husene | 0.10 |
| `fc49b9f` | N6: fast handel med andre byer | 0.10 |
| `7a0bf07` | Allierte sender folk som slåss sammen med bygda | 0.10 |
| `53ecf4b` | PR 348: huspanelet viser hvem som bor der, og personkortet har venner og om | 0.10 |
| `eaad161` | PR 475: krøniken i byoversikten | 0.10 |
| `48ad043` | PR 330: ledige hjelper til når hus bygges ut | 0.10 |
| `902f7fa` | PR 403: frøet til kartet i testpanelet | 0.10 |
| `7a34885` | PR 332: lyd til veier og kro | 0.10 |
| `af8bf9c` | jobbvalg: jobbpanelet viser hva personen liker og er flink til | 0.10 |
| `c05b1ea` | forste-30-min: tekst midt i knappene, beskjeder til venstre, og jobber som mangler bygning vises svakt | 0.10 |
| `295ead5` | 0.9: musepekeren er gul og ikke turkis på Windows | 0.10 |
| `78d1993` | PR 477: piler til byer utenfor kartet, bynavn under husene, og beskjeder som ikke dekker topplinja | 0.10 |
| `7763974` | raad: råd om mat to dager før vinteren, og varsel når skogen tar slutt | 0.10 |
| `7ec6612` | vaakner-spredt (med raskere-leting): folk i store bygder våkner innen ti tikk, så morgenen ikke hakker | 0.10 |
| `4d30868` | En vakt som ikke kommer fram til posten sin, holder vakt der den står | 0.10 |
| `e9087b0` | PR 305: bilder av brygge og plass, og hus som følger byens trinn | 0.10 |
| `bdd19e2` | aakeraaret og sopper: stubb og visne planter, fem slag sopp, ren snø og rund tråkket bakke | 0.10 |
| `4e0c659` | lagerbrann: brannen i lageret synes og høres | 0.10 |
| `1549e2e` | Resten av PR 465, og fem feil fra gjennomgangen til Codex i 302, 329 og 330: øvelse i feil jobb, skoleavslutning i gamle lagringer, tom favorittjobb, falskt stormvarsel og stein som alt er levert | 0.10 |
| `9bccd79` | PR 479: 73 leveranser fra Codex (C47 til C179), ingen koblet inn. Regelprøvene kjører færre frø til vanlig. `GARD_ALLE_FRO=1` gir alle, og det kjøres før hver bolk | 0.10 |
| `54c7406` | PR 436: drap med årsaker (lite mat, nød, sinne), tvister om arv og handel, og noen få som er født farlige | 0.10 |
| `3f5b9ca` | PR 506: «Build» på linje med de andre knappene, og selvtesten for bobler under beskjeder | 0.10 |
| `f8d7214` | besok: handelsfolk kommer dobbelt så ofte, også om vinteren, så det blir kortere mellom hvert valg | 0.10 |
| `efd1ba2` | PR 480: matrådet står til noen fisker om vinteren | 0.10 |
| `b66f3cc` | PR 481: uhell skjuler ikke at noen er utslitt | 0.10 |
| `14ce19e` | PR 482: ugyldige ansiktsvekter og fargeramper avvises | 0.10 |
| `0124a41` | PR 484: en avvist ordre fjerner ikke den forrige | 0.10 |
| `db927ad` | PR 476: kortere koblingsprøver | 0.10 |
| `5795bc2` | PR 483: steinveier og bruer, med smalere stier (og PR 331) | 0.10 |
| `c2d4fda` | PR 524: kroa, der folk møtes om kvelden | 0.10 |
| `8430ef5` | Ferdigheter med bonuser: folk velger selv en fordel i faget de blir flinke i | 0.10 |
| `2777ecb` | PR 528: slektsbånd teller også når en forelder er på reise | 0.10 |
| `dd2e347` | PR 527: ingen brannvarsel når bygda mangler lager | 0.10 |
| `5184558` | PR 507: veien fra leir til by i krøniken | 0.10 |
| `406c332` | PR 538: byoversikten i små vinduer, og beskjeder som ikke dekker bynavnet | 0.10 |
| `0ba1cde` | `peker-en-gang`: det musa peker på, finnes én gang per bilde | 0.10 |
| `9a4a34b` | PR 557: 64 leveranser fra Codex, med tre års prøvespill og gjennomgang av 0.10. De nye reglene er ikke koblet til bygda | 0.10 |
| `e4addfd` | PR 558: husene og plassen rundt bålet følger byens trinn | 0.10 |
| `04e5215` | PR 539: lyd til rotter, brann, storm, allierte, sandstorm og geysirer | 0.10 |
| `09cde04` | PR 559: vedvarsel også første vår, og når hytta bare er en tomt | 0.10 |
| `8011d8a` | PR 560: vintermeldingen om mat kommer når maten ikke rekker, og bare da. Koblet i Rasjonflate | 0.10 |
| `4b69c47` | PR 562: skoleavslutningen blir med når jobben velges etter lasting | 0.10 |
| `17b1e37` | Siste del av PR 483: halve bruer kan bestilles på nytt, angring tar bare den ene brua, og en stanset bru stenger ikke for annet veiarbeid | 0.10 |
| `d09b805` | PR 563: byoversikten sier hvor mange som er på reise | 0.10 |
| `67379be` | Kartbilde bygger i Unreal igjen, og den uekte motoren oppdager samme slags feil | 0.10 |
| `a7844fa` | `folkerad-smaa-vinduer`: raden med folk går ikke inn under verktøylinjen | 0.10 |
| `0.10-tre-rettelser` | Bynavn og beskjeder dekker ikke hverandre på kartet, og panelet for mat og ved vises ikke bak det | 0.10 |
| `955e086` | PR 483: ingen kan bygge oppå en steinvei | 0.10 |
| `1ac8f19` | PR 585: skritt på stein og planker, og lyden når noen legger vei | 0.10 |
| `39b8622` | Reisende som vil noe: en mester, en bestilling, varer på krita, værfaste folk og bytte av arbeidskraft | 0.10 |
| `85439ec` | PR 535: feberen går også på reise | 0.10 |
| `191ff6f` | PR 589: 27 leveranser fra Codex, med tolv prøvespill. Merkes i spillet: ingen gave sendes til en by mens et bud er på vei dit | 0.10 |
| `b5c27f7` | `sno-paa-forhaand`: bakken tegnes én bit om gangen når snøen kommer og går, og når stiene endrer seg | 0.10 |
| `5a2c2aa` | PR 483: ingen vei over graver, og ingen graver på vei | 0.10 |
| `331c40b` | `vedvarsel-kompilerer`: samlegrenen lenkes i Unreal igjen | 0.10 |
| `6ffc77d` | PR 595: riktig tekst og kryss i kropanelet, og tilbudet fra handelsfolk bare ett sted | 0.10 |
| `f9c523d` | PR 590: markedsdagen synes, med boder og folk som handler | 0.10 |
| `38ac1fd` | PR 596: msvc-jobben lenker reglene, så navn som mangler, oppdages før Unreal | 0.10 |
| `3fc7d5e` | Tydeligere tekst om fast handel på siden om en by | 0.10 |
| `0ea9aa4` | Bynavnet i krøniken deles på to linjer når det ikke får plass | 0.10 |
| `daba138` | Ytelsesprøven måler rennende elv og letingen til utforskerne | 0.10 |
| `5b980c5` | Testpanelet: handelsfolk kan sendes hjemmefra, og kameraet finner dem | 0.10 |
| `39de25d` | PR 602: «Find the travellers» i testpanelet viser de reisende hele veien | 0.10 |
| `119f602` | Skiltet med lengde og pris på veier er lett å lese i små vinduer | 0.10 |
| `ab87433` | PR 600: drap og angrep mellom innbyggere rundt hvert 4,6. år på vanlig og hvert 3,6. på hard, målt på det store kartet | 0.10 |
| `37d5ac7` | PR 594: ulvene sier fra én gang, de som ligger med feber, spiser i tide, og frost på vanlig måles over flere bygder | 0.10 |
| `da3249c` | Gulrot, potet og rug i åkeren: folk velger, og spilleren kan velge for et jorde | 0.10 |
| `baa0920` | PR 605: ulvene hyler før de biter, ulvedød er en egen dødsårsak, smia sier hva som mangler, og fem andre småfeil fra prøvespillene (C297 til C304) | 0.10 |
| `8cefd8c` | Landet under en by gjøres klart på forhånd, og utforskere med mål langt borte leter raskere, så det ikke hakker | 0.10 |
| `34ae9c7` | **0.10 er låst** her. Alt etter denne raden hører til 0.11 | 0.10 |
| `a153a90` | PR 606: 352 ledige rader på bildearket, og de gamle ferdige figurene i et eget ark | 0.11 |
| `8a58d08` | PR 544: allierte som er truet, ber oss om folk, og innbyggerne avgjør | 0.11 |
| `c68d6a4` | PR 597: brygge, fiskere og handelsbåt | 0.11 |
| `7b9a4f5` | PR 604: avskjed på torget før folk drar i krig, og hjemkomst etterpå | 0.11 |
| `12cd400` | Raskere å lage nye felt: 16 % mindre tid, og helt likt land | 0.11 |
| `1cb9d9b` | PR 609: nylig godkjente idéer lagt i versjoner | 0.11 |
| `4cfaf93` | PR 598: folk oppgraderer veiene selv, fra sti til grus og stein | 0.11 |
| `b901954` | PR 608: lyd til brygga, handelsbåten, løperen og hjemkomsten | 0.11 |
| `5c765db` | PR 578: «Who decides?», fra Off til Film, og åtte områder for seg | 0.11 |
| `53f2a41` | PR 603: den som styrer byen, med fem styreformer. Hver svarer fortsatt for seg selv når en alliert ber om hjelp | 0.11 |
| `9388bdb` | PR 567 og 488: fanen Council og lovene. De er ikke koblet til bygda ennå, så spilleren ser dem ikke | 0.11 |
| `7d08bd6` | Krangler om dårlige byttehandler og arv skjer også på det store kartet | 0.11 |
| `ca3d3c1` | PR 612: lyd til den som styrer byen | 0.11 |
| `bc08667` | PR 610: bygda kan gå til krig mot en annen by, og innbyggerne avgjør | 0.11 |
| `cb01567` | PR 613: de fire lovene gjelder i bygda | 0.11 |
| `f9bcc85` | PR 611: Council viser det ekte styret og lovene | 0.11 |
| `a8d84d4` | Rettet: følget kunne bli borte når tiden flyttes i testpanelet, og Council spådde av og til en avstemning feil | 0.11 |
| `9cd615b` | PR 614: folkene bytter med handelsbåten, bygger brygge og bestiller bruer når området er deres | 0.11 |
| `54003b1` | PR 616: lyd til krigen mot en annen by | 0.11 |
| `8a10de6` | På Film følger bildet det viktigste som skjer | 0.11 |
| `38a2247` | PR 618: kameraet står stille mens introteksten vises | 0.11 |

## Slik låses en utgave

Når alt er grønt, låses utgaven til én commit på samlegrenen. PC-en lager grenen `utgave-<tall>` derfra. Rettelser etter prøven i Unreal legges der, og flettes tilbake til samlegrenen, som alt er åpen for neste utgave.

## Slik prøves en utgave

1. Alle regelprøvene, `Tester/uekte.sh` og `Tester/skjerm.sh` på det som er samlet.
2. Bygg i Unreal på PC-en, og kjør alle selvtestene der. Les linjene `SELVTEST FEIL` i loggen. Et pakket spill svarer 0 også når noe feiler.
3. Åpne lagringer fra eldre utgaver.
4. Skriv «What's new», og pakk.

## Filer

| Hva | Hvor |
| --- | --- |
| Regler | `Source/Gardsspill/Kjerne/Bygd.*` |
| Styring, mål og åpning | `Source/Gardsspill/Spill.*` |
| Tegning av verden | `Source/Gardsspill/Verden.cpp`, `Pensel.*` |
| Knapper, paneler og beskjeder | `Source/Gardsspill/Flate.cpp` |
| Selvtest i spillet | `Source/Gardsspill/Selvtest*.cpp` |
| Regelprøve | `Tester/folk_test.cpp` |
| Tegner bildene | `node Verktoy/skog.js` |
| Pakker spillet og prøver pakken | `bash Verktoy/pakk.sh` (lukk spillet først, ca. 4 minutter) |
| Bygger og prøver alt | `bash Verktoy/prov.sh` (bilder i `Saved/Bilder`) |

Forkastet: `Dal.*`, `Verktoy/dal*.js`, `Verktoy/b_*.py` og konseptbildene i 2.5D. De er ikke slettet.
