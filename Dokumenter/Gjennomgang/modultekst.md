# Engelsk tekst i modulene som venter

C171. Gjennomgangen følger [Sprak.md](../Sprak.md). Endre først meldingene som kan røpe en plan, slå fast en mistanke eller love et resultat. Tabellene viser tekstforslag. Ingen spilltekst er endret.

## Hva kan spilleren vite?

Navnene i eksemplene står for verdier fra spillet. Bruk navnet som faktisk er kjent. Er en melding om en annen by ennå ikke kommet frem, skal den heller ikke stå i dagboka. En tryggere formulering alene holder ikke en hemmelighet skjult.

| Sted i Kjerne | Nå | Forslag | Når det er sant |
| --- | --- | --- | --- |
| Byraad.cpp 12 | Oak is waiting for conditions to change | No news from Oak | Bare ved manglende nytt fra byen. En ugyldig plan forteller ingenting om hvorfor byen venter. |
| Byraad.cpp 21 | Oak wants more homes because space is tight | Oak needs more houses | Vis først når vi kjenner boligsituasjonen. |
| Byraad.cpp 22 | Oak is gathering food for the days ahead | Oak plans to gather food | Ved kjent plan. Valg av mat i rådet viser ikke at innsamling har begynt. |
| Byraad.cpp 23 | Oak wants to trade for supplies | Oak wants to trade | Ved kjent ønske. Vent med å nevne bestemte varer til et tilbud finnes. |
| Byraad.cpp 24 | Oak seeks an alliance with a trusted neighbour | Oak wants an ally | Ikke røp tilliten til en tredje by. Ved tilbud til oss passer «Oak wants an alliance with us». |
| Byraad.cpp 25 | Oak is arming because they fear a neighbour | Oak is preparing for a fight | Bare ved kjent opprustning. Hold frykt og selve planen skjult. |
| Byraad.cpp 26 | Oak is demanding goods from a weaker neighbour | Oak wants goods from us | Ved krav til oss. «Weaker» bygger på rådets styrkesammenligning. |
| Byraad.cpp 27 | Oak is planning an attack over a recent wrong | Raiders from Oak are on their way | Bare når en flokk er sett, opphavet er kjent og det faktisk er et raid. Ellers bruk «An armed group is heading our way» ved synlig fare. Ikke meld rådets hevnmotiv. |
| Byraad.cpp 28 | Oak is asking for help because food is scarce | Oak has asked us for food | Bare når forespørselen om mat er kommet frem. |
| Kallenavn.cpp 19 | Known far and wide as the largest town | Known for its many people | Linje 29–41 sammenligner med den midterste byen. En enda større by kan finnes. |
| Kallenavn.cpp 20 | Known far and wide as the safest place to live | Known for a long stretch of peace | Linje 42 teller tid uten vold i egen by. |
| Kallenavn.cpp 21 | Known far and wide for its full stores | Known for its wealth | Varer per person sier ingenting om ledig plass på lageret. |
| Kallenavn.cpp 22 | Known far and wide as a town no one dares to attack | Feared by other towns | Ryktet gjør ikke byen usårlig. De fire variantene blir kortere uten «far and wide». |
| Tvist.cpp 46–49, 82–86 | Ida feels cheated by Bo at the market. The jar was cracked | Ida says the jar from Bo was cracked | Hendelsen lages fra et bytte og forholdet mellom folkene. Det finnes ingen uavhengig kontroll av krukken. |
| Feide.cpp i #436, Uro | Ida was seen standing outside Bo's door in the night | Someone saw Ida outside Bo's door last night | Bare ved kjent observasjon. Uten kjent vitne eller identitet, behold saken skjult. Ei dør er ikke bevis på skyld. |
| Person.cpp i #436, Aarsak | over nothing at all | for no clear reason | Bruk bare om synlig hendelse uten kjent grunn. Ved ukjent drapsmotiv, avslutt etter hendelsen. |
| Person.cpp i #436, Aarsak | and no one knows why | La tillegget falle bort | Fortelleren vet ikke hva alle vet. Ved ukjent gjerningsperson beholder Feide ansvaret for hele meldingen. |

