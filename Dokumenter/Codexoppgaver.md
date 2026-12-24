# Oppgaver til Codex

Køen for Codex. Alt Codex trenger, står her og i [AGENTS.md](../AGENTS.md). C1 til C7 er beskrevet i [Utviklingsplan.md](Utviklingsplan.md), resten her. Ta dem i rekkefølge, én gren og én pull request per oppgave. Grenen heter `codex/` og navnet i parentes. Ingen av oppgavene trenger Unreal, og bare C73 venter på en annen (C72).

**Ingen grafikk.** Codex lager regler, prøver og dokumenter. Bilder, tegneskript, ark og utseendet på skjermen lages av Claude. Trenger en oppgave et bilde, skriv det i pull requesten.

**Fortsett til køen er tom.** Når en oppgave er levert, tar du den neste med en gang, i samme økt. Ikke stopp for å fortelle hva du har gjort, ikke spør om du skal fortsette, og ikke vent på at noe slås sammen. Er tabellen tom, tar du [reserven](#reserven-som-aldri-blir-tom) nederst.

**Før første commit i hver økt**, fordi repoet er offentlig og ingen privat e-post skal vises:

```bash
git config user.name matfelhau
git config user.email 111960714+matfelhau@users.noreply.github.com
```

Sjekk adressen før hver push, slik [AGENTS.md](../AGENTS.md) sier.

## Først når du starter igjen

Utkastene 268, 269 og 270 er dine, og skal gjøres ferdige først. Flett samlegrenen inn i hver av dem, uten tvungen push. Pull requestene 238 til 240 og 258 til 267 er slått sammen gjennom PR 279. Finnes en av dem fortsatt åpen, la den være. Fortsett så med listen under.

## Slik går du fram

Mathias skriver bare «ta neste oppgave». Da gjør du dette. Sier Mathias et nummer, starter du der:

1. Hent siste `claude/project-thread-fu2nlc`, og les denne filen på nytt.
2. Har du en åpen pull request med en ubesvart kommentar, gjør den ferdig først. Det gjelder ikke oppgaver som er merket «Claude tar den».
3. Se etter åpne saker på GitHub med merkelappen `codex`, laget av `matfelhau`. Er noen av dem ikke tatt, ta en av dem først, slik [AGENTS.md](../AGENTS.md) sier under «Saker til Codex».
4. Ellers ta den øverste oppgaven som er **ledig**. Lag en ny gren fra samlegrenen, og åpne pull requesten som utkast mot samlegrenen.
5. Gjør oppgaven, kjør prøvene, skriv resultatet i pull requesten, og merk den som klar.
6. Begynn på punkt 1 igjen med en gang, uten å vente på svar. Slås pull requestene dine sammen sakte, gjør ikke det noe. Start alltid neste gren fra samlegrenen, ikke fra den forrige oppgaven.

### Flere agenter samtidig

Codex kan kjøre opptil fem agenter samtidig. Da gjelder dette i tillegg:

- **Hovedagenten deler ut.** Den henter samlegrenen, ser på åpne og sammenslåtte pull requester, og gir hver agent ett nummer. Agentene velger aldri nummer selv. Når én er ferdig, deler hovedagenten ut neste ledige nummer, uten å vente på de andre. Saker med merkelappen `codex` og rundene i reserven deles ut på samme måte.
- **Én oppgave, én agent, én gren og én egen kopi av repoet**, for eksempel med `git worktree add ../c69 -b codex/bytrinn origin/claude/project-thread-fu2nlc`. To agenter arbeider aldri i samme mappe. Midlertidige filer legges i en mappe fra `mktemp -d`.
- **Ta oppgaven synlig:** åpne pull requesten som utkast med nummeret i tittelen før arbeidet begynner. Finnes grenen på GitHub fra før, er oppgaven tatt.
- **Ingen agent endrer denne filen, `AGENTS.md`, `Utviklingsplan.md` eller `Kontrakt.md`.** Statuslisten holdes av Claude. Skriv resultatet i pull requesten.
- **Bare egne filer.** C68 til C107 rører ingen felles filer. C73 deles ut først når C72 er slått sammen. C40 og C58 endrer filer som finnes fra før, så ha bare én av gangen av dem.
- Bygg og kjør bare din egen prøve mens du arbeider. GitHub kjører alle prøvene på pull requesten.

### Skån PC-en til Mathias

Prøvene dine kjører på PC-en Mathias bruker og spiller på. Dette gjelder alle agentene til sammen:

- **Én tung prøve om gangen.** Tung er alt som tar over ett minutt eller bruker mer enn to kjerner: lange simuleringer, `bygg.sh`, `innlagte_feil.js` og store bygg. Hovedagenten holder rekkefølgen. Skriving, lesing og korte prøver kan gå samtidig.
- **Høyst to kjerner**, også når du bygger, og lav prioritet. I PowerShell: `$p = Start-Process <program> -PassThru; $p.PriorityClass = 'BelowNormal'`.
- **Aldri flere frø samtidig** i lange løp. Start med en kort utgave, og regn ut hvor lenge den lange tar. Tar den over 20 minutter, kort den ned og skriv det i pull requesten.
- **Sett en tidsgrense** på alt du starter. Et langt løp skriver en linje underveis. Kommer det ingen ny på ti minutter, regnes det som hengt.
- **Rydd etter deg.** Avslutt dine egne prosesser når oppgaven er ferdig, avbrutt eller har hengt seg opp. Avslutt etter prosessnummeret du startet, aldri etter navn, og rør aldri spillet, Unreal eller noe du ikke startet selv.
- GitHub kjører alle prøvene på pull requesten, så la de lange kjøre der når du kan.

### Når du ser etter nye oppgaver

Codex ser etter nye oppgaver hvert tiende minutt, også når køen er tom. Hver gang, i denne rekkefølgen:

1. Dine egne utkast som ikke er ferdige. Et utkast uten endringer etter en time er stoppet, og tas opp igjen på samme gren. Push det du har minst hver halvtime.
2. Kommentarer på dine åpne pull requester.
3. Saker med merkelappen `codex`.
4. Den øverste ledige oppgaven i tabellen.
5. Reserven. Den gir alltid noe å gjøre.

### Velg selv, ikke spør

Mathias er ofte borte, så et spørsmål stopper arbeidet. Endrer noe seg underveis, velg slik og skriv valget i pull requesten:

- **Oppgaven er tatt av andre, eller gjort ferdig:** la den ligge, og ta den neste ledige. Har du upubliserte endringer til den, legg dem på din egen gren hvis den er åpen. Ellers dropper du dem.
- **Denne filen sier noe annet enn chatten eller Utviklingsplan.md:** denne filen gjelder for C-oppgavene, hvis ikke Mathias nettopp har bestemt noe annet i chatten.
- **Oppgaven er uklar:** ta den enkleste tolkningen som oppfyller «Ferdig når».
- **Du får ikke gjort oppgaven:** skriv hvorfor, og ta den neste.
- **Oppgaven trenger en fil som er endret i en åpen pull request:** gjør resten av oppgaven, og skriv hva som gjenstår.
- **Et program er tregt eller mangler på maskinen din:** kjør en kortere utgave, og skriv det.

Spør bare hvis valget kan slette noe eller endre `main`.

## Status

C1 til C43, C62, C68 til C72, C74 til C80, C82 og C90 er ferdige. C55 er tatt ut, og C87 lages av Claude. De står i pull requestene sine.

**Ledig** kan tas. **Påbegynt** er ditt eget utkast som skal gjøres ferdig først. **Tatt** har en gren eller en pull request som utkast. **Levert** venter på gjennomgang. **Ferdig** er slått sammen. Codex-tråden hos Claude holder tabellen ved like, men GitHub gjelder hvis de er uenige: finnes grenen eller en pull request med nummeret, er oppgaven tatt. Køen fylles på før den er tom, og ferdige oppgaver tas ut.

| Oppgave | Hva | Gren | Status |
| --- | --- | --- | --- |
| C73 | Bygg: markedsdag, etter C72 | `codex/marked` | Claude tar den (PR 293) |
| C81 | Bygg: vertshuset | `codex/vertshus` | påbegynt, PR 268 |
| C83 | Sterk modell: feiljakt i det nye siden 0.7 | `codex/feiljakt-0-8` | påbegynt, PR 270 |
| C84 | Sterk modell: samspill mellom systemene | `codex/samspill` | påbegynt, PR 269 |
| C85 | Sterk modell: fart ved 200 folk | `codex/fart-200` | ledig |
| C86 | Sterk modell: hvordan andre byer tenker | `codex/byraad` | ledig |
| C88 | Sterk modell: finn den minste feilen | `codex/krymp` | ledig |
| C89 | Sterk modell: hundre år i en stor by | `codex/storby-hundre-aar` | ledig |
| C91 | Koble hva folk synes om byen | `codex/kobl-mening` | ledig |
| C92 | Koble bytrinn | `codex/kobl-bytrinn` | ledig |
| C93 | Koble hvem som eier | `codex/kobl-eie` | ledig |
| C94 | Koble flinkere på jobben | `codex/kobl-kunnen` | ledig |
| C95 | Koble stier | `codex/kobl-sti` | ledig |
| C96 | Koble krøniken | `codex/kobl-kronike` | ledig |
| C97 | Koble verdi | `codex/kobl-verdi` | ledig |
| C98 | Bygg: kallenavnet til byen | `codex/kallenavn` | Claude tar den (PR 301) |
| C99 | Bygg: øyeblikk på torget | `codex/samling` | Claude tar den (PR 297) |
| C100 | Bygg: innflyttere med bakgrunn | `codex/innflytter` | Claude tar den (PR 307) |
| C101 | Bygg: rotter og katter | `codex/skadedyr` | ledig |
| C102 | Bygg: frukthagen | `codex/frukthage` | ledig |
| C103 | Bygg: dyr og fisk i balanse | `codex/bestand` | ledig |
| C104 | Bygg: egne skikker | `codex/skikker` | ledig |
| C105 | Bygg: lærlinger | `codex/laerling` | ledig |
| C106 | Bygg: bryllup | `codex/bryllup` | ledig |
| C107 | Bygg: familier med makt | `codex/slektsmakt` | ledig |
| C44 | Uvennskap og mord over tid | `codex/feider-over-tid` | ledig |
| C45 | Sykdom over tid | `codex/sykdom-over-tid` | ledig |
| C46 | Ulver over tid | `codex/ulver-over-tid` | ledig |
| C47 | Angrep på bygda | `codex/angrep` | ledig |
| C48 | Gruve og smie over tid | `codex/gruve-over-tid` | ledig |
| C49 | Matrasjoner over tid | `codex/rasjoner` | ledig |
| C50 | Hvor mye av dagen behovene tar | `codex/behov-i-dagen` | ledig |
| C51 | Hvor ulike folk er | `codex/ulike-folk` | ledig |
| C52 | Husene som bygges ut | `codex/husdeler` | ledig |
| C53 | Redskaper som ikke blir borte | `codex/redskaper` | ledig |
| C54 | De som skal vernes | `codex/vern` | ledig |
| C56 | Regler på vanlig norsk | `codex/reglene-forklart` | ledig |
| C57 | Kontrakten mot koden | `codex/kontrakten` | ledig |
| C58 | Lenker og filer i dokumentene | `codex/lenker` | ledig |
| C59 | Ordlisten som prøve | `codex/ordliste` | ledig |
| C60 | Kode som ikke brukes | `codex/ubrukt` | ledig |
| C61 | Fart i modulene | `codex/modulfart` | ledig |
| C63 | Hva som gjør lagringen stor | `codex/lagringsstoerrelse` | ledig |
| C64 | Det store kartet gjennom ti år | `codex/stort-kart` | ledig |
| C65 | Gjennomgang av håndverk og farer | `codex/gjennomgang-farer` | ledig |
| C66 | Gjennomgang av hverdagen | `codex/gjennomgang-hverdag` | ledig |
| C67 | Gjennomgang av utseendet | `codex/gjennomgang-utseende` | ledig |
| R | [Reserven som aldri blir tom](#reserven-som-aldri-blir-tom) | `codex/reserve-<nummer>` | alltid ledig |

## Felles for alle

- Lag bare nye filer, hvis ikke oppgaven sier noe annet. Endre bare filene som står i oppgaven. Finner du en feil i spillet, rett den ikke. Skriv i pull requesten hvordan den gjenskapes, med frø og handlinger, og hvilken fil og linje den kommer fra.
- Finner prøven en ekte feil, skal samlegrenen likevel ikke bli rød. Legg tilfellet i en kort, forklart liste over kjente feil i prøven. Lista skrives ut hver gang, og prøven feiler når et tilfelle på lista ikke lenger feiler, så lista blir ryddet.
- `Tester/bygg.sh` kjører alle `Tester/*_test.cpp`. En ny prøve skal bruke høyst 30 sekunder uten argumenter der. Lengre kjøringer velges med et argument. Tid på klokka skal aldri avgjøre om en prøve er grønn.
- Vis i hver pull request at prøven virker: legg inn en feil i en kopi utenfor repoet, og skriv hva som ble oppdaget.
- Bruk faste frø. Skriv ut frøet når noe feiler.
- Skal en måling si noe om det spilleren merker, bruk `NyVerden`, som spillet gjør. `NyDal` er en liten prøvedal, der trær ofte stenger veien til vannet.
- Node-skript bruker ingen pakker.
- Er noe alt dekket av en prøve som finnes, skriv det i pull requesten og prøv det som mangler.

## Køen

Oppgaver som er ferdige, er tatt bort herfra. De står i pull requesten sin.

### C68 til C81: nye regler som egne moduler

Dette er byggeoppgaver, og de går foran prøvene under. Alt er godkjent av Mathias eller hører til planen, men ligger i senere versjoner. Når modulen er ferdig, kobler planteamet hos Claude den inn i spillet.

**Felles for alle:**

- Lag bare `Source/Gardsspill/Kjerne/<Navn>.h`, `<Navn>.cpp` og `Tester/<navn>_test.cpp`. Ikke rør `Bygd`, `Spill`, `Verden`, `Flate`, `Tall.h` eller andre filer. Ingen grafikk, og ingen kobling til skjermen.
- Eget navnerom, `gard::<navn>`. Modulen kjenner ikke `Bygd`: den tar inn enkle verdier i små `struct`-er, og et tall fra `Slump()` der noe er tilfeldig. Den bruker aldri klokka eller `rand()`. `Rasjon.h`, `Smie.h` og `Sykdom.h` viser stilen. Legg også hjelpefunksjoner i navnerommet, for Unreal slår `.cpp`-filer sammen.
- Alle tall som kan endres, og all tekst spilleren ser, står i navngitte konstanter eller tabeller øverst. Tallene under er startverdier. Et nytt slag skal være én ny linje i en tabell, ikke en ny gren i koden.
- Modulen har `Skriv(std::ostream&, …)` og `Les(std::istream&, …)` med eget versjonstall først. `Les` svarer nei på en versjon den ikke kjenner. Tall fra lagringen holdes innenfor lovlige grenser.
- Norsk kode og kommentarer, engelsk tekst til spilleren, etter `Dokumenter/Sprak.md`.
- Varer regnes i hele tall. Gir eller tar modulen varer, returnerer den nøyaktig hvor mange, så bygda kan føre dem som `laget` eller `brukt`.
- Folkene velger selv. Spilleren kan gi råd og jobb, ikke styre livene deres.
- **Ferdig når:** alt under «Prøv» er dekket av prøven, lagring midt i gir samme fortsettelse, samme frø gir samme svar, `Tester/uekte.sh` er grønn, og minst to innlagte feil i en kopi er oppdaget. Skriv øverst i pull requesten hvilke funksjoner bygda skal kalle, og når på dagen.

**Flere samtidig:** hver oppgave har egne filer, så alle kan gjøres samtidig, unntatt C73, som venter på at C72 er slått sammen. Blir du bedt om å starte på et bestemt nummer, ta det, og deretter neste ledige nedover.

**C68: innflytelse** (`codex/innflytelse`, versjon 0.9). `Innflytelse.*`. Spilleren er byens ånd og får litt innflytelse hver dag folk har det bra.
- `Konto { int poeng; int dag; }` og `Dag { int voksne, fornoyde, sultne, dode; }`. `Morgen(Konto&, const Dag&)` gir 0 til 3 poeng, aldri to ganger samme dag. Høyst 30 kan spares.
- Innflytelsen brukes på tegn: fugl, drøm og bål, med styrke og pris 1, 2 og 3. `enum class Sak { Krig, Fred, Allianse, Flyktninger, Antall }` har prisen i en tabell, og den er lik for alle saker nå.
- `Kan` og `Gi(Konto&, Sak, int styrke, int nylig)`. `Gi` trekker prisen og returnerer hvor mye tegnet teller, ikke i hvilken retning, for folk kan tolke det motsatt. `nylig` er antall tegn de siste dagene, og gjør virkningen mindre. Poengene er brukt også når folk sier nei.
- **Prøv:** poeng går aldri under null eller over taket, sult gir ingen poeng, et sterkere tegn koster mer og teller mer, mange tegn teller mindre, og ett tegn avgjør aldri alene.

**C69: fra leir til by** (`codex/bytrinn`, versjon 0.10). `Bytrinn.*`. Fire trinn: Camp, Village, Town og City.
- `Krav { int folk, hus, matdager; }` per trinn i en tabell: Village 12 folk, Town 40, City 100. `By { int folk, senger, hus, matdager; }`.
- `Neste(trinn, By)` gir hva som mangler, og `Morgen(Tilstand&, By, dag)` går opp ett trinn når alt har vært oppfylt tre dager på rad. Byen faller aldri tilbake, men `Truet` sier fra når folketallet er under halvparten av kravet. `Mangler` gir tekst som «8 more people».
- **Prøv:** ingen trinn hoppes over, tre dager på rad nullstilles ved brudd, og trinnet består etter et stort tap.

**C70: hvem som eier** (`codex/eie`, versjon 0.10). `Eie.*`. En husstand eier huset sitt. Lageret er felles.
- `Hus { int id; std::vector<int> eiere; int siden; }` og `Slekt { int person; std::vector<int> partner, barn, foreldre, sosken; }`. `Flytt`, `Dod`, `Dro` og `EierAv`.
- Når noen dør, går delen til partneren, så barna likt, så foreldre, så søsken. Finnes ingen, blir huset felles. Et barn kan eie, og hvem som bor der, avgjøres av bygda, ikke her. Den som drar, mister delen på samme måte.
- **Prøv:** et hus står aldri med døde eiere, ingen arver to ganger, og et hus med ti dødsfall i tilfeldig rekkefølge ender riktig.

**C71: flere avlinger** (`codex/avling`, versjon 0.10). `Avling.*`. Planter som data.
- `Slag`-tabell med navn, årstider den kan sås i, voksetid, vannbehov, gir per høst, og om den gir flere høster. Start med kål, gulrot, potet, løk, erter, bønner, gresskar, bygg, rug og lin. Kål skal være som i dag: `tall::MODEN` og `tall::GIR_KAAL`.
- `Plante { int slag, alder, vann, tort, hoster; }`. `Voks(Plante&, bool vannet, int aarstid, int tikk)`, `Moden`, `Host(Plante&, int kvalitet)` og `Visner`. Året har tolv dager, så ingen plante bruker mer enn åtte.
- **Prøv:** hver plante kan bli moden i minst én årstid, ingenting vokser om vinteren, `Host` gir aldri varer to ganger fra samme høst, og kål gir samme antall som i dag.

**C72: hva varer er verdt** (`codex/verdi`, versjon 0.10). `Verdi.*`. Ingen mynter og ingen gjeld, bare bytte.
- `Vareinfo { grunnverdi, dagsbehov per person }` i en tabell, med vare som `int`, så nye varer kan legges til. `Lager { int antall, folk, dagerTilVaar; }`.
- `Verdi(vare, Lager)` stiger når det er lite igjen og synker når det er mye, innenfor en firedel til fire ganger grunnverdien. `Rettferdig(gir, faar)` sier hvor godt et bytte er for hver side. Se på `nabo::Verdi`, og hold mat, ved og stein på samme nivå.
- **Prøv:** mer på lager gir aldri høyere verdi, et bytte fram og tilbake gir aldri gevinst fra ingenting, og store tall går ikke over grensen for `int`.

**C73: markedsdag** (`codex/marked`, versjon 0.10, etter C72). `Marked.*`. Husstander bytter det de har for mye av, og bruker `Verdi`.
- `Bod { int husstand; std::vector<int> har, trenger; }`. `Bytt(boder, slump)` gir en liste med bytter begge vil ha. En handel skjer bare når begge kommer like godt eller bedre ut.
- **Prøv:** summen av hver vare er lik før og etter, ingen får mindre enn null, og markedet blir alltid ferdig.

**C74: flinkere på jobben** (`codex/kunnen`, versjon 0.10). `Kunnen.*`. Folk velger selv små bonuser når de blir flinke, etter `person::ferdighet`.
- Tabell med bonuser per `person::Fag`: for eksempel raskere vanning, flere avlinger per høst, bedre kvalitet, mindre ved per bygg og tryggere hogst. Minst tre per fag. En person får velge én ved 3000, 6000 og 9000 poeng.
- `Velg(person, fag, personlighet, slump)` velger etter trekkene, `Bonus(person, slag)` gir prosent. En bonus er aldri over 15 prosent alene eller 30 til sammen.
- **Prøv:** ingen får mer enn tre per fag, bonusen blir aldri borte av seg selv, 1000 folk velger ikke alle det samme, og grensene holder.

**C75: hva folk synes om byen** (`codex/mening`, versjon 0.10). `Mening.*`. Ett tall per voksen, med grunner.
- `Forhold { matdager, seng, varme, venner, naboerDode, bosted, arbeidsvei, rettferdig; }`. `Mening(Forhold)` gir -100 til 100, og `Grunner` gir de tre viktigste med tekst på engelsk. Gårsdagens tall trekker med, så meningen endrer seg gradvis.
- `Byen(liste)` gir snittet, hvor mange som er misfornøyde, og den vanligste grunnen. `VilDra` er sann bare etter fem dårlige dager på rad.
- **Prøv:** bedre forhold gir aldri lavere mening, summen av grunnene forklarer tallet, og én dårlig dag får ingen til å dra.

**C76: stier** (`codex/sti`, versjon 0.10). `Sti.*`. Der folk går mye, blir det sti, og etter hvert vei.
- Slitasje lagres bare for ruter som er brukt. `Gikk(x, y)`, `Morgen()` og `Trinn(x, y)`: ingen, tråkk, sti og vei. Slitasjen går sakte tilbake når ingen går der. `Fart(trinn)` er 100, 105, 110 og 120 prosent.
- **Prøv:** ruter ingen bruker, forsvinner fra lagringen, 200 folk i ti år gir høyst 20 000 ruter, og rekkefølgen folk går i, endrer ikke svaret.

**C77: byens krønike** (`codex/kronike`, versjon 0.10). `Kronike.*`. Det viktigste som har skjedd i byen, som en fortelling.
- `Hendelse { int slag, dag, viktighet; std::string hvem, hvor; }`. `Legg` tar vare på høyst 500, og de minst viktige går ut først. `Side(aar)` gir teksten for ett år: grunnlegging, fødsler, bryllup, dødsfall, harde vintrer, krig, nye bygninger og nye trinn. Mange like samles, som «Six children were born».
- Gjør teksten variert med flere setninger per slag, valgt fast ut fra dag og slag.
- **Prøv:** grunnlegging og krig går aldri ut før en fødsel, samme år gir samme tekst hver gang, og navn med mellomrom overlever lagringen.

**C78: mat som blir dårlig** (`codex/holdbarhet`, versjon 0.17). `Holdbarhet.*`. Med tørkestativ, røyking og kjeller.
- `Parti { int vare, antall, dag, behandling; }`. `Legg`, `Ta` med eldste først, og `Morgen(aarstid, lager)`, som returnerer nøyaktig hvor mange av hver vare som ble dårlige. Fersk fisk varer 3 dager, bær 4, kål 12, tørket og røykt mat 36, og det dobbelte om vinteren.
- `Torkestativ { plass, partier }` gjør fersk om til tørket på to dager.
- **Prøv:** lagt inn er lik tatt ut pluss dårlig pluss igjen, i 1000 tilfeldige dager, og like partier slås sammen så lagringen ikke vokser.

**C79: høner og sauer** (`codex/husdyr`, versjon 0.17). `Husdyr.*`. Dyrene får navn, eldes, får unger og trenger fôr.
- `Dyr { id, art, navn, alder, mett, frisk, stelt; }` og tabell per art: fôr per dag, egg eller ull, plass, voksentid og levealder. `Morgen(flokk, fôr, plass, slump)` returnerer brukt fôr, det dyrene ga, fødte og døde. Dyr som stelles, gir mer.
- **Prøv:** flokken vokser aldri over plassen, ingenting lages uten fôr, og en flokk uten stell dør ikke uten to dagers varsel.

**C80: vær** (`codex/vaer`, versjon 0.18). `Vaer.*`. Klart, regn, uvær og snø i samme rekkefølge som `Vaer` i `Tellere.h`, og i tillegg vind, tørke og flom.
- `Morgen(Tilstand&, dag, aarstid, slump)` gir dagens vær, og `Varsel` sier hva folk kan se på himmelen dagen før, noen ganger feil. `Virkning` gir prosent for vekst, arbeid ute, gange, fiske og ved, og om lynet slår ned. `Himmel` gir navnet på engelsk.
- **Prøv:** snø bare om vinteren, uvær aldri uten varsel, tørke og flom varer høyst tre dager, og fordelingen over 1000 år er nær tabellen.

**C81: vertshuset** (`codex/vertshus`, versjon 0.10). `Vertshus.*`. Et sted folk møtes om kvelden, og der reisende sover.
- `Gjest { id, reisende, humor; }`. `Kveld(gjester, mat, plasser, slump)` returnerer måltider brukt, hvem som ble bedre kjent, hvem som fikk bedre humør, og én historie de reisende forteller. Tekstene er en tabell på minst 30.
- **Prøv:** aldri flere gjester enn plasser, aldri flere måltider enn mat, og ingen møter seg selv.

### C90: hvorfor bygdene vokser saktere (`codex/saktere-vekst`)

C82 fant hvorfor flere bygder går tomme tidlig: to små hus krever mer arbeid enn det gamle, og byggingen tar folk vekk fra maten. Det rettes i PR 145, så ikke let etter det på nytt.

Det som gjenstår: med en ryddig spiller har bygda 6,9 folk på dag 12 i 0.7 (`1649790`), mot 10,3 i 0.6 (`6ca8d3f`). Med hard vinter er det 4,9 mot 8,7. Uten husutbyggingen er det 8,2 og 5,8, så noe annet tar resten.

- Bygg `Kjerne/` fra begge i hver sin mappe utenfor repoet, og spill de samme 240 frøene i tolv og 36 dager med samme spiller. Finnes ikke `6ca8d3f` på GitHub, bruk `539ee93`. Halver lista med commiter mellom dem, og ta også ut én regel om gangen i en kopi, for flere kan virke sammen.
- **Ferdig når:** `Dokumenter/Gjennomgang/saktere-vekst.md` sier hvor mye hver regel tar, med fil og linje, og hva som bør endres. Endre ingen regler.

### C83 til C89: oppgaver for en sterk modell

Disse krever mest omtanke, og passer for én egen økt med den sterkeste modellen. Ta dem i denne rekkefølgen, og gjerne C90 og C62 først. De andre agentene tar C68 til C81.

**Felles:** bruk tid på å forstå før du skriver. Et funn teller bare når det kan gjenskapes med frø og en liten prøve, og når du kan forklare hva spilleren merker. Skriv også hva du prøvde uten å finne noe. Endre ingen regler i filer som finnes. Skriv heller forslaget som en liten diff i dokumentet.

**C83: feiljakt i det nye siden 0.7** (`codex/feiljakt-0-8`). Gå gjennom det som er endret i `Kjerne/` mellom `1649790` og siste samlegren, og se etter det prøvene ikke dekker: tilstander som ikke lagres, varer utenfor regnskapet, folk som dør eller drar midt i noe, og rekkefølgen ting skjer i om morgenen. Lag `Tester/feiljakt_test.cpp` med den minste prøven for hver feil, som kjent feil, og `Dokumenter/Gjennomgang/feiljakt.md`. Høyst ti funn, viktigst først. **Ferdig når:** hver feil har frø, prøve, fil og linje, forklaring for spilleren og et forslag.

**C84: samspill mellom systemene** (`codex/samspill`). Hvert system er prøvd for seg. Lag `Tester/samspill_test.cpp`, som setter sammen to og tre hendelser samme dag i `Bygd`: dødsfall under bygging, sykdom i en sultevinter, noen som drar mens de bærer varer, siste ledige seng når et barn fødes, matrasjoner som endres mens folk spiser, og lagring mellom hver av dem. Regnskapet, sengene, familiene og jobbene skal stemme etterpå, og bygda skal gå likt videre etter lasting. **Ferdig når:** minst 30 kombinasjoner er dekket, og tre innlagte feil i en kopi er oppdaget.

**C85: fart ved 200 folk** (`codex/fart-200`). Mål et helt døgn i `Bygd` med 50, 100, 200 og 300 folk, og del tiden på det som bruker den. Lag `Verktoy/fart200.cpp` og `Dokumenter/Gjennomgang/fart200.md` med de tre endringene som gir mest, hver som en liten diff prøvd i en kopi. `avtrykk` i `ytelse_test` skal være helt likt før og etter på minst ti frø. C62 tar `VelgJobb`, så ta det med bare i målingen. **Ferdig når:** tiden før og etter hver endring står der, og det er klart hva som stopper bygda fra å ha 300 folk.

**C86: hvordan andre byer tenker** (`codex/byraad`). I dag følger byene faste regler. Lag `Kjerne/Byraad.*` og `Tester/byraad_test.cpp`, etter fellesreglene for C68 til C81. Kjenner verken `Bygd` eller `Nabo`.
- `By { folk, voksne, vakter, matdager, hus, lynne; }`, `Forhold { by, tillit, frykt, avstand, styrke, handler, sisteUrett; }` og `Plan { hva, mot, siden, hvorfor; }`. Lynnet er tall for stolthet, forsiktighet, grådighet og troskap.
- Planene er å vokse, samle mat, handle, søke forbund, ruste seg, kreve varer, angripe eller be om hjelp, én linje hver i en tabell. `Tenk(By, forhold, Plan, slump)` veier dem og bytter bare når en ny plan er klart bedre, så byen ikke vingler.
- `Hvorfor(Plan)` gir en setning på engelsk som spilleren kan få vite, som «Oakrest is arming because they fear you».
- **Prøv:** en sulten by angriper ikke den sterkeste, en by med samme lynne og forhold gir samme svar, planen varer minst tre dager, og ingen plan tar over 60 prosent av tiden i 100 byer gjennom 50 år.

**C88: finn den minste feilen** (`codex/krymp`). Når `tilfeldig_test` eller `lik_test` feiler, er rekken av handlinger lang. Lag `Verktoy/krymp.cpp`, som tar et frø som feiler, og fjerner handlinger så lenge feilen består, til bare de nødvendige er igjen. **Ferdig når:** en innlagt feil i en kopi krymper fra minst hundre handlinger til under ti, og resultatet kan limes inn som en prøve.

**C89: hundre år i en stor by** (`codex/storby-hundre-aar`). Lag `Verktoy/storby.cpp`, som spiller 200 folk i tjue år på tre frø, ett frø om gangen, og hundre år på ett frø til slutt hvis PC-en er ledig. Se etter tall som vokser uten grense, slekter som dør ut, alder som samler seg, jobber ingen velger, og en by som låser seg. **Ferdig når:** `Dokumenter/Gjennomgang/storby.md` forklarer de tre viktigste mønstrene med årsak i koden, ikke bare tall.

### C91 til C97: koble modulene til bygda, uten å endre bygda

Modulene fra C68 til C81 kjenner ikke `Bygd`. Disse oppgavene lager broen, så planteamet bare trenger å legge til noen få linjer i `Bygd`.

**Felles:** lag bare `Kjerne/<Navn>kobling.h`, `.cpp` og `Tester/<navn>kobling_test.cpp`. Koblingen tar inn `const Bygd&` og leser det som er offentlig. Den endrer aldri bygda, bruker aldri `Slump()` i `Bygd`, og endrer ikke modulen. Trenger den noe som ikke kan leses, skriv nøyaktig hvilken linje `Bygd` mangler i pull requesten, og gjør resten. Lagringen skal få sin egen navngitte del i `Deler.cpp`. Endre ikke den filen, men skriv linjene i pull requesten. Vent hvis modulen ikke er slått sammen, og ta neste oppgave. **Ferdig når:** prøven spiller en vanlig bygd i to år på minst ti frø med koblingen ved siden av, bygda går helt likt med og uten, lagring midt i gir samme fortsettelse, og pull requesten viser de linjene `Bygd` trenger, og tallene som ser feil ut i en ekte bygd.

- **C91: hva folk synes om byen** (`codex/kobl-mening`). Fyll `mening::Forhold` for hver voksen hver morgen. Vis fordelingen gjennom året, og hvor mange som vil dra. Innflytelsen kobles av Claude (`Aand.*`), så la den være.
- **C92: bytrinn** (`codex/kobl-bytrinn`). Fyll `bytrinn::By`. Vis hvilken dag bygdene når Village og Town, og hva de venter på.
- **C93: hvem som eier** (`codex/kobl-eie`). Lag eierlister av hvem som bor sammen, og følg dødsfall, utflytting og nye hus. Vis hvor ofte et hus blir felles.
- **C94: flinkere på jobben** (`codex/kobl-kunnen`). La folk velge når ferdigheten passerer en grense. Vis hvilke bonuser som velges, og hvor lenge det tar.
- **C95: stier** (`codex/kobl-sti`). Følg hvor folk går. Vis hvor mange ruter som blir tråkk, sti og vei. Med dagens tall blir en rute til vei av 48 passeringer, så se om hele bygda blir vei, og foreslå tall.
- **C96: krøniken** (`codex/kobl-kronike`). Gjør hendelser i `Bygd` om til krønike. Vis tre år fra én bygd, og rett ikke teksten, men skriv hva som er kjedelig eller galt.
- **C97: verdi** (`codex/kobl-verdi`). Fyll `verdi::Lager` for hver husstand og for lageret. Sammenlign med `nabo::Verdi` gjennom året.

### C98 til C107: flere moduler

Fellesreglene for C68 til C81 gjelder.

**C98: kallenavnet til byen** (`codex/kallenavn`, versjon 0.10). `Kallenavn.*`. Byen blir kjent som størst, tryggest, rikest eller mest fryktet, som «Oakrest the Safe». `Rykte { folk, trygghet, rikdom, frykt; }` for denne byen og de andre. Navnet kommer først når byen klart skiller seg ut, og skifter ikke oftere enn hvert år. **Prøv:** like byer får ikke navn, og små endringer får det ikke til å vingle.

**C99: øyeblikk på torget** (`codex/samling`, versjon 0.10). `Samling.*`. Folk samler seg av seg selv når noe har skjedd, først ved begravelser. `Hendelse { slag, sted, dag, hvem; }`. `HvemKommer` velger etter slekt, vennskap og hvem som må arbeide eller holde vakt, og `Plasser` gir hver sin rute rundt stedet. Slag, lengde og hvem som kommer, står i en tabell. **Prøv:** ingen får samme rute, vakter og syke blir borte, og ingen er på to samlinger samtidig.

**C100: innflyttere med bakgrunn** (`codex/innflytter`, versjon 0.10). `Innflytter.*`. Den som flytter inn, kommer fra et sted og av en grunn: ødelagt hjem, slekt i byen, arbeid eller eventyrlyst. `Lag(byer, slump)` gir bakgrunn, hva de kan, hva de har med, og en setning på engelsk. **Prøv:** grunnen passer med byen de kommer fra, og 1000 innflyttere er ulike.

**C101: rotter og katter** (`codex/skadedyr`, versjon 0.17). `Skadedyr.*`. Rotter kommer når det ligger mye mat, og katter holder dem nede. `Morgen(Tilstand&, mat, katter, slump)` gir nøyaktig hvor mye mat som er spist. **Prøv:** uten mat dør rottene ut, de tar aldri mer enn en tidel på en dag, og én katt per 50 folk holder.

**C102: frukthagen** (`codex/frukthage`, versjon 0.17). `Frukthage.*`. Trær som bruker to år før de bærer, og så gir frukt hver høst. Eple, pære, plomme og kirsebær som linjer i en tabell. **Prøv:** ett tre gir aldri frukt to ganger samme høst, og gamle trær gir mindre.

**C103: dyr og fisk i balanse** (`codex/bestand`, versjon 0.18). `Bestand.*`. Vilt og fisk per område vokser av seg selv, og blir færre når bygda tar for mye. `Ta` gir nøyaktig hvor mange, og `Morgen` lar dem vokse. **Prøv:** et område uten uttak holder seg stabilt i hundre år, hardt uttak tømmer det, og det kommer tilbake fra naboområdet.

**C104: egne skikker** (`codex/skikker`, versjon 0.14). `Skikker.*`. Byen får skikker av det den har opplevd: en stille dag etter en sultevinter, blomster til de døde, eller en fast dag for fred. `Merk(hendelse)`, `Morgen(dag)` og `Idag`. Skikker som ingen husker, blir borte. **Prøv:** to byer med ulik historie får ulike skikker, og det er aldri mer enn fem.

**C105: lærlinger** (`codex/laerling`, versjon 0.20). `Laerling.*`. En ung voksen velger selv en mester etter fag, slekt og vennskap, og lærer fortere sammen med hen. **Prøv:** en mester har høyst to, ingen lærer forbi mesteren, og båndet brytes når en av dem dør eller drar.

**C106: bryllup** (`codex/bryllup`, versjon 0.21). `Bryllup.*`. Et par bestemmer dagen selv, når det er nok mat og ingen sorg i nær familie. `Gjester` og `Mat` sier hvem som kommer, og hvor mange måltider det koster. **Prøv:** aldri barn, nære slektninger eller noen som alt er gift, og aldri bryllup i en sultevinter.

**C107: familier med makt** (`codex/slektsmakt`, versjon 0.14). `Slektsmakt.*`. En slekt får innflytelse av hus, arbeid, slektninger og gode gjerninger, og mister den av urett. `Regn(slekter)` gir rangeringen og de to viktigste grunnene på engelsk. **Prøv:** summen fordeles mellom alle, ingen slekt i en vanlig by får over halvparten, og en slekt som dør ut, forsvinner.

### C35: prøv alt som venter, samlet (`codex/flett`)
- Lag `Tester/flett.sh`, som tar numre på pull requester i rekkefølge, fletter dem én etter én inn i samlegrenen i en midlertidig mappe, og kjører `Tester/bygg.sh`, `uekte.sh` og Node-sjekkene etter hver. Den skriver hvilke som går rett inn, hvilke filer som er i konflikt, og hvilken prøve som ble rød etter hvilken pull request. Hent dem med `git fetch origin pull/<nummer>/head`. Skriptet pusher aldri noe.
- Én som er i konflikt, hoppes over, og resten fortsetter.
- **Ferdig når:** resultatet for rekkefølgen under «Skjermen: hvem som fletter når» i Utviklingsplan.md står i pull requesten.

### C36: tekst som ikke får plass (`codex/tekstplass`)
- Den uekte motoren i `Tester/uekte/` tegner selvtestene uten Unreal. Lag en sjekk som bruker den til å finne tekst som går utenfor skjermen, og tekst som tegnes oppå annen tekst i samme bilde. Den skal kunne kjøres med `Tester/tekstplass.sh`, og skrive navnet på selvtesten, bildet, teksten og hvor den står.
- Trenger du en krok i `Tester/uekte/`, hold den liten, og la `Tester/skjerm.sh` gi samme bilder som før.
- Tekst i verdenen, som navn over folk, kan ligge oppå hverandre med vilje. Hold den for seg.
- **Ferdig når:** listen står i pull requesten, og sjekken finner en tekst du har gjort for lang i en kopi.

### C37: nye hull i prøvene (`codex/hull-3`)
- `Tester/innlagte_feil.js` tar alltid de samme to stedene i hver fil. La den ta et tall som velger andre steder, og kjør med et nytt tall. Lyd hoppes over.
- Lag prøver for hullene spilleren ville merket, i `Tester/hull3_test.cpp`. Unngå å låse bilder og kart til enkelte piksler.
- **Ferdig når:** pull requesten viser hvilke feil ingen prøve oppdaget, og hvilke av dem den nye prøven tar.

### C38 til C67

En «gjennomgang som C26» tar bare med feil du har gjenskapt, med den minste koden som viser dem, hva spilleren merker, og et forslag til retting. Høyst ti funn, viktigst først. Verktøyene i `Verktoy/` tar antall frø som argument, skriver CSV eller en kort tabell, og endrer ingen tall i reglene. En rask utgave av verktøyet skal ta under ett minutt.

**C38: velg frø til prøvene** (`codex/proev-froe`). La `tilfeldig_test`, `lik_test`, `generasjon_test` og `vei_test` ta første frø og antall som argumenter. Uten argumenter skal de gjøre akkurat det samme som før. Reserven nederst bruker dette. **Ferdig når:** en runde med minst 1000 nye frø per prøve er kjørt, og funnene står i pull requesten.

**C40: engelsken i reglene** (`codex/engelsk-i-reglene`, en del av sak 199). Rett forslagene fra PR 149 som gjelder filer i `Kjerne/`. La skjermfilene stå, for andre team bygger på dem nå. Hopp over et forslag når prøver eller lagringer bruker teksten som nøkkel, og skriv hvilke det gjaldt. **Ferdig når:** `spilltekst.js`, `replikker.js` og prøvene som leser tekstene, er grønne.

**C41: startkartene** (`codex/startkart`). Lag `Verktoy/startkart.cpp`, som lager minst 500 startkart og måler avstand til nærmeste vann, stein, bær og skog, og hvor mye plass det er til hus. Skriv de ti dårligste frøene og hva som er galt med dem. **Ferdig når:** fordelingen og de ti dårligste står i pull requesten.

**C42: andre byer gjennom femti år** (`codex/byer-over-tid`). Lag `Verktoy/byer.cpp`, som lar byene i `Nabo` leve i femti år på minst 100 frø. Vis hvor mange som vokser, krymper og forsvinner, hvor ofte de angriper, og om noen tall vokser uten grense. **Ferdig når:** tabellen står i pull requesten, sammen med frø for det rareste som skjedde.

**C43: handel med andre byer** (`codex/byhandel-proeve`). Lag `Tester/byhandel_test.cpp`, som handler, gir gaver, slutter fred og angriper i tilfeldig rekkefølge gjennom `Nabo`. Varer som sendes, skal komme fram, komme tilbake eller være meldt tapt. Folk som reiser, skal ikke bli borte uten nyhet. **Ferdig når:** en vare som forsvinner i en kopi, blir oppdaget.

**C44: uvennskap og mord over tid** (`codex/feider-over-tid`). Lag `Verktoy/feider.cpp`, som spiller `Feide` og `Hevn` i ti år med 10, 30 og 100 folk. Vis hvor mange trusler, slagsmål og drap det blir per år, og hvor lenge uvennskap varer. **Ferdig når:** tabellen sier om drap er for vanlig eller for sjeldent til at spilleren merker hvorfor de skjer.

**C45: sykdom over tid** (`codex/sykdom-over-tid`). Lag `Verktoy/sykdom.cpp`, som spiller utbrudd i `Sykdom` med 10, 30 og 100 folk, med og uten lege og urter, i varme og kalde hjem. Vis varighet, hvor mange som er syke samtidig, og dødsfall. **Ferdig når:** tabellen står i pull requesten, med det tallet som betyr mest for utfallet.

**C46: ulver over tid** (`codex/ulver-over-tid`). Lag `Verktoy/ulver.cpp`, som spiller ti vintre i `Ulv` med ulike antall folk, vakter og fakler. Vis angrep, tap av mat og skader, og hvor mye én fakkel eller vakt hjelper. **Ferdig når:** tabellen viser om det alltid finnes en måte å verge seg på.

**C47: angrep på bygda** (`codex/angrep`). Lag `Verktoy/angrep.cpp`, som spiller minst 500 slag i `Herjing` med ulike antall forsvarere, våpen, mur og varsel. Vis hvem som vinner, tapene, brente hus, og hvor lenge slaget varer. Se etter slag som aldri blir ferdige. **Ferdig når:** tabellen står i pull requesten, med frø for slag som varer uvanlig lenge.

**C48: gruve og smie over tid** (`codex/gruve-over-tid`). Lag `Verktoy/gruve.cpp`, som graver ut minst 200 gruver i `Smie` og lager redskaper av funnene. Vis jern og tid per dag, hvor lenge et redskap varer, og når gruva er tom. **Ferdig når:** tabellen sier om smia lønner seg, og hvor mange dager det tar.

**C49: matrasjoner over tid** (`codex/rasjoner`). Lag `Verktoy/rasjoner.cpp`, som spiller en vinter med for lite mat for hver porsjon i `Rasjon`. Vis hvor lenge maten varer, hvem som blir svake, og om rådet i `Raadet` og `Forslag` ville berget bygda. **Ferdig når:** tabellen viser når rådet er godt, og når det kommer for sent.

**C50: hvor mye av dagen behovene tar** (`codex/behov-i-dagen`). Lag `Verktoy/behov.cpp`, som måler hvor stor del av dagen folk bruker på arbeid, gange, mat, søvn og andre behov, med korte og lange avstander til arbeidet. **Ferdig når:** tabellen viser hvor langt unna arbeidet kan ligge før behovene spiser opp dagen.

**C51: hvor ulike folk er** (`codex/ulike-folk`). Lag `Verktoy/ulikefolk.cpp`, som lager 10 000 folk med `Innbyggere` og `Utseende`. Tell like navn, like utseender, og hvor ofte hvert trekk, hver frisyre og hvert plagg brukes. **Ferdig når:** listen over det som aldri eller nesten aldri brukes, står i pull requesten.

**C52: husene som bygges ut** (`codex/husdeler`). Lag `Tester/husdeler_test.cpp`, som bygger ut hus i `Husbygg` i tilfeldig rekkefølge. Senger, vedbruk, størrelse og pris skal aldri gå feil vei, og det `Hindring` sier nei til, skal ikke kunne bygges. **Ferdig når:** prøven oppdager en del som gir færre senger i en kopi.

**C53: redskaper som ikke blir borte** (`codex/redskaper`). Lag `Tester/redskap_test.cpp`, som gir, tar, sliter ut og reparerer redskaper i `Smie` i tilfeldig rekkefølge, mens folk drar. Hvert redskap skal ha høyst én eier, og ingen skal bli borte uten at det er utslitt. **Ferdig når:** prøven oppdager et redskap som dobles i en kopi.

**C54: de som skal vernes** (`codex/vern`). Lag `Tester/vern_test.cpp`, som prøver reglene fra Mathias på tvers av `Livslop`, `Sykdom`, `Ulv`, `Feide` og `Familie`: barn er aldri del av et par, ingen barn dør i drap eller ulveangrep, og de to siste voksne dør ikke av sult eller kulde. Slå opp i Utviklingsplan.md hva som gjelder i krig. **Ferdig når:** hver regel har en innlagt feil i en kopi som prøven oppdager.

**C56: regler på vanlig norsk** (`codex/reglene-forklart`). Skriv `Dokumenter/Reglene.md` for Mathias: hvordan mat, ved, vinter, par, barn, sykdom, uvennskap, andre byer og angrep virker, med tallene fra koden og hvor de står. Korte avsnitt og ingen kode. Skill mellom det som er i spillet, og moduler som venter. **Ferdig når:** hvert tall er sjekket mot koden på samlegrenen.

**C57: kontrakten mot koden** (`codex/kontrakten`). Lag `Tester/kontrakt.js`, som sjekker at navn og felter i `Dokumenter/Kontrakt.md` finnes i koden. Rett ikke dokumentet, men skriv avvikene i pull requesten. **Ferdig når:** skriptet svarer 1 på et felt som er skrevet feil i en kopi.

**C58: lenker og filer i dokumentene** (`codex/lenker`). Lag `Tester/lenker.js`, som sjekker at lenker og filnavn i `Dokumenter/` og AGENTS.md finnes. Rett feilene i dokumentene, men la Utviklingsplan.md stå og skriv funnene der i pull requesten. **Ferdig når:** skriptet er grønt, og svarer 1 på en lenke som ikke finnes.

**C59: ordlisten som prøve** (`codex/ordliste`). Lag `Tester/ordliste.js`, som leser ordlisten i `Dokumenter/Sprak.md` og finner ord i spillteksten som står under «Ikke». Det som finnes i dag, står i en liste over kjente avvik som skal krympe. **Ferdig når:** skriptet svarer 1 på «nobody» i en ny tekst i en kopi.

**C60: kode som ikke brukes** (`codex/ubrukt`). Finn funksjoner, tall og felter i `Kjerne/` som ingenting bruker, og skriv `Dokumenter/Gjennomgang/ubrukt.md`. Skill mellom rester og moduler som venter på å kobles inn. Slett ingenting. **Ferdig når:** hvert funn er bekreftet ved å fjerne det i en kopi og bygge.

**C61: fart i modulene** (`codex/modulfart`). Lag `Verktoy/modulfart.cpp`, som måler `Nabo` med mange byer, `Statistikk` etter mange år, `Syn`, `Kart`, `Feide` og `Behov` med 30, 100 og 300 folk. Ta ikke `Bygd` på nytt. **Ferdig når:** de tre dyreste står i pull requesten med tall, fil og et forslag.

**C62: raskere jobbvalg, som forslag** (`codex/raskere-jobbvalg`). `VelgJobb` og `Tatt` i `Bygd.cpp` vokser raskest (PR 129). Finn en raskere måte i en kopi, og skriv `Dokumenter/Gjennomgang/jobbvalg.md` med endringen som en liten diff. `avtrykk` i `ytelse_test` skal være helt likt før og etter. `Bygd.cpp` endres ikke i pull requesten. **Ferdig når:** tiden før og etter står for 30, 100 og 300 folk, og avtrykket er likt på minst ti frø.

**C63: hva som gjør lagringen stor** (`codex/lagringsstoerrelse`). Lag `Verktoy/lagringsstorrelse.cpp`, som viser hvor mange byte hver del av `Lagre()` bruker etter 1, 10 og 50 år, og med 10 og 100 folk. **Ferdig når:** de delene som vokser uten at bygda gjør det, står i pull requesten med fil og linje.

**C64: det store kartet gjennom ti år** (`codex/stort-kart`). Lag `Verktoy/stortkart.cpp`, som spiller `NyVerden` i ti år med en spiller som bygger når det er fullt, på minst 20 frø. Vis folk, mat, ved, utflyttinger, og hvor mye av landet som er sett. **Ferdig når:** tabellen står i pull requesten, med frø for bygdene som gikk under, og hvorfor.

**C65: gjennomgang av håndverk og farer** (`codex/gjennomgang-farer`). Som C26, for `Smie`, `Ulv`, `Herjing`, `Krigsfolk` og `Hevn`. Skriv `Dokumenter/Gjennomgang/farer.md`. **Ferdig når:** hvert funn kan gjenskapes med kommandoen som står der. Finner du ingen, skriv hva du prøvde.

**C66: gjennomgang av hverdagen** (`codex/gjennomgang-hverdag`). Som C26, for `Behov`, `Dagligliv`, `Arbeidsplass`, `Husbygg` og `Veiledning`. Skriv `Dokumenter/Gjennomgang/hverdag.md`. **Ferdig når:** som C65.

**C67: gjennomgang av utseendet** (`codex/gjennomgang-utseende`). Som C26, for `Drakt`, `Utseende`, `Katalog` og `Innbyggere`. Skriv `Dokumenter/Gjennomgang/utseende.md`. **Ferdig når:** som C65.

## Reserven som aldri blir tom

Er det ingen ledige oppgaver over, gjør du én runde her, henter samlegrenen, ser etter nye oppgaver i tabellen, og gjør en ny runde hvis det fortsatt ikke er noen. Rundene nummereres R1, R2 og videre. Se på titlene til pull requestene for å finne neste nummer. Bytt mellom disse tre:

1. **Nye frø.** Kjør prøvene fra C38 og verktøyene i `Verktoy/` med 1000 frø ingen har brukt. Runde n bruker frø fra n × 10 000. Følg opp det rareste tallet, ikke bare røde prøver.
2. **Det siste som kom inn.** Ta den nyeste sammenslåtte pull requesten som endret `Kjerne/` og ikke er prøvd i en tidligere runde. Hent den i en kopi, les endringen, kjør prøvene, også `tilfeldig_test`, `langtid_test` med 100 år, `lik_test` og `generasjon_test`, og prøv det nye på måter prøvene i pull requesten ikke gjør.
3. **Innlagte feil.** Kjør `Tester/innlagte_feil.js` med et nytt tall (se C37), og lag en prøve for det viktigste hullet.

Skriv resultatet i `Dokumenter/Gjennomgang/reserve-<nummer>.md`, høyst 20 linjer: hva du kjørte, frøene, og funnene med gjenskaping. Fant du ingenting, legg runden til i den forrige reserve-filen din hvis pull requesten fortsatt er åpen, så det ikke blir en ny pull request for hver tomme runde.
