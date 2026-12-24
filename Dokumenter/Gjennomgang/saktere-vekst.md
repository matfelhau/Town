# C90 · Hvorfor bygdene vokser saktere

**Prøv fire senger i det første huset før dere kutter byggetiden.** På 240 kart kommer nesten hele fallet ved `72957fd`, som kobler husutbyggingen inn i spillet. Uten rom og etasjer har hvert nytt hus fortsatt bare to senger. Når alle nye småhus får fire og spilleren bygger separate hus, stiger snittet fra 7,08 til 9,29 med vanlig vinter og fra 5,01 til 8,08 med hard vinter. En særregel bare for første hus er et forslag til neste prøve.

## Hvor ble det av folkene?

Antall personer per bygd etter henholdsvis 12 og 36 døgn. Hver rad begynner med fire voksne. Innflyttere og fødsler er samlede hendelser per bygd til og med døgn 12.

| Versjon | Vinter | Dag 12 | Innflyttere | Fødsler | Dag 36 |
|---|---|---:|---:|---:|---:|
| 0.6 | Vanlig | 10,171 | 3,913 | 2,258 | 21,267 |
| 0.7 | Vanlig | 7,075 | 1,383 | 1,692 | 17,300 |
| 0.6 | Hard | 8,396 | 2,746 | 1,650 | 17,058 |
| 0.7 | Hard | 5,008 | 0,171 | 0,838 | 11,833 |

Vanlig vinter gir 743 færre personer i alt på dag 12. Det er 607 færre innflyttere og 136 færre fødsler. Hard vinter gir 813 færre, fordelt på 618 og 195. Ingen døde eller dro det første året. Oppveksten tar 12 dager på begge revisjonene (`Familie.h:10`), og de nyfødte rekker ikke å bli voksne det året.

Jeg delte historikken ved flettingene og sammenliknet til slutt husendringen med den direkte forelderen. Alle tall nedenfor gjelder dag 12.

| Revisjon | Vanlig | Hard |
|---|---:|---:|
| `6ca8d3f` | 10,171 | 8,396 |
| `08ec04e` | 10,021 | 8,458 |
| `14189aa` | 10,021 | 8,458 |
| `221e116` | 10,013 | 8,429 |
| `72957fd` | 7,075 | 5,008 |
| `1649790` | 7,075 | 5,008 |

## Hvorfor ledige senger avgjør

Jeg la tellere ved hvert avbrudd i `Kjerne/Bygd.cpp:848–855` på 0.7 og tilsvarende i 0.6 (836–846). Hver morgen teller én gang, i den rekkefølgen spillet prøver vilkårene. Tabellen viser **antall morgener** av 2 880 per rad.

| Vinter og variant | Fødsel | Vinterstopp | Ingen ledig seng | Ledig, men holdt av | For lite mat etter sengesjekken | Innflytting |
|---|---:|---:|---:|---:|---:|---:|
| Vanlig 0.6 | 542 | 720 | 287 | 392 | 0 | 939 |
| Vanlig 0.7 | 406 | 720 | 911 | 511 | 0 | 332 |
| Vanlig 0.7 uten tilbygg | 394 | 720 | 758 | 469 | 0 | 539 |
| Hard 0.6 | 396 | 1200 | 333 | 292 | 0 | 659 |
| Hard 0.7 | 201 | 1200 | 1287 | 151 | 0 | 41 |
| Hard 0.7 uten tilbygg | 239 | 1200 | 1139 | 199 | 0 | 103 |

Et par som ikke har fått barn de siste 12 dagene holder av én seng (`Bygd.cpp:826,852`). Fire voksne med to par må dermed ha **minst sju** senger før noen kan flytte inn. To gamle hus ga åtte. Tre nye småhus gir seks. Samtidig bestiller spilleren først mer plass når antall folk når sengetallet (`Provespiller.h:75–79`). Med seks senger og fire voksne venter spilleren derfor på fødsler. De krever blant annet mat, ledig seng og riktig årstid (`Familie.cpp:78–92`). Null i matkolonnen utelukker ikke indirekte matvirkninger. Hard vinter stenger fem morgener mot tre (`Tall.h:12`, `Bygd.cpp:851`).

## Regel for regel

I kopier av 0.7 prøvde jeg alle kombinasjoner av disse fire endringene. Grunnverdiene i 0.6 står i `Tall.h:42–45`.

