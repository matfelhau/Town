# Kontrakt mellom delene (norsk kode, engelsk spilltekst)

Spillet: 2D-pikselkunst i Unreal. Folk våkner i en skog og bygger en by. Regler i ren C++ (Kjerne/Bygd.h), bilder tegnet av Node-skript (Verktoy).

Rekkefølge, eierskap til filer og krav til hver oppgave står i [Utviklingsplan.md](Utviklingsplan.md).

## Faste rammer
- Hver oppgave har sin egen gren og pull request, og starter fra samlegrenen i utviklingsplanen.
- Ikke bruk Meshy eller andre bildetjenester. På PC-en finnes ikke Python; bruk Node og Bash.
- `Gardsspill/Saved/Sverm` på PC-en skal ikke slettes.
- Ikke kopier grafikk, navn eller figurer fra andre spill.
- Kommentarer på norsk, i samme tette stil som koden ellers. **All tekst i spillet er på engelsk**, også beskjeder, replikker, grunner, biomnavn og livshistorier som lages i `Kjerne/`. Skissene i idékontrollpanelet har norsk tekst, så oversett den.

## Nye regler (Bygd.h)
- `enum class Aarstid : int { Vaar, Sommer, Host, Vinter };`
- `constexpr int AARSDAGER = 3;` dager per årstid. Spillet starter dag 1 om våren, et år er 12 dager.
- `Aarstid Tid() const; int Aar() const; int DagerTilVinter() const;` (0 når det er vinter)
- `bool GiJobb(int id, Jobb j);` finnes allerede. `Rom()` er 150 per vare per lager.
- Folk får: `std::string figur;` (bildenavn, små bokstaver), `bool kvinne; bool gammel; int alder;` (dager), `int partner, mor, far;` (id eller -1), `bool barn;` `int kulde;` og `int sultet;`
- Innflyttere har figur = navnet i små bokstaver. Barn har figur `barn0` til `barn7`: partall er jenter, oddetall er gutter.
- Barn født i bygda beholder navnet sitt som voksne og får en voksen figur. Da er figuren ikke navnet i små bokstaver, så tegn alltid etter `figur`.
- `std::vector<Hendelse> hendelser;` med `struct Hendelse { enum Slag { Par, Fodt, Voksen, Kom, Dro, Vinter, Vaar, Kaldt, Sulten } slag; int folk; std::string navn; int x, y; };` Reglene legger til, skjermen tømmer. Lagres ikke.
- `figur` lagres aldri som tom tekst, for lagringen deles ved mellomrom.
- `int MatPerDag() const;` hvor mye bygda spiser per dag, og `int VedPerNatt() const;` hvor mye ved som brennes per vinternatt.

## Vinteren slik den er laget (R1)
- Alle tall som styrer vanskeligheten, ligger i `Kjerne/Tall.h` (`gard::tall`).
- `kulde` er kalde netter på rad, og `frost` er tikk uten varme i natt. `f.kald()` er sant i begge tilfeller; bruk den til å vise at noen fryser. `sultet` er tikk helt uten metthet, og går ett ned per tikk når personen har spist.
- `Ting::varme` er over 0 når det brenner ved i huset eller bålet.
- `Vinter` og `Vaar` har `folk` lik -1 og stedet til bålet. `Dro` har navn og sted, men personen finnes ikke lenger.
- `VedPerNatt()` er det høyeste som kan gå med, også når det ikke er vinter. `MatPerDag()` er en vanlig dag uten kulde.
- Årstidene kom i `GARD3`. Et nytt felt tas med i `Alt` bak `if (versjon >= N)`, og `VERSJON` økes. `GARD2` begynner året om våren den dagen den lastes.

## Familiene slik de er laget (R3)
- Familiene kom i `GARD4`. `int maalnr` sier hvor langt spilleren er kommet i målene; reglene bare lagrer det.
- `Hjem(f)` gir huset til familien, eller -1. `f.kjent` er hvor godt to kjenner hverandre, og bare den med lavest id har det.
- `Grunn::Leker` er grunnen til barn uten plan. Den skal ikke ha noen boble på skjermen.
- `Hendelse::Par` har id-en til den ene; den andre er `partner`. Drar en forelder med barn, kommer det en `Dro` for hver av dem.
- `GiJobb` og `GiOppgave` gir `false` for barn. `Ada` og `Edda` er de eneste gamle, og blir ikke foreldre.

## Det store kartet slik det er laget (B2)
- Lagringen var `GARD5`, og alle merker fra `GARD2` kan lastes. Gamle bygder er ren skog.
- **Luft:** trær og berg er tegnet større enn ruten sin. `ForNaer(dx, dy)` i `Kart.h` sier hvor et tre står for tett på et berg, og berg ligger samlet i knauser (`Knauser` i `Kart.cpp`) med åpent land mellom, aldri inntil vann. All kode som planter trær eller legger ut berg, skal følge dette. Lagringer uten ordet `LUFT` foran `SLUTT` er fra før dette, og `Last` rydder dem.
- **Ørkenen:** `Biom::Orken` ligger i varmt og tørt land, tidligst seks felt ute. Bergene der ligger enkeltvis og er egne figurer, ikke knauser. Trær og berg har `ORKENLUFT` ruter mellom seg (palmene `PALMELUFT`), og `KanPlante` følger det samme. Ruter høyst `OASE` ruter fra vann er oase, med palmer og grønn bakke. Bygder fra før ørkenen kom, får den bare i land minst seks felt utenfor alt som er laget: `Kart::landfra`, som gjelder hvert biom fra og med nummer 11 (`Bygd::Nyttfra` regner det ut). Ørkenen og boken om dyr og planter der lagres i delen `ORKEN`, og biomene fra og med nummer 12 i delen `NYLAND` (se `Deler.cpp`), som tåler at det kommer flere.
- **Regnskogen:** `Biom::Regnskog` ligger i varmt og vått land, tidligst åtte felt ute. Trærne har `JUNGELLUFT` ruter mellom seg og to ruter fri til vann, som kjempetrærne. `Treluft(biom)` sier luften mellom trær i alle biomer. Det er varmt, så snøen ligger bare i flekker. De brede plantene på bunnen (`ASkog::Jungelplante`) er bare tegnet.
- **Kildelandet og saltsletta:** `Biom::Kilder` ligger høyt, og `Biom::Salt` lavt og tørt, begge tidligst åtte felt ute. Som i ørkenen står hvert berg for seg selv (`Enkeltberg(biom)`): terrasser, geysirer og svovel, og saltkrystaller. Reglene ser vanlig stein. Fargene i vannet og flekkene på bakken (`FBakke::Flekk`) er bare tegnet.
- **Et nytt biom** trenger en plass sist i `Biom`, en linje i hver tabell med `ALLE_BIOMER` (kompilatoren sier fra), bakkebilder i `Verktoy/bakke.js`, og minst to `tekst hjem` i `folk.txt`. Det er plass til 16.
- **Vannkanten:** et tre står aldri inntil vann eller et vadested, heller ikke på skrå, for røttene og skyggen går ut over ruten. Kjempetrær har to ruter fri til hver side. I regnskogen er det i tillegg fem ruter til vannet når det er nord for treet (`KRONEHOYDE`), så kronen ikke skjuler elva. `VedVann` i `Kart.h` er regelen, og `Bygd::TreVedVann(x, y)` spør den i bygda. All kode som planter trær, skal følge den. Lagringer slutter nå med `KNAUS SLUTT`. Står det `LUFT SLUTT`, tas trærne i vannkanten bort ved lasting. Står det `LUFT` eller `BREDD`, samles bergene, og steinen fra dem som blir borte, legges i dem som står igjen
- `NyVerden(fro)` starter på 144 x 102 ruter, `NyDal(fro)` på det lille. `BiomPaa(x, y)` gir biomet, og `vad` er 1 på vadesteder, der `vann` er 0. Man kan ikke bygge på vadesteder.
- `Kjent(x, y)` sier om noen har sett ruten. På dette kartet er alt kjent.

## Landet som vokser slik det er laget (U2)
- `NyVerden(fro, 41)` starter en verden med ramme på 41 x 41 felt, og startområdet i midten. `NyVerden(fro)` er som før: 144 x 102 ruter der alt er kjent. `Vokser()` skiller dem. Koden ligger i `Kjerne/Land.cpp`.
- **Tegn og klikk bare på det som er `Kjent`.** Ukjent land kan ha ting i seg, eller ikke være laget ennå, og da er ruten skog uten vann. Gå aldri over hele rammen: finn rutene fra det kameraet ser.
- Ukjent land er stengt for alle, så `Fri` er usann der. Hytter kan ikke settes der, og `Skogen` teller bare trær noen har sett. Folk ser 11 ruter rundt seg når de går, og 24 ruter rundt bålet er kjent fra starten.
- `Jobb::Utforsk` («Explore») gis med `GiJobb`, eller med `GiOppgave` på en ukjent rute. Da går personen mot stedet. Den som utforsker, er hjemme igjen før natten.
- Nye grunner: `AltSett`, `ForLangt` og `ForSent`.
- `Hendelse::Land` kommer første gang noen ser et biom. `biom` sier hvilket, `folk` hvem som så det, og `x, y` hvor.
- Høyst ett felt lages i hvert tikk, på hovedtråden. Alle ting i det kommer i `Endret` som nye.
- Lagringen er `GARD9`. Bare felt som er laget, er med, med rutene deres, så gammelt land ikke endrer seg når kartkoden gjør det. Eldre bygder vokser ikke.

## Det som synes nå (U6)
- `Synlig(x, y)` sier om noen av våre folk eller bygninger ser ruten akkurat nå. `Kjent` uten `Synlig` er land som er sett før. Der alt er kjent fra starten, er alt også synlig. Koden ligger i `Kjerne/Syn.cpp`.
- Folk og ferdige bygninger ser 11 ruter, og bålet 24. Svaret er likt for ruter på 4 x 4, regnes ut høyst én gang for hvert tikk, og lagres ikke.
- Landet, trærne og våre egne ting vises slik de er. Det andre eier, må huskes slik det så ut sist, av den som lager det.

## Den store verdenen (U8)
- `NyVerden(fro, Bygd::STOR)` starter en verden på 16384 x 16384 ruter med start i midten. Størrelsen er tallet `STORB` i `Bygd.h`. Det kan være 8192, 16384 eller 32768, og lagrede verdener beholder sin egen størrelse.
- Rutene ligger i `Flis<T>`, som brukes som en vector med `y * B + x`. Bare sider på 64 x 64 ruter som noe er skrevet i, finnes. **Gå aldri over alle rutene, og bruk ikke `begin` og `end` på en stor verden.** Reglene bruker `HverRute`.
- Skjermen bør spørre med `Vann(x, y)`, `Vad(x, y)`, `BiomPaa(x, y)`, `Kjent(x, y)` og `Synlig(x, y)`.
- Folk gjør nøyaktig det samme i en ramme på 41 felt og i den store.

## Klimaet som styrer biomene (U9)
- Hvilket biom som ligger hvor, følger av varme, fukt, høyde og hav i `Celle` i `Kjerne/Kart.cpp`. Varmen veksler i belter mot nord og sør, så landet skifter hele veien, uansett hvor langt man går.
- De sjeldne biomene finnes alltid et sted i nærheten: tundra 5 til 7 felt mot nord, og kløft, aske og kjempeskog 11 til 15 felt ut i andre retninger. Hvor de ligger, avhenger av startallet.
- Hvor tett skog og stein er, varierer også fra sted til sted. Land som alt er lagret, endrer seg ikke.

## Sjeldne steder langt ute (U4)
- `Kjerne/Steder.*` (`gard::steder`) kjenner ikke `Bygd`. Bygda skal ha én `steder::Verden` med `fro` lik landets startall, og lagre den med `Skriv` og `Les`. Stedene er blomsterlundens bier, vrak, frossen skute, knokler, varm kilde og krystaller, og drivgods etter uvær.
- **Hvor:** høyst ett sted i hver celle på 4 x 4 felt, aldri nærmere enn tre felt utenfor startområdet. Det følger av landet, uansett hvilken vei noen går. `x, y` er i startkartets egne tall, som i `LagFelt`.
- **Kall:** `Vekk(x, y)` når noen er et nytt sted, `Steg(start, dag)` høyst én gang i hvert tikk (den lager ett felt, noen få ms), `Se(x, y, syn, dag, hvem)` når noen ser nytt land, og `Morgen(dag)` hver morgen.
- **Når noen undersøker et sted:** `Undersok(nr, dag, hvem)` gir `Funn`. Bygda fører `ved` og `stein` som `laget`. `sjeldne` er varer bygda ikke har ennå (honning, skjell, gammelt verktøy, bein og krystall). En ny vare skal ha minst én bruk når den kommer. `frisk` betyr at personen blir uthvilt. Den frosne skuta har et kart, som viser det nærmeste ukjente stedet som `rykte`.
- `LagLand` må hoppe over trær og berg i rutene stedet dekker (`Storrelse`), så stedet må være funnet før feltet lages. `VEKKER` på 260 ruter gir god tid.
- **Boken om dyr og planter:** `Tegn(biom, dag, kast, hvem)` når en utforsker har vært en dag i biomet. Etter fem sider er `Trygg(biom)` sann, og bygda vet hva som er trygt å spise der.
- Skjermen viser steder med `Kjent()`, og bruker `Navn`, `Om` og `Tegning`, som er på engelsk.

## Sjeldne steder i bygda og på skjermen
- `Kjerne/Utferd.cpp` kobler `steder` til `Bygd`. Et sted blir en `Ting` med `Slag::Sted` når noen ser det. `mengde` er nummeret i `Bygd::steder.poster`. Ingen kan gå gjennom det, bygge der eller plante der.
- Når bygda får sin første utforsker, viser et gammelt kart det nærmeste stedet. Store ting synes på langt hold, og landet rett rundt dem blir kjent. En utforsker uten eget mål går dit.
- Den som undersøker et sted, bærer med seg så mye ved eller stein hen har plass til. Bare det føres som `laget`. De sjeldne tingene telles i `Bygd::funnet` og er ikke varer ennå.
- Hendelsene er `Sted`, `Undersokt`, `Kart` og `Bok`. `sted` er `steder::Slag`, og `funn` er det hen fant, eller retningen på kartet.
- I lagringen står det mellom folkene og merket `LUFT`, bak merket `LANGT`. Nummeret på lagringen er ikke endret. Lagringer uten merket lastes som før.
- Bildene lages av `Verktoy/steder.js`: `sted_*` med `_v` for snø, `baat`, `baat_1` og `baat_2` med fotpunktet i vannlinja, og `i_*` for tingene fra stedene og øyene. Båten er tegnet, men ingen bruker den ennå.

## Øyer og båter (U7)
- Øyene ligger i havet der det er langt til land, og følger av landet. `LagOyer(start, fx, fy)` i `Kart.h` gir dem som har midten i feltet, i startkartets egne tall. De fleste kan ikke nås til fots.
- `Kjerne/Seilas.*` (`gard::seilas`) kjenner ikke `Bygd`. Bygda skal ha én `Flaate` med `fro` lik landets startall, og lagre den med `Skriv` og `Les`.
- **Av gårde:** spør `Kan` og vis `Tekst(Nei)`. `Trengs(folk, Tar(...))` sier hvor mye mat og vann som må med. Bygda tar maten ut av lageret før `LaUt`. Den er fortsatt bygdas til den er spist: før det som mangler i `tur.mat` ved hjemkomst som `brukt`, og legg resten tilbake.
- **Hver morgen:** `Morgen(dag, vaer, kast, vern)` gir turene som er ferdige. Før `tur.fisk` som `laget`. `baat` er usann når båten gikk tapt, og da er lasten borte. `skadd` er folk som må hvile, og `druknet` er den som døde. `vern` er de bygda ikke kan miste. Ingen dør uten at `Lekk` er meldt minst én morgen før.
- Folk som er på tur (`Paa(id)`), er borte fra kartet. `Sent` betyr at båten er forsinket. Da skal noen vente på bryggen med lys.
- `tur.skatt` er ting som bare finnes på øyene. De er varer bygda ikke har ennå, og hver øy gir dem én gang.
- Mannskapet velger selv hva de gjør med hvalen, ut fra `mot`. Hver fjerde blir sjøsyk til hen har vært med på seks turer. Sjøkartet gjør turene kortere og tryggere.

## Karakterene slik de er laget (K1)
- `Kjerne/Person.*` (`gard::person`) kjenner ikke `Bygd`. Bygda skal ha én `person::Person` per innbygger, lagre den med `Skriv` og `Les`, og spørre modulen om fart, humør og forhold. Det gjør K2.
- **Start:** `FraFigur(figur, navn)` for innflyttere og gamle bygder, så `SettEvner` med de gamle `evne`-tallene for gamle bygder, og `FraKjent` for `kjent`. `NyttBarn` for barn. Barnet beholder trekkene som voksen, også når figuren byttes.
- **Fag** har samme tall som `Jobb` fra 0 til 6. Fra 7 er rekkefølgen egen, så gå via en tabell for nye jobber.
- **Arbeid:** `Fart` erstatter `evne`, og `Kraft` (helse og alder) ganges på etterpå. Kall `Ov` for hvert `OVE_TIKK` med arbeid, i stedet for `++evne`.
- **Hver morgen:** `NyDag` og `NyHelse` for alle, og `Vaar` når vinteren er over. `Prat` høyst én gang om dagen per par, ikke for barn og foreldre.
- **Hendelser:** `Endre` med `Aarsak::Sjalusi`, `Mat`, `Svik`, `Hjelp` eller `Arbeid` når noe skjer mellom to. `Husk` for Kom, Fodt, Voksen, Par og Barn. Venner, uvenner, savn, vintre og mester skriver modulen selv.
- **Død (F1):** `Dode` for alle som er igjen, `Avslutt` for den døde, så livshistorien kan stå på graven. `Dro` når noen flytter. Modulen lar aldri noen dø. `helse` 0 betyr bare at kroppen har gitt opp, og F1 bestemmer hva det fører til.
- **Fiendskap (F4):** `Trusselen` går Nag, Hat, Fare, alltid i rekkefølge. Krangler alene gir ikke Fare. Noe mer må ha hendt, eller de må gå oppå hverandre lenge (`GAMMEL_FEIDE` i `Feide.h`).

### Vaner, rytme og talenter (K6)
Alle er morgenfugl eller nattugle (`rytme`), og noen har én vane i tillegg (`saertrekk`). Vis dem med `Saernavn`, `Saerhjelp`, `Rytmenavn` og `Rytmehjelp`. Bygda (K2) må kalle:
- **`Sted`** i `Fart` har fått `klokke` (0 ved soloppgang, 100 ved solnedgang, mer om natten) og `ute`. **`Tilstand`** har fått `kolleger` og `pratsomme`.
- **`Ov`** svarer nå `Nytt`: ingenting, et talent ble oppdaget, eller mester. Vis aldri `talent` før `talentKjent` er sann.
- **`Arbeidstid`** gir når dagen starter og slutter for hver person. **`Tor`** er false når det er for mørkt ute uten en venn.
- **`Sovner`** én gang per nattevakt.
- **`PaaPlass`** når noen legger varer på lageret. Svarer den nei, blir varene liggende ved døra som en vanlig haug, og noen må bære dem inn. De skal fortsatt stå i regnskapet.
- **`DelerMat`** før et måltid. Svarer den ja, får den andre måltidet i stedet. Kall så `Delte`, og `SaaDeling` for venner i nærheten. Måltidet føres som `brukt` én gang.
- **`Takk`** når spilleren eller andre roser noen. Prat med en venn gjør det av seg selv.
- **`StorHendelse`** etter et dødsfall i nær krets, en hard vinter eller en redning.
- **`Matlyst`** er lavere for den som sultet som barn. `NyHelse` teller dagene selv.

## Behovene slik modulen er laget (K12)
- `Kjerne/Behov.*` (`gard::behov`) har seks behov: Food, Sleep, Toilet, Hygiene, Company og Fun. Food er `Folk::sult`, så det finnes bare ett tall for mat. De andre går fra `FULLT` til 0; vis dem med `Verdi` (0 til 100), `Nivaaet`, `Navn` og `Hjelp`. Bruk varselfarge bare for `Kritisk` og `Tomt`.
- **Hvert tikk:** `Tikk` med en `Stund` som sier hva personen gjør. Tungt og skittent arbeid, og å være mer enn `LANGT` ruter fra bålet, tærer mer. Den kan svare `Uhell` eller `Sovnet`.
- **Folk velger selv** med `Haster`: under 30 prosent, eller 60 mot kvelden for vask, prat og moro. `Dekker` sier hva et sted gir. Skog, elv og bål dekker alt, så ingen bygning er nødvendig, bare bedre. `Lyst` sier hvem de går til, og `NEI` betyr en uvenn.
- **Følgene:** `Fart` ganges på arbeidet (aldri under 60). `Grunner` legges til dem fra `person::Grunner` før `person::Humor`. `Smittefare` er til F3.
- **Ordre** (`behov::Ordre`) går foran jobben til den er gjort. Jobben beholdes.

### Behovene i bygda (GARD12)
- Koblingen ligger i `Kjerne/Dagligliv.cpp`. `Velg` prøver i denne rekkefølgen: ordre, natt, mat, behov, lek, arbeid, det bygda mangler (`FinnPaa`). Den som dekker et behov, har `plan.gjor == Gjor::Dekk`, og `plan.behov` og `plan.hvor` sier hva og hvor. Jobben beholdes.
- **Den som ikke har noe å gjøre**, finner på noe selv (`Kjerne/Paafunn.cpp`). `Savnes(jobb, f)` sier i prosent hvor mye bygda mangler, og `FinnPaa` velger det som mangler mest, etter evne og smak. `plan.jobb` er da en annen enn `f.jobb`, som aldri endres. Hjelpere arbeider i `tall::HJELP_FART` prosent, skaffer mat bare vår og sommer, henter bare stein som en tomt venter på, og hogger aldri ved. Skal de hjelpe til med en ny jobb, er det én linje i `Savnes` og jobben i listen i `FinnPaa`.
- Fritiden har fått `Fritid::Laer` (ser på en flinkere og lærer litt) og `Fritid::Stell` (steller ved huset sitt). `Tekst(Fritid)` er det kortet viser i stedet for et spørsmål. Skjermen viser ett tegn per grunn, og `MeldStille` gir én beskjed om dagen når to eller flere står stille av samme grunn.
- **Spilleren styrer bare jobben.** Mathias bestemte 24. desember at folk lever livet sitt selv, så personkortet har ingen ordrer. `GiOrdre` og `HoldUnna` ligger igjen i reglene, men skjermen skal ikke bruke dem.
- **Ordrer i reglene, ikke i bruk:** `GiOrdre(id, ordre, maal)` svarer med en gang, og `false` betyr at det ikke går nå. `maal` er en person for `Prat` og en rute for `Gaa`. `Ordre::Ingen` tar ordren tilbake. `HoldUnna(a, b, paa)` skiller to.
- **Til personkortet:** `Humor(f)`, `Grunner(f)` og `f.person.kjente`. `Folk::kjent` er bare til par og barn.
- **Hendelser:** `Venner`, `Uvenner`, `Forsonet` og `Krangel` gjelder to, med `med` og `medNavn`. `Uhell` og `Sovnet` gjelder én. `Uvenner`, `Forsonet` og `Krangel` kommer ofte og blir ikke beskjeder. De står på personkortet. Nag, hat og fare kommer fra `feide` med egen tekst, og de blir beskjeder.
- **Til F1 og F4:** `Folk::doegn` teller måltider, sult, kulde og laveste metthet siden forrige morgen. `Folk::naer` teller tikk ved siden av hver av de andre på jobb. Begge nullstilles i `NyttDoegn`, så les dem før det.
- **Den som lager folk** på egen hånd, må sette `person` og `behov`. Ellers blir de fylt inn ved lasting, og bygda er ikke lik lenger.
- **Personkortet** ligger i `Personkort.cpp`, med fanene Job, Needs, Friends og About. Alle knappene lages i `Kortknapper()`, som både tegningen og musa bruker. Et nytt behov er én linje i `Rader`, og en ny linje om personen legges i `KORT_OM`. Nytt innhold om én person skal hit, ikke i et eget vindu.

