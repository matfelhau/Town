# Lyd og musikk

All lyd regnes ut av spillet selv og er laget for dette spillet. Det finnes ingen lydfiler og ingen lisenser å holde styr på.

| Hva | Hvor |
| --- | --- |
| De 114 lydene, og det som lytter til bygda, et angrep, dyrene og behovene | `Source/Gardsspill/Kjerne/Klang.*` |
| Naturen og melodiene | `Source/Gardsspill/Kjerne/Lydbilde.cpp` |
| Lyden av stedet kameraet ser på | `Source/Gardsspill/Kjerne/Landskap.*`, prøvd i `Tester/landskap_test.cpp` |
| De fire landene langt borte | `Source/Gardsspill/Kjerne/Biomlyd.*`, prøvd samme sted |
| Kroa: krus, benker, skål og peis | `Source/Gardsspill/Kjerne/Stedlyd.*`, prøvd i `Tester/lyd_test.cpp` |
| Vinterfarene og allierte som kommer | `Source/Gardsspill/Kjerne/Farelyd.*`, prøvd i `Tester/lyd_test.cpp` |
| Brygga, handelsbåten, og bud og svar mellom oss og allierte | `Source/Gardsspill/Kjerne/Kailyd.*`, prøvd i `Tester/kailyd_test.cpp` |
| Den som styrer byen | `Source/Gardsspill/Kjerne/Styrelyd.*`, prøvd i `Tester/styrelyd_test.cpp` |
| Stemmene til folk | `Source/Gardsspill/Kjerne/Stemme.*` |
| Miksen: hva som slipper til, og hvor sterkt | `Source/Gardsspill/Kjerne/Miks.*`, målt i `Tester/miks_test.cpp` |
| Avspillingen i Unreal | `Source/Gardsspill/Lyd.*` |
| Prøven, som også skriver lydene som WAV | `Tester\lyd.bat Saved\Lyd` |

- **Natur:** følger kameraet, og hvert biom har sin egen stemning: måker og bølger ved kysten, frosker i myra, bier i blomsterlunden, ulende vind på tundraen, i fjellet og i kløften, og tung rumling i askelandet. Om vinteren er det nesten bare vind igjen.
- **Musikk:** dag, natt, forside, sorg, fare og fest. Bare forsiden, fare og fest spilles uten lang pause. I rask fart går dagens melodi videre om natten, for natten er så kort.
- **Av seg selv:** `Lytter` leser bygda og melder fra om fottrinn, spising, trær som begynner å falle, kvelden, nye innbyggere og arbeidet i sankerhytta og skogvokterhytta.
- **Stemmer:** *slått av* (`ULyd::bSnakk`) til Mathias har valgt nye. Slik er de laget: når folk prater, bytter de på å si korte lyder uten ord. Tone, klang, tempo og svingninger regnes ut fra id, kjønn og alder, så de lagres ikke. Sultne snakker mørkere, saktere og svakere. Høyst to stemmer høres om gangen, og bare nær kameraet. Venner snakker lyst og livlig og ler av og til, og uvenner kort, mørkt og hardt.
- **Søvn:** hver tredje snorker svakt når kameraet er nær, og aldri to samtidig.

## Landskapet

`SeOmland` leser bygda fire ganger i sekundet og sier hva som ligger innen 14 ruter fra midten av kameraet. `Landskapslyd` lager lyden, og `Lydbilde` blander den inn i naturen, så den følger lydstyrken for Nature.

| Sted | Lyd | Når |
| --- | --- | --- |
| Hav | Dønning langt ute, og vann som trekker seg tilbake over småstein | Vann i kystbiomet |
| Elv | Bekken fra før, nå fra den siden elva ligger på | Smalt vann |
| Stryk | Vann som presses mellom steiner | Vadesteder |
| Innsjø | Et klukk mot land av og til, nesten stille om vinteren | Vann som er bredt til alle kanter |
| Dyp skog | Mørkt sus i kronene, en stamme som knirker, en hakkespett om dagen | Tette trær |
| Fjell | Småstein som løsner | Fjell, og svakere i kløft, aske og tundra |
| Tørt land | Sand og tørt gress som visler i vindkastene, tre ganger så sterkt i en sandstorm i ørkenen | Kløft og ørken, og svakere i aske |
| Blomstereng | En lerke, bare om dagen i oppholdsvær | Blomst og eng om våren |
| Ovner | Dempet glo og smell gjennom veggen | Hus med `varme` igjen, vinternetter |
| Ørkenen | En dyp tone når sanden raser nedover en sanddyne og synger, hvert halve minutt | Ikke i uvær |
| Regnskogen | Sikader og en fugl med bøyde fløyt om dagen, trefrosker om natten, og det drypper alltid fra bladene | Ingen hakkespett her |
| Kildelandet | Vann som koker, og damp. Den nærmeste geysiren rumler og bruser når den gjør det i spillet | Sterkest ved `Slag::Berg` i biomet, for det er terrassene og geysirene |
| Saltsletta | Nesten stille: et tynt plystr i krystallene, og salt som sprekker | Alltid |

