# Oppgaver til Codex

Køen for Codex. Alt Codex trenger, står her og i [AGENTS.md](../AGENTS.md). C1 til C7 er beskrevet i [Utviklingsplan.md](Utviklingsplan.md), resten her. Ta dem i rekkefølge, én gren og én pull request per oppgave. Grenen heter `codex/` og navnet i parentes. Ingen av oppgavene trenger Unreal, og de venter ikke på hverandre.

**Fortsett til køen er tom.** Når en oppgave er levert, tar du den neste med en gang, i samme økt. Ikke stopp for å fortelle hva du har gjort, ikke spør om du skal fortsette, og ikke vent på at noe slås sammen. Er tabellen tom, tar du [reserven](#reserven-som-aldri-blir-tom) nederst.

**Før første commit i hver økt**, fordi repoet er offentlig og ingen privat e-post skal vises:

```bash
git config user.name matfelhau
git config user.email 111960714+matfelhau@users.noreply.github.com
```

Sjekk adressen før hver push, slik [AGENTS.md](../AGENTS.md) sier.

## Slik går du fram

Mathias skriver bare «ta neste oppgave». Da gjør du dette. C28 til C34 har ingen egen gren, se beskrivelsen deres:

1. Hent siste `claude/project-thread-fu2nlc`, og les denne filen på nytt.
2. Har du en åpen pull request med en ubesvart kommentar, gjør den ferdig først. Det gjelder ikke oppgaver som er merket «Claude tar den».
3. Se etter åpne saker på GitHub med merkelappen `codex`, laget av `matfelhau`. Er noen av dem ikke tatt, ta en av dem først, slik [AGENTS.md](../AGENTS.md) sier under «Saker til Codex».
4. Ellers ta den øverste oppgaven som er **ledig**. Lag en ny gren fra samlegrenen, og åpne pull requesten som utkast mot samlegrenen.
5. Gjør oppgaven, kjør prøvene, skriv resultatet i pull requesten, og merk den som klar.
6. Begynn på punkt 1 igjen med en gang, uten å vente på svar. Slås pull requestene dine sammen sakte, gjør ikke det noe. Start alltid neste gren fra samlegrenen, ikke fra den forrige oppgaven.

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

C1 til C27 er ferdige. De står i pull requestene sine.

**Ledig** kan tas. **Tatt** har en gren eller en pull request som utkast. **Levert** venter på gjennomgang. **Ferdig** er slått sammen. Codex-tråden hos Claude holder tabellen ved like, men GitHub gjelder hvis de er uenige: finnes grenen eller en pull request med nummeret, er oppgaven tatt. Køen fylles på før den er tom, og ferdige oppgaver tas ut.

| Oppgave | Hva | Gren | Status |
| --- | --- | --- | --- |
| C28 | Prøv PR 163: personkort, dødsfall og matrasjoner på skjermen | ingen, svar på PR 163 | ledig |
| C29 | Prøv PR 145: H1, husutbygging | ingen, svar på PR 145 | ledig |
| C30 | Prøv PR 155: slekten som huskes | ingen, svar på PR 155 | ledig |
| C31 | Prøv PR 154: snu når målet er borte | ingen, svar på PR 154 | ledig |
| C32 | Prøv PR 136: W4 og W5, gruve, smie og ulver | ingen, svar på PR 136 | ledig |
| C33 | Prøv PR 156: M4, vanskelighet og lagring | ingen, svar på PR 156 | ledig |
| C34 | Prøv PR 162: andre byer, handelsfolk og reisende | ingen, svar på PR 162 | ledig |
| C35 | Prøv alt som venter, samlet | `codex/flett` | ledig |
| C36 | Tekst som ikke får plass | `codex/tekstplass` | ledig |
| C37 | Nye hull i prøvene | `codex/hull-3` | ledig |
| C38 | Velg frø til prøvene | `codex/proev-froe` | ledig |
| C39 | Leveringer i statistikken | `codex/leveringer` | ledig |
| C40 | Engelsken i reglene | `codex/engelsk-i-reglene` | ledig |
| C41 | Startkartene | `codex/startkart` | ledig |
| C42 | Andre byer gjennom femti år | `codex/byer-over-tid` | ledig |
| C43 | Handel med andre byer | `codex/byhandel-proeve` | ledig |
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
| C55 | En ny spiller følger rådene | `codex/ny-spiller` | ledig |
| C56 | Regler på vanlig norsk | `codex/reglene-forklart` | ledig |
| C57 | Kontrakten mot koden | `codex/kontrakten` | ledig |
| C58 | Lenker og filer i dokumentene | `codex/lenker` | ledig |
| C59 | Ordlisten som prøve | `codex/ordliste` | ledig |
| C60 | Kode som ikke brukes | `codex/ubrukt` | ledig |
| C61 | Fart i modulene | `codex/modulfart` | ledig |
| C62 | Raskere jobbvalg, som forslag | `codex/raskere-jobbvalg` | ledig |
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
- Node-skript bruker ingen pakker.
- Er noe alt dekket av en prøve som finnes, skriv det i pull requesten og prøv det som mangler.

## Køen

Oppgaver som er ferdige, er tatt bort herfra. De står i pull requesten sin.

### C28 til C34: prøv det som venter på å slås sammen

Det som er laget, skal bli spillbart før noe nytt begynner. Disse oppgavene finner feilene før de når spillet. De har ingen egen gren, og svaret er én kommentar på pull requesten.

- **Ta oppgaven:** se etter en kommentar som begynner med oppgavens nummer, for eksempel «C28:». Finnes den, er oppgaven tatt eller ferdig. Er pull requesten slått sammen eller lukket, hopp over oppgaven, hvis den ikke er erstattet av en ny som står i den siste kommentaren.
- **Gjør:** flett pull requesten med siste samlegren i en kopi. Kjør prøvene som finnes, også `tilfeldig_test`, `langtid_test` med 100 år, `lik_test` og `generasjon_test`. Les endringen, og prøv det nye på måter prøvene i pull requesten ikke gjør. Bruk punktene under Code Review Rules i AGENTS.md.
- **Svar:** begynn med nummeret, hvilken commit du prøvde, og om den kan slås sammen. Ta bare med feil du har gjenskapt, viktigst først: hva spilleren merker, frø og handlinger, fil og linje, og et forslag. Fant du ingen, skriv det og hva du prøvde. Lar den seg ikke flette, skriv hvilke filer det gjelder, og prøv grenen alene.
- **Ikke** push til grenen, og ikke slå den sammen. Eieren retter.
- **Ferdig når:** kommentaren står der. Er den samme pull requesten endret mye siden, legger Claude en ny oppgave i køen.

Se særlig etter:

- **C28, PR 163:** PR 115 er reglene til dødsfallene, så prøv dem sammen. Se også skjermbildene: lange navn, mange venner, og tekst som ikke får plass.
- **C29, PR 145:** Bygg ut hus mens folk bor og bygger i dem, fjern dem midt i, og lagre og last underveis.
- **C30, PR 155:** Prøv funnet fra C16, og at gamle lagringer gir samme slekt som før.
- **C31, PR 154:** Prøv funnene fra C8 og C15. Når den er inne, skal den kjente feilen i `tilfeldig_test` bort. Sjekk at noen gjør det.
- **C32, PR 136:** Følg regnskapet for malm, stein og redskaper, og se etter folk som dør eller drar med redskap i hendene.
- **C33, PR 156:** Prøv at valget følger med når bygda lagres og lastes, og at vinteren blir like lang som valget sier, også etter lasting.
- **C34, PR 162:** Følg regnskapet når varer byttes med andre byer, og når reisende kommer eller drar midt i en handel. Lagre og last mens de er på besøk.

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

**C39: leveringer i statistikken** (`codex/leveringer`, sak 173). Rett funnet fra PR 150 i `Kjerne/Statistikk.cpp`: to som leverer i samme tikk, skal få hver sin leveranse. Legg prøven i `Tester/levering_test.cpp`. Lagringen skal ikke endres. **Ferdig når:** programmet i `Gjennomgang/kart.md` skriver `6 6 3 3` to ganger, og `statistikk_test` er grønn.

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

**C55: en ny spiller følger rådene** (`codex/ny-spiller`). Lag `Tester/nyspiller_test.cpp`, der spilleren bare gjør det `Veiledning` foreslår, i ett år. Rådene skal komme i en rekkefølge som er mulig å følge, ikke gjentas når de er gjort, og bygda skal klare første vinter på de fleste frø. **Ferdig når:** pull requesten viser hvor mange av 50 frø som klarte vinteren, og hvilke råd som aldri kom.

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
2. **Det siste som kom inn.** Ta den nyeste sammenslåtte pull requesten som endret `Kjerne/` og ikke er prøvd i en tidligere runde. Prøv den som i C28.
3. **Innlagte feil.** Kjør `Tester/innlagte_feil.js` med et nytt tall (se C37), og lag en prøve for det viktigste hullet.

Skriv resultatet i `Dokumenter/Gjennomgang/reserve-<nummer>.md`, høyst 20 linjer: hva du kjørte, frøene, og funnene med gjenskaping. Fant du ingenting, legg runden til i den forrige reserve-filen din hvis pull requesten fortsatt er åpen, så det ikke blir en ny pull request for hver tomme runde.
