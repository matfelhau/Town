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
- **Luft:** trær og berg er tegnet større enn ruten sin. `ForNaer(dx, dy)` i `Kart.h` sier hvor et tre står for tett på et berg, og to berg ligger aldri side ved side. All kode som planter trær eller legger ut berg, skal følge dette. Lagringer uten ordet `LUFT` foran `SLUTT` er fra før dette, og `Last` rydder dem.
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

## Liv og død slik reglene er laget (F1, første del)
- `Kjerne/Livslop.*` (`gard::livslop`) kjenner ikke `Bygd`. Hver innbygger trenger en `Liv`, og bygda en liste med `Grav`. Begge har `Skriv` og `Les`. Gamle bygder starter med `Liv{}`, og da er alle trygge de første døgnene.
- **Hver morgen:** `person::NyHelse` for alle, så `livslop::NyMorgen` én gang for hele bygda. Den gir varslene og høyst én som døde. Bygda må telle måltider, tikk uten metthet og tikk uten varme for hver person siden forrige morgen, og nullstille etterpå.
- **Sult og kulde** går i to trinn, `VARSLET` og `KRITISK`, og så dør personen den tredje morgenen. Ett måltid stopper sulten, og et godt døgn går ett trinn tilbake. `Varsel::trinn` 0 betyr at faren er over.
- **Alder:** varselet kommer når personen blir skrøpelig, og ingen dør før `ALDER_FRED` dager etter det.
- **Når noen dør:** `person::Avslutt` for den døde, lag graven, `person::Dode` for alle som er igjen, og `Verge` for barna. Bygda legger ned det personen bar, og rydder jobb, partner, seng og planer.
- `NyInnflytter` her erstatter den i `Familie` når det finnes graver. `NyeOmVaaren` spørres den første vårdagen.

## Folk og jobber på skjermen slik det er laget (L2)
- **En ny jobb er én linje i `Yrker` i `Tegnehjelp.h`:** jobben i reglene, gruppen, navnet, ikonet og størrelsen på ikonet. Da kommer den i jobbpanelet, i folkelisten og på portrettene. En gruppe uten jobber vises ikke. Selvtesten feiler hvis en jobb i reglene mangler her.
- Åtte folk eller færre har portretter nederst. Blir de flere, står People, Free og Hungry der, og `Kortrad()` er falsk. Alt dette ligger i `Folkeflate.cpp`.
- Bare ett panel er åpent om gangen. Legg nye paneler i `EPanel`, og åpne dem med `Apne`. `Portrett(id, midt)` sier hvor ansiktet til en person står nå, for selvtesten.

## Uvennskap og mord slik reglene er laget (F4, første del)
- `Kjerne/Feide.*` (`gard::feide`) kjenner ikke `Bygd`. Bygda lagrer én `Feider` med `Skriv` og `Les`, og kaller `NyMorgen` hver morgen etter `person::NyDag` og `livslop::NyMorgen`. `rolig` er sann når noen alt døde den natten.
- **Bygda må vite** hvem som arbeidet ved siden av hverandre eller sov under samme tak det siste døgnet (`naer`), hvem som har et varsel om sult, og hvem som er mette. Send også med barna, med `voksen` lik `false`.
- **Når to blir par:** kall `NyttPar`. En enslig venn av den ene kan bli sjalu på den andre.
- **Trinnene** er Nag, Hat og Fare, med en `Hendelse` for hvert. Ingenting skjer før tre varsler er gitt, og bare når de to er nær hverandre. Så å skille dem i arbeid og bolig hjelper alltid.
- **`dod`:** gjør som for alle dødsfall, med `Dodsfall::Drap`. **`forvist`:** gjør som når noen flytter, med `person::Dro` for de andre. Barna får en verge.
- **Hvor ofte:** skru på `HYPPIGHET` i `Feide.h`. I prøven gir 100 omtrent ett mord på seks til sju år i en bygd med dårlige hus og sult hver vinter, og ett på rundt 140 år når folk har det bra. En krangel kan også ende ille, men bare når de to har vært fiender i et halvt år og fortsatt er nær hverandre.
- **Skjult gjerningsperson:** `Mord` har `a` lik -1 når ingen vet hvem. Vis aldri `Sak::skyldig` på skjermen før `avslort` er sann. `Mistenkte` er trygg å vise.
- **Oppgjøret:** `stemmer` sier hva hver voksen mente og hvorfor. Den som soner (`Soner`), skal jobbe for fellesskapet.