- Spillet har ingen fosser ennå. En foss skal føres som `stryk` i `SeOmland`.
- Alt glir over på omtrent halvannet sekund. Land ingen har sett, høres aldri.
- Ingenting lagres. Lagene bruker 864 byte, og ingen lydklipp.

## Styrkene

`Tester/miks_test.cpp` måler lydstyrken slik øret hører den (LUFS), og sier fra når noe havner på feil plass. Rekkefølgen, fra svakest til sterkest: det folk gjør hele dagen (-34 til -24), knappene (-27 til -21), dyrene (-25 til -20), nyheter (-23 til -16) og alarmen (-13,5). Naturen ligger rundt -30, uvær og brann rundt -20 og musikken rundt -23.

Er en ny lyd for høy eller for lav, får den en linje i `Nivaa` i `Miks.cpp`. Ikke endre selve lyden, og ikke styrken der den spilles. Det som gjentas, skal høyst komme to ganger i sekundet; det styres i `Avstand`.

## Kobling i Spill.cpp

`Lyd->Folg(...)` nederst i `Oppdater` styrer natur, døgn, musikk og det `Lytter` hører. Slagene i arbeidet spilles sammen med flisene og sprutet, med `Lyd->Spill(...)`.

Den siste verdien i `Folg` er `Tid`. Den styrer også munnen og boblen i `TegnFolk`, der hver får snakke i 2,4 sekunder. Endres det tallet, må `Lytter::TUR` i `Klang.h` endres likt.

## Miksen

`Vekten` i `Miks.cpp` deler lydene i tre. **Varsler** (feil, alarm, brann, død, ulver, lyn) har egne stemmer, og alt annet dempes mens de spilles. **Vanlige** er knapper, mål og store hendelser. **Små** er arbeid, skritt, dyr og behov. De blir sjeldnere og svakere jo travlere det er, så hundre folk låter nesten like høyt som åtte. En ny lyd som kommer ofte, må stå under små.

Prøven spiller en hel bygd med 8 og 100 folk og feiler hvis miksen sprenger, bråker eller gjemmer varslene. Med en mappe som argument skrives `bygd-100-fart-1.wav`, så den kan høres.

## Koblet til spillet

- Forsiden spiller `Lyd->Forside()` i stedet for `Lyd->Folg(...)`.
- `ASkog::Nullstill` kaller `Lyd->Nullstill()`, så fest, sorg, vær og ventende lyder ikke følger med til en annen bygd eller til forsiden.
- Folk vasker seg med lyd, og døra på utedoen høres. Den som får en jobb, svarer med sin egen stemme.
- Dyrene i `Natur.*`: ender snadrer, frosker kvekker, småfugler kvitrer og letter, reven bjeffer når den setter seg, og det plasker når en fisk eller frosk treffer vannet. `FNatur::Laater` sier hva som er der, og `TegnVerden` gir det til lyden.
- Venner prater mykt og uvenner skarpt (`Lyd->Forhold`).
- Hendelsene i `ASkog::LesHendelser`: nytt par, fødsel, noen som kommer, venner, forsoning, uvenner, krangel, uhell og den som sovner av utmattelse.
- Angrep: `ASkog::StellKrig` kaller `Lyd->Angrep(...)`. Alarm, slag, port, brann og musikk kommer av seg selv.
- Andre byer: `ASkog::SettNabosyn` gir `Nabotegning.Naer(...)` til `Lyd->Folkeliv`. En by noen ser nå, høres sterkere jo nærmere kameraet er og jo flere som bor der.
- Gruven, smia og ulvene: slagene spilles i `Spill.cpp` sammen med gnistene. `Verkstedlyd` og `Ulvelyd` i `Hendelsesflate.cpp` spiller `Smidd` når et verktøy er ferdig, `Brakk` når et ryker, `Ulvehyl` når de er i skogen, `Varsko` når en vakt ser dem, `Knurr` når de truer, biter eller tar mat, og `Klynk` når en blir jaget eller felt. `Varsko` er jern som slås, så den ikke forveksles med hornet i et angrep.
- Dyrene i `Natur.*`: ender snadrer, frosker kvekker, småfugler kvitrer
- Sankeren og skogvokteren har lyd når de sanker, planter og hogger.