**De fem andre varene i Tvist.cpp 82.** Med samme kildeangivelse blir resten «Ida says the scarf from Bo came apart», «Ida says the honey from Bo was watery», «Ida says the basket from Bo fell apart», «Ida says the candle from Bo wouldn't light» og «Ida says the toy from Bo broke that day».

I Byraad er `Hvorfor` en forklaring av et internt valg. Behold hele grunnen i utviklerprøven. Forslagene over gjelder den senere visningen til spilleren. Det er ikke påvist at alle disse planene vises i dagens spill.

## Der to moduler lager én setning

| Sted | Nå | Forslag | Grunn |
| --- | --- | --- | --- |
| Bytrinn.cpp 11–14, Samfunn.cpp 23 | Camp / Village / Town / City | Camp / Small town / Town / City | Ordet «village» er forbeholdt opphav. Dette gjelder visningsnavnene, ikke verdiene som lagres. |
| Samfunn.cpp 23 | Our camp has grown into a village | Our camp has grown into a small town | Ved neste overgang blir «Our small town has grown into a town» tomt. Bruk «Our town has grown to 40 people» med faktisk folketall i stedet for en fast verdi. Siste overgang kan være «Our town has grown into a city». |
| Kronike.cpp 26 | We established our settlement / Three settlements were established | We founded our town / We founded three towns | Bruk «town» i begge variantene. Hvis tallordet fortsatt kommer først, bruk «Three towns were founded». |
| Kronike.cpp 27 | Ida came into the world / Three children came into the world | Ida was born / Three children were born | Den korte varianten fungerer også uten navn, «A child was born». |
| Kronike.cpp 28 og Kronikekobling.cpp 23 | Ida and Bo got married / Three weddings took place | Ida and Bo became a couple / Three couples got together | Koblingen reagerer på `Hendelse::Par`. Vent med «got married» til det har vært et bryllup. Ved manglende navn passer «Two people became a couple». |
| Kronike.cpp 29 og Kronikekobling.cpp 39 | We lost Ida / We mourned Ida / Three lives were lost | Ida died / Three people died | Det finnes en offentlig grav. Bruk «Someone died» uten navn. Ikke innfør skjult dødsårsak. |
| Kronike.cpp 30 og Kronikekobling.cpp 25–29 | It was a harsh winter / Winter was hard | Someone was cold that winter | Det holder at én person var kald én natt. Bruk navnet hvis koblingen tar det med. |
| Kronike.cpp 33 | We grew to a new stage / Three new stages were reached | Our town grew / Our town grew three times | Bruk helst det konkrete trinnet hvis det er kjent. Endre også malen for tall først, ellers blir rekkefølgen feil. |
| Kronikekobling.cpp 49 | a storehouse | a storage building | «Storage» følger ordlista. Behold «a healer's hut» på linje 56, i tråd med Lege.cpp. |
| Samfunn.cpp 122 i #436 | Market day: 4 households traded 6 things | 4 households traded goods at the market | Hvis begge tall skal stå, bruk antall bytter fra `marked.sist.size()`, «4 households made 3 trades at the market». Bøy «trade» i entall. |
| Tvist.cpp 87 | Ida and Bo have settled the bad trade | Ida and Bo settled their quarrel over the trade | De er blitt enige. Ingen har avgjort at handelen var dårlig. |
| Flytting.cpp 28 i #307 | . Brought 2 wood | . They brought some wood | Vis mengden ved siden av varen, for eksempel «Wood × 2». |
| Innflytter.cpp 14 | Ida moved here from Oak, trusting our alliance | Ida moved here from Oak because our towns are allies | Alliansen er kjent. «Trusting our alliance» lyder som en vurdering av sinnelaget. |
| Innflytter.cpp 15 | Ida moved here from Oak, where every bed was taken | Ida left Oak because there weren't enough beds | `folk > senger` viser at det er for få senger. |
| Innflytter.cpp 13–17 | Came to be near a friend. / Came because the towns are allies. / Left because every bed was taken. / Came to find work in a bigger town. / Came to see something new. | To be near a friend / Our towns are allies / Too few beds back home / To find work / To see something new | På kortet under en overskrift som «Why Ida moved here». Ingen sluttpunktum på frittstående linjer. |