## Andre byer slik reglene er laget (N2)
- `Kjerne/Nabo.*` (`gard::nabo`) kjenner ikke `Bygd`. Bygda skal ha én `nabo::Verden`, lagre den med `Skriv` og `Les`, og kalle `NyMorgen` én gang hver morgen. `NyeByer(startkart, landfro, vi, kantX, kantY)` lager den, der `kant` er hvor mange ruter det er fra bygda til enden av rammen.
- **En stor verden:** landet er delt i ruter på 600 x 600 med høyst én by i hver. Den første byen ligger 300 til 500 ruter fra bygda. Resten blir til når noen fra bygda er 1500 ruter unna, med en fortid som alt er levd. Kall `Vekk` hver morgen for den som er lengst ute i hver retning. Den regner ut én rute om gangen, for hver kan ta opptil 30 ms. `Avstand` i `Kart.cpp` må regne i 64 bit før noen kan være lenger ute enn omtrent 5000 ruter, ellers stopper `LagFelt`.
- **Innbyggerne er bestemte personer:** `Innbygger` har fødebyen (`fro` og `biom`), et nummer som aldri brukes om igjen, og alder. De beholder det når de flytter, reiser eller blir med i en flokk. Navn, utseende og personlighet regnes ut av `Kjerne/Folkelag.*` når noen skal vises. `Nyhet::hvem` sier hvem som kom.
- **Sant og kjent:** `By` er det som er sant, og `Vet` er det spilleren sist fikk vite, med dagen. Skjermen viser bare `Vet`, nyhetene og flokker der `sett` er sann. Kall `Se` når byen er synlig, og `SeFlokk` når en flokk er det. De gir `true` første gang, og da lager bygda selv `Funnet` eller `Paavei`.
- **Varer:** `Mat` er fisk og kål under ett. `Nyhet::gods` er det bygda får, eller mister når tallet er under 0, og bygda fører det som `laget` og `brukt`. `Handler` og `Krever` er bare spørsmål: der flyttes ingenting før `TaImot` eller `Betal` gir `true`. Da, og når `Gave`, `Handle` eller `SluttFred` gir `true`, tar bygda varene ut av lageret.
- **Folk:** for bygdas egne flokker teller modulen bare hvor mange som er ute, døde og skadde. Bygda husker hvem de er etter nummeret på flokken, og velger hvem det gjelder. Barn og gamle er aldri med, og `MINST_FOLK` voksne overlever alltid et angrep på bygda.
- **Varsel:** ingen krever noe det første året. Et angrep kommer alltid etter et krav, minst `FRIST` + 1 dager senere. Betaling gir ett år uten nye krav fra den byen.
- **Slag på kartet:** når `Bygda::kart` er sann, gjør ikke modulen opp slag der bygda er med. Den sender `Angriper` med hvem som kom, og flokken venter til bygda melder utfallet med `Avgjort`. Bygda utkjemper slaget med `Kjerne/Herjing.*`. Slag mellom andre byer, og slag ingen ser, regnes fortsatt ut på et øyeblikk, og da brenner det også hus.
- `x` og `y` regnes fra hjørnet av startområdet, som i `LagFelt`, og kan være negative. Den som setter byen på kartet, må hoppe over trær og berg der.

## Statistikken slik den er laget (S5)
- `Kjerne/Statistikk.*` (`gard::stat`) leser bygda og endrer den aldri. Kall `Start` for en ny bygd, `Folg` rett etter hvert `Tikk()`, og `Last` etter at bygda er lastet. Den sammenligner med tikket før, så `Bygd` trenger ingen kall til den.
- **Lagring:** `Bygd::Lagre() + Statistikk::Lagre()` i samme fil. Bygda leser ikke lenger enn til `SLUTT`. Mangler statistikken, eller er den skadet, begynner den tom og `Last` svarer `false`. Lagringsnummeret til bygda endres ikke.
- **Ny vare eller jobb** får rekkene sine av seg selv. Gi varen navn i `Varenavn`, og ta den med i `Mat` hvis den kan spises.
- **Ny ting å telle:** ett navn i listen over rekker, én linje i `LagRekker`, og ett kall til `Tell` (noe skjedde) eller `Sett` (slik er det nå). Da vises den på skjermen og blir lagret. Dødsfall, handel, krig og vær legges til slik når reglene for dem er inne.
- Historiene har 120 punkter for et døgn, en årstid, et år, ti år og alt. De vokser aldri.

## Angrep på kartet (N5, modulen)
- `Kjerne/Herjing.*` (`gard::herjing`) kjenner verken `Bygd` eller `Nabo`. Den som starter et slag, tar et utsnitt av kartet, setter `Flate` for hver rute, legger inn `Kar`, `Hus`, `Lager` og mur, kaller `Start` og så `Tikk` ti ganger i sekundet til `ferdig`. Lagre slaget med `Skriv` og `Les`.
- **Angriperne:** noen slåss, noen tenner på hus, og resten bærer varer ut av lageret og løper. De river muren hvis de ikke kommer rundt. De snur når en tredel er falt, eller når det ikke er mer å ta.
- **De som bor der:** hver gjør det `mot` tilsier: slåss, slukker, hjelper sårede eller gjemmer seg i et hus som ikke brenner. `ordre` er det spilleren ber om. Den som `nekter`, slåss aldri. Barn og gamle gjemmer seg, og ingen går løs på dem.
- **Tap:** den som faller, dør med en gang eller ligger såret og dør hvis ingen hjelper. Sårede fiender som blir hjulpet, er fanger. `minst` er hvor mange voksne som aldri dør. `Resultat` gir hvem det gjaldt, det som ble stjålet, og husene som er nede.
- **Regnskap:** rekkefølgen i `gods` er det de helst tar, så legg maten først. Bare det som står i `stjaalet`, er borte. Resten ligger i lagrene i slaget når det er ferdig, og bygda fører det tilbake derfra.

## Voksne figurer (24)
Kvinner: ida, ada (gammel), rosa, edda (gammel), liv, una, mira, freya, noor, signe, yara, astrid
Menn: bo, ned, tor, finn, sam, jo, leo, erik, kai, omar, nils, mateo

## Byggemenyen slik den er laget (L2, trinn 2)
- En ny bygning er én linje i `Byggverk` i `Tegnehjelp.h`: slag, fane, navn, bilde og en setning om nytten på høyst rundt 45 tegn. Prisen kommer fra `Bygd::Pris`. Fanene ligger i `Byggfaner`, og en fane uten bygninger vises ikke.
- Safety trenger et eget ikon i `Byggfaner` før den første bygningen kommer dit.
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