### Personligheten i arbeidet (K2 del 2)
- **Farten** er `Folk::fart`: `person::Fart` ganger `Kraft`, regnet ut i `SeRundt` når arbeidet begynner og hvert 50. tikk. Så kommer sult, kulde og `behov::Fart` i `Utfor`.
- **`person.ferdighet` er fasiten.** `Folk::evne` er bare det skjermen og statistikken viser. Endrer du ferdigheten, kall `Bygd::Vis(f)`. `Jobb` og `person::Fag` har samme tall for alle jobbene.
- **Øvelse** skjer i `Ov(f, jobb)`. Den som bærer eller utforsker, øver mens de går.
- **Vanene:** den seine står opp og legger seg senere (`Kveld(f)`), den rotete slipper av og til varer ved lageret, den gavmilde gir bort måltidet sitt, og en hard vinter eller et dødsfall kan gjøre den bedagelige flittig (`Preges`). `Tor` og `Sovner` venter på vaktene i W5.
- **Forhold:** de fire første har reist sammen og kjenner hverandre litt. Uvenner kan gjøre opp når det har vært rolig noen dager (`person::Forsones`), men ikke etter svik eller krig.
- **Hendelser:** `Talent` og `Mester` har `fag`. `Delte` gjelder to. `Vendte` gjelder én.
- **Treet spilleren peker på,** hogges også når lageret er fullt, og veden blir liggende. Ellers kunne et fullt vedlager stenge veien til vannet.
- **`Foran`** gir en plass å spise på der man ses. Bak lageret brukes bare når det ikke er annet.
- **Lagring:** farten er delen `VANER` i `Deler.cpp`. Mangler den, blir øvelsen fra `evne` gjort om til ferdighet ved lasting.

### Snakkeboblene
- `Kjerne/Replikk.*` velger alt folk sier. Den leser bare bygda, bruker ikke `Slump`, og ingenting lagres. Skjermen spør `Praten.Si(Bygd, F, Tur)` og viser den viktigste boblen i bildet.
- **Alt som sies, skal være sant akkurat da.** Et nytt emne trenger tre ting: et vilkår i `Saker`, linjer i `SAGT` og et svar i `SVAR`. Hvert emne må ha en linje uten navn, for lange navn får ikke plass i 22 tegn.
- **Rekkefølgen:** det samtalen endte med (krangel, forsoning, vennskap, kjærlighet), så det kroppen trenger, det som har hendt, det bygda mangler, jobben, og til slutt småprat. Under `VIKTIG` trekkes det, og det som nettopp ble sagt, må vente.
- `Folk::utfall` er det siste samtalen endte med. Kall `Endte(slag, a, b)` når to opplever noe nytt sammen. `Tester/replikk_test.cpp` spiller hele bygder og sjekker at det som sies, stemmer.

## Liv og død slik reglene er laget (F1, første del)
- `Kjerne/Livslop.*` (`gard::livslop`) kjenner ikke `Bygd`. Hver innbygger trenger en `Liv`, og bygda en liste med `Grav`. Begge har `Skriv` og `Les`. Gamle bygder starter med `Liv{}`, og da er alle trygge de første døgnene.
- **Hver morgen:** `person::NyHelse` for alle, så `livslop::NyMorgen` én gang for hele bygda. Den gir varslene og høyst én som døde. Bygda må telle måltider, tikk uten metthet og tikk uten varme for hver person siden forrige morgen, og nullstille etterpå.
- **Sult og kulde** går i to trinn, `VARSLET` og `KRITISK`, og så dør personen den tredje morgenen. Ett måltid stopper sulten, og et godt døgn går ett trinn tilbake. `Varsel::trinn` 0 betyr at faren er over.
- **Alder:** varselet kommer når personen blir skrøpelig, og ingen dør før `ALDER_FRED` dager etter det.
- **Når noen dør:** `person::Avslutt` for den døde, lag graven, `person::Dode` for alle som er igjen, og `Verge` for barna. Bygda legger ned det personen bar, og rydder jobb, partner, seng og planer.
- `NyInnflytter` her erstatter den i `Familie` når det finnes graver. `NyeOmVaaren` spørres den første vårdagen.

### Liv, død og matrasjoner i bygda (GARD13)
- Koblingen ligger i `Kjerne/Livsgang.cpp`. Ingen drar lenger av sult eller kulde. `Hendelse::Dro` og `Dra` står igjen til F4, der noen kan bli sendt bort.
- **Hendelser:** `Varsel` (noen kan dø, eller faren er over) og `Dod`. Den ferdige teksten på engelsk ligger i `Hendelse::tekst`. Begge må vises på skjermen, ellers blir folk borte uten forklaring. `Nytt` er andre nyheter med tekst, for eksempel hvem som tar seg av et barn.
- **Graver:** `Bygd::graver` har navn, årsak, dag, historien til personen og ruten graven ligger på. Folk går over den, men ingen kan bygge oppå den: `Hindring`, `HindringMur` og `HindringPort` svarer `Byggfeil::Grav` (`Grav(x, y, b, h)`), og et husrom får «No room here». Det som alt står oppå en grav i en gammel bygd, blir stående. Nye graver legges på `Bygd::gravplasser` (`Kjerne/Gravplass.cpp`, delen `GRAVPLASS`): en firkant utenfor hus og åkrer, og en ny når den er full eller bygd på. Gamle graver flyttes aldri, og skogvokteren planter ikke der (`Gravmark`). `dode` teller etter årsak, til statistikken.
- **Barn uten foreldre** har `Folk::verge`, og bor hos den voksne.
- **Matrasjoner:** `VelgPorsjon` er spillerens valg, `porsjon` det som gjelder, og `Matbod()` det `rasjon::Raadet`, `Forslag` og `Varer` trenger. En ordre om å spise går foran porsjonen. `Matbod().tilVaar` teller fra `rasjon::VARSEL` (2) dager før vinteren, så rådet kommer mens det ennå går an å skaffe mer.
- **Tilbake til fulle måltider:** `Matvakt` ser etter ni ganger i døgnet. Har `Raadet` vært `Nok` i én hel dag, får alle full porsjon igjen, og det kommer én `Nytt`. Nær vinteren må maten også rekke gjennom den. Bygda begynner aldri å spare av seg selv.
- **`Skogvarsel()`** gir teksten når skogen innen 25 ruter fra bålet ikke holder til veden i fire vintre, og skogvokterhyttene ikke dekker veden for én vinter, regnet som 200 ved for hver hytte. Den kommer som `Nytt` den første dagen i vår, sommer og høst. Ingenting lagres.
- **`Matvarsel()`** gir teksten når det er lite mat og høyst én voksen skaffer mer. Den kommer som `Nytt` hver morgen, og midt på den første dagen, og står i vinterpanelet.
- **Når noen spiser:** mat andre er på vei til, er ikke til overs for barna. Spør derfor `Bygd::FaarMat`, ikke `rasjon::FaarSpise` direkte.

## Feberen i bygda (F3)

Reglene står i `Kjerne/Sykdom.*`, og koblingen i `Bygd::Feberen` (`Livsgang.cpp`), som kalles hver morgen rett etter `LivOgDod`.

- `Folk::syk` er feberen, og `Bygd::sykvalg` om de syke hviler eller arbeider. Det siste har ingen knapp ennå. Begge lagres i delen `FEBER`.
- Den som ikke skal arbeide, legger fra seg det hen bærer, og holder sengen (`plan.igjen == SYKESENG`). Hen står opp for å spise og for andre behov. `Gjoremaal` svarer «Sick in bed».
- Smitten går i huset man sover i, og mellom dem som er lenge ved siden av hverandre (`naer`). Renslighet og rasjoner endrer faren.
- Høyst én dør av sult, kulde eller feber om dagen. Den som dør av feber, var kritisk morgenen før.
- På reise går feberen sin gang (`Reisefeber`): den som går med feber, blir verre, den som er alvorlig syk, hviler på kjerra, og følget kan bli smittet. Ingen dør der, og bygda får vite det når de kommer hjem.
- `Bygd::Feber(f)` er linjen på personkortet. Gamle som er skrøpelige, blir bare friske med stell i legehytta. Urter er ikke laget.

## Uvennskap, mord og hevn i bygda (F4)
- **Lagringen:** uvennskap og drap ligger i delen `DRAP` i `Kjerne/Deler.cpp` (`Bygd::SkrivDrap` og `LesDrap`). Mangler den, er det ingen feider ennå. Hevnen ligger i `KRIG`.
- `Livsgang.cpp` kaller `feide::NyMorgen` hver morgen. Feidene ligger i `Bygd::uvenner`. Hevnen mot andre byer tar `Slagene.cpp` seg av.
- `feide::Natt::borte` er de som er på reise (`Bygd::Reisende`). Er den skyldige eller den dømte blant dem, venter saken til de er hjemme, høyst til `SAK_DAGER`. En feide der den ene er på reise, står stille og glemmes ikke. Den som har dratt for godt, står ikke i listen.
- Alt spilleren får vite, kommer som `Hendelse::Nytt` med ferdig tekst i `tekst`. `Hendelse::alvor` er 0 for en vanlig nyhet, 1 for et varsel, og 2 for det som haster og blir stående.
- **Før et angrep eller drap** kommer alltid tre varsler: nag, hat og fare, med minst to dager etter det siste. Det skjer aldri med færre enn `feide::MINST_VOKSNE` (seks) voksne.
- `En::sulten` og `En::fryser` er satt for den som har et varsel om sult eller kulde. Slikt går ut over dem man ikke liker, så harde bygder får flere feider. Den som nettopp er blitt forsont (`Bekjent::hat` er ikke null ennå), får være i fred for dårlig humør.
- `Hendelse::Slagsmaal`: høyst ett om dagen, og ingen dør av det.
- **Presset** (`feide::Press`, 0 til 100) er hvor mye en person har å bære på: sult, kulde, dårlig humør, sorg, lite mat på lageret, og om hen er født farlig. Det bestemmer hvor lett hat blir til fare, og hvor mye som skal til for at faren går over. Uten press er alt som før. En ny årsak er én linje i `Press`, og et felt i `En` eller `Natt`.
- `feide::Natt::knapp` er `feide::Knapphet` av dagene med mat på lageret. Under `KNAPP_DAGER` ryker de som alt misliker hverandre, sammen om maten.
- **Født farlig:** `Bygd::Farlig(f)` gjelder rundt 3 av 100, og regnes ut fra dalen og nummeret til personen, så det lagres ikke. De henger seg opp i noen uten grunn (`Aarsak::Mork`), men varsles som alle andre. `Hendelse::Uro` er tegnene folk merker lenge før. **Vis aldri `Farlig` på skjermen.**
- **Tvister** (`Kjerne/Tvist.*`, delen `TVIST`): søsken som arver et hus sammen, kan krangle om det, og noen kan føle seg lurt på markedet. Det skjer bare når det er mat til mer enn to dager, for ellers har folk annet å tenke på, og er så vanlig som det blir fra åtte. På det store kartet har en bygd oftest mat til tre til ni dager. De fleste ordner opp selv. Resten blir en vanlig feide med `Aarsak::Arv` eller `Aarsak::Handel`.
- **Skjermen skal aldri vise** `Sak::skyldig` før `avslort`, eller `vitne`, `redskap`, `logner`, `domt` og `Bygd::savnede`. Bruk `feide::Mistenkte` og `feide::Soner`.

## Folk og jobber på skjermen slik det er laget (L2)
- **En ny jobb er én linje i `Yrker` i `Tegnehjelp.h`:** jobben i reglene, gruppen, navnet, ikonet og størrelsen på ikonet. Da kommer den i jobbpanelet, i folkelisten og på portrettene. En gruppe uten jobber vises ikke. Selvtesten feiler hvis en jobb i reglene mangler her.
- Åtte folk eller færre har portretter nederst. Blir de flere, står People, Free og Hungry der, og `Kortrad()` er falsk. Alt dette ligger i `Folkeflate.cpp`.
- Bare ett panel er åpent om gangen. Legg nye paneler i `EPanel`, og åpne dem med `Apne`. `Portrett(id, midt)` sier hvor ansiktet til en person står nå, for selvtesten.

## Uvennskap og mord slik reglene er laget (F4, første del)
- `Kjerne/Feide.*` (`gard::feide`) kjenner ikke `Bygd`. Bygda lagrer én `Feider` med `Skriv` og `Les`, og kaller `NyMorgen` hver morgen etter `person::NyDag` og `livslop::NyMorgen`. `Natt` sier om noen alt døde (`rolig`), hvor mange som gikk vakt, og om det ligger eller faller snø.
- **Bygda må vite** hvem som arbeidet ved siden av hverandre eller sov under samme tak det siste døgnet (`naer`), hvem som har et varsel om sult, hvem som er mette, og hvem som var langt fra folk (`ute`). Send også med barna, med `voksen` lik `false`.
- **Når to blir par:** kall `NyttPar`. En enslig venn av den ene kan bli sjalu på den andre.
- **Trinnene** er Nag, Hat og Fare, med en `Hendelse` for hvert. Ingenting skjer før tre varsler er gitt, og bare når de to er nær hverandre. Så å skille dem i arbeid og bolig hjelper alltid.
- **`dod`:** gjør som for alle dødsfall, med `Dodsfall::Drap`. **`forvist`:** gjør som når noen flytter, med `person::Dro` for de andre. Barna får en verge.
- **Hvor ofte:** skru på `HYPPIGHET`, eller på `PRESS_`-tallene for én årsak om gangen, i `Feide.h`. I prøven gir 100 omtrent ett mord på seks til sju år i en bygd med dårlige hus og sult hver vinter, og ett på rundt 140 år når folk har det bra. En krangel kan også ende ille, men bare når de to har vært fiender i et halvt år og fortsatt er nær hverandre.
- **Venner roer:** hver dag snakker to venner med den som bærer nag. Med over `LITEN_BY` voksne når en venn hen ikke har vært sammen med det siste døgnet, dårligere inn (`SPREDT`, `LANGT_FRA`), og når lageret er tynt, har alle mindre tid. Mål alltid på det store kartet, `NyVerden(frø, 41)`, og over minst 150 bygdeår. På det lille kartet blir det omtrent dobbelt så mange drap.
- **Skjult gjerningsperson:** `Mord` har `a` lik -1 når ingen vet hvem. Vis aldri `Sak::skyldig` på skjermen før `avslort` er sann. `Mistenkte` er trygg å vise.
- **Savnet:** er `savnet` sann, vet ingen at `dod` er død. Ta personen bort, men vent med `person::Dode`, graven og beskjeden om mord til `Funnet` kommer. Vis bare at personen ikke kom hjem.
- **Bygda kan ta feil:** `Overbevist` er ikke det samme som `Avslort`. `domt` er en uskyldig, og det skal ikke stå noe sted før `Angrer` kommer. Vis aldri `vitne`, `redskap`, `logner` eller `domt` fra `Sak`.
- **Etterpå:** `Humor` legges til `person::Grunner`. Når `Utrygg` er sann, låser folk dørene og går sammen om kvelden. Når `Tynget` er sann, spiser og sover personen dårligere og prater mindre. Det gjelder også dem som sørger, så det røper ikke den skyldige.
- **Rømte og gamle saker:** den som rømmer, kommer i `forvist` og i `Feider::romt`, så en annen by kan bruke det. `Historier` er det barna forteller om uløste saker. En gammel sak kan få svar mange år senere, så bruk `aNavn` og `bNavn` når personen er borte.
- **Oppgjøret:** `stemmer` sier hva hver voksen mente og hvorfor. Den som soner (`Soner`), skal jobbe for fellesskapet.

## Matrasjoner slik reglene er laget (R6)
- `Kjerne/Rasjon.*` (`gard::rasjon`) kjenner ikke `Bygd`. Bygda lagrer én `Rasjon`, og hvor mange måltider hver person har fått siden i morges (F1 trenger det samme tallet). Gamle bygder starter med `Rasjon{}`, full porsjon.
- **En vare er fortsatt ett måltid.** Halv porsjon betyr færre måltider om dagen, så `laget` og `brukt` er som før. Alle får minst ett om dagen så lenge det er mat, og da kommer det ikke noe varsel om sult. Sparing kjøper bare tid: kommer det ikke ny mat, dør like mange til slutt.
- **Før noen spiser:** spør `FaarSpise`. Den som får nei, skal gå tilbake til arbeidet, og ikke lete etter mat igjen før neste morgen, eller til det kommer mer mat.
- **Skjermen:** `Raadet` sier når valget skal vises og når det er trygt å slutte, `Forslag` hva som passer, og `Varer` hvor lenge maten holder. `Velg` er spillerens valg, høyst ett om dagen.
- **Ellers:** `Humor` legges til `person::Grunner`. Tregere arbeid kommer av seg selv fra `SULT_SVAK`. `Smitte` er til sykdom (F3).

## Sykdom slik reglene er laget (F3)
- `Kjerne/Sykdom.*` (`gard::sykdom`) kjenner ikke `Bygd`. Bygda lagrer én `Syk` for hver person og ett `Valg` for hele bygda: de syke holder seg hjemme, eller de arbeider. Gamle bygder starter med `Syk{}`, frisk.
- **Hver morgen**, etter `livslop::NyMorgen`: fyll ut `Dogn` for alle og kall `NyMorgen`. Døde noen av alder, sult eller kulde i natt, sett `dodAlt`. Dør noen her, er årsaken `Dodsfall::Sykdom`, og resten går som ved andre dødsfall (F1).
- **Hver dag:** `Arbeider` sier hvem som skal på jobb, og `Fart` ganges med resten av farten. `Pasienter` sier hvem legen tar imot. De sover i legehytta den natten.
- **Urter er varer.** Bygda tar én urt per pasient ut av lageret og fører den som `brukt`, og setter så `Dogn::urt`. Modulen teller ingen varer selv.
- **`Dogn::fare`** er `rasjon::Smitte` ganget med `behov::Smittefare`, delt på 100.
- Faget til legen og varen urt finnes ikke ennå. De legges til når F3 kobles inn.

## Sorg og hevn etter krig slik reglene er laget
- `Kjerne/Hevn.*` (`gard::hevn`) er bygdas side: hvem som er sint på en by, og på en bestemt fiende der. Den kjenner verken `Bygd`, `Nabo` eller `Herjing`. Bygda lagrer én `Hevner` med `Skriv` og `Les`. Fiendens side ligger hos krigen.
- **Etter et slag:** kall `EtterSlag` med de døde, før `person::Dode` og før de tas ut av bygda, for den bruker vennskapet til dem. Kall så `Dode` for sorgen, og `Borte` for de døde. `Tap::av` er `{fro, nr}` til den som gjorde det, og `nr` 0 når ingen så det. Da får byen skylden.
- **Skam:** `Skam` når en av våre drepte noen forsvarsløse. Folk mister tilliten til den som gjorde det, bortsett fra dem som selv vil ha hevn over byen. Uvennskapet ligger i `Person`, så `Feide` tar det videre hvis det vokser.
- **Hver morgen:** `NyMorgen`. Et barn som mistet en forelder, glemmer aldri, og sverger hevn den dagen det blir voksen.
- **Senere:** `Fred` når det blir fred med en by, og `FiendeDod` når en navngitt fiende dør.
- **Spør:** `Mot` legges til `herjing::Kar::mot`, `Humor` til `person::Grunner`, `Stemning` sier hvor sint bygda er på en by, og `Erkefienden` hvem alle hater mest.

## Minner og avgjørelser

- **`Kjerne/Minner.*` (`gard::minner`) er det eneste stedet som vet hvem som så eller hørte noe.** Bygda melder med `Skjedde` og vitnene, og kaller `NyMorgen` én gang i døgnet. Åpne hendelser når alle voksne neste morgen, skjulte bare med `Fortell`.
- **Sannheten og det folk tror, er skilt.** `Hendelse::av` er sannheten, og `Minne::tror` er det personen tror. Skjermen skal bruke `Vet`, `HvemVet` og `Hva`, aldri `Sannhet`.
- **`Mener(b, id, hvem, dag)`** er det alle skal spørre om når de lurer på hva noen mener om en by eller en fremmed: -100 til 100, med hendelsen som veide tyngst. For folk som bor her, er svaret `person::kjente`.
- **I bygda:** `Bygd::minnebok`, og alt som melder til den, står i `Kjerne/Husker.cpp`. Noe nytt meldes med `Bygd::Husk(slag, av, navn, mot, navn, vitner)`. Uten vitner vet alle voksne det neste morgen. `Bygd::Naerheten` finner hvor nær noen sto den det gikk ut over, også når den er død.
- **Et drap røper ingen.** Drapet kommer i boken når bygda vet om det (`Mord` eller `Funnet`), og den skyldige husker det samme som alle andre til `Avslort`. Hemmelige vitner og den skyldige står bare i `feide::Sak`.
- **Praten:** i `Samtale` sier hver av dem det sterkeste den andre ikke vet (`Bygd::Fortell`). Det som er eldre enn ett år, går ikke rundt lenger. Det hver morgen regner ut om folk som var nær hverandre, er ikke en prat.
- **Skjermen:** `Bygd::Husker(f, antall)` gir ferdig tekst, slik personen tror det var. `Minnemorgen` går 40 tikk ut i døgnet (`MINNETID`), så det tyngste tikket ikke blir tyngre.
- **To tall om andre byer:** `Mener` er det folk vet og stemmer etter. `Hevn` er følelsen, og styrer humør og mot i kamp. De skal ikke legges sammen.
- `Hendelse::x` og `y` fylles ikke ut ennå.
- **Lagringen:** delen `MINNER`: boken, og de som har sultet denne vinteren. Mangler den, lager `LesKrig` boken av sinnet i `hevner`.
- Et nytt slag hendelse er én linje i `Slag` (sist) og én i tabellen i `Minner.cpp`. Et drap på en i familien blekner aldri.
- Gamle lagringer: `FraHevn` gjør sinnet i `hevn::Hevner` om til minner. Løftene til barna og erkefienden blir i `Hevn`.
- **`Kjerne/Avgjorelse.*` (`gard::avgjorelse`)** er måten folk sier ja eller nei på. Et nytt spørsmål er én linje i tabellen og én funksjon som gir poeng. `Mener` er én persons svar med grunn, `Avgjor` teller. Hvem som bestemmer, er `Bestemmer`, og rådet fra spilleren er `Raad`.
- Det byen har bestemt, står i `Vedtakene`. Svarene lagres ikke, for de blir de samme hver gang.
- Begge har egen del i lagringen med eget versjonstall. 200 folk med fulle minner er under 100 kB.