Kronike setter i dag sammen prefiks, navn og suffiks på linje 72–75. Sjekk både manglende navn og de to variantene som velges fra dagnummer. De samlede meldingene fra tre hendelser får tallet før teksten på linje 68–69. Et bytte av bare suffikset er ikke alltid nok.

## Hjelp, vilkår og årsaker

| Sted | Nå | Forslag | Grunn |
| --- | --- | --- | --- |
| Seilas.cpp 15, 42 | The boat needs repairs first | Choose a boat / Repair the boat first | Samme svar brukes for ukjent båt og for lav stand. Skill dem før teksten vises. |
| Seilas.cpp 15, 44–45 | Not enough people for the boat / Too many people for the boat | Choose at least 2 people / Choose at most 5 people | Bruk `MINST` og `MEST` fra Seilas.h så spilleren vet hvordan turen blir mulig. |
| Seilas.cpp 15, 46 | Someone is already at sea | Choose someone who is free / Choose each person only once | Avviser også samme id to ganger. Ingen trenger å være ute. |
| Seilas.cpp 15, 49 | Not enough food and water | Check the food and water for the trip | Det kan mangle bare én av delene. Vis heller «Bring more water» eller «Bring more food» når underskuddet er kjent. |
| Seilas.cpp 15 | Nobody sails out in a storm / Too far away | No one sails in a storm / Choose a closer destination | Følg «no one» og gi et konkret råd. |
| Mening.cpp 13–17 | Food in store / Low food stocks | Enough food / Food is running low | Regelen måler dager med mat. |
| Mening.cpp 14 | Friends nearby | Several friends | Måler hvor mange venner personen har. Ingen avstand inngår. |
| Mening.cpp 15 | Lost neighbours | I miss my neighbours | Døde naboer, ikke savnede. I en hel setning med navn, «Ida mourns the neighbours who died». |
| Mening.cpp 17 | Better yesterday / Worse yesterday | Yesterday still helps / Yesterday still weighs on me | Bidraget på linje 30 er relativt. I går kan ha vært vanskelig selv om dagen gir et positivt bidrag i dag. |
| Kunnen.cpp 16, 20, 40 | Longer axe life / Longer pickaxe life / Longer basket life | Axes last longer / Pickaxes last longer / Baskets last longer | La redskapet være subjekt. |
| Kunnen.cpp 24, 45, 51 | Less bait / Longer sight range / Less coal | Uses less bait / Sees further / Uses less coal | «Less» alene kan høres ut som en mangel i stedet for en fordel. |
| Slektsmakt.cpp 17 | Unfair treatment of others | Treated others unfairly | Vis med familienavnet som overskrift så det er tydelig hvem som handlet. |
| Villvarer.cpp 14, 26 | Eases both hunger and thirst, but spoils in a week | Eases hunger and thirst. Keeps for 8 days | Bruk verdien fra tabellen. Én uke og åtte dager er forskjellige tidsrom. |
| Villvarer.cpp 15, 26 | Grows all year, but spoils in days | Grows all year. Keeps for 5 days | Oppgi faktisk holdbarhet som for kaktusfrukt. |
| Villvarer.cpp 27, Villfare.cpp 95 | Cures snakebites and helps against fever / Rest helps. A healing plant cures it faster | Helps with snakebites and fever / Rest helps. A healing plant speeds recovery | Planten påvirker endringen i gift. Den gir ingen garanti for å bli frisk. |
| Villvarer.cpp 27 | Its smoke keeps the mosquitoes away at night. It never grows back | The smoke keeps mosquitoes away at night. This supply of sulphur won't return | Unngå at «it» kan peke på røyken. I samme visning kan varen hete «Sulphur». |
| Villfare.cpp 94 | The sky is turning yellow. A sandstorm comes tomorrow | The sky is turning yellow. A sandstorm is coming tomorrow | Naturlig varsel. Bruk bare med sikkert varsel for neste dag. |
| Villmarken.cpp 104 i #302 | Bo was burned by a geyser and needs a few days to heal | Bo was hurt by a geyser. Recovery takes a few days | Nøktern melding. Når et barn eller en eldre rammes, bruk «Bo needs a few days to recover». |
| Villmarken.cpp 131–132 | 2 pieces of fruit preserved with salt / 2 pieces of fruit from far away went bad | We salted 2 pieces of fruit / 2 pieces of fruit spoiled | Si hva byen gjorde. Behold entallsformen «1 piece». |
| Villmarken.cpp 144 | Ida is recovering from a snakebite, thanks to a healing plant | Ida is recovering from a snakebite | Planten ble gitt, men også hvile og alder inngår. Ved behov kan neste setning være «Ida used a healing plant». |