- **S** gir fire i stedet for to senger per nytt hus i `Husbygg.cpp:18`.
- **T** setter arbeidet for småhus fra 200 000 til 80 000 i `Bygd.cpp:22`.
- **P** setter ved og stein fra 30 og 10 til 16 og 6 i `Bygd.cpp:21`. Både T og P bruker gamle tall fra `tall` i stedet for `husbygg`.
- **U** hopper over `ByggUt` i `Provespiller.h:78`. Spilleren setter opp nye hus når den trenger plass.

| Endringer | Vanlig | Hard | Med U i tillegg | Vanlig | Hard |
|---|---:|---:|---|---:|---:|
| Ingen | 7,075 | 5,008 | U | 7,888 | 5,425 |
| S | 7,971 | 6,617 | SU | 9,292 | 8,075 |
| T | 5,879 | 4,871 | TU | 6,850 | 5,279 |
| P | 7,058 | 4,967 | PU | 7,658 | 5,546 |
| ST | 7,771 | 6,658 | STU | 9,992 | 8,513 |
| SP | 7,658 | 6,367 | SPU | 9,188 | 8,354 |
| TP | 5,754 | 4,917 | TPU | 6,825 | 5,833 |
| STP | 7,971 | 6,754 | STPU | 9,983 | 8,446 |

For å fordele samspillet regnet jeg endringen når én regel legges til, i alle 24 rekkefølger, og tok gjennomsnittet per regel. Positive tall er gjenvunnet folketall ved å gå tilbake til den gamle løsningen. Dette er én måte å fordele virkningen på.

| Regel | Vanlig | Hard |
|---|---:|---:|
| Senger | +1,912 | +2,198 |
| Arbeid | -0,297 | +0,068 |
| Materialer | -0,056 | +0,043 |
| Separate hus | +1,349 | +1,127 |
| Sum fire endringer | +2,908 | +3,438 |
| Rest opp til målt 0.6 | +0,188 | −0,050 |

Kortere arbeid alene ga 5,879 mot 7,075 med vanlig vinter. Med fire senger og uten tilbygg ga samme kutt 9,992 mot 9,292. Å legge sammen enkeltprøvene ville derfor gitt feil svar.

Andre kontroller ble kjørt enkeltvis fra uendret 0.7. De overlapper med virkningene over.

| Hva ble tatt ut i kopien | Vanlig | Hard |
|---|---:|---:|
| Avsatt seng ved innflytting, `Bygd.cpp:852` | 9,317 | 5,563 |
| Vedreserve til vinteren, `Husarbeid.cpp:42–44` | 7,367 | 5,154 |
| Vinterstopp kun for innflyttere, `Bygd.cpp:851` | 7,683 | 5,075 |
| Fartstap for flere byggere, `Husbygg.cpp:84` | 7,075 | 5,008 |
| Rom og etasje ned til 80 000 arbeid hver, `Husbygg.cpp:43–44` | 6,529 | 5,458 |

**Forslag til spilleren i prøven.** Bestill plass når folk pluss reserverte senger fyller kapasiteten. Behold vernet for kommende barn og vinterved. Prøv det først med dagens priser og mål kalde netter, fødsler og innflyttere samtidig. Denne endringen av bestillingsgrensen er ikke målt.

## Gjenta målingen

Jeg bygde hver revisjons `Source/Gardsspill/Kjerne/*.cpp` med Clang 20.1.8, C++20 og `-O2` i separate mapper utenfor repoet. Bruk `Provespiller.h` fra `1649790` for alle. På eldre utgaver uten `Husarbeid.cpp` teller spilleren fire senger per hus og bare tomter som byggeplasser, summerer 16 ved og 6 stein minus leverte varer per tomt, teller fisk og kål som mat og hopper over tilbygg. Ingen katalog for utseende.

For hver vinter og hvert heltall `i` fra 1 til 240, start en ny `Bygd g` og `Provespiller p`. Kall `g.NyDal(i * 7919u)` som i `Tester/spiller_test.cpp`, og sett `g.vanskelighet = Vanskelighet::Hard` etterpå i den harde serien. Hvert tikk kjøres `p.Tikk(g,100)` før `g.Tikk()`. Tell `Hendelse::Kom` og `Hendelse::Fodt`, tøm `g.hendelser` og les `g.folk.size()` etter 12 og 36 ganger `DOGN` (5 400 tikk). Mellomrevisjoner og regelkopier kjøres i 12 døgn. De to endepunktene kjøres i 36. Tallene fra oppgaveteksten er ikke nøyaktig gjenskapt. Med de første 24 frøene fikk jeg 10,33 og 6,83 på vanlig vinter mot 8,71 og 4,75 på hard.