### Den som styrer byen (0.11)
- **`Kjerne/Styre.*` (`gard::styre`)** avgjør hvem som er leder, hvordan makten skifter, hva lederen velger i hverdagen, og hva misfornøyde folk gjør. Modulen kjenner ikke bygda: den som kobler, fyller ut `Borger` og `Byen` og kaller `Morgen` én gang i døgnet. Det som hendte, kommer tilbake i `Dagen`, og `Tekst` lager linjen.
- **Hvem som bestemmer:** `Hvem(t, voksne, emne)` gir en liste med id-er og en `avgjorelse::Bestemmer`. Under de eldste og ordføreren avgjør alle voksne om krig, fred, allianser og flyktninger, som før. Rådet trenger tre av fem, og høvding og krone bestemmer alene. En tom liste betyr at ingenting endres.
- **`avgjorelse::Tell`** tar nå `naa`, det som gjelder i dag. Det blir stående når ingen vinner.
- **Hverdagsvalg:** `Tilstand::valg` har ett tall for hvert `Omraade`. Bygda skal bare bruke det der området står på folkene, og sette det samme i `Byen::folkene`. Matvalget gjelder bare så lenge loven om mat står på «som før» (`rasjon::Porsjon::Full`). Har byen vedtatt noe annet, går loven foran.
- **Styreformen:** byen begynner med de eldste. De andre åpner etter hvor mange folk byen har hatt (`AAPNER`), og byen kan ta opp et bytte selv. Spilleren kan bare `Foresla` og `Stott`.
- **Misnøye:** `Motstand` går trinn for trinn etter dager med lite tillit. `Arbeid` er prosenten det koster. `VilFlytte` er et ønske, og bygda avgjør om det kan skje. Ingen dør i modulen.
- **Koblingen** er `Kjerne/Styringen.cpp`: `Bygd::styret` er tilstanden (delen `STYRE`), `Borgerne` og `Styrebyen` er det reglene får vite, og `Styremorgen` kalles sist om morgenen. `Bygd::Stemmer` lar rådet, høvdingen eller kongen avgjøre alene (`Avgjort`), og viser da bare svarene deres. Er ingen av dem hjemme, avgjør alle. Krig er unntatt, for der er svaret hvem som er klare.
- `Styrebyen().folkene` kommer fra `Bygd::Folkene`, og `Ledervalg` i `Bystyre.cpp` er det eneste stedet som bruker `styret.valg`. Der spilleren bestemmer, har valgene ingen virkning, og folk blir ikke uenige med lederen om dem.
- **Lovene** har sin egen modul. Den gir `Borger::urett`, og spør `Hvem` med `Emne::Lov`.
### Lover og holdninger (0.11)
- **`Kjerne/Lov.*` (`gard::lov`)** har fire lover: mat når det er lite, hvem som må i krig, ekteskap og straff for drap. Valg 0 er alltid det som gjelder i dag, så ingenting endrer seg før noen har stemt. Straffen for drap er stengt til `Sted::dommer` er sann (0.13).
- **Bygda kaller `lov::NyMorgen` én gang i døgnet**, etter `minner::NyMorgen`, med alle voksne (også dem som er ute), og `lov::Borte` når noen dør eller drar. `Lovbok` og `Vedtakene` lagres sammen i delen `LOVER`.
- **Hvem som avgjør,** er `lov::Styret`, som `Kjerne/Styre.*` fyller ut. Er `folket` sann, tar noen opp loven når over halvparten har likt et forslag bedre i fire dager, og det stemmes to dager etter. Er den usann, endrer den ene lederen loven alene. En lov får stå i ett år. Spilleren kan foreslå (`Foreslaa`) og hviske til én som er usikker (`Hvisk`), men aldri bestemme.
- **`Kjerne/Holdning.*` (`gard::holdning`)** er fire tall for hver voksen: straff, fremmede, deling og skikker. De følger av lynnet og litt av foreldrene, flyttes av nye minner (tabellen i `Holdning.cpp`) og blekner litt for hvert år. Et nytt slag minne trenger en linje der.
- **Det som følger av en lov,** spørres det om her: `Porsjonen`, `Innkalt`, `KanGifte` og `Drapsfare`. Par som alt er gift, forblir gift. `Misfornoyde` gir 0 til 100 for hver voksen, og brukes av styret til tillit og protest.
- `Velger::samme` er sann for den som er sammen med en av samme kjønn, eller kan bli det (`Bygd::Legningen` er ikke `Andre`). `naerSamme` og `naerDrapsmann` gjelder familie og venner.
- **Koblingen** er `Kjerne/Lovkobling.cpp`. `Bygd::lovbok` og `Bygd::vedtatt` er tilstanden, `Velgerne` og `Lovsted` er det reglene får vite, og `Lovmorgen` kalles rett etter `Styremorgen`, som får misnøyen med lovene i `Borger::urett`.
- **Trenger du en lov, spør `Bygd::Loven`**, ikke `Vedtakene`. Den gir 0 der området står på spilleren i «Who decides?», og da tar ingen opp loven heller (`Sted::spilleren`). Maten hører til Food and supplies, ekteskap til Friends and family, og krig til Defence and war. En lov som alt er vedtatt, gjelder igjen når området går tilbake til folkene.
- **Maten:** loven bestemmer porsjonen når det er lite (`Maten` i `Bystyre.cpp`). Da velger lederen ikke. Er det nok igjen, får alle fulle måltider. Valg 0 er det bygda gjorde før: den mildeste porsjonen som rekker.
- **Krigen:** `Bygd::Innkalt(villige)` gir alle som drar når bygda går til krig, de villige først og så dem loven kaller inn, de sterkeste først. Kutt bakfra. Barn og syke er aldri med, gamle bare når de vil, og loven tar aldri den siste som passer på et barn. Å hjelpe en alliert og å forsvare bygda går utenom.
- **Ekteskap:** `Kjenner` spør loven før to blir et par. Ingen skilles.
- `avgjorelse::Spm::naa` er valget som gjelder, og `forslag` gjør spørsmålet til for eller mot. Tegnene handler bare om slagene under `OM_BYER`.

### Tolkningen av tegnene
- **`Kjerne/Tegn.*` (`gard::tegn`)** avgjør hva hver som så fuglen, drømmen eller bålet, tror det betyr. Svaret lagres og endres aldri siden.
- **Skjermen kaller `Bygd::SendTegn(motiv, spm, hvem)`** (`Kjerne/Tolkning.cpp`). Den sender tegnet, trekker prisen og lar alle som så det, tolke det med en gang. `tanker` er det hver av dem tenkte, `tegn::Tekst` er linjen til kortet, og en med `poeng` over 0 tror på det (lyden `Tolket`).
- **Det bygger på** motivet, det personen husker om dem det gjelder (`minner::Mener`), trekkene, og `Tro`, som er et fast tall for hver person. Noen bryr seg ikke, og to kan forstå det samme motsatt.
- **`Bygd::Tankene(motiv, spm, id)`** gir sjansen for hver tanke i prosent, til kortet, før tegnet sendes. Den endrer ingenting, og bruker de samme tallene som `Tolk`.
- **`tegn::Avgjor`** brukes i stedet for `avgjorelse::Avgjor` når tegnene skal telle. Hver får sitt eget råd. Et tegn teller høyst `MEST` poeng, gjelder bare den ene saken, og er borte etter `BLEKNER` dager. `tegn::Hvorfor` sier hvilket tegn det var.
- **Et nytt motiv eller en ny tanke** er én linje i `Tegn.h` (sist, tallet lagres) og én i tabellen i `Tegn.cpp`. En ny sak er en kolonne i tabellen over tanker. Motivene har samme rekkefølge som bildene i `Aandbilde.h`.
- **Lagring:** `Bygd::tegnbok` i delen `TEGN`. Den som dør eller flytter, tar tolkningene med seg.
- **I bruk:** stemmene om allianser og om folk på flukt (`Bygd::Stemmer(sak, by)`), og hvem som tør å forsvare bygda (`Krigsfolk::Kalt`). Send tegnet med `Om(sak, by)` som sak. `Bygd::Tegnsaker()` er sakene det går an å sende tegn om nå, den som haster mest først: byer på vei hit eller med et krav, sultne byer som kjenner oss, og byer man kan bli alliert med.
- **Tegnene teller bare litt.** Ved angrep gjør det sterkeste tegnet sjansen for å nekte halvparten så stor, eller halvannen gang så stor (`Nektsjanse`). Den modige blir aldri redd av det. `tegnsaker_test` krever at én fugl nesten aldri snur en avstemning, og at ti på én gang sjelden gjør det.
- **Om krig er `Stemmer` ingen avstemning:** ja er de som er klare, og nei er de som har minst `NOLER` prosent sjanse for å nekte.
- **Panelet** står i `Aandflate.cpp`. `Aapneaand()` åpner og lukker det (`EPanel::Aand`, G, fuglen i raden og «Send a sign» i byoversikten). `StellAand` regner ut det som vises, noen ganger i sekundet. `Aandknapper` sier hvor knappene er, både for tegningen og musa. Ingenting av dette lagres.
- **En ny sak på skjermen** trenger en linje i `Tegnsaker` og en rad i `SAKER` i `Aandflate.cpp` med spørsmålet og de to svarene.
- **Etterpå** tenker de som så tegnet i `TENKER` sekunder, og så bestemmer de seg etter tur (`Aandnaar`). Svarene er avgjort når tegnet sendes, så tiden er bare for øyet. `Aand.Byttet` er de som svarer noe annet enn før.
- **Igjen:** bygda går ikke til krig mot andre byer selv ennå, så fred og angrep har ingen sak. Tolkningen leser minnene i `Bygd::minnebok`.

## Byens ånd: innflytelse og tegn i bygda (0.9)

- **`Bygd::aand` (`Kjerne/Aand.*`)** har kontoen (`aand.konto.poeng`, 0 til 30) og tegnene fra de siste fire dagene. Bygda gjør den opp én gang hver morgen: ett poeng for hver tredel av de voksne som er «Happy», og ingen etter sult eller dødsfall. En by som går godt, får rundt to om dagen.
- **`Bygd::SendTegn(tegn, sak, hvem)`** trekker prisen og gir `Svar`: vekten uten retning, og id-ene til de voksne som så tegnet. Går det ikke, sier `nei` hvorfor, og ingenting er trukket. `aand::Tekst(nei)` er teksten til skjermen.
- **Tolkningen** ligger i `Tegn.*`, se «Tolkningen av tegnene». Skjermen bruker `SendTegn` med motiv, ikke denne.
- **Til skjermen:** `aand::Hindring` sier om knappen skal være grå og hvorfor, `aand::Pris` hva tegnet koster, og `aand::Mulige` hvem som kan få se det. Ingen av dem endrer noe.
- Fuglen ses av omtrent en tredel av de våkne, og aldri om natten. Drømmen går til én som sover, og bålet til alle våkne innen fem ruter. Barn ser ikke tegn.
- Egen del `AAND` i lagringen. Gamle lagringer begynner på 0.

## Andre byer slik reglene er laget (N2)
- `Kjerne/Nabo.*` (`gard::nabo`) kjenner ikke `Bygd`. Bygda skal ha én `nabo::Verden`, lagre den med `Skriv` og `Les`, og kalle `NyMorgen` én gang hver morgen. `NyeByer(startkart, landfro, vi, kantX, kantY)` lager den, der `kant` er hvor mange ruter det er fra bygda til enden av rammen.
- **En stor verden:** landet er delt i ruter på 600 x 600 med høyst én by i hver. Den første byen ligger 300 til 500 ruter fra bygda. Resten blir til når noen fra bygda er 1500 ruter unna, med en fortid som alt er levd. Kall `Vekk` hver morgen for den som er lengst ute i hver retning. Den regner ut én rute om gangen, for hver kan ta opptil 30 ms. `Avstand` i `Kart.cpp` må regne i 64 bit før noen kan være lenger ute enn omtrent 5000 ruter, ellers stopper `LagFelt`.
- **Innbyggerne er bestemte personer:** `Innbygger` har fødebyen (`fro` og `biom`), et nummer som aldri brukes om igjen, og alder. De beholder det når de flytter, reiser eller blir med i en flokk. Navn, utseende og personlighet regnes ut av `Kjerne/Folkelag.*` når noen skal vises. `Nyhet::hvem` sier hvem som kom.
- **Klærne deres:** hjemme i byen `Kle(k, m.utseende, Klaer(m, fag, vinter))`, der `m` er `Innbygger(k, {q.fro, q.biom}, q.nr, q.alder)`. På reise `Reisedrakt`, og i kamp `Slagdrakt`. Begge bruker fargen til byen fra `Merke(k, hjem, opptatt)`, der fargen til bygda står først i `opptatt`. `Slagdrakt` velges én gang når slaget starter, og våpen, skjold og fane tegnes utenpå.
- **Navn, klær og bakgrunn samlet:** `Kjerne/Gjester.*` (`gard::gjester`) gjør linjen over for skjermen. Ha én `Gjestebok`, og kall `Oppdater(verden, {landfro, biom})` hver morgen etter `NyMorgen`, når en flokk drar, og etter lasting. `Finn(q, vinter)` gir navn, drakt og bakgrunn for alle i `Verden`. For flyktningene i `Nyhet::hvem` brukes `Finn(q, vinter, Rolle::Flyktning, nyhet.by)`, og for fangene `Rolle::Fange`, som gir grå klær uten pynt. `FNabosyn::Navn` er `Finn(q, vinter).navn`, og `Figur` er `Pensel.Person(Finn(q, vinter).drakt)` med endelsen bak. `Merke(by)` er fargen til skjold, faner og kart. Ingenting lagres.
- **Når noen flytter inn:** `Innflytter(q, Navnene())` gir mennesket til `Bygd::NyttMenneske`, og navnet er ledig i bygda. `Folk::fodeby` og `Folk::bynr` er `q.fro` og `q.nr`, så slekta i byen fortsatt vet hvem det er. `bynr` er 0 for alle andre. `Fodebyen(f)` gir byen, og bakgrunnen på kortet nevner den. De lagres i delen `FODEBY`.
- **Sant og kjent:** `By` er det som er sant, og `Vet` er det spilleren sist fikk vite, med dagen. Skjermen viser bare `Vet`, nyhetene og flokker der `sett` er sann. Kall `Se` når byen er synlig, og `SeFlokk` når en flokk er det. De gir `true` første gang, og da lager bygda selv `Funnet` eller `Paavei`.
- **Varer:** `Mat` er fisk og kål under ett. `Nyhet::gods` er det bygda får, eller mister når tallet er under 0, og bygda fører det som `laget` og `brukt`. `Handler` og `Krever` er bare spørsmål: der flyttes ingenting før `TaImot` eller `Betal` gir `true`. Da, og når `Gave`, `Handle` eller `SluttFred` gir `true`, tar bygda varene ut av lageret.
- **Folk:** for bygdas egne flokker teller modulen bare hvor mange som er ute, døde og skadde. Bygda husker hvem de er etter nummeret på flokken, og velger hvem det gjelder. Barn og gamle er aldri med i en flokk, men kan bli rammet når bygda blir angrepet (`Nyhet::uskyldige`). `MINST_FOLK` voksne overlever alltid et angrep på bygda.
- **Varsel:** ingen krever noe det første året. Et angrep kommer alltid etter et krav, minst `FRIST` + 1 dager senere. Betaling gir ett år uten nye krav fra den byen.
- **Slag på kartet:** når `Bygda::kart` er sann, gjør ikke modulen opp slag der bygda er med. Den sender `Angriper` med hvem som kom, og flokken venter til bygda melder utfallet med `Avgjort`. Bygda utkjemper slaget med `Kjerne/Herjing.*`. Slag mellom andre byer, og slag ingen ser, regnes fortsatt ut på et øyeblikk, og da brenner det også hus.
- **Vinteren:** `Bygda::vinter` må settes til `Bygd::Vinterdager()`. Byene sparer ved og mat etter den.
- `x` og `y` regnes fra hjørnet av startområdet, som i `LagFelt`, og kan være negative. Den som setter byen på kartet, må hoppe over trær og berg der.

## Andre byer på skjermen (N4)
- **`Kjerne/Byplan.*`** (`gard::byplan`) regner ut hvor alt i en by står: `Lag(Fra(by, dag), fri)` gir hus, ruiner, lager, bål, jorder, tårn, graver og veiskilt. Det samme grunnlaget gir alltid den samme planen, så ingenting lagres. `fri` sier hva som er tørt land. Trær og stein tas bort der `Ryddet` er sann.
- `Folk(plan, folk, dag, tikk, vinter)` sier hvor hver innbygger er og hva de gjør. `Besok` og `Rekke` gjør det samme for handelsfolk på besøk og for flokker på veien. Alt er regnet ut av klokka, så det koster ingenting når ingen ser på.
- **Tåken:** er byen synlig, brukes `Fra(By, dag)`. Er den bare husket, brukes `Fra(By, Vet, dag)`, og da tegnes ingen folk. En by spilleren bare har hørt om, tegnes ikke på bakken.
- **`Kjerne/Byskjerm.*`** (`gard::byskjerm`) lager panelene som en liste med flater, tekst og ikoner, og tar imot klikk. `Lag` tegner, `Klikk` gir et `Svar`, `Rull` ruller. `Dagbok` husker de 60 siste nyhetene, lagres med `Skriv` og `Les`, og får hver nyhet fra `NyMorgen` med `Legg`.
- **`Svar` skal gjennomføres av bygda:** `Sendt`: flokken `flokk` er alt på vei i `Verden`; velg `folk` voksne og `vakter` vakter, og før `tar` som `brukt`. `Byttet` og `Betalt`: `tar` som `brukt` og `faar` som `laget`. `Vis`: flytt kameraet til `x`, `y`, som regnes fra hjørnet av startområdet, så legg til `Hjorne`. `Nektet` og `Lukket` flytter ingen varer.
- **`Kjerne/Saker.*`** (`gard::saker`) gir krav og tilbud som venter på svar, med tekst og frist, og `Sakflate.cpp` viser dem som lapper under dagen. Den som kobler inn byene, setter to funksjoner på `ASkog`: `Hentsaker` og `Apnesak`. Det gjør `SettNabosyn` i `Nabolag.cpp`. Uten dem vises ingen lapper, og de er skjult mens et panel for andre byer står midt på skjermen.
- **Beskjeder** (`Meldingsflate.cpp`): `Meld(FMelding)` legger en beskjed i køen. Sett `Slag`, og `Folk` eller `Sted` (i verden, ikke rute) når det finnes, så et klikk kan gå dit. Med `Navn`, `Hale` og `FlereHale` slås like beskjeder sammen. `bIlle` går foran i køen. Kan saken ta slutt, som et tilbud eller fremmede på vei, settes `Gjelder` til en funksjon som svarer nei når den er over. Da tas beskjeden bort, men den står igjen i What happened. Et klikk på et sted åpner hytta eller byggeplassen der, og panelet for hus kobles inn i `Gaatil`.
- **`Nabotegning.*`** (`FNabotegning`) tegner dette i Unreal. Den kjenner verken `Bygd` eller `ASkog`: den som kobler inn, fyller ut `FNabosyn`. Hele koblingen er ett kall for hvert av disse stedene:

| Sted | Kall |
|---|---|
| `TegnVerden`, rett etter jordene | `Nabotegning.Bakke(S)` |
| `TegnVerden`, der trær og småplanter legges i køen | hopp over ruten når `Nabotegning.Ryddet(X, Y)` |
| `TegnVerden`, rett før `Q.Sort` | `Nabotegning.Samle(S, [&](double Y, int32 Nr) { Q.Add({Y, 6, Nr, 0}); })` |
| `TegnVerden`, i løkken over køen | `else if (S.Slag == 6) Nabotegning.Tegn(Syn, S.A);` før den siste `else` |
| `TegnFlate`, sist | `Nabotegning.Flate(S)` |
| rett etter `Nabotegning.Flate` | `TegnBybilde()` i `Bybilde.cpp`: et utsnitt av byen der panelet har plass. `UPensel::Kutt` skjærer alt som tegnes, langs en rute, til `Slutt()` |
| `TegnKart`, før rammen | `Nabotegning.Kart(S, H, S, [&](double X, double Y) { return Til(FVector2D(X, Y) * R); })` |
| `InputKey`, etter `Utvikler->Tast` | `if (bNed && Start <= 0.0 && !bMeny && !bKart && Nabotegning.Tast(S, A.Key)) return true;` |
| `Trykk`, først | er `Apent()` sann, går klikket til `Klikk(S)` og ikke til verden |

- `Bakke` må kalles før `Ryddet`, `Samle` og `Tegn` i det samme bildet. Når et annet panel åpnes, kalles `Lukk()`. `Uro(S)` er tallet på knappen for byene.

### Koblingen (N3, GARD16)
- **`Kjerne/Naboskap.cpp`** er `Bygd` sine kall til de andre byene: `utland` er byene, `dagbok` nyhetene, `ferder` de herfra som er ute, og `teller` tallene til statistikken. Alt lagres. `bynytt` er nyhetene skjermen ikke har vist, og skjermen tømmer den.
- `Utland()` kjøres hver morgen, og `SeByer()` hvert tjuende tikk. En by er funnet når noen herfra ser torget eller nabotomtene. Byene kommer i alle verdener som er store nok, også i gamle lagringer når de åpnes. Dalen og små land har ingen.
- **Varer** går bare gjennom `Betal` og `Motta`, som fører `brukt` og `laget` og teller `solgt` og `kjopt`. Fullt lager: resten legges ved bålet.
- **Folk som reiser**, er ute av `folk` til de kommer hjem med samme id. `Borte(id)` finner dem. Sengene deres holdes av. Død, sorg og verger gjelder dem også: bruk `AlleFolk()` når noe skal gjelde begge.
- **Reisende i statistikken:** `slekt::Bosatte(bygd)` er de hjemme og de som er ute. De telles som folk her, verken som flyttet ut eller inn, og beholder tallene og livshistorien sin. Behov, humør og jobber gjelder bare dem som er hjemme.
- **Landet:** der en by står, ryddes trær og stein, og `Hindring` svarer `Opptatt`. Husene deres stenger ikke for folk som går.
- **Slag** er `Kjerne/Slagene.cpp`. En flokk som kommer fram for å angripe, gir et utsnitt av landet rundt husene i `strid` (`herjing::Slag`, tomt i fred), og `Tikk` kaller `Strid()`. Folk inne i utsnittet står stille i `folk` og styres av slaget. `Hindring` svarer `Angrep` så lenge det varer.
- **Varer i slag:** godset er delt mellom lageret og slaget hvert tikk, og `ISlaget(v)` er det som ligger på bakken eller bæres. Regn med det når du teller varer: det som finnes, og `ISlaget`, er `laget` minus `brukt`.
- **Etter slaget:** døde, brente hus, fanger, hevn (`hevner`) og minner (`krigsfolk`) føres én gang, i `Slagslutt`. Et brent hus blir en `branntomt` som kan bygges på, og som gror igjen på to år.
- **Lagring:** slaget og alt etter det er den navngitte delen `KRIG`, som bare er med når det finnes byer. Man kan lagre midt i et slag.
- **Gammel kunnskap:** `Vet` er det bygda sist hørte om en by, også hva de syntes om oss. Skjermen viser alltid `Vet`, aldri det som er sant nå. Har ingen hørt fra en fiendtlig by på `STILLE` dager, kan den angripe uten å kreve noe først, og handelsfolk til en by som er blitt fiende, kan bli ranet.
- **Egne angrep** er av i spillet (`Bygda::angrep` er usann) til innbyggerne kan stemme over dem.
- **Prøve og test:** `Tester/slagene_test.cpp`, selvtesten `-Selvtest -Krig`, og `Juks::Angrep(g, antall, sett)` som sender en flokk som er framme neste morgen.
- **Skjermen** er `Nabolag.cpp`. `SettNabosyn()` fyller ut `FNabosyn` i hvert bilde. Selvtesten er `-Selvtest -Byer`.