## Fortellinger og korte navn

I Vertshus.cpp 12–43 er det 32 historier. Alle er lengre enn 22 tegn. `Utfall::historie` er en hel fortelling med en forteller, ikke nødvendigvis en snakkeboble. Behold lengden i et eget fortellerfelt. Hvis teksten skal inn i en boble, vis en egen replikk på høyst 22 tegn. Tre muligheter følger.

| Linje | Lang variant | Forslag i boblen |
| --- | --- | --- |
| 12 | I once saw a fox cross a frozen lake with a loaf of bread | A fox with a loaf |
| 28 | I traded my boots for a boat and walked home barefoot | A boat for my boots |
| 38 | The oldest house in my town was once a boat | A boat became a house |

På linje 38 og 42 i #268 står «my village» og «A fisherman taught me». I #388 er de allerede endret til «my town» og «An old fisher taught me». Bruk versjonen fra #388. Det er lov å skrive «village» om opphav i folk.txt, men fortellingen trenger ikke det unntaket.

På Gjenreising.h 9 varierer «No urgent need» med fire handlingsforslag. Hvis dette er en melding om hva folk har valgt, bruk «No rush», «Looking for shelter», «Gathering food», «Collecting firewood» og «Asking for help». Dersom det er knapper, behold verbene i grunnform. På Skikker.h 15 kan «Peace day» bli «A day of peace» ved siden av «A quiet day».

## Hva som ble lest

Grunnlaget er `22a3a6ed` og åpne grener hos matfelhau til og med #459. Jeg hentet tekstene i Kjerne fra kildekoden, så på sammensatte setninger og sammenholdt dem med vilkårene for visning. Filnavn viser til `Source/Gardsspill/Kjerne/`. Linjenummer gjelder versjonen som ble lest. Ved overlapp er de nyere koblingene i #436 brukt for Samfunn, og #388 er sammenlignet med de opprinnelige modulene.

- **Samlegrenen** omfatter de tolv modulene fra #279. Avling, Bytrinn, Eie, Holdbarhet, Husdyr, Innflytelse, Kronike, Kunnen, Mening, Sti, Vaer og Verdi. I tillegg er Seilas, Villfare og Villvarer lest sammen med de aktuelle åpne grenene.
- **Andre åpne grener** omfatter Vertshus, Marked, Samling, Kallenavn, Innflytter, Flytting, Samfunn, Tvist, Villmarken, Veiarbeid, Veinett, Stedlyd og de nye årsakstekstene i Feide og Person fra #436. Byraad, Skadedyr, Frukthage, Bestand, Skikker, Bryllup, Laerling og Slektsmakt samt koblingene i #340–351, #393–394 og #400 er også gjennomgått.
- **C126–147** omfatter Baatbygg, Baatlag, Garn, Tidevann, Bottekjede, Gjengrodd, Isolasjon, Nodmat, Gjenreising, Gjeld, Herre, Beleiring, Fangebytte, Ovelse, Utpost, Fyrtaarn, Dykking, Kunnskap, Mesterstykke, Sosken, Navnevalg og Gjerde. Også koblingene i #437–450 og Handelsbaat i #452 er undersøkt. Leteaksjon i #458 og Vaktlag i #459 hadde ingen egne engelske strenger.
- **Uten egne merknader** er blant annet navnene på frukt, dyr, skatter, båter, urter, mesterstykker, vær og gjengroing. Mange moduler returnerer bare tall, id-er og valg. Ingen skjermtekst kan vurderes der før den er skrevet. Kartlapp i #403 bruker «seed», «map», «tile», «day» og «version» i et format som leses tilbake. Behold disse, lagringsmerkene og feltnavnene.

Dette er en tekstgjennomgang. Ingen bygg eller skjermprøve. Før innkobling bør skjermen prøves med en ukjent by, en hendelse uten vitner, ett og flere bytter og en krønike med ett, to og tre tilfeller av samme hendelse.