`Tester/skjerm.sh` kjører lyden med, uten å spille den. Med `-Lydfil=<fil.wav>` til `Kjor` skrives alt som ville vært hørt.

## Klart til bruk

Dette er laget og prøvd, men ingen kaller det ennå. Den som bygger oppgaven, legger inn kallet.

| Oppgave | Kall |
| --- | --- |
| F2, død | Koblet til i `LesHendelser`: `Lyd->Sorg()` én gang, også når flere dør samtidig, siden den døde begraves i samme hendelse. Den spiller klokken og den stille melodien. `ELyd::Farvel` høres ved `Hendelse::Varsel` |
| W4, gruve og smie | `ELyd::Gruvehakke`, `Ambolt` og `Blasebelg` på hvert slag, ganget med `Naer` som de andre jobbene |
| W5, ulver | `ELyd::Ulvehyl`, gjerne litt før de kommer. `Klinge`, `Stoet` og `Falt` passer også der |
| V1 og V3, uvær | `Lyd->Vaer(Regn, Storm)` når været endrer seg, fra 0 til 1. Fuglene tier og vinden øker av seg selv. `ELyd::Lynnedslag` når lynet slår ned nær, og `Torden` et par sekunder etter et lyn langt borte |
| D1, D2, D3, D4 og D5, dyr | `Lyd->Dyr(Id, ELyd::Sau, Sted, bUro)` hvert bilde for hvert dyr nær kameraet, før `Lyd->Folg(...)`. Lyden bestemmer selv når dyret sier noe. Hanen galer når natten er over. `ELyd::Hov` spilles på hvert skritt til en hest, ganget med `Naer` |
| W10 og W12, farlige dyr og vakt | `ELyd::Bjorn`, `Orn`, og `Gaas` eller `Hund` med `bUro` når noen nærmer seg |
| K12, behov | `EHverdag::Spiser` ved langbordet og `Bronn` ved brønnen, når de bygningene finnes: `Lyd->Hverdag(Id, EHverdag::Spiser, Sted)` hvert bilde så lenge det varer, før `Lyd->Folg(...)` |
| K12, ordre | `Lyd->Svar(Folk, bJa)` i `ASkog::Kortsvar`, når personkortet er inne |
| K7, bryllup og fest | `Lyd->Fest(true)` én gang når noen gifter seg, og `Lyd->Fest(false)` ved andre fester. Klokker, jubel og dansemusikk kommer av seg selv. `ELyd::Frieri` når noen får ja |
| Familier | `ELyd::Spedbarn` når et lite barn gråter om natten, ganget med `Naer`. Fødselen høres alt |
| Folk samler seg (0.10) | Koblet til i `Lytter`. Ved en begravelse slår `Sorgklokke` én gang, stille, når den første er framme ved graven, og den stille melodien spilles så lenge kameraet er i nærheten (`Lytter::Avskjed()`). På markedsdagen høres `ELyd::Handel` ved bålet hvert 2,5 til 5,3 sekund. Ingen stemmer |
| Avskjed før krig (0.11) | Koblet til i `Lytter`. Den samme stille melodien som ved en begravelse spilles mens de tar farvel, uten klokke. `Avmarsj`, rolige trommeslag som går sin vei, høres én gang når følget går. Når de kommer hjem og blir tatt imot, høres `Jubel` én gang, svakt. Har noen falt, høres `Stillehjem` i stedet, trommen som kommer hjem og stanser, og den stille melodien |
| Brygge, båt og bud (0.11) | Koblet til i `Kailyd`, som `ULyd::Folg` kaller. Nær brygga høres `Skvulp` hvert tredje til sjette sekund, svakere om vinteren, og `SkrittPlanke` når noen går ut for å fiske. Hamringen og plasket kommer fra `Spill.cpp`. `Baatklokke` når handelsbåten kommer, `Fortoyd` når den legger til, `Seil` når den drar, og `Handel` når det byttes. `Sendebud` når en alliert spør om hjelp eller en by vil bli alliert, `Allianse` ved ja, `Avslag` når ingen går, og `Brutt` når alliansen er over |
| Den som styrer byen (0.11) | `Styrelyd` sammenligner styret før og etter morgenen, og `Kailyd` spiller det i køen: `Leder` for en ny leder, `Stemt` når et valg eller en avstemning er avgjort, `Styreform` når byen styres på en ny måte, `Protest`, dempet, når flere enn før står på torget og ikke noe større hendte, og `Oppror` enten lederen falt eller ikke. Hendelsene har `Hendelse::lyd`, så feillyden ikke spilles i tillegg. En ny lov: legg `if (!ny && Lovstemt(forrige, b.<lovboka>)) nyhet(Effekt::Stemt, 0.7f);` ved siden av i `Kailyd::Folg` når lovboka ligger i bygda |
| Krig mot en annen by (0.11) | `Krigslyd` følger krigsboka, og `Kailyd` spiller det i køen: `Krigstale` når innbyggerne vil i krig, og `Fjernkamp`, dempede trommer langt borte, når våre er framme. Følget får `Avmarsj` én gang: av `Lytter` etter avskjeden, ellers av `Kailyd`. Hjemkomsten får også bare én lyd, `Jubel` eller `Stillehjem`. Det er alltid den stille når de tapte eller noen falt. Slaget kalles med `Lyd->Angrep(..., true)`. Da høres det bare når kameraet er der, uten alarm hjemme, og ingenting røper hvordan det gikk før de er tilbake. `klang::HarLyd` sier hvilke beskjeder som ikke skal ha feillyden |
| Nyheter om morgenen | Det meste hender på det samme tikket. `Kailyd` spiller én nyhet om gangen med 4,6 sekunder mellom, etter sorgklokken hvis noen er død, og ingen når det er kamp hjemme. En ny nyhet fra andre byer bør legges i den samme køen (`nyhet`) |
| Vinterfarene (0.10) | Koblet til i `Farelyd`, som `ULyd::Folg` kaller. Rottene gnager i det nærmeste lageret om natten, omtrent hvert tiende sekund (`Gnag`, og av og til `Rotte`). Når det brenner i et lager, høres `Tent` én gang og `Boette` så lenge noen slukker; knitringen er `Lyd->Brann`. Vinterstormen er vind i omtrent halv styrke, og den når ikke de fire landene langt ute |
| Allierte (0.10) | Koblet til samme sted. `Hjelpere`, en lys lur og skritt, høres én gang når en flokk som skal verne byen, er framme |
| N3 og N4, handel | `ELyd::Handel` når en handel er gjort. `ELyd::Reisende` når noen fra en annen by kommer. `ELyd::Vogn` hvert halvannet sekund for en kjerre som ruller, ganget med `Naer` |
| 0.9, tegn fra ånden | `ELyd::TegnFugl`, `TegnDrom` eller `TegnIld` når spilleren gir tegnet, og `ELyd::Tolket` når noen tror på det, ganget med `Naer`. Den som ikke bryr seg, gir ingen lyd. De tre deler den samme lille melodien, så nye tegn bør bruke den (`e, h, a`) |
| 0.9, allianser | Koblet til i `Kailyd` (0.11), så ikke spill `ELyd::Allianse`, `Brutt` eller `Sendebud` i tillegg |
| 0.9, mur og port | `ELyd::PortOpp` og `PortIgjen` når den åpnes og stenges, ganget med `Naer`. `ELyd::Murbrudd` når et stykke av muren gir etter. Når selve porten ryker, brukes `Gjennom`. I et angrep spiller `Slaglytter` `Gjennom` for begge, så spill ikke `Murbrudd` i tillegg der |
| 0.9, legehytta | `ELyd::Morter` hvert andre til fjerde sekund mens legen arbeider, ganget med `Naer`, og `ELyd::Frisk` når noen er blitt frisk |
| 0.10, kroa | Koblet til. `Lyd->Kro(Id, Bygd.Kroa(Id), Sted)` hvert bilde for hver kro nær kameraet, også når den er tom, før `Lyd->Folg(...)`. Krus, benker, skålen når det kommer noen til, og peisen kommer av seg selv (`Kjerne/Stedlyd`), så `ELyd::Skaal` skal ikke spilles i tillegg. Ingen stemmer |
| W6, veier og bruer | Koblet til. `ASkog::Underlaget` i `Veiflate.cpp` sier hva skrittene går på, og `LeggerStein` velger `ELyd::Brostein` for veien og `Hamre` for bruene. En stein kommer annethvert slag |
| V1, brann | `ELyd::Tent`, `Boette` og `Raser`. Skal ilden høres hele tiden uten et angrep, må `Omgivelser::brann` fylles i `Lytter::Se` |

Tabellene har plass til 15 biomer (`BIOMPLASS`). Kommer det et biom til, stopper byggingen til tallet er økt og det har fått en kolonne i `Lydbilde::Sett` og `Landskap.cpp`.