**Veien flokkene går** (`Kjerne/Ferdsel.*`): rett fram mellom byene, men rundt dypt vann eller over et vadested. `Bygd::Underveis(flokk, vi, dogn, bak)` sier hvor de er, og reglene (hvem som ser dem) bruker den. `nabo::Gaatt` er bare hvor stor del av veien de har gått. Det letes bare i land som er laget, og veien regnes ut på nytt når det kommer nytt land der den går, så ingenting lagres. Finnes det ingen tørr vei, tegnes og ses de ikke mens de er på vannet. Skjermen bruker `Bygd::Utenom`, som i tillegg går utenom trær, stein og hus og helst langs stier. Reglene skal bare bruke `Underveis`, for `Utenom` regnes ut på nytt hver morgen og kan endre seg når noe felles eller bygges. Med `Juks::Besok(..., true)` går de hjemmefra nå. Prøver: `Tester/ferdsel_test.cpp` og `-Selvtest -Ferdsel`.

#**Hus i andre byer** stenger for den som går, der noen bor. `Bygd::Byvegger` i `Naboskap.cpp` regner ut rutene når en by eller landet er endret, og ser på dem hver tikk, så også et hus noen nettopp har oppdaget, stenger. Det lagres ikke. Står det noe av bygda sitt på ruten, gjelder det i stedet.

## Angrep og besøk fra samme by (0.9)
- **`nabo::KallHjem`** snur alle som er på vei hit fra byen, eller er her, med varene sine. Den kalles når byen går til angrep, også fra testpanelet. En by som krever noe, sender ingen nye handelsfolk så lenge kravet står.
- **Det de voksne sier om en allianse** kan rulles med `byskjerm::Rull` og knappen «Show more». `Valg::stemme` er den første som vises.
- **Beskjeden `Angriper`** gjelder bare så lenge en flokk fra eller til byen slåss, se `byskjerm::Gjelder`.
- **Fanger** bruker rollen `fange` i `folk.txt`, og får grått tøy også om vinteren. Hver av dem har et lite hvitt flagg over seg.
- **Etter et angrep** husker byen dagen i `By::angrep`, og sender ingen handelsfolk på `ETTER_ANGREP` dager. Fred eller en unnskyldning nuller den. Tilliten er som før, så det blir ikke flere angrep. `nabo::Verden` lagres som utgave 5, og utgave 4 kan fortsatt leses.

## Allianser, første trinn (0.9)
- **`Kjerne/Allianse.*`** har reglene og all teksten, og **`Kjerne/Forbund.cpp`** er `Bygd` sin side: vennene, avstemningen og hva som skjer hver morgen. Tallene står øverst i `Allianse.h`. Prisene og hvor ofte de kommer, står øverst i `Nabo.h` (`PRIS_ALLIERT`, `BYTTE_ALLIERT`, `OFTERE`). Ingen av tallene er godkjent av Mathias ennå.
- **Det som skal til:** byen kjenner oss, tilliten er minst `TILLIT`, og en herfra har en venn der (`krigsfolk::Venn` på minst `VENNSKAP`). Folk blir venner når handelsfolk kommer hit, og når noen herfra kommer hjem (`Bygd::Moter`).
- **De voksne avgjør** med `avgjorelse::Slag::Allianse`. `Bygd::Stemmer(by)` gir alle svarene. Den lager minnene av `hevner` til `minner::Minnebok` ligger i `Bygd`; da byttes bare den ene linjen.
- **Svaret kommer med budet.** `nabo::Bud` sender én person uten varer (`Aerend::Bud`), og `allianse::Svaret` leser hva byen syntes den dagen budet var der. En by som er redd for en nabo, kan også spørre selv (`Spurt`), og da står det en lapp under dagen.
- **Den gir** bedre priser begge veier, flere besøk, nytt om alle byene rundt dem hver gang noen reiser, og varsel når de ser noen på vei hit.
- **Den tar slutt** når tilliten er for lav i `LAVT` dager, etter `BYTTER` bytter med en fiende av dem, når vi angriper dem eller en venn av dem, eller når byen dør ut. De to midterste er brutte løfter, som byene rundt husker i `HUSKES` dager.
- **Sant og kjent er to ting:** `By::alliert` og `allianse::Gjelder` er slik det er, `Vet::alliert` og `allianse::Tror` er det bygda vet. Skjermen bruker bare de siste. Et brudd meldes først når noen har vært der etterpå. Begge feltene settes av `allianse::Merk` og lagres ikke i `Nabo`.
- **Lagring:** delen `ALLIANSE`, som bare er med når det er noe i den. **Prøve og test:** `Tester/allianse_test.cpp` og `-Selvtest -Allianse`. `Juks::Byvenn(g, by, tillit)` gir en venn og tillit i en by.
- **Ikke laget:** å si opp en allianse selv.

## Allierte som hjelper i slag (andre trinn, 0.10)
- **`Kjerne/Hjelpere.*`** har reglene, tallene og koblingen til slaget. Tallene er ikke godkjent av Mathias ennå.
- **Hvem som sender:** en alliert med nok folk, som ikke er syk, sulten eller i krig selv, og som rekker fram før angrepet. Det gjelder bare angrep bygda vet om. En nabo av dem som angriper, så dem selv. De andre må få bud først, så da tar det dobbelt så lang tid.
- **Flokken** er en vanlig flokk med `Aerend::Vern` (`nabo::SendVern`). Den står i bygda så lenge noen er på vei for å angripe, og går så hjem. Ingenting nytt lagres.
- **I slaget** har de nummer fra `herjing::GJEST` og opp, og `hjelpere::Hvem` gir hvem det er. De teller ikke med i de to voksne som alltid overlever. Faller en, sier `nabo::FaltHosOss` det til byen, og bygda får vite navnet.
- **Prøve og test:** `Tester/hjelpere_test.cpp` og `-Selvtest -Hjelp`.
- **Ikke laget:** at de som falt, får en grav her. At de ber oss om hjelp, står under.

## Allierte som ber oss om hjelp (0.11)
- **`Kjerne/Bistand.*`** har reglene, tallene, teksten og koblingen til `Bygd`. Tallene står øverst i `Bistand.h` og er ikke godkjent av Mathias ennå.
- **Hvem som spør:** en alliert med en farlig nabo bygda har hørt om, høyst én om gangen, aldri om vinteren og ikke når bygda selv er truet. Den vet hvilken dag angrepet kommer, og angriperen går den dagen uansett hva vi svarer (`nabo::SendMot`).
- **Hvem som går:** hver voksen svarer for seg selv med `avgjorelse::Slag::Bistand`. Når fristen er ute, går de som vil mest (`Bygd::Hjelperne`): to til fire, aldri flere enn halvparten av de voksne, og aldri begge foreldrene eller en som er alene med et barn. Spilleren har ingen ja-knapp, bare tegnene.
- **Slaget** skjer hos dem, i `Framme` i `Nabo.cpp`. Flokken er `Aerend::Vern` fra bygda (`nabo::SendBistand`), og blir til de har slåss eller i `BLIR` dager. Høyst halvparten av dem kan falle. `Nyhet::Hosdem` er bare til reglene: `Bistand` tar vare på hvordan det gikk til noen har vært der.
- **Hjemme igjen:** `Bygd::FraBistand` avgjør hvem som falt og ble såret, gir dem grav, sorg og minner, og forteller nytt fra byen. De som angrep, liker bygda dårligere.
- **Et nei** koster `SKUFFET` tillit, og det andre innen `HUSKES` dager avslutter alliansen (`allianse::Slutt::Hjelp`). Er vi truet selv, koster det ingenting.
- **Lagring:** delen `BISTAND`, som bare er med når det er noe i den. **Prøve og test:** `Tester/bistand_test.cpp` (med et ord etter kjører den bare reglene) og `-Selvtest -Bistand`.

## Bygda går til krig (0.11)
- **`Kjerne/Krigstog.*`** har reglene, tallene, teksten og koblingen til `Bygd`. Tallene står øverst i `Krigstog.h` og er ikke godkjent av Mathias. Bestemt av Mathias: både spilleren og innbyggerne kan foreslå krig, og flertallet av de voksne avgjør.
- **Avgjørelsen** ligger bare i `Bygd::VilAngripe` (`avgjorelse::Slag::Angrep`). Den går utenom lederen. Hvem som drar, ligger bare i `Bygd::Krigsfolket`: de som vil mest, høyst halvparten av de voksne, og aldri alene om barn (`Bygd::Frivillige`, som deles med Bistand).
- **Spilleren** åpner siden fra byen («War») og kan bare gå når flertallet vil. `Bygd::Krigshinder` sier hva som er i veien. **Innbyggerne** foreslår det selv når de er sinte nok (`SINNE`), høyst én gang per by på `IGJEN` dager. De går etter `BETENKT` dager hvis flertallet fortsatt vil, og tegn kan endre det. `Bygd::Krigssak` gir lappen under dagen.
- **Målet** er varene eller skatt (`krigstog::Maal`). For varer slåss, tenner og plyndrer de som når andre byer angriper oss. For skatt (`herjing::KREVER`) brenner og tar de ingenting, men må stå `KRAV` tikk ved lageret uten at noen går imot dem.
- **Slaget** er `Bygd::uteslag`, bygd opp av `Byplan` der byen ligger. Det er samme slag som hjemme, men våre er angriperne. To voksne i byen overlever alltid, høyst halvparten av våre dør, og de andre bæres hjem. Barn og gamle blir skånt. `Uteslagslutt` gir utfallet til `nabo::Avgjort`, og `FraKrigstog` gir sår, graver, sorg og minner når de er hjemme.
- **På skjermen:** siden er `Krigen` i `Kjerne/Krigssider.inl`, og slaget tegnes av `Krigsbilde` på kartet med «Go and see». Siden om skatt (`Skatten` samme sted) er tegnet, men ikke koblet til regler ennå.
- **Lagring:** delen `KRIGSTOG`, som bare er med når det er noe i den. **Prøve og test:** `Tester/krigstog_test.cpp` og `-Selvtest -Krigstog`.

## Fast handel med andre byer (N6)
- **`Kjerne/Byhandel.*`** har reglene, tallene og all teksten, og **`Kjerne/Fasthandel.cpp`** er `Bygd` sin side. Tallene står øverst i `Byhandel.h` og er ikke godkjent av Mathias ennå.
- **Avtalen:** bygda og en by bytter de samme varene hver `HVER` dag, altså hver årstid. En herfra går dit med forslaget (`Aerend::Bud`, som for en allianse; `byhandel::ErSpurt` skiller dem), og svaret kommer med hjem. De voksne avgjør med `avgjorelse::Slag::Handel`.
- **Byttet:** byen sender flokken selv (`nabo::SendAvtalt`, `Aerend::Levering`), og `nabo::Lever` bytter varene. `Bygd::Fastbytte` fører dem gjennom `Betal` og `Motta`. Har bygda ikke det den lovet, venter de til neste morgen, og byttet skjer med en gang varene er der. Ingen gir bort maten de trenger samme dag.
- **Brudd:** da er avtalen over, byen og vennene dens mister tillit, og `mistenksom` hindrer nye avtaler lenge. Kommer de ikke selv, får bygda bare vite at ingen kom, og etter `UTEBLIR` ganger er det slutt uten skyld.
- **Hva de mangler:** `byhandel::Vet` er varen en by hadde for lite og for mye av sist noen fikk nytt derfra. Prisen i forslaget følger det, ikke det som er sant nå. Byen kan derfor si nei.
- **Lagring:** delen `BYHANDEL`, som bare er med når det er noe i den. **Prøve og test:** `Tester/fasthandel_test.cpp` og `-Selvtest -Handel`.
- **Ikke laget:** å hjelpe en naboby som brenner (`r3-065`). Bytte av arbeidskraft står under «Reisende som vil noe».

## Reisende som vil noe (0.10)
- **`Kjerne/Reisende.*`** har reglene, tallene og all teksten, og kjenner ikke `Bygd`. **`Kjerne/Reisekobling.cpp`** er `Bygd` sin side. Tallene er ikke godkjent av Mathias ennå. `REGLER` har en bryter for hver av dem.
- **Sakene:** en mester som lærer bort et fag, en bestilling, varer på krita, folk som er værfaste om vinteren, og en by som låner bort byggere. Et nytt slag er en rad i `REGLER`, og en gren i `Passer`, `Lag`, `Svar` og `Vis`.
- **Løfter** ligger i `Tilstand::avtaler` til dagen før fristen. Da blir de til en ny sak med `gjor`, og den må besvares. Får en sak ikke noe svar, regnes det som nei.
- **Varene:** modulen flytter ingenting selv. `Utfall::inn` og `ut` føres av `Bygd::Reiseutfall` med `Faa` og `TaVare`.
- **Byggerne** er en flokk med `Aerend::Laan` (`nabo::SendLaan`), og våre går dit med det samme ærendet (`nabo::SendArbeid`). De blir i `LAAN_DAGER` dager. `Bygd::Laanetikk` gjør arbeidet deres på det som har varene sine, og en herfra gjør det siste.
- **Skjermen:** `Bygd::Reisesider()` gir lappene og arket (`byskjerm::Ark::Reisende`), og `Bygd::SvarReisende(nr, svar)` er svaret. De som ikke er byggere, synes ikke som figurer ennå.
- **Lagring:** delen `REISENDE`, som bare er med når det er noe i den. **Prøve og test:** `Tester/reisende_test.cpp` og `-Selvtest -Reisende`.

## Folk i krig (N7)
- `Kjerne/Krigsfolk.*` (`gard::krigsfolk`) er det krig gjør med folk ved siden av slaget. Den bruker `hevn::En` og `hevn::Hevner`, og kjenner verken `Bygd`, `Nabo` eller `Herjing`. Bygda har én `Krigsfolk`, lagrer den med `Skriv` og `Les`, og kaller `NyMorgen` hver morgen. Modulen flytter aldri varer.
- **Når en flokk skal av sted:** kall `Kalt` først. De som er i `nekter`, blir hjemme. Kall `Dro` med resten, `Falt` for hver som dør, og `KomHjem` når flokken er tilbake. Når bygda selv blir angrepet, er de som er i `nekter`, `Kar::nekter` i slaget.
- **Dårlig nytt:** ute er en død ikke kjent hjemme før et brev er lest høyt eller flokken er tilbake. Kall `person::Dode` først når `Kjent` er sann. Blir et brev gjemt, er teksten tom, og spilleren ser det bare på humøret til den som gjemmer det.
- **Etter et slag:** `EtterSlag` med det hver enkelt opplevde gir krigsminner og helter. `Vaakner` spørres én gang om natten, og `Skvetter` når det er torden, et tre faller eller alarmen går.
- **Fangene på skjermen:** `Fangeleir.*` gir hvor de sitter eller ligger, og teksten i boksen. `Fangeflate.cpp` finner et åpent sted ved bålet og gir dem til `Nabotegning`. Spilleren styrer dem ikke. Selvtesten er `-Fanger`.
- **Fanger:** `NyFange` for hver fra `Utfall::fanger`, `Lege` når en lege får spørsmålet, og `Behandle` én gang om dagen. `Blir` betyr at bygda får en ny innbygger, og `Rommer`, `Dode` og `Hjem` at fangen er borte. `tall` er nummeret til fangen.
- **Flukt:** når `nabo` melder `Flyktninger`, stemmer de voksne med `Bygd::Stemmer`. Sier de nei, blir de som kom, sendt bort, og byboka sier det. `krigsfolk::Flukt` brukes ikke.
- **Stille fred:** `Mottok` ved hvert besøk gir vennskap på tvers. `Unnskyld` fra `NyMorgen` betyr at noen gikk til vennen sin. Kall da `nabo::Unnskyld`, og `Fred` når svaret er ja. `Fred` kalles også når freden er kjøpt.
- **Øvelse:** `Ov` når barna øver. `ovelse` settes i `herjing::Slag::ovd`, så barna finner gjemmestedet fortere.
- **Hjemme uten dem:** `Hjelp` gir prosent av arbeidet til en voksen for barn over et halvt år og for gamle, når en tredel av de voksne er ute.

## Forsiden og lagringene slik de er laget (S4)
- **Hvem gjør hva:** `Kjerne/Arkiv.*` (`gard::arkiv`) vet hva som står i en fil og hvordan den skrives trygt. `Lagring.*` (`FLagring`) kjenner mappen, listen, navnene på filene og hvilket spill som er i gang. `Meny.*` (`FMeny`) er sidene spilleren ser. `ASkog::Lagre()` er den automatiske lagringen.
- **Filene** ligger i `Saved/Saves/`: `auto-<linje>.town` er den automatiske, én for hvert spill, og `save-<nummer>.town` er de spilleren lager. Bildet ligger ved siden av som `.png`. `.town.old` er forrige utgave av samme fil, og `.town.new` er en som ble avbrutt.
- **I en fil:** `TOWNSAVE 1 <lengde> <sum>`, så linjer med `navn=verdi` (navn, by, linje, dag, år, årstid, folk og tid), så delene. Hver del har navn, lengde og sum. Ukjente linjer og deler hoppes over. `FORMAT` økes bare når en eldre utgave ikke lenger kan lese filen riktig.
- **Bygda** ligger i delen `bygd`, og den lagres og lastes som hele teksten, også det som står etter `SLUTT`. Hele teksten fra lagringen som sist ble åpnet, ligger i `Lagring->Sist`. Noe som ikke hører til `Bygd`, kan få sin egen del i `F.deler` i `FLagring::Jobb`.
- En fil skrives ferdig ved siden av og leses tilbake før den tar plassen til den gamle. Er den nyeste ødelagt, åpnes `.town.old`. En fil fra en nyere utgave skrives aldri over.
- **Eldre kopier:** `back-<linje>-1` til `3` er den automatiske lagringen slik den var for noen dager siden, én for hver femte dag. De vises som «Backup» i listen, og åpnes på en ny linje, så ingenting skrives over.
- **Ny dag:** `Lagring->Selvbak()` kopierer bygda og gjør resten på en annen tråd. Alt annet i `FLagring` venter til den er ferdig, og `Feilet()` sier fra én gang når det gikk galt. Går spilleren ut, lagres det mens spillet venter.
- Før en fil skrives, åpnes bygda på prøve. Kan den ikke åpnes igjen, blir den forrige lagringen liggende, og spilleren får beskjed.
- **Gamle lagringer** (`skogen.txt`, `skogen_bytte.txt` og `skogen_forrige*.txt`) kopieres inn første gang spillet starter. Originalene røres ikke.
- Åpnes en egen lagring som er eldre enn den automatiske, får spillet en ny linje, så den automatiske blir liggende.
- **Ny side eller knapp:** ett valg i `ESide` eller `EKnapp`, plassen i `Legg()` og det den gjør i `Trykk()`. Prøven ligger i `Menytest.cpp` og kjøres med `-Selvtest -Forside`.
- **Innstillinger:** `Saved/lyd.txt` er én linje med tall: hovedstyrke, stille, så styrke og av for musikk, stemmer og lyder, så dager mellom autolagringene (0 er bare når spilleren går ut) og bredde og høyde på vinduet. Nye valg legges bakerst, så gamle filer fortsatt virker. `ULyd::FDel` holder styrken til hver del.
- **Skjermbytte:** prøves med `-Selvtest -Forside -Skjermbytte`. Det virker bare i spillet uten synlig vindu, og innstillingene i Unreal lagres ikke.
- **Versjonshistorikken** på forsiden leses fra `Content/Bilder/whatsnew.txt`, og det øverste tallet er versjonen spillet viser. Før hver pakking legges en ny utgave øverst, med `<tall> <år-måned-dag>` og linjer som begynner med `new:` eller `fix:`. Teksten er på engelsk, i spillerens ord, og bare om det som er med i pakken. `Tester/nyheter_test.cpp` prøver filen, også på Linux.
- Navnet «Clockwork Acres» på skiltet er tegnet av `Verktoy/forside.js`. Byttes navnet, endres teksten der og bildet lages på nytt.

## Statistikken slik den er laget (S5)
- `Kjerne/Statistikk.*` (`gard::stat`) leser bygda og endrer den aldri. Kall `Start` for en ny bygd, `Folg` rett etter hvert `Tikk()`, og `Last` etter at bygda er lastet. Den sammenligner med tikket før, så `Bygd` trenger ingen kall til den.
- **Lagring:** `Bygd::Lagre() + Statistikk::Lagre()` i samme fil. Bygda leser ikke lenger enn til `SLUTT`. Mangler statistikken, eller er den skadet, begynner den tom og `Last` svarer `false`. Lagringsnummeret til bygda endres ikke.
- **Ny vare eller jobb** får rekkene sine av seg selv. Gi varen navn i `Varenavn`, og ta den med i `Mat` hvis den kan spises.
- **Ny ting å telle:** ett navn i listen over rekker, én linje i `LagRekker`, og ett kall til `Tell` (noe skjedde) eller `Sett` (slik er det nå). Da vises den på skjermen og blir lagret.
- Historiene har 120 punkter for et døgn, en årstid, et år, ti år og alt. De vokser aldri.
- **Når du kobler dødsfall, drap, handel, krig eller vær inn i `Bygd`:** bruk `Kjerne/Tellere.h`. Den har et tall for hver ting, og rekkene i statistikken er alt laget og prøvd. Bygda får ett felt `Tellere teller`, øker tallene der det skjer, og lagrer dem med `Skriv` og `Les`. Så gis de med: `Tall.Folg(Bygd, Bygd.teller)`, og likt for `Start` og `Last`.
- Hendelsene i `hendelser` brukes ikke til dette, for skjermen tømmer dem. Den som er død, må være borte fra `folk` i samme tikk som `dode` øker. Alle andre som forsvinner, telles som «Left town».
- `kjopt` skal også stå i `laget`, og `solgt` og `tapt` i `brukt`, ellers går ikke regnskapet opp. Statistikken trekker dem fra igjen, så «Made» og «Used» bare er det bygda selv har gjort.
- **Tallene til hver person** ligger i `folk[id]` (`Ferd`): arbeid i hver jobb, mat, skritt, sult, kulde og en dagbok over de siste 24 dagene (`Dagene`). Et nytt tall legges bakerst i `Ferdtall`.
- **Feber, sår, stell, skolen, redskap, gruver og ulver** telles i `Kjerne/Virketall.cpp`, som sammenligner bygda med tikket før. En ny rekke der er én linje i `Virkerekker` med nøkkel, navn og rute, og ett kall til `Tell` eller `Sett`. Alle vises først når det har skjedd. Det som ligger i en gruve eller smie fordi arbeiderne bruker det selv, telles ikke som varer som venter. Selvtesten er `-Virketall`.
- **Vennskap, behov og humør** leser statistikken selv av `Folk`. Tallene `venner`, `uvenner` og `forsont` i `Tellere` brukes ikke.
- **Hva dagen brukes til:** `Bruk` har åtte deler, og `Bruker()` i `Statistikk.cpp` bestemmer hvilken et tikk hører til. Kommer det et nytt gjøremål i `Gjor`, må det få sin plass der, ellers telles det som å gå. Grafen gjelder bare voksne.
- **Sidene i fanene** på skjermen står i `Sider` i `Statistikkflate.cpp`. En ny side er én linje. En side med grafer vises når noe på den har skjedd, og tabellene vises alltid. Det skal ikke være flere enn fem faner.

### Sidene som forklarer (Forecast, Bottlenecks og Compare years)
- `Kjerne/Analyse.*` (`gard::stat`) har `Sinke` (hvor arbeidstiden blir av, de siste tre dagene og i dag) og `Aarbok` (18 tall for hver dag, 20 år tilbake). Statistikken eier dem (`Tall.sinke` og `Tall.aarbok`), så `Start`, `Folg` og lagring går av seg selv. Lagringsnummeret endres ikke, og gamle filer begynner tomme.
- `Kjerne/Prognose.*`: `Spaa(bygd, statistikk)` regner ut hvor lenge mat og ved varer. Den husker ingenting, og regner med samme takt som de siste dagene, frossen jord om vinteren og full plass på lagrene. Ved til nye bygninger er ikke med.
- **Ny grunn til å vente** (`Grunn`): legg den til bakerst i `GRUNNER` i `Analyse.h` og med tekst i `Aarsaker` i `Analyseflate.cpp`, ellers står det «Other».
- **Dødsfall:** `Doedsfallene(bygd, bok)` teller årsaker, alder, årstid og år på nytt fra slektsboken, så ingenting lagres to steder. En ny `person::Dodsfall` må ha en rad i `Dodene` i `Analyseflate.cpp`; bygget stopper hvis den mangler.
- **Byene:** `Kjerne/Bybok.*` husker nyhetene om de andre byene over tid (`Tall.bybok`, høyst 60 for hver, delen `BYBOK1`). Den leser bare `utland.vet`, aldri det som er sant nå. Town → Other towns kommer når bygda har hørt om en by.
- **Handel, angrep og hjelpere:** Town → Trade and raids viser `Kort::Handel` (handler fra `Tellere.h`, reiser fra `ferder`) og `Kort::Krig`. En hjelper er en voksen som jobber med noe annet enn sin egen jobb, se `Hjelper()` i `Kjerne/Analyse.h`. De har sin egen linje i Work → Jobs, og står som «Helping out» i Bottlenecks. Jobber ingen har hatt i tidsrommet, vises ikke.
- **Rekordene:** `Rekord::hvem` er nummeret i slektsboken, lagret i delen `REKHVEM1`. Mangler delen, finnes personen på navnet når bare én har hatt det, ellers er den 0. Et klikk på rekorden åpner livshistorien. En ny rekord trenger ett bilde i `Rekordbilder`. Rekorder, grafer og kolonner for en vare etter `BAER` vises først når bygda har hatt den, se `Vistvare()`.
- **Hvem som er noe for hverandre:** `nett::Nettverket(b, plass)` i `Kjerne/Nettverk.*` samler vennskap, uvennskap, par og familie fra `Folk`. Den husker og lagrer ingenting. Reglene er som i statistikken: begge må kalle det et vennskap, men det holder at én er uvenn. People → Relationships (`Nettflate.cpp`) viser høyst 18 i rutenettet, og de sterkeste båndene i hele bygda ved siden av.
- **Ny linje i sammenligningen:** ett tall i `Aarstall`, én linje i `Aarslinjer` og ett tall i `Statistikk::Prove`. Legg den bakerst, så gamle filer kan leses.

### Slektsboken (slektstre og livshistorie)
- `Kjerne/Slektsbok.*` (`gard::slekt`) husker alle som har bodd i bygda, også etter at de er døde eller har dratt. Statistikken eier den (`Tall.bok`), så `Start`, `Folg` og lagring går av seg selv. Den leser bygda og endrer den aldri. Lagringsnummeret endres ikke.
- **Livshistorien** kopieres fra `person.historie` før reglene glemmer den. Skriv derfor nye hendelser med `person::Husk` som før, og gi dem en setning i `person::Tekst`. Boken legger selv til jobber og hvor lenge de varte, nytt land og store tall. Høyst 40 linjer for hver person, og det minst viktige glemmes først. Vekten står i `Vekt` i `Slektsbok.cpp`.
- **Gravene:** finnes `Bygd::graver`, leser boken dødsårsaken og livshistorien der. Ellers regnes alle som er borte, som at de har dratt.
- **Skjermen** er slekten som dynasti. `Stamfar(id)` er den eldste i den lengste linjen bakover, `Slekta(stamfar)` er alle etter den personen med partnere, én rad for hvert ledd og ferdig plassert, og `Vaapen(blad)` er skjoldet. Skjoldet regnes ut av navnet, fødselsdagen og kjønnet til stamfaren uten `Slump()`, så det er likt hver gang. Huset øverst i skjoldet er for dem som var her den første dagen.
- **Merkene på ansiktene** er bare det boken vet: hus for grunnleggere, stjerne for `Minne::Mester`, kors for døde og pil for dem som har dratt. Et nytt merke er én `FSmaamerke` i `Slektflate.cpp` og én linje i `TegnLiv`. Helt og drapsmann kommer når reglene for dem er inne, og en drapsmann skal bare merkes når bygda vet det.
- **Livshistorien** er siden `Livsflate.cpp`, som åpnes fra hvert ansikt. `Bragder(id)` er det man er kjent for, og `Siden(id)` er hva som skjedde med de andre etter at noen ble borte. Et drap (`Minne::Drepte`) vises ingen steder før den samme personen har fått `Minne::Dom`, se `slekt::Kjent`. Et nytt slag hendelse får tegnet sitt i `Merkefor` i `Slekttegn.h`.
- `Stortre()` er sann når slekten dekker skjermen. Da tar den imot alle klikk, og `TegnFlate` tegner bare varslene over den.
- **Spør med** `Slekten(id)` for treet, `Hva(a, b)` for hva b er for a, `Finn(id)` for én person og `Borte()` for alle som er borte. Skjermen er `Slektflate.cpp`, og `Tallknapp(PERSONEN + id)` med `bPersontall = false` åpner den for hvem som helst, også fra en grav.
- En rekke som er merket `sent`, vises først når det har skjedd, se `Hendt`.
- `Bygd::Sett()` er antall ruter noen har sett, og `Bygd::Biomer()` har én bit for hvert biom. Den som endrer hvordan landet lagres, beholder de to.

## Angrep på kartet (N5, modulen)
- `Kjerne/Herjing.*` (`gard::herjing`) kjenner verken `Bygd` eller `Nabo`. Den som starter et slag, tar et utsnitt av kartet, setter `Flate` for hver rute, legger inn `Kar`, `Hus`, `Lager` og mur, kaller `Start` og så `Tikk` ti ganger i sekundet til `ferdig`. Lagre slaget med `Skriv` og `Les`.
- **Angriperne:** noen slåss, noen tenner på hus, og resten bærer varer ut av lageret og løper. De river muren hvis de ikke kommer rundt. De snur når en tredel er falt, eller når det ikke er mer å ta.
- **De som bor der:** hver gjør det `mot` tilsier: slåss, slukker, hjelper sårede eller gjemmer seg i et hus som ikke brenner. `ordre` er det spilleren ber om. Den som `nekter`, slåss aldri. Barn og gamle gjemmer seg, og de voksne følger dem i sikkerhet først. De kan bli rammet når angriperne bryter seg inn der de gjemmer seg eller huset brenner. `grusom` avgjør hvem som gjør det, og `skaan` er beskjeden om å la dem være. En angriper som ikke vil være med på det, går hjem.
- **Slik vises det:** aldri at et barn blir rammet. Figuren blir borte, og beskjeden, sorgen og graven forteller det.
- **Tap:** den som faller, dør med en gang eller ligger såret og dør hvis ingen hjelper. Sårede fiender som blir hjulpet, er fanger. `minst` er hvor mange voksne som aldri dør. `Resultat` gir hvem det gjaldt, det som ble stjålet, og husene som er nede.
- **Hvem gjorde det:** `Utfall::drap` har offeret, den som gjorde det, og om offeret var barn eller gammel. Bygda gir det videre til `hevn` (våre følelser) og til `nabo::Avgjort` (`gjort`).
- **Rivaler i andre byer:** `nabo::Verden::rivaler`. En som drepte noen i bygda og kom seg unna, er med neste gang byen angriper, og varsles med `Hevner`. Når bygda dreper noen i en by, husker en etterlatt det, og et barn sverger hevn som voksen (`Sverger`). Drepte bygda barn eller gamle, får byen `hat` som varer i mange år, og naboene liker det dårlig.
- **Regnskap:** rekkefølgen i `gods` er det de helst tar, så legg maten først. Bare det som står i `stjaalet`, er borte. Resten ligger i lagrene i slaget når det er ferdig, og bygda fører det tilbake derfra.

## Innflyttere fra andre byer slik reglene er laget (0.10)

`Kjerne/Innflytter.*` velger by og grunn, `Flytting.cpp` kobler det til bygda, og `Tester/innflytter_test.cpp` prøver begge deler.

- **Hvor mange:** uendret. `NyMorgen` avgjør som før om noen kommer (senger, mat, årstid, `NY_DAGER`). Først da prøver `Bygd::FlytterHit()` en by, ellers kommer en ny person med `Innflytter()` som før. Den ene som kan komme om våren (`Vaarfolk`), kommer aldri fra en by.
- **Hvilken by:** en som kjenner bygda, uten hat, krav, krig eller angrep, med minst seks voksne og tillit over -20. Hver by gir høyst én i året, og de nærmeste oftest.
- **Hvorfor:** en venn i bygda, en allianse, flere folk enn senger, en større by, eller lysten på noe nytt. Vektene og teksten står i en tabell i `Innflytter.cpp`. En ny grunn legges sist.
- **Personen:** `nabo::Flytt` tar en voksen ut av byen og fører det i `Verden::dro`. Hen kommer inn gjennom `Flyktninger`, med samme navn og utseende. Rivaler, og de som er venn med noen her, blir der de er.
- **Bakgrunn og det de kan:** ferdighetene er de hen hadde hjemme. `Bygd::Bakgrunn` nevner byen med navn, og den siste setningen er den virkelige grunnen.
- **Det de har med:** to til seks mat eller ved etter grunnen (samme tabell), høyst en tidel av byens lager. `nabo::TaMed` tar det ut av byen, og `Motta` legger det i lageret her.
- **Skjermen:** `Hendelse::Kom` har da `tekst`, som «Ada moved here from Oakrest to be near a friend». Uten `tekst` står det «moved in» som før.
- Egen del `INNFLYTTER` i lagringen: siste dag noen flyttet fra hver by, og by, dag og grunn for hver som bor her. Gamle lagringer begynner uten.

## Mur og port i bygda slik reglene er laget (W9)
- `Kjerne/Mur.cpp`. Hver rute mur er en `Ting` med `Slag::Mur`, og en port er én `Ting` med `Slag::Port` på to ruter. `mengde` er skaden, fra 0 til `tall::MUR_HEL`. På en tomt som blir mur eller port, betyr `mengde` 1 at det ligger en ødelagt mur der. Det som skal rives, ligger i delen `MUR` i lagringen.
- **Bygge:** `HindringMur(ruter)` gir svaret for hver rute når alle settes ned sammen, og `ByggMur(ruter)` setter ned dem som går. Verktøyet samler rutene musa går over, og kaller dem med hele rekken. Spør bare når rekken har endret seg, ikke i hvert bilde: 150 ruter i tett skog tar rundt 90 ms.
- **Port:** `HindringPort(x, y, opp)` og `ByggPort(x, y, opp)`. `opp` er sann når muren går nord og sør. Porten kan settes rett i en mur, og stokkene derfra brukes i den. En rute som får `Byggfeil::Stenger`, er stedet å foreslå en port.
- **Ingen stenges inne:** den ruten som ville lukket ringen uten port, blir nektet. Det samme gjelder hus, hytter og trær foran den siste utgangen. Høyst 200 ruter kan gjerdes bort uten port, så en liten lomme ved et hus er lov.
- **Rive:** `RivMur(ruter)`, og `RivMur(ruter, false)` for å la den stå likevel. `Rives(id)` sier hva som er merket. Halve veden kommer tilbake og føres i `laget`.
- **Arbeidet:** jobben Bygg bygger, lapper og river, med én på hver rute. Muren tar ikke av veden som trengs til vinternettene.
- **Angrep:** `Slagstart` legger muren inn i slaget, og `Slagslutt` fører skaden tilbake. Porten er stengt for fienden når bygda var varslet, eller når en våken voksen er nærmere enn `tall::PORTVAKT` ruter. Ellers er den åpen.
- **Verktøyene** Wall (5) og Gate (6) er i `Murverktoy.cpp`, og Remove (7) river. `Murrekke` lager rekken fra draget, en vinkel med den lengste veien først, høyst 60 ruter i ett drag. `SeMur` spør reglene bare når rekken er endret, og ruten som får `Stenger`, blinker i gult med en forklaring. `Portsted` velger hvilken vei porten skal stå etter muren rundt. Remove merker ferdig mur for riving, og et drag som begynner på en som skal rives, lar den stå likevel (`bMerkebort`). Selvtesten er `-Tegnmur`.
- **Skjermen** spør `Murliv(id, del)`, som også gjelder midt i et slag, og `PortStengt(port)`. Bildene er i `Murbilde.*`, og `Murflate.cpp` kobler dem til reglene (`ASkog::TegnMur`). `Skade` tegnes en gang til av ruten sør for en skadet rute, som ellers ville dekket hoggene. En port som går oppover, tegnes i to deler, så folk kommer mellom stolpene. Selvtesten `-Mur` bygger en ring med to porter og angriper den.
- **Ikke med:** vakter som har porten som jobb, skyttergang, ulver, og `nabo::Bygda::vern`, som fortsatt er 0. Andre byer vet altså ikke at bygda har mur når de velger hvem de angriper.

## Gruve og smie slik reglene er laget (W4 og W13, modulen)
- `Kjerne/Smie.*` (`gard::smie`) kjenner ikke `Bygd`. Bygda lagrer én `Gruve` per gruve og én `Smie` for hele bygda med `Skriv` og `Les`. Tallene står øverst i `Smie.h`.
- **Gruven:** seks nivåer med `Stein`, `Jern`, `Kull` fra det andre og `Krystall` fra det fjerde. `Nest` sier hva som skal gjøres, hvor mye arbeid det er, og veden til bjelker og fakler som må være der først. `Ferdig` gir varene, som føres i `laget`. `onske` er det spilleren helst vil ha. Når alle nivåene er tomme, er gruven brukt opp.
- **Smien:** `Bestill` legger i køen, `Velg` finner den første det er råd til, `Arbeid` sier hvor lenge den tar, og `Smi` gjør den. Trekk `brukt` fra det som ligger i smien, og før det i `brukt`. `Forslag` sier hva bygda trenger. Alt jern som er tatt inn, er lik jernet i verktøy, skrap og `tapt`.
- **Verktøy:** øks, hakke, hammer, ljå, spyd og skjold. Spilleren gir det bort med `Gi`. Gang farten med `Fart`, og kall `Bruk` for hver øvelse, altså sammen med `person::Ov`. Kall `Borte` når noen dør, drar eller slutter, så verktøyet går i arv.
- **Kamp:** `Styrke` er `herjing::Kar::styrke`, og `Kjempet` kalles for hvert slag. `Utstyr` er prosenten `Nabo` bruker.
- **Hver morgen:** `NyDag`. En mester kan finne en hemmelig måte å herde på, fortelle den til én lærling, og bruke ledige dager på et mesterstykke. Dør den siste som kan hemmeligheten, er den borte.
- **Ikke med:** gass og vann i gruven, nøkler og låser, pynt av jern, og å slå når jernet har riktig farge.

### Gruve og smie i bygda (W4, koblingen)
- Varene `JERN`, `KULL` og `KRYSTALL` ligger sist i `Vare`. `Slag::Gruvehus` og `Slag::Smie` er arbeidsplasser i `Arbeidsplass.cpp`. Gruven må stå ved berg, ellers sier `Hindring` `Byggfeil::IngenBerg`. Reglene står i `Kjerne/Haandverk.cpp`.
- **Gruvearbeideren har `Jobb::Gruve` og gruven i `hytte`.** Jobben alene gir den nærmeste gruven med plass og noe igjen, ellers bergene ute. Smeden har `Jobb::Smi`. `Bygd::Faget(jobb)` gir faget, for numrene er ikke like for alle jobbene.
- **Skjermen** leser `gruver` og `verksted`, og kaller `OnskeGruve`, `Bestill`, `Avbestill` og `GiRedskap`. Uten bestillinger lager smeden selv det `smie::Forslag` sier. `Arbeidsplass` kan nå gi flere varer, se `Gir(v)`.
- `Hendelse::Verksted` har en ferdig engelsk setning i `tekst`. Er den tom, er det bare en lyd. `hva` er `smie::Hendelse::Slag`.

## Husutbygging slik reglene er laget (H1)
- `Kjerne/Husbygg.*` (`gard::husbygg`) kjenner ikke `Bygd`. Bygda lagrer én `Hus` for hvert hus med `Skriv` og `Les`. Tallene står øverst i `Husbygg.h`, og erstatter `HUS_VED`, `HUS_STEIN`, `ARBEID_HUS`, `VED_HUS` og `SENGER` for hus.
- **Nytt og gammelt:** et nytt hus får `Nytt` med et tall fra `Slump` når tomta er ferdig. Hus fra gamle lagringer får `Gammelt`, og beholder fire senger og veden de brukte.
- **Å bygge ut:** `Hindring` sier om det går an, `Koster` hva det koster, og `Plass` hvilke ruter et rom trenger. Ta plassen på kartet med en gang, og sjekk at ingen blir stengt inne. Så kalles `Start`. Når varene er på plass, kalles `Bygg` for hvert tikk hver byggmester arbeider, med farten ganget med `Fart` for hvor mange de er. Gir den true, føres varene i `brukt`. `Stans` avbryter, og da må bygda gi tilbake plassen og varene.
- **Senger og ved:** bruk `Bygd::Sengene()` for hele bygda og `husbygg::Senger(b.Huset(id))` for ett hus. `Bygd::Senger()` er bare tallet for et gammelt hus.
- **Hver morgen:** `NyDag` for hvert hus. Gir den true, er huset blitt slitt eller lekk, og spilleren bør få vite det. Det varsles alltid to ganger, og et hus faller aldri sammen eller mister senger.
- **Trivsel og råd:** `Trivsel` legges til grunnene i `person`. `Raad` sier hva huset trenger mest. Tak, dør, pynt og speilvending er bare utseende, koster ingenting og kan endres når som helst.
- **Ikke med:** møbler, gulv, pipe som må feies, gjenbruk når et hus rives, og de andre idéene i H6.

### Husene i bygda (GARD15)
- `Kjerne/Husarbeid.cpp` har det som gjelder kartet, varene og folkene. `Bygd::hus` har én `Hus` for hver ting av slaget `Slag::Hus`, med samme id.
- **Skjermen bruker:** `Huset(id)`, `HindringUt(id, del)` (også `IngenPlass` og `Stenger`), `ByggUt(id, del)`, `StansUt(id)`, `Stell(id, tak, dør, pynt, speilvendt)`, `Raad(id)` og `Bor(id)`. Prisen er `husbygg::Koster`, det som er kommet, ligger i `ting.varer`, og framdriften er `1 - igjen / Koster(hus, hus.bygger).arbeid`. For en tomt gir `Trengs(ting)` prisen og arbeidet.
- **Plassen:** `ting.x` og `ting.b` gjelder hele huset, også et rom som er bestilt og ikke ferdig. Det lille huset i midten begynner på `ting.x + ROM_B` når det finnes et rom til venstre, eller når det er i gang.
- **Den som bygger:** folk med jobben Bygg bærer materialer og bygger, høyst fire på hvert hus. De begynner selv på å reparere et hus som er blitt slitt, og det går foran nye rom.
- **Ved til vinteren:** fra høsten av blir det liggende så mye ved på lageret som nettene fram til våren krever (`Vedreserve`). Den som ikke får hente, har `Grunn::SparerVed`. Tomter til lager og hytter er ikke med.
- **Hendelser:** `Slitt`, `Lekk` og `Utbygd`, med stedet i `x` og `y` og uten navn.
- **Gamle lagringer:** husene blir `Gammelt()`, med fire senger. En hustomt fra før koster det den kostet, og blir også et hus med fire senger. `NyTing(Slag::Hus)` gir et gammelt hus, og `Bygg` et nytt.

### Lager og hytter i større utgaver
- `Kjerne/Oppgradering.cpp`. Lageret, sankerhytta og skogvokterhytta har tre nivåer (`Bygd::NIVAAER`). En ny arbeidsplass i tabellen i Arbeidsplass.cpp får nivåene til hyttene av seg selv.
- **Skjermen bruker:** `Trinnet(id)` (nivået, om noe bygges, og det som er kommet), `Tallene(slag, nivaa)` (navn på lageret, plass, arbeidere og pris), `HindringOpp(id)` med `Tekst(Oppfeil)`, `Oppgrader(id)`, `StansOpp(id)` og `Navnet(ting)`. Framdriften er `1 - igjen / Trengs(ting).arbeid`, og `Trengs` gjelder bare mens noe bygges. Prisen på forhånd er `Tallene(slag, nivaa + 1)->kost`.
- **Plassen:** bruk `Rommer(ting)` for én bygning, `Lagerplass()` for alle lagrene og `Folkeplass(id)` for arbeiderne. `Rom()`, `Arbeidsplass::rom` og `Arbeidsplass::folk` er bare tallene for nivå 1.
- **Mens det bygges** virker bygningen som før. Materialene ligger ikke i `ting.varer`, men i `Kommet(ting, vare)`, og er ført som brukt. Angrer spilleren, føres de tilbake og legges på lageret eller bakken.
- **Lagring:** nivåene står i delen `NIVAA` i `Deler.cpp`, som bare skrives når noe er oppgradert eller holder på.
- Grunnen på kartet er den samme på alle nivåer. Folk med jobben Bygg gjør arbeidet, høyst fire om gangen, og veden til vinternettene går foran. `Hendelse::Utbygd` kommer når det er ferdig.

### Mur og port på skjermen

- `Murbilde.*` tegner stokkmuren og porten. Den kjenner ingen regler: `Maske(x, y, paa)` regner ut hvilke naboruter som er mur eller port, og `Mur`, `Bygges` og `Port` tegner én rute. Sorter etter `Midt(x, y).Y`.
- Regn ikke en mur som er revet ned (liv 0), som nabo for dem som står. Da får enden en stolpe. Porten regnes alltid med.
- `Hel` er livet delt på livet fra ny. Under 0,7 er det hakk i muren, under 0,35 også sot, og på 0 ligger den nede.
- Porten er to ruter og kan stå begge veier. Når muren går oppover (`Oppover(maske)`), er `bOpp` sann, og de to rutene tegnes hver for seg.
- Bildene er `mur_<maske>` fra `Verktoy/mur.js`: nord 1, øst 2, sør 4, vest 8. `Murflate.cpp` kobler dem til reglene.

### Brygge og båter på skjermen

- `Bryggebilde.*` tegner brygga og båtene. Den kjenner ingen regler. Bildene kommer fra `Verktoy/brygge.js`. `Bryggeflate.*` tegner bryggene i bygda, fiskerne som går ut på dem og handelsbåten som seiler inn og ut. `Bryggepanel.cpp` er panelet.
- **Reglene** står i `Kjerne/Brygge.cpp`, og tallene øverst der. En brygge er `Slag::Brygge`, 3 x 3 ruter i åpent fiskevann med land midt på den ene siden og tre åpne ruter utenfor. `Bryggeside(x, y)` gir siden mot land (`NORD`, `VEST`, `OST`, `SOR`, 0 når den ikke kan ligge der), og den lagres i `Ting::mengde`. `Bryggefot(t)` er ruta på land folk går til. Den koster ved (`Bryggepris()`), og `RivBrygge(id, paa)` merker den for riving, som en mur.
- Fiskere i nærheten tar selv en ledig plass (`TilBrygga`), fisker litt raskere der og bærer fisken hjem selv.
- **Handelsbåten** (`Kjerne/Handelsbaat.*`) er `Bygd::baat`. `Baatmorgen()` kalles i `Utland` etter `Handelsmorgen` og bruker ingen tilfeldighet så lenge bygda ikke har brygge, så bygder uten er helt som før. `Baatpartier()` er hvor mange bytter det er råd og plass til, og `Baathandel(n)` bytter. Den lagres i delen `BAAT`, versjon 1. Mangler delen, er det ingen båt.
- **Ønsket:** `Bryggeforslag()` gir stedet der minst to fiskere uten en plass på ei brygge ønsker seg en, og `fiskere` er 0 når ingen gjør det eller noe annet er under bygging. Den endrer ingenting. Skjermen spør hver dag (`StellBryggeonske`), og sier fra når de har ønsket seg den tre dager på rad og det er ved nok. Målt i 72 bygder over fire år: bygges den før fisket er fast, koster den mer mat enn den gir.
- I prøver: `Juks::Baat(g)` henter en båt til en ferdig brygge.
- **Brygga** er ruter på 32. Tegn `Dekk` for alle rutene rett etter vannet, og så `Kant` for alle, siden pælene stikker ut i ruta foran. `Maske` sier hvor det er brygge ved siden av; la land i nord telle med, så kaien ligger inntil stranda. `bStaaende` er planker som ligger oppover, og passer for kai og bryggehode. Gangen ut fra land har liggende planker.
- **En båt** er to bilder med folkene imellom: `RobaatBak`, folkene på `Plass`, så `RobaatFrem`, som også tegner årene. Handelsbåten har det på samme måte. `Kjolvann` tegnes på vannet før båten. Den som sitter i en robåt, bruker bildet for å sitte (`_s`).
- `Vei` er grader der 0 er øst og 90 er sør. Robåten har egne bilder når den går opp eller ned; handelsbåten har bare bilder fra siden, og speiles mot vest. Den er omtrent fem ruter lang og trenger vann i to rader.
- `brygge_paal`, `brygge_lykt`, `fiskekasse`, `tonne`, `garnstativ` og `fiskestativ` har fotpunkt og sorteres som andre ting. `boye` flyter. `Bygges` er båten som blir til på land.

### Leir, landsby, by og storby på skjermen

- `Plassbilde.*` tegner plassen rundt bålet. Trinnet er 0 til 3, i samme rekkefølge som `bytrinn::Trinn` (C69). Bildene kommer fra `Verktoy/plassen.js`.
- `Bunn` er bakken og tegnes før alt som sorteres. Der `Dekker` er sann, skal gress og blomster ikke tegnes.
- `Bytrinnbilde.*` (`ASkog::Bytrinnet`) kobler tegningene til `Bygd::bytrinnet`. Plassen skifter samme dag som byen når et nytt trinn, og husene ett og ett de neste seks dagene (`Huset(bygd, id)`). Det huskes bare på skjermen, så etter lasting er alle ferdige. Plassen ligger rundt det eldste bålet, og bare når det ikke er vann der. Selvtesten er `SelvtestTrinn.cpp` (`-Trinn`).
- `UPensel::Paabakken` tegner en stor figur som ligger flatt, med lyset i hvert rutehjørne, som bakken. Bruk den i stedet for `Figur` når bildet er større enn en rute, ellers lyser hele bildet like sterkt.
- `Tingene(trinn)` er listen over det som står på plassen, med foten i ruter fra bålet og hvor mange ruter hver ting dekker. `Bytrinnet.Tingene()` er de det er plass til: en ting vises bare der alle rutene er ledige, og der folk sjelden går. De stenger ikke for noen og finnes ikke i reglene, så spilleren kan bygge der, og da blir tingen borte.
- I storbyen ligger bålet i et fat av stein (`Ildfat`). Tegn `TegnIldfat` i stedet for steinene, og flammene fra `Ildsted`.
- Fakler, gryte og lykter lyser i mørket med `Natt` fra 0 til 1. Alt lys er ild.

### Bildearket

- `Verktoy/pakking.js` legger bildene på `ark.png`, og `Verktoy/skog.js` skriver `ark.txt`. Tomme kanter klippes bort, helt like bilder deler rute, og hver rute får den ledige plassen der den passer best. En som tegner, trenger ikke å tenke på det: `legg(navn, bilde, fx, fy)` er som før.
- En linje i `ark.txt` er `navn x y b h fx fy`, der foten er regnet fra ruten. Er bildet klippet, kommer `venstre over bredde høyde` etterpå: det som er klippet bort, og størrelsen bildet ble tegnet med. `FFigur::Storrelse` og `Fot` er alltid slik bildet ble tegnet, så koden i spillet merker ingenting. `Fra` og `Til` sier hvilken del av arket som hører til bildet.
- `Tester/bildeark.js` stopper når arket blir høyere enn `HOYEST` rader. Hver rad koster 0,14 MB på skjermkortet.
- De ferdige figurene (`f_ned` og de andre, med omriss) ligger på `folkeark.png` med `folkeark.txt`. Folk settes sammen av deler, så de trengs bare når `folk.txt` eller `deler.bin` mangler. `UPensel::Finn` leser arket første gang noen spør etter en av dem, og ellers tar det ikke noe minne. Navn som begynner med `f_`, havner der av seg selv. Alt annet hører til på `ark.png`: et bilde som tegnes ofte sammen med resten, skal ikke på et eget ark, for hvert bytte av ark er et kall til på skjermkortet.

### Tegnene fra byens ånd på skjermen

- `Aandbilde.*` tegner fuglen, drømmen og varselet i bålet. Den som kaller, gir stedet, `Alder` i sekunder og hvor lenge det varer. Alt regnes ut av `Alder`, så ingenting lagres.
- `Fugl`: hvit eller svart. Den flyr inn på 2,4 sekunder, sitter, og drar de siste 2. `Sitter` sier når folk kan se på den.
- `Drom`: byen som brenner, et tomt lager, en gammel venn eller et langt bord. `Figur` og `Annen` er de samme navnene som `FVis::Figur`. Tegnes etter alt som står, så den ligger over husene.
- `Varsel`: ulv, sverd eller tre. Tegnes rett etter `baal` i stedet for de vanlige flammene, og `Lyser` gir styrken til `ASkog::Lys`.
- Reglene bestemmer hva tegnene betyr. Tegningen sier det aldri selv.

### Husene og lagrene på skjermen
- **Utseendet:** `FHusbilde::Preg(valg, id)` trekker takform, kledning, taktekking, pipe, skodder, dør, sidetak og småting ute. Det regnes ut av id-en til huset hver gang, så det trengs ikke noe i lagringen, og et hus ser likt ut hele livet. Det som er valgt i reglene, bestemmer rammen: tømmer kan også være malt panel, puss kan være bindverk, stein kan være tegl, blått tak kan være skifer, grønt kan være torv og gult kan være halm.
- **Trinnet byen har nådd:** `FNaa::Trinn` er 0 for leir, 1 landsby, 2 by og 3 storby, som i `Plassbilde.h`. Med -1, som er det vanlige, tegnes huset som før trinnene fantes. I en leir er huset av tømmer med tak av halm, torv eller spon, bordlem og små vinduer, uansett hvilken takfarge som er valgt. Derfor er et hus der spilleren har valgt utseendet selv, som før (-1) så lenge byen er en leir. `Bygd::stelt` husker hvilke det er (delen `HUSVALG`). Mangler delen, er lagringen eldre, og alle husene regnes som valgt. Fra landsbyen av er formen og fargene de samme, og huset får heller, trapp, tak over døra og klipte trær. `ASkog::Tegnhus` setter trinnet.
- **Ny variant:** tegn delen i `Verktoy/husformer.js`, og legg navnet i tabellen øverst i `Husbilde.cpp`. `Tester/bildenavn.js` sjekker alle kombinasjonene. Snøen er egne bilder (`_sno`) som legges oppå, og er lik for alle slags tak.
- **Røyk og lys:** husene har ikke strøm. `ASkog::Folgehus` følger `ting.varme`: brenner det ved, ryker det fra pipa, og det skinner fra rommet ved siden av den. Et stearinlys er tent en stund etter at noen har lagt seg inne. Alle andre vinduer er mørke.
- **Lageret:** `FHusbilde::Lager(id, trinn)` gir ett av tre utseender på hvert trinn. Trinnet er `Trinnet(id).nivaa`.
- `Tak::Brun` og dørene `Bla`, `Hvit` og `Brun` kom til etter `GARD15`, sist i listene, så gamle lagringer virker som før.

### Jordene på skjermen
- **Jord og planter:** `Aakertegn.*` velger bitene fra `Verktoy/aker.js` ut fra naborutene, så alle former og størrelser henger sammen. Gulrot, potet og rug (`gulrot`, `potet`, `rug` + `<1-7>_<0-2>`) tegnes i `Verktoy/avlinger.js` i de samme sju stadiene som `kaal`, med samme fotpunkt; ikonene heter `v_gulrot`, `v_potet` og `v_rug`.
- **Når ingenting er sådd** (`saadd` er 0), sier `Ting::mengde` hva som skjedde: 0 er nypløyd, `Bygd::STUBB` er høstet, og `Bygd::VISNET` er tatt av frosten. Det blir stående til noen sår igjen. Spør derfor alltid om `saadd` før `mengde` brukes som vekst.

## Ulver og vakt slik reglene er laget (W5, modulen)
- `Kjerne/Ulv.*` (`gard::ulv`) kjenner ikke `Bygd`. Bygda lagrer én `Ulvene` med `Skriv` og `Les`. Tallene står øverst i `Ulv.h`.
- **Hver kveld:** `Kommer` sier om det blir ulver, og da kaller bygda `Start`. Lyset regnes ut med `Lyskart` fra bål, fakler, hus og tårn, og på nytt når noe tennes eller slukker. En fakkel koster `FAKKEL_VED` hver natt.
- **Hvert tikk mens `ute` er sann:** bygda flytter folkene, fyller `Naa` og kaller `Tikk`. Den gjør så det hendelsene sier: `Tok` tar mat fra lageret og føres i `brukt`, `Bitt` trekkes fra helsen, og `Drept` er et dødsfall med `Dodsfall::Angrep`. `Skremt` og `Varsel` får folk til å gå inn eller til lyset.
- **Trygt:** inne, i et tårn og alle steder med lys. `Utsatt` gir maten som ligger mørkt, så skjermen kan vise hvor en fakkel trengs.
- **Vernet:** barn blir aldri rørt, høyst én dør hver natt, og ingen dør når `tapbare` er 0. Den første natten tar de bare mat.
- **Vakter:** den i tårnet ser lengst, men jager dem ikke lenger unna enn en vakt på bakken. `vaaken` kommer fra `person::Sovner`, og `styrke` fra `smie::Styrke`. En hund hører dem også.
- **Ikke med:** gauper, bjørn, rev og de andre dyrene i W10, og runder om natten og de andre idéene i W12.

## Kroa (delen `KRO` i lagringen, `Kjerne/Vertshus.*` og `Kjerne/Kro.cpp`)
- `Kjerne/Vertshus.*` (`gard::vertshus`) kjenner ikke `Bygd`. `Kveld` får gjestene, maten som er til overs og ett tall fra `Slump()`, og sier hvem som spiser, blir kjent og forteller. Tallene står øverst i `Vertshus.h`, og fortellingene i `Historie(nr)`. Nye legges bakerst, for nummeret lagres.
- **Bygningen** er `Slag::Kro`, 5 x 3 ruter, og er ikke en `Arbeidsplass`. `Kroa(id)` er alle som sitter der nå, også reisende, og 0 når den er tom eller stengt. `Krogjester(id)` er bare de herfra, og `PaaKroa(f)` om noen sitter inne. Da tegnes de ikke.
- **Folk velger selv**, og spilleren kan ikke sende noen. Kroa er et `behov::Sted` for prat og moro og velges framfor bålet når dagen er på hell. Den som er ledig, går også når hen har lyst (`Krolyst`): oftere for den selskapelige, og når en venn sitter der. Ingen setter seg der det sitter en fiende. Barn går ikke.
- **Når natten kommer**, gjør `Krokveld` opp. Bare den som har plass til et helt måltid, får mat, og bare av det bygda har ut over `MATDAGER` dager. Maten tas med `TaVare`, så regnskapet stemmer. De som satt ved siden av hverandre, har pratet, og alle får bedre humør til neste dag.
- **Reisende:** handelsfolk som blir til neste morgen, sover på den første kroa (`Overnatter`), høyst fire. De har med mat selv, og én av dem forteller. `FNabosyn::Paakro` er de som derfor ikke står i leiren.
- **På skjermen:** `Kroflate.cpp` er panelet. `FHusliv` styrer røyken og `kro_lys`, som bare vises når noen sitter der. Selvtesten er `-Kro`. Lyden får hver kro og antallet gjester hvert bilde (`ULyd::Kro`, kalt i `Spill.cpp` før `Folg`).

## Hvem som passer til hva (`Kjerne/Jobbvalg.*`)
- `jobbvalg::Se(f, jobb)` gir smaken, null til tre stjerner og en kort grunn på engelsk. `Beste(b, f, antall)` er det som passer best, først, av det bygda har bygninger til. Den foreslår aldri noe personen misliker, og et talent ingen har oppdaget, røpes ikke. Ingenting lagres.
- Jobbpanelet viser de tre beste øverst (`Raad`, `Raadboks`), og et fjes og stjerner på hver jobb. Jobbene bytter aldri plass, så man finner dem igjen. En ny jobb trenger ikke noe her så lenge `Faget` kjenner den.

## Bonusene i arbeidet (delen `KUNNEN`, `Kjerne/Kunnen.*` og `Kjerne/Bonus.cpp`)
- Når `person.ferdighet` i et fag når 3000, 6000 og 9000 (`GRENSER`), velger personen selv én fordel til i faget, etter trekkene sine. Høyst 15 % for én fordel og 30 % til sammen i et fag. Spilleren ser dem, men bestemmer dem ikke, og valget endres aldri.
- **I arbeidet:** `Bonus(f, slag)` er prosenten. `Fartsbonus` er farten på det personen gjør nå, `Mer` gir flere varer, `Sparer` er en sjanse, og `Spar` legger materialer byggeren sparte, på bakken før `Brukt`, så regnskapet stemmer.
- **En ny fordel:** legg den bakerst i `Slag` og i tabellen i `Kunnen.cpp`, ta den i bruk der arbeidet blir ferdig, og sett `virker`. Det som ikke virker, velges aldri og vises aldri.
- `Baerer(f)` er ikke lenger `static`, for den som har valgt tyngre last, bærer mer enn `f.plass`.
- Prøver som regner ut prisen på noe som bygges, må ta en bygger uten ferdighet (`Uovd`), ellers kan hen spare materialer.
- **På skjermen:** linjen nederst i fanen Job (`Fordelfag`) viser fagets bonuser for jobben under musa, ellers for den personen er best i. Beskjeden er `Hendelse::Fordel`.

## Skolen slik reglene er laget (K4, modulen)
- `Kjerne/Skole.*` (`gard::skole`) kjenner ikke `Bygd`. Bygda lagrer én `Skolegang` for hver person med `Skriv` og `Les`. Gamle bygder starter med `Skolegang{}`, og da er alt som før for dem. Tallene står øverst i `Skole.h`.
- **Barna:** fra fire dager leker de, og fra `SKOLE_FRA` går de på skole eller har lett arbeid (`Lett(fag)`: dyrke, bære og sanke). Alt annet er bare for voksne. Leken gir litt ferdighet i arbeid som finnes der de er (`En::naer`), og kommer i tillegg til skolen.
- **Hver morgen:** `Morgen` med lærerne og hvor mange dager maten rekker, og det lette arbeidet som finnes. Planen sier hvem som leker, går på skole eller arbeider, og hvorfor (`Hvorfor`, med `Tekst`). `TilSkolen` er det barnet velger selv, etter lærelyst, flid og hvor lenge maten rekker. `En::vil` er det spilleren har bestemt, og går foran. Hver lærer trenger sin egen skole og har plass til `PLASSER`. Er det lite mat, arbeider alle som ikke er bedt om noe annet. `Hjelp(alder)` er farten i prosent av en voksen.
- **Når dagen er over:** `Kveld` med den samme planen. Elevene lærer det læreren kan, og velger etter talent, det de liker, og det foreldrene er flinke til.
- **Nesten voksen** (`Ung`, fra `UNG_FRA`): ferdig på skolen (`FerdigPaaSkolen`), og prøver ett arbeid om gangen i `PROVE_DAGER` dager (`Gjor::Prover`). Liker hen det eller har talent for det, er letingen over (`Skolegang::passer`). `Best` er det hen tar med seg som voksen.
- **All øvelse:** kall `skole::Ov` i stedet for `person::Ov`. Full skolegang gir dobbel fart og ingen grense. Den som vokste opp her uten skole, stopper på `UTEN_TAK`. Folk som flyttet inn som voksne, er som før.
- **Læreren** er ikke et fag i `person::Fag`. Spilleren velger, og `BesteLaerer` gir et forslag. Gamle og de som kan mange ting, passer best.
- `SKOLE_VED`, `SKOLE_STEIN` og `ARBEID_SKOLE` er forslag til balanseteamet.

### Skolen i bygda (delen `SKOLE` i lagringen, `Kjerne/Skoledag.cpp`)
- **Bygningen** er `Slag::Skole`, 5 x 3 ruter. Den er ikke en `Arbeidsplass`, for den har ingen varer. `Laereren(id)` og `Elever(id)` sier hvem som er der i dag, og `IKlassen(f)` om noen er inne nå. Da tegnes de ikke.
- **Læreren** har `Jobb::Laerer`, som er 100 og står utenfor `Antall`. Bruk `Gyldig(jobb)`, og slå aldri opp i `evne[int(jobb)]` uten å ha sett at jobben er under `Antall`. `Folk::hytte` er skolen.
- **Hvem underviser:** spilleren velger med `VelgLaerer`, `GiOppgave` på skolen eller `GiJobb`. Mangler det en lærer, melder den ledige voksne som passer best, seg selv om morgenen (`skoledag.meldte`), og blir ledig igjen når det ikke er noen elever. Den som har en jobb, slutter aldri av seg selv.
- **Dagen:** `Skolemorgen` legger planen etter `NyMorgen`, og `Skolekveld` gjør opp før den. Et barn må ha vært der en fjerdedel av skoledagen for at dagen teller. Etter skolen er alle fri. De som arbeider, holder på litt lenger.
- **Lett arbeid:** barnet får `Folk::jobb` for dagen, og arbeider som en voksen, men saktere (`skole::Hjelp` ganges inn i `Folk::fart`) og med halvparten i hendene. Bruk `Baerer(f)`, ikke `f.plass`. `VelgDag` er spillerens valg, gjelder fra nå og til noe annet er valgt, og ligger i `skoledag.vil` og `skoledag.onske`. Tell derfor aldri `jobb` uten å se på `barn`.
- **Nesten voksen i bygda:** `Folk::barn` er fortsatt sant. Bruk `Ung(f)` og `Skolebarn(f)` for å skille dem, og `Kan(f, jobb)` for hva de kan gjøre. De får jobbpanelet til de voksne. På dagen de blir voksne, beholder de jobben som passet best. Figuren er en voksen med `Drakt::vekst` 0.
- **Øvelse:** `Bygd::Ov` går gjennom `skole::Ov`, som legger på `skole::Skolering` og `skole::Tak`. Barn øver ikke mens de arbeider. De får det de har lært i `Skolekveld`. Syke barn og lærere er hjemme (`sykdom::Arbeider`).
- **Beskjeder:** `Hendelse::Skole` har hele setningen i `tekst`.
- **Lagring:** `SkrivSkole` og `LesSkole`, bare for dem som har noe å huske, også de som er ute og reiser. Et nytt felt i `Skolegang` eller `Skoledag` må med der, i `Husker`, og med ny versjon på delen.
- **Skjermen:** `Skoleflate.cpp`. Valget for et barn er fanen Day på personkortet. `Hytte` er også skolen når det er den spilleren har klikket på, og `Skolen()` gir den.
### Rotter, storm og brann om vinteren
- `Kjerne/Vinterfare.*` har reglene og teksten, og `Kjerne/Vinterfarene.cpp` kobler dem på bygda. Alle tallene står i `REGLER`, en rad for hver. Med `paa` lik false kommer hendelsen aldri.
- De trekkes den siste høstdagen fra det andre året, hver for seg: 15, 35 og 70 prosent på rolig, vanlig og hard.
- **Varslene** er `Hendelse::Varsel`: dagen før for rotter og storm, og `ROYK` samme kveld for brannen. `vinterfare::Kjent` er sann fra varselet til det er over.
- **Hjelpen** er jobber: bud mot rotter, bud og vakter mot brann (`Bygd::Farehjelp`), og ved som er hogget før stormen. I storm arbeider ingen ute, `Bygd::Storm()`, og grunnen er `Grunn::Uvaer`.
- **Brannen på skjermen** er `Lagerbrann.*`, og følger klokka i bygda: røyk fra `ROYK`, ild som vokser til den er størst ved `SKJER`, og sot og litt røyk til midt på neste dag. Med nok hjelp blir ilden 40 prosent så stor, og røyken lysere. `Bygd::Brannlager()` sier hvilket lager det gjelder. `FLagerbrann::Ild()` gir lyset (`Lamper`) og lyden (`ULyd::Brann`). Soten lagres ikke, så den er borte etter lasting.
- Det rottene og brannen tar, føres som `brukt`.
- **Lagring:** delen `VINTERFARE`, bare den vinteren noe er trukket. `Farene` har også det som ikke er varslet, så skjermen må spørre `Kjent` først.

### Ulver og vakt i bygda (W5, koblingen)
- `Bygd::ulver` er ulvene, og `fare` er hvor ofte de kommer i prosent. 0 er aldri, og 100 er vanlig. `Vanskelighet` styrer ikke `fare` ennå. Reglene står i `Kjerne/Vakthold.cpp`.
- `Slag::Vakttaarn` har plass til to med `Jobb::Vakt`. En vakt uten tårn står ved maten som ligger mørkt, eller går mot ulvene når noen har sett dem. Vakter spiser og sover om morgenen, og er våkne hele natten.
- `Slag::Fakkel` tennes i skumringen for én ved, men ikke for veden som trengs mot kulden. `Lyser(t)` sier om noe lyser nå, og `Utsatt()` gir maten som ligger mørkt.
- `Hendelse::Ulver` har `tekst` og `hva`, som er `ulv::Hendelse::Slag`. `tall` er maten som ble tatt, eller skaden av et bitt. Maten føres i `brukt`.
- Den ulvene dreper, får en grav (`Dodsfall::Angrep`), og meldingen om graven sier hva som hendte. Verktøyet går i arv i `Verktoyarv`, uansett hvordan noen dør. Maten ulvene tar, føres også i `Tellere::tapt`.
- Ulvene hviler mens bygda blir angrepet. Spyd og skjold fra smia gir mer styrke i slaget (`smie::Styrke`), og slites av det. Fienden tar mat, ved og stein, men ikke jern, kull eller krystaller.
- **Lagringen:** gruven og smien ligger i delen `GRUVE`, også de tre nye varene og evnen til å smi. Ulvene, `fare` og evnen til å holde vakt ligger i `ULV`. Resten av filen er som i `GARD16`. En ny vare eller jobb må lagres i sin egen del på samme måte, for listene i selve filen har fortsatt fem varer og ti jobber.

### Gruve, smie, vakttårn, fakler og ulver på skjermen
- Tegningen, og det som er deres eget i panelet, ligger i `Haandverkflate.cpp`. Panelet åpnes med et klikk på bygningen, som for hyttene (`Hytteflate.cpp`), og størrelsen kommer fra `Hyttemaal`.
- Smia: et klikk på et verktøy bestiller ett til (`Bygd::Bestill` uten navn), og krysset på raden tar det bort. Spilleren velger ikke hvem som får det, for folk deler verktøyet mellom seg selv. Gruven: et klikk på et stoff gir `OnskeGruve`, og et klikk til tar ønsket bort.
- `TegnBygning` tegner en bygning som består av flere bilder. Vakten som står i tårnet, tegnes av `TegnVerksted` mellom de to bildene, og `Taarnet(F)` sier om noen står der.
- Ulvene er bare øyne til noen har sett dem (`ulver.varslet`), og de vises aldri der ingen ser. `Morkmaten()` er `Utsatt()`, regnet ut to ganger i sekundet.
- På F1 er det pensler for alle fire under Build, og `Wolves tonight` under Time (`Juks::Ulver`). Selvtesten heter `-Haandverk`.
- Bildene av ulvene er i `Verktoy/farlig.js`: `ulv_j` jakter, `ulv_f` flykter, `ulv_b` flykter med mat, `ulv_bit`, `ulv_r` viker for lyset, `ulv_e` spiser og `ulv_d` er død.

## Sår, feber og legehytta i bygda (F3)
- **Reglene:** `Kjerne/Lege.*` (`gard::lege`) kjenner ikke `Bygd`. Koblingen er `Kjerne/Legevakt.cpp`. `Bygd::Saare(f, skade)` kalles ved ulvebitt og etter slag, og gir et sår like dypt som helsen det tok. Andre som skader folk, bruker den samme.
- **Forløpet:** alt avgjøres om morgenen i `Saarene`. Et lett sår gror alltid. Et dypt kan bli betent når ingen steller det. Da kan man dø, men aldri uten et varsel dagen før, og aldri de to siste voksne. Den som blir stelt, blir alltid bedre: et sår på 80 tar omtrent 3 dager, mot 10 med bare hvile.
- **Folk velger selv:** `Holdersengen(f)` sier om noen er for såret til å arbeide. De flittige holder ut lenger. Er det en lege i hytta, legger de seg der, ellers hjemme. `Pasienter(hytte)` er de som ligger der, det verste først.
- **Legen:** `Slag::Legehytte` har fire senger og plass til to med `Jobb::Lege` («Healer»). En lege rekker fire om dagen, og `Folk::stelt` er sann til neste morgen. `Ting::mengde` på hytta teller dagens stell. Det koster ingen varer.
- **Feber:** de syke bruker samme senger og samme lege som de sårede. `Sengeliggende` er begge, `Holdersengen` bare de sårede, og `Pleiebehov` er det tyngste av såret og feberen. `Dogn::lege` er `f.stelt`, så `Feberen` må kalles før `Saarene`, som nullstiller `stelt`. Urter er ikke laget.
- **Lagringen:** delen `LEGE` har sårene, `stelt` og evnen til å stelle. `person::Fag` har ikke noe fag for legen ennå, så ingen liker eller misliker jobben.
- **Skjermen:** `Legeflate.cpp`. På F1 er hytta en pensel under Build, og `Wounds` ligger under Life (`Juks::Saar`). Prøven er `Tester/lege_test.cpp`, og selvtesten heter `-Lege`.

## Steinveier og bruer i bygda (W6)
- **Reglene:** `Kjerne/Veinett.*` (`gard::veinett`) har prisene, det som er lagt og bestilt, og `Forslag`. Den kjenner ikke `Bygd`. Koblingen er `Kjerne/Veiarbeid.cpp`. Rutene i `Bygd::veier` regnes fra `HjorneX` og `HjorneY`, som i `Sti.h`.
- **Spilleren bestiller:** `HindringVei(x, y)` og `LeggVei(ruter)` for en vei, `HindringBru(x0, y0, x1, y1)` og `LeggBru(...)` for ei bru. Ei bru går rett fra land til land over høyst ni ruter vann eller vadested. `AngreVei(x, y)` tar bort det som ikke er lagt ennå. Det som er lagt, blir liggende.
- **Folk legger:** de som har jobben Bygg, tar veiene når det ikke er noe annet å bygge. Bønder som venter, og andre som ikke har noe å gjøre, hjelper til når verken mat eller hus trenger dem, og henter stein når det mangler (`FinnPaa`). De henter på lageret og legger én rute om gangen: tre stein for vei, fire ved for bru. Varene føres som brukt når ruten er ferdig.
- **Farten:** et skritt mellom to ruter med vei eller bru tar ett tikk mindre, og koster 1 mindre i veivalget. Grus sparer et halvt tikk (`spart` i prislisten), og koster det samme i veivalget. Vanlige stier er fortsatt bare til pynt. Endres prisene, må `SKRAA` og `RETT` minus `SPARER` være minst 1, og likt begge veier.
- **Ei bru er et vadested i `vad`**, så ingen bygger på den. `Veien(x, y)` sier hva som ligger på ruten. På en steinvei svarer `Hindring` `Byggfeil::Vei` for hus, lager, åker og fakkel. Mur og port kan gå over den. `HindringVei` svarer `Byggfeil::Grav` på en grav, og ingen graver legges der det er lagt eller bestilt vei.
- **Folk foreslår:** `Veiforslag()` gir rutene de går mest på, én rute bred. `Bruforslag()` gir stedet nær bålet der ei bru korter mest, og `spart` er 0 når ingen trengs. Ingenting bygges uten at noen bestiller det. Begge tar rundt et millisekund, så spør når panelet åpnes og ikke for hvert bilde.
- **Lagringen:** delen `VEIER`, bare når det finnes veier. Prøven er `Tester/veinett_test.cpp`, og `Juks::Veiene` gjør alt som er bestilt, ferdig.
- **Skjermen:** `Veiflate.cpp`, bildene fra `Verktoy/vei.js` og selvtesten `-Vei` (`Veitest.cpp`). Verktøyet heter Road (tast 7), og Remove er flyttet til 8. Draget er `Drarekke()`, det samme som muren bruker. Der det krysser vann fra strand til strand, blir det bru, så ett verktøy er nok. `Veiplan(rekke)` sier hva draget blir til, og hvorfor noe ikke går.
- **Ønskene** vises svakt mens Road er framme, og ett klikk bestiller hele ønsket. Ellers ser spillet etter én gang om dagen, og sier fra om ei bru når lageret har det som trengs, høyst hver sjette dag. Veiene legger folk selv, se under. Beskjeden lagres ikke.
- **Veien på den andre siden** av ei bestilt bru kan bestilles med en gang, selv om ingen kommer dit ennå.
- **Vannet under ei bru:** `ASkog::Landet` sier vann og ikke vadested der det ligger ei bru, så bakken tegnes som før. Reglene bruker `Vad`.
- **Kartet:** `FKartbilde::Veiene` tegner veier og bruer som streker med mørk kant.
- **Mangler:** det som er lagt, kan ikke tas bort.

## Folk oppgraderer veiene selv (0.11, første del)
- **Reglene:** `Kjerne/Veivekst.*` (`gard::veivekst`). Tabellen `TRINN` har alt som kan stilles: hvor mange som må gå der, bytrinn, antall folk, og steinen som skal ligge igjen. Sti blir grus fra leiren av, og grus blir stein fra landsbyen av. En vei går aldri ned igjen. Brolagte gater og torg er ikke laget.
- **Når:** `Bygd::Veimorgen` velger én strekning om gangen, ikke om vinteren, ikke i strid, og bare med mat for `MATDAGER` dager. `Steinrest` er lageret minus det byggeplassene mangler. Strekningen kommer fra `veinett::Forslag`, og hjørnene fylles ut så veien henger sammen. Så legges den som det spilleren bestiller.
- **Trafikken:** `Bygd::veivekst.trafikk` teller skritt på lagte veier, på samme måte som `Bygd::stier`. Stien gir tallet videre til veien når den legges.
- **Grus er `veinett::Slag::Grus`.** Den koster én stein per rute. Hus og åkrer kan bygges over den, som over en sti, og steinen er da borte. `Veifast(x, y)` sier om det ligger noe som ikke kan bygges over. Spilleren kan legge steinvei på den.
- **Spilleren** får beskjed den første gangen, og kan angre med Remove. Da lar folk være i `NEI` dager.
- **Lagringen:** delen `VEIVEKST`, bare når noe er telt eller valgt. Grusen ligger i `VEIER` som slag 2. Eldre bygder åpnes som før.
- **Bildene** er `grus_<maske>` fra `Verktoy/vei.js`. Prøven er `Tester/veivekst_test.cpp`, og selvtesten er `-Veivekst`.

## Fødsler i store bygder

- `familie::Fodsler(folk)` er hvor mange som kan bli født på to dager: én, og én til for hver `FODSEL_FOLK` (30) folk. `FodslerMorgen` er hvor mange av dem det kan bli samme morgen. Før var det én uansett, og da stoppet bygdene på 40 til 60 folk.
- Hvert par får fortsatt høyst ett barn i året, ingen blir født om vinteren, og hvert barn trenger seng og mat.
- `familie::Holdes(par, folk)` er sengene som holdes av til par som kan vente barn, høyst `SENGER_HOLDES` (2) for hver fødsel det er plass til. Før holdt hvert par av en, så ingen flyttet hit selv om mange senger sto tomme.
- Til skjermen: det kan komme flere `Hendelse::Fodt` samme morgen. Ingenting nytt lagres.

## Stier som slites og gror igjen
- **Reglene:** `Kjerne/Sti.*` husker omtrent hvor mange som går på hver rute om dagen (`Slitt`, i `SKRITT`). Hver morgen går tallet en femdel mot det som ble gått dagen før, så bare de faste rutene blir stier, uansett hvor gammel bygda er. Fire skritt om dagen gir tråkk, ti gir sti og 24 gir bar jord (`grenser`).
- **Gror igjen:** en helt slitt sti som ingen bruker, er borte etter omtrent et år. Om vinteren gror ingenting.
- **Smale stier:** er to veier like korte, velger folk den som er mest slitt (`Bygd::Bane`), så de samler seg i samme spor. Skjermen viser bare ryggen av det som er slitt: `sti::Smale` tar bort den minst brukte ruten først, så lenge stien henger sammen uten den. Farten og veiforslagene bruker fortsatt hele kartet.
- **Bygg:** `Sporbart(x, y)` sier hvor folk setter spor: ikke på åker, steinvei eller bru. Når noe bygges, dyrkes eller legges, forsvinner stien under med en gang (`Sporvekk`).
- **Målt:** 24 bygder med 10, 40 og 100 folk i 16 dager. Med 100 folk er rundt 230 ruter helt slitt etter ti dager og 270 etter 24. Før ble det over 600 på 16 dager, og det fortsatte å vokse.
- **Lagringen:** delen `STIER`. Tallene inni er versjon 2, og versjon 1 leses og regnes om (`GAMMEL`).
- **Skjermen:** `FTun` gjør slitasjen om til en jevn overgang, så gresset kommer tilbake litt for hver dag. Farten til folk er ikke endret av stier. Prøvene er `sti_test` og `stier_test`, og selvtesten heter `-Stier`.

## Voksne figurer (24)
Kvinner: ida, ada (gammel), rosa, edda (gammel), liv, una, mira, freya, noor, signe, yara, astrid
Menn: bo, ned, tor, finn, sam, jo, leo, erik, kai, omar, nils, mateo

## Byggemenyen slik den er laget (L2, trinn 2)
- En ny bygning er én linje i `Byggverk` i `Tegnehjelp.h`: slag, fane, navn, bilde og en setning om nytten på høyst rundt 45 tegn. Prisen kommer fra `Bygd::Pris`. Fanene ligger i `Byggfaner`, og en fane uten bygninger vises ikke.
- Et klikk løfter bygningen (`bBaerer`), og neste klikk setter den ned. Med Shift får man en ny i hånden. Esc, høyreklikk eller et klikk på en knapp legger den fra seg. Å dra fra menyen virker også.
- Alt ligger i `Byggflate.cpp`. `ByggUnder` gir knappen, fanen eller bygningen under musa.

## Varer, mat og ved på skjermen slik det er laget (L2, trinn 3 og 4)
- Øverst til venstre står mat samlet, ved og stein. Et klikk åpner alle varene i grupper (`Vareflate.cpp`). En vare vises der når bygda har hatt den.
- En ny vare er én linje i `Varer` og ett bilde i `Varefigur` i `Tegnehjelp.h`. Mangler en av dem, stopper byggingen. Hva som er mat, bestemmer `Bygd::Mat`.
- Verktøy får sitt tall øverst når smia finnes.
- Under dagen står hvor lenge mat og ved varer. Et klikk der åpner forrådet (`EPanel::Forraad`). Det åpner seg selv når maten varer i mindre enn én dag, og om høsten og vinteren når veden varer i mindre enn én natt.

## Jobber og byggeplasser på skjermen slik det er laget (M2)
- **Pluss og minus** står på hver jobb i folkelisten. Pluss gir jobben til den ledige med høyest `evne`, og minus gjør den med lavest `evne` ledig (`Endre`). «N missing» kommer fra `Mangler`: byggere når det finnes en tomt, bønder når det finnes et jorde, og ledige plasser i hyttene. En ny jobb som trenger folk, får sin gren der.
- **Flere valgt:** Shift og klikk på folk eller ansikter, eller Shift og dra en firkant. `Flere` har alle, og `Valgt` er alltid en av dem. Gi oppgaver med `GiAlle`, så virker det for både én og flere.
- **De som står stille** (`Stillefolk`) er folk med jobb som ikke får gjort den. En ny `Grunn` som spilleren kan gjøre noe med, er én linje i `Hinder` i `Folkeflate.cpp`: teksten og fanen i byggemenyen som hjelper, eller -1 for å vise personen.
- **Byggeplassen** åpnes med et klikk (`EPanel::Plass`). Panelet viser det som mangler, og hvem som er på vei (`Paavei`). Er noen valgt, betyr klikket fortsatt at de skal bygge der.
- **Fjerning:** alt som fjernes med høyreklikk, går gjennom `ASkog::Fjern`. Et jorde der noe vokser, må høyreklikkes to ganger innen fire sekunder.

## Musa og oversikten på skjermen slik det er laget (M1)
- Alt ligger i `Pekeflate.cpp`. `StellPeking` kalles hver ramme, og `TegnPeking` tegner.
- **Zoom:** gå gjennom `Zoomtil`, så blir det musa peker på, stående. Over et panel zoomer bildet mot midten.
- **Alt** viser navn og jobb over alle, i fargen til gruppen jobben hører til.
- **Pek på ting:** boksen kommer når musa har ligget stille i 0,3 sekunder. En ny bygning som er en `Arbeidsplass`, får teksten sin av seg selv. Andre slag trenger en gren i `Beskriv`.
- **Følg en person:** knappen Follow i jobbpanelet, eller F. `Folges` er den bildet følger. Esc, F, H eller å flytte bildet selv stopper det.
- **Merkene for målet:** et klikk på målet viser dem. Et nytt mål som kan vises, får en gren i `Malmerker`, og nummeret forsvinner når steget er gjort.

## Avlingene på jordet (0.10)

`Kjerne/Avling.h` har tallene for hver avling, og `Kjerne/Aakeren.cpp` bestemmer hva som blir sådd. Prøven er `aakeren_test`, og selvtesten heter `-Aaker`.

- **Fire avlinger dyrkes:** kål, gulrot, potet og rug (`avling::JORDENE`). De andre i tabellen er ikke i bruk. Alt som høstes, er samme matvare i lageret (`KAAL`, som spilleren ser som «Crops»), så lager, handel og regnskap er som før.
- **Hver rute** har `avling` (det som vokser der, eller sist vokste der) og `onske` (det spilleren vil ha, -1 når folk velger). `Bygd::Moden(rute)` er veksttiden til det som står der; `Bygd::Moden()` uten rute er kålens. `vaat` er antall dager jorda holder seg fuktig, to for potet og rug.
- **Folk velger** i `Saavalg`: bare det som er i sesong og rekker å bli modent, én avling per rad, og av det det er minst av. Poteter og rug bare når det er mat til åtte dager. Rekker ingenting, blir det kål, som før.
- **Spilleren velger** for hele det sammenhengende jordet med `Velgavling`. Det som alt vokser, får vokse ferdig. Er ønsket utenfor sesongen, velger folk imens. Panelet står i `Aakerflate.cpp`.
- **Lagringen:** delen `AVLING` har bare ruter som ikke er vanlig kål. Gamle jorder er kål der folk velger.
- **Ny avling:** en linje i `SLAG` og nummeret i `JORDENE`, en linje i `Avlinger` i `Tegnehjelp.h`, bilder i `Verktoy/avlinger.js` og en gren i `aaker::Plante`. Arket er nesten fullt.
- **Målt** med prøvespilleren, 24 dager i 24 bygder på hard og 12 på vanlig: like mye mat per arbeid som med bare kål (0,62 til 0,63), og omtrent like mange folk (14,3 mot 14,8 på hard).

## Samfunnet i bygda (0.10)

`Samfunn.cpp` kobler reglene i `Bytrinn.*`, `Eie.*` og `Mening.*` til bygda. Prøven er `samfunn_test`, som også viser at resten av spillet går helt likt med og uten.

- `Bygd::bytrinnet` er trinnet byen er på (`bytrinnet.trinn`: Leir, Landsby, By, Storby) og hvor mange gode morgener den har hatt på rad. Det telles i `Trinnmorgen()` hver morgen, etter dødsfallene og innflytelsen.
- `Bygd::TilTrinn()` gir folk, senger, hus og matdager. Skjermen kan vise det som mangler med `bytrinn::Mangler(bytrinn::Neste(g.trinn.trinn, g.TilTrinn()))`. De som er ute og reiser, teller med.
- Et opprykk gir hendelsen `Hendelse::Trinn` med ferdig tekst, for eksempel «Our camp has grown into a village». En gammel bygd som alt er stor nok, går opp ett trinn hver tredje morgen.
- Trinnet åpner eller låser ingenting ennå. Egen del `BYTRINN` i lagringen, som bare skrives når det er noe å huske.
- `Bygd::eiere` har eierne av hvert bolighus, etter id-en til huset. Et hus som ikke står der, er felles, og lageret er alltid felles. Det er ingen priser eller salg.
- Hver morgen får en familie huset den bor i, og et par eier sammen. Er huset noen andre sitt, beholder eierne det så lenge en av dem ikke har noe annet hjem, også når de er ute og reiser. Et tomt hus beholdes av eierne eller arvingene.
- `Bort` og `Dra` kaller `Arves` før slekten glemmes. Delen går til partneren, så barna, foreldrene og søsknene, og ellers tilbake til bygda. Ny kode som tar noen bort fra bygda, må gå gjennom en av de to. Egen del `EIE`.
- `Bygd::meninger` har én mening om byen per voksen, fra -100 til 100, med bidragene som forklarer den. Den regnes ut hver morgen i `Meningsmorgen()`, og den styrer ingenting: hvem som drar, avgjøres av de samme reglene som før. `Bymening()` gir snittet, hvor mange som er misfornøyde, og den vanligste grunnen.
- Slik fylles `mening::Forhold` ut: hjem er at man eier et hus, venner er venner og partner, sorg er gravene fra det siste halve året, og «Unfair treatment» er voksne uten barn når barna spiser først. Uten en fast arbeidsplass teller veien til jobben ikke. Egen del `MENING`.

### Markedsdagen

`Marked.*` er reglene, og `Markedsmorgen()` i `Samfunn.cpp` kobler dem til bygda. Prøven er `marked_test`.

- Lageret er felles, så familiene bytter ikke ved og mat. De bytter småting de har laget selv på fritiden: krukker, skjerf, honning, kurver, lys og leker (`marked::Kram`). `laget` og `brukt` på `Bygd` røres aldri. Tingene har sitt eget regnskap: det som finnes, er `marked.laget` minus `marked.borte`, og `marked::Avvik` er 0.
- En husstand er de som bor i ett hus. Tingene hører til huset og går derfor i arv med det, og blir borte hvis huset blir borte. De som ikke har noe hjem, lager ingenting og har ingen bod.
- Hver voksen lager sin faste slags ting annenhver dag, til husstanden har tre flere enn den trenger. Første vintermorgen brukes én av hver opp i hvert hus.
- Markedet er den midterste dagen i våren, sommeren og høsten (`Bygd::Markedsdag()`), også på hard, der høsten bare er én dag, og avgjøres om morgenen. De voksne i husstanden bytter på å stå i boden, etter løpenummeret for markedet (`Markedsnr()`). En husstand gir bare bort det den har for mye av, får bare det den mangler, og begge må tjene på det (`verdi::Rettferdig`). Det er ingen mynter, gjeld eller valg for spilleren.
- De to som bytter, får én vanlig samtale (`Samtale`), så vennskap, uvennskap og par kan oppstå der. Det er det eneste markedet gjør med resten av spillet.
- Skjermen får `Hendelse::Nytt`, for eksempel «Market day: 4 households traded 6 things». Byttene står i `marked.sist` med husene, personene og tingene, og `marked::Navn(ting, flere)` gir navnet på engelsk. En person eller et hus i listen kan være borte senere. Husstandene som har noe å vise fram, møtes ved bålet, se under.
- **Bodene:** `Selgere()` er husstandene som viser fram noe de har laget: først de som byttet, så de andre. Er det færre enn to, blir det ikke noe marked den dagen. `Boder()` er bodene som står ute akkurat nå, med plassen til hver, fra litt før folk kommer til litt etter. De regnes ut hver gang og lagres ikke. Den som selger, står i ruten over bordet, og de andre går til rutene under. Bodene stenger ikke for noen.
- På skjermen tegnes de av `Bytrinnbilde` (`TegnSeil` bak den som selger, og `TegnBord` foran), med bildene `marked_*` fra `Verktoy/plassen.js`. Et nytt slag i `Kram` trenger et bilde i `TegnBord`. Selvtesten er `SelvtestMarked.cpp` (`-Marked`).
- Egen del `MARKED` i lagringen. Nye slags ting legges sist i `Kram` og i tabellen i `Marked.cpp`; eldre lagringer åpnes fortsatt.

### Folk samler seg

`Samling.*` er regelen for å samle seg, og `Samlingsmorgen()` og `VelgSamling()` i `Samfunn.cpp` kobler den til bygda. Prøven er `samling_test`. Spilleren kan ikke kalle noen inn.

- `Bygd::samlinger.liste` er dagens samlinger: slaget, stedet, hvem det gjelder (`hvem`), og hvem som vil komme (`kommer`). Den lages på nytt hver morgen.
- **Begravelse** ved graven, fra 55 til 70 på klokka (`Klokke()`). De som er meldt døde siden forrige morgen, også når et skjult drap først er funnet nå, får én begravelse sammen. Familie og venner kommer, det vil si de som husker dødsfallet i livshistorien. Bekjente og uvenner blir hjemme.
- **Markedsdag** ved bålet, fra 25 til 45. Alle i husstandene som har en bod, kommer, og de som står ved siden av hverandre, slår av en prat.
- Ordre, natt, sult, egne behov og det man bærer på, går foran. Er det mindre enn en dags mat, blir de som skaffer mat, på jobb, og det samme gjelder ved om vinteren (`Haster`). Under et angrep samler ingen seg.
- Arbeid som er begynt, gjøres ferdig først. De som ikke rekker fram, eller ikke har noen vei, har en vanlig dag.
- `Samlingen(f)` gir samlingen en person står på nå, så skjermen kan vise det. `Gjoremaal` er da «Saying goodbye» eller «At the market». Når den første er framme ved graven, kommer `Hendelse::Nytt`: «People gather at the grave to say goodbye to Ada», med stedet i `x` og `y`.
- Et nytt slag, for eksempel bryllup, får én linje i `REGLER` i `Samling.cpp` og en gren i `Samlingsmorgen()`. Tidene kan ikke overlappe, så ingen kan være to steder. Egen del `SAMLING` i lagringen.

#### Avskjed før folk drar i krig

`Avskjed.*` er både regelen og koblingen. Prøven er `avskjed_test`, og selvtesten er `-Avskjed`.

- Gjelder flokker fra bygda med ærendet `Angrep` eller `Vern`. Sendes de ut om morgenen (før `fra` for `Avreise` i `Samling.cpp`), blir de hjemme til avskjeden er over: de står i `folk`, ferden i `ferder` er tom, og `Bygd::avskjeder` husker hvem som drar. Ellers går de med en gang, også når bygda er i kamp, når det ikke finnes et bål, og når ingen vil ta farvel med dem.
- **Hvem kommer:** partneren, foreldre, barn, søsken, verge og venner. Den som er uvenn med hen, blir hjemme, og det gjør de som bare er bekjente, også.
- Følget går når `Avreise` er over (`Avskjedstikk`, `FoelgetGaar`), eller med en gang hvis noen angriper bygda. Dagen de er framme (`framme`) endres aldri. `Bygd::Gaatt` lar flokken på kartet begynne ved bålet da.
- **Hjem igjen:** morgenen de er tilbake, tar familien, vennene og de som tok farvel, imot dem (`Hjemkomst`). Kom ingen hjem i live, er det bare begravelsen.
- `Vi().voksne` teller ikke dem som skal dra, så ingen kan sendes ut to ganger. Bruk `SendUt` for alle som drar, så kommer avskjeden av seg selv. `Avskjedsmorgen` kjøres sist i `Utland()`.
- Beskjeder: «People gather at the campfire to see off Ada and Bo» og «... to welcome Ada home». Egen del `AVSKJED` i lagringen, bare når noen er ute i krig.
- I prøver: `Juks::Krigsferd(g, antall, helst)` og `Juks::Vend(g, flokk)`.

### Hva byen er kjent som

`Kallenavn.*` er reglene, og `Ryktet()` og `Ryktemorgen()` i `Samfunn.cpp` gir dem tallene. Prøven er `kallenavn_test`. Navnet påvirker ingenting ennå.

- `Bygd::rykte.kjent` er `Ingen`, `Storst`, `Tryggest`, `Rikest` eller `Fryktet`. `kallenavn::Navn(byen, kjent)` gir «Oakrest the Great», «the Safe», «the Rich» eller «the Feared», og `kallenavn::Linje(kjent)` gir en setning til oversikten. På skjermen gir `ASkog::Bynavnet()` navnet spilleren skrev, med kallenavnet bak. Oversiktskartet bruker det, og alt annet som viser navnet på byen, bør gjøre det samme.
- `kallenavn::Maal(g.rykte, g.Ryktet(), hva)` gir hvert mål i prosent, der 100 er som en vanlig by. Folk og varer per person måles mot den midterste av de andre byene. Trygghet er dager uten drap og tapte angrep. Frykt kommer av angrep som er slått tilbake, fiender som falt, og hat, og går ned med én om dagen.
- Et navn kommer etter fire morgener på rad med minst 150 og klart forsprang på det nest beste. Det varer minst et år, og glemmes når målet faller under 110, eller når ingen av de andre byene som er igjen, vet om byen. Leirer med under åtte folk, og bygder ingen andre byer kjenner til, får ikke noe navn. Uten andre byer telles det ikke.
- Et drap telles først når det er oppdaget, så navnet røper ingenting.
- Egen del `KALLENAVN`. Grensene står øverst i `Kallenavn.cpp`.

## Bergknauser på skjermen

- `Slag::Berg` tegnes ikke rute for rute. `FBergbilde` (`Bergbilde.*`) finner rutene som henger sammen, og `Kjerne/Bergform.*` regner ut ett bilde av hele knausen. `Tegn(ruter, farge, vinter)` er ikke en regel og endrer ingenting i bygda. Samme ruter gir samme bilde.
- `rest` går fra 1 til `FULL` (4) og kommer av `mengde`, så knausen krymper der det hugges. Et nytt bilde lages bare når en rute går ned et trinn eller forsvinner, årstiden skifter eller knausen endrer form.
- Fargen følger biomet: rød i kløften, svart i asken, is på tundraen og ellers grå med mose. Om vinteren ligger det snø oppå.
- Malmen er klar til å tegnes, men er 0 til rutene i reglene har den: `Malm` er jern, kull, krystall og gull. Lambdaen i kallet til `Berget.Samle` i `Verden.cpp` er stedet å koble den til.
- Klikk på berg går gjennom `Berget.Treff`, som treffer det man ser og ikke ruten bak. Prøvetegningen er `node Verktoy/berg.js`, som også tegner klipper.

## Nytt i lagringen: navngitte deler (O4)

`GARD`-nummeret går opp én gang for hver utgave av spillet, og planteamet gjør det når samlegrenen åpner (0.8 er `GARD16`, 0.9 er `GARD17`). Da sier en eldre utgave at lagringen er laget av en nyere, og ikke at den er ødelagt. Teamene rører det ikke.

Et nytt system får en egen del i lagringen, og ikke et nytt `GARD`-nummer. Slik gjør du det:

1. Skriv `SkrivNoe(std::ostream&) const` og `LesNoe(std::istream&, int versjon)` i filen til systemet. `Les` svarer `false` når tallene ikke kan stemme.
2. Legg én linje i tabellen i `Kjerne/Deler.cpp`: navnet, versjon 1, når delen er med, og de to funksjonene. Står systemet i en privat del av `Bygd`, når tabellen fram likevel.
3. Er delen ikke i filen, er systemet som i en ny bygd. Gamle lagringer åpnes derfor uten mer arbeid.
4. Endrer du innholdet senere, øker du versjonen til delen, og leser den gamle måten når `versjon` er lavere.

I filen står en del som `DEL navn versjon lengde innhold`, etter `LANGT` og foran `SUM`. Ukjente deler, en nyere versjon, to like navn og feil lengde avvises. Tider i tikk regnes ikke om hvis lengden på dagen endres, så lagre helst dager. `Tester/deler_test.cpp` prøver reglene.

## Varer og farer langt ute

Reglene for ørkenen, regnskogen, kildelandet og saltsletta ligger i `Kjerne/Villvarer.*` og `Kjerne/Villfare.*`, og prøves i `villmark_test`. De kjenner ikke `Bygd`. **Alle fire er koblet inn** i `Kjerne/Villmarken.cpp`, og `Koblet(Biom)` sier hvilke land som er slått på. Slagene og tallene er kartrådens forslag, og Mathias har ikke svart ennå.

- **Slik går det i bygda:** en utforsker plukker det som ligger ved veien (`VelgVilt`), og bærer det til hen er ved et lager, et hus eller et bål. `Kasse::hos` er den som bærer. Dør eller drar hen, føres det som råtnet. `VelgVann` går foran alt annet i `Velg`, også ordre, og `Stormer` holder utforskerne unna sandstormen. Om vinteren blåser det ingen sandstorm. `ASkog::Sandstorm` er hvor tett sanden driver på skjermen, bare der noen ser den nå, og styrer også vindlyden (`ULyd::Vaer`).
- **Slangebitt:** `Villmarken` kaster om bitt for den som er i regnskogen om dagen. Den som er bitt (`Bitt`), går hjem og ligger til giften er borte, så lenge `sykvalg` er `Hjemme`. Legeplanter i boden brukes av seg selv om morgenen, først på bitt og så på den som er alvorlig syk av feber (`Feberen`). Når boken om regnskogen er full (`steder.Trygg`), blir en av tre bitt igjen. Mygg stikker bare den som er i regnskogen ved daggry.
- **Geysirer:** `VedGeysir(x, y)` sier om en geysir er nær nok til å brenne den som står der. `VelgVann` går unna en som rumler, og `Skritt` venter utenfor til den er rolig. Bare den som er `Uvoren` den dagen, en av fem, går rett forbi. En brannskade gjør folk trege i tre dager og dreper aldri.
- **Saltsletta:** saltvann kan ikke drikkes, så tørsten virker som i ørkenen. Salt brukes av seg selv om morgenen på bananer og kaktusfrukt. Én svovel brukes for hver natt noen er ute i regnskogen. `Se` ser kortere i sandstorm og i det hvite lyset midt på dagen.
- **Maten langt fra** er ikke med i `Mat()`, for den kan ikke byttes bort eller telles i rasjonene. `VelgMat` tar den først, og et måltid av den har `plan.vare` lik -1 og metthetten i `plan.antall`.
- **Varer:** dadler, kaktusfrukt, bananer, legeplanter, svovel og salt. `Stedene(fro, fx, fy, ruter)` sier hva som vokser i et felt. `Bod` har sitt eget regnskap, så `enum Vare` er urørt til det er bestemt hvor varene skal ligge. Salt holder mat frisk, og svovelrøyk holder myggen borte.
- **Farer:** `Kropp` er vannet, giften og brannsårene til en person. `Gaa` kalles hver `DEL` tikk, og `NyMorgen` hver morgen etter `livslop` og `sykdom`, med `dodAlt` hvis noen alt er død. `Snu` sier når en person må gå hjem, og skal spørres før alt annet arbeid langt ute. Mygg gir feberen i `Sykdom.h`.
- **Ved kobling:** `Bygd::villmark` (`Villmark.*`) er det bygda husker, og lagres i delen `VILLMARK` når den ikke er tom. `person::Dodsfall` har `Torst` og `Bitt`; tallene for dem lagres i delen `DODE`, for `LIV` har bare plass til de seks første. Geysirene på skjermen bruker alt `Steinen` og `Utbrudd`, så det som synes, er det som skal brenne.
- **Sandstein** er ikke en egen vare. Bergene i ørkenen kan hugges fra før og gir vanlig stein. En egen vare trenger noe den kan brukes til, for eksempel lyse vegger.
- **Fisk og trær:** `Bygd::Fiskevann` sier hvor det er fisk; det er det ikke i de varme kildene og saltsjøene. `Bygd::PaaStranden` sier hvor ingenting skal plantes.

## Merking og verktøylinjen slik det er laget (M3)
- **Reglene** står i `Kjerne/Merker.cpp`. `IFirkant(slag, x0, y0, x1, y1)` gir det folk har sett i en firkant, `Marker(id-er, paa)` setter eller tar bort merker, `Markert(id)` og `Markerte()` leser dem, og `Gevinst(id-er)` er veden eller steinen de gir. Bare trær og berg kan merkes.
- **Hvem som tar dem:** merket gjelder jobben, aldri en bestemt person. `VelgJobb` lar tømmerhoggere og gruvearbeidere ta et merket sted som er ledig og kan nås, før de velger selv. Skogvoktere bryr seg ikke om merker. Er alt merket tatt, eller står det inne i tett skog, velger folk som før. Uten merker er alt som før.
- **Fullt lager:** det som er merket, tas likevel. Varene legges på bakken og er med i regnskapet.
- **Merket forsvinner** når treet blir en stubbe eller berget er tomt (`Byttet` og `TaBort`).
- **Lagring:** delen `MERKET` i `Kjerne/Deler.cpp`, og bare når noe er merket. Eldre lagringer åpnes som før. En lagring med merker kan ikke åpnes i en eldre utgave.
- **Jorder** er én `Ting` per rute, så størrelsen er fri og lagringen er uendret. Byggemenyen gir fortsatt 3 x 2. Ett drag er høyst 20 x 20 ruter.
- **Skjermen** står i `Verktoyflate.cpp`. `Verktoy` (`EVerktoy`) er verktøyet som er i bruk, `EDra::Omraade` er en firkant som dras med det, og `bMerkebort` betyr at den begynte på et merke og tar dem bort. Å åpne et panel eller løfte en bygning legger verktøyet bort. Selvtesten er `-Omraader`.

## Byoversikten, siden «Now», slik den er laget (0.9)

- `Kjerne/Byoversikt.*` regner ut hva som skal stå der, og `Tester/byoversikt_test.cpp` prøver det. `Byflate.cpp` har plassene, tegningen og klikkene. Ingenting lagres. Selvtesten er `SelvtestByen.cpp` (`-Byen`).
- `Byen()` gir tallene og regner dem ut på nytt hvert halve sekund. Sett `Bysett = -1` når noe må synes med en gang.
- Siden er `EPanel::Byen`, åpnes med O eller skjoldet (knapp 4), og dekker hele skjermen. Klikk og musehjul når ikke det som ligger bak.
- `Byfelter()` er alt som kan klikkes, og `Byvalg()` sier hva det gjør. Et nytt felt får et tall ved siden av `BYKORT` i `Spill.h`.
- Et nytt kort eller råd legges til i `Byoversikt.cpp`. Trengs det en ny handling, får den en verdi i `byoversikt::Trykk` og en gren i `Bytrykk()`.
- «Send 4 to fish» gir jobb bare til voksne som ikke har noen.
- Innflytelsen vises bare. Knappen som sender et tegn, kobles på sammen med skjermen for byens ånd.

## Byoversikten, siden «Chronicle», slik den er laget (0.10)

- `Kjerne/Byhistorie.*` lager krøniken med `byhistorie::Lag(Bygd, Statistikk)`, og `Tester/byhistorie_test.cpp` prøver den. **Ingenting nytt lagres.** Den leser slektsboken (født, flyttet inn, par, mestre, dødsfall, dommer, nye land), årboken (sult, kulde og det første bygget), `Bybok` (når vi først hørte om en by) og `Bygd::dagbok` (angrep, krav, fred og allianser).
- Dagboken om andre byer husker 60 nyheter. Angrep som er eldre enn det, faller ut av krøniken, men dødsfallene i dem blir stående.
- En ny slags hendelse er én verdi i `byhistorie::Slag`, ett tall i `Slagene` (hvor viktig den er) og linjene som finner den. Merket velges i `Hendtmerke()` i `Kronikeflate.cpp`.
- Hendelser av samme slag i samme årstid blir én linje. Et år viser høyst ni linjer, og de viktigste blir med. Overskriften er den første i `Tittel()` som passer, og aldri den samme to år på rad.
- Trinnene fra leir til storby og «To become a …» leses fra `bytrinnet` og `TilTrinn()`. Kravene står bare i `Bytrinn.cpp`. Dagen byen gikk opp et trinn, huskes ikke, så den står ikke i historien.
- Et skjult drap står som «went missing» til noen finner den døde. Morderen nevnes først når det er dømt.
- `Kronikeflate.cpp` har plassene, tegningen, klikkene og rullingen. `Byfelter()`, `Byvalg()` og `TegnByen()` sender videre dit når `bKronike` er satt. Selvtesten er `SelvtestKronike.cpp` (`-Kronike`).
- `Kjerne/Kronike.*` (C77) er en egen modul med egen lagring, og brukes ikke.

## Hvem som bestemmer, «Who decides?» (0.11)

`Kjerne/Selvstyre.*` er innstillingen, og `Kjerne/Bystyre.cpp` er det folkene gjør når de bestemmer over byen. Prøven er `selvstyre_test`, og selvtesten heter `-Styre`.

- **Åtte områder**, hvert på spilleren («You») eller folkene («Folk»): behov, venner og familie, jobber, bygging, mat og forsyninger, handel, forsvar og krig, utforsking. Spør alltid `Bygd::Folkene(selvstyre::Omraade::…)`. Nivåene Off, Low, Normal, High og Film er bare ferdige oppsett, og Custom er alt annet. Ingen regel skal spørre om nivået.
- **Normal er spillet slik det var.** En gammel lagring er på Normal. Delen `SELVSTYRE` skrives bare når valget er noe annet. Et nytt område legges sist, og er som i Normal i lagringer fra før det fantes.
- **Behov på «You»:** en voksen spiser, sover, vasker seg og går på do bare når spilleren sier det. `Selvhjulpen(f)` er sann for barn og syke uansett. `Trenger()` gir listen over dem som trenger beskjed, det verste først, og `GiOrdre(folk, ordre)` gir den samme ordren til flere. Den som ikke får sove, segner om, og den som ikke spiser, dør. Tørst langt ute tar folk seg alltid av selv.
- **Venner på «You»:** ingen går bort til hverandre av seg selv, og de blir ikke kjent av å arbeide eller sove ved siden av hverandre. En prat spilleren ber om, virker som før. Følelsene er deres egne. På kroa går de selv bare når både behov og venner er folkenes, ellers når spilleren ber dem slappe av om kvelden.
- **Jobber på «Folk»:** hvert tjuende sekund på vanlig fart bytter høyst én voksen jobb. `Onskes` sier hvor mange byen trenger av hver, det viktigste først, og resten deles mellom ved og fisk etter hva det er minst av. Den som liker arbeidet og kan det, går foran (`jobbvalg::Se`). Står et tre i den korteste veien til vannet, hogges det.
- **Bygging på «Folk»:** én byggeplass om gangen. Rekkefølgen er lys mot ulvene, senger, lager, og så hyttene, kroa og skolen når byen er stor nok. En ny bygning er én linje i `Byggene`. Jordene hører til mat. Brygga kommer sist, når minst tre fisker uten plass på ei brygge, og høyst én for hver tolvte innbygger. Ei bru bestiller de når `Bruforslag` har et sted og det er ved nok. Skjermen spør ikke om brygge eller bru når folkene bygger. Folkene bygger ikke mur eller port ennå. Prøven for alt dette er `bystyre_test`.
- **Mat på «Folk»:** de følger rådet fra `rasjon::Raadet`, og velger avlingene selv. Det spilleren ønsket seg på et jorde, huskes og gjelder igjen når hen tar maten tilbake. **Handel:** de tar imot tilbud når de har nok av det de gir, sier ja til en allianse når de fleste vil, og sender to som handler når det er mye av noe og lite av noe annet. Med handelsbåten ved brygga bytter de én gang om dagen det de kan avse (`Baaten`), til en pris som er til å leve med, og opptil det dobbelte når de mangler det båten har. **Krav fra andre byer** svarer de på når både handel og forsvar er deres. **Forsvar på «You»:** avstemninger om allianser og fast handel stopper ikke spilleren lenger. Mot til å slåss har hver person fortsatt selv.
- **Lederen** velger hva folkene legger vekt på, og `Ledervalg` i `Bystyre.cpp` er det eneste stedet som spør. `styre::Omraade` er de samme områdene i samme rekkefølge uten behov og venner; bygget stopper hvis det endres.
- **På skjermen:** siden er `ESide::Styre` i `Meny.cpp`, fra «New game» og pausemenyen. Når folkene bestemmer noe, kaller skjermen `ASkog::Folkets(omraade)` før den endrer noe: er svaret ja, får spilleren vite det, og ingenting skjer. Nye knapper som gir jobber, bygger, sparer på maten eller handler, må gjøre det samme.
- Alt går gjennom de samme grepene som spilleren har, så regnskapet for varer er det samme. Ingenting er tilfeldig, og `Bystyre.cpp` lagrer ingenting.

### Bildet som følger historien på «Film» (0.11)

- `Kjerne/Klipper.*` bestemmer hvor lenge et bilde står og når det bytter, og kjenner ikke `Bygd`. `Kjerne/Klipperkobling.*` sier hva i bygda som er verdt å vise og hva linjen nederst sier. `Filmflate.cpp` flytter bildet og tegner. Prøven er `klipper_test`, og selvtesten heter `-Film`.
- **Bildet går bare når** alle områdene står på folkene, «The camera follows the story» er på (siden «Who decides?», lagres i `lyd.txt`), og spilleren ikke har åpnet, valgt eller løftet noe. Musa, en tast eller et klikk stopper det med en gang (`Filmstopp`), og det går videre etter ti sekunder i ro.
- **Roen:** et bilde står minst 8 sekunder, og en hendelse 14. Bare noe mye viktigere (`HASTER`) bryter inn før det, og aldri før fem sekunder. De samme to får ikke bildet tilbake før det har gått 40 sekunder, men en krangel bildet har vist, går foran de neste tre dagene. Tidene er sekunder på skjermen, uansett fart.
- **En ny hendelse** er én linje i `klipper::Fra`, med hvor viktig den er. Uten linje der vises den ikke.
- **Ingenting hemmelig:** koblingen leser bare `Bygd::hendelser`, det folk gjør, og det som står på personkortet. Den skal aldri lese `savnede` eller `uvenner`. Er personen i en hendelse borte, brukes stedet bare når alle vet hva som hendte (`Dod` og `Dro`). Den som ikke kom hjem, vises med bålet.
- **Ingen regler endres:** klipperen får bare en `const Bygd&` og bruker ikke `Slump()`. Bygda er lik med og uten.
- **En familie i et år:** F på en person når filmen går. `Bygd::film` er id-ene og den siste dagen, og lagres i delen `FILM` når noen er valgt. Bare det som er stort (`STORT`), tar da bildet bort fra dem. F en gang til gir hele byen tilbake.

### Fanen «Council» (0.11)

- `Kjerne/Raadsside.*` lager siden med `raadsside::Lag(Regler, Grunnlag)`. Den har ingen egne regler: alt spørres det om i `Lov.h`, `Styre.h` og `Holdning.h`, så siden viser det samme som når det stemmes. `Tester/raadsside_test.cpp` prøver det.
- `Raadsflate.cpp` tegner den, og knappene kaller bare `lov::Foreslaa`, `lov::Hvisk` og `styre::Foresla`. Selvtesten er `-Raad`.
- `raadsside::Regler` er bare pekere til det bygda lagrer, så det aldri er to av reglene. `ASkog::Raadsreglene()` er det eneste stedet som vet hvor de er. Styret er `Bygd::styret`.
- Lovene er `Bygd::lovbok` og `Bygd::vedtatt`. Bestemmer spilleren over området selv i «Who decides?», står det på kortet, og loven kan ikke foreslås.
- `raadsside::Les(Bygd)` bruker `Bygd::Borgerne()`, `Styrebyen()`, `Velgerne()` og `Lovsted()`, de samme som `Styremorgen` og `Lovmorgen`. Får reglene vite noe nytt om bygda, legges det inn der, ikke her.
- Å snakke med noen, foreslå en lov og foreslå en styreform koster ikke innflytelse, for reglene har ingen pris på det. Bestemmes det en pris, trekkes den i `Raadsvalg()`.
