# Oppgaver til Codex

Køen for Codex. Alt Codex trenger, står her og i [AGENTS.md](../AGENTS.md). C1 til C7 er beskrevet i [Utviklingsplan.md](Utviklingsplan.md), resten her. Ta dem i rekkefølge, én gren og én pull request per oppgave. Grenen heter `codex/` og navnet i parentes. Ingen av oppgavene trenger Unreal, og ingen venter på en annen, hvis det ikke står.

**Ingen grafikk.** Codex lager regler, prøver og dokumenter. Bilder, tegneskript, ark og utseendet på skjermen lages av Claude. Trenger en oppgave et bilde, skriv det i pull requesten.

**Fortsett til køen er tom.** Når en oppgave er levert, tar du den neste med en gang, i samme økt. Ikke stopp for å fortelle hva du har gjort, ikke spør om du skal fortsette, og ikke vent på at noe slås sammen. Er tabellen tom, tar du [reserven](#reserven-som-aldri-blir-tom) nederst.

**Før første commit i hver økt**, fordi repoet er offentlig og ingen privat e-post skal vises:

```bash
git config user.name matfelhau
git config user.email 111960714+matfelhau@users.noreply.github.com
```

Sjekk adressen før hver push, slik [AGENTS.md](../AGENTS.md) sier.

## Først når du starter igjen

**0.9 låses nå.** Ikke merk flere pull requester klare, og ikke push til dem som alt er klare. Fortsett med oppgavene, la dem ligge som utkast, og skriv «ferdig, venter på 0.9» øverst når de er levert. Utkast prøves ikke på GitHub. Denne linjen tas bort når 0.9 er låst.

1. Avslutt dine egne lange prøver på PC-en som er glemt eller har hengt seg opp, slik «Skån PC-en til Mathias» sier.
2. Gjør ferdig utkastene dine: C61, C63 til C67, og C89 i kortet utgave.
3. Rett PR 270 (C83). Skolen begynner nå ved fjorten dager, så `feiljakt_test` stopper på «skolevalg». Bruk grensen fra `Skole.h` og ikke et fast tall.
4. Ta oppgavene under. **C108 til C113 først**, for de gjør alt det andre raskere.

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
- **Bare egne filer.** C109 og C110 endrer filer i `Kjerne/` som finnes fra før, og C108, C111, C112 og C113 endrer prøver. De andre lager nye filer, og alle kan gjøres samtidig.
- Bygg og kjør bare din egen prøve mens du arbeider. GitHub kjører alle prøvene på pull requesten.
- **Push sjelden.** GitHub har plass til få kjøringer samtidig, og hver push til en klar pull request starter fem jobber som også Claude venter på. Push utkast når du vil, for utkast fra `codex/` prøves ikke. Merk pull requesten som klar når den er ferdig, og helst én gang.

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

C1 til C62 og C68 til C107 er ferdige, levert eller tatt av Claude, unntatt utkastene i tabellen. De står i pull requestene sine.

**Ledig** kan tas. **Påbegynt** er ditt eget utkast som skal gjøres ferdig først. Finnes grenen eller en pull request med nummeret på GitHub, er oppgaven tatt, uansett hva som står her. Codex-tråden hos Claude fyller på køen før den er tom, og tar ut ferdige oppgaver.

| Oppgave | Hva | Gren | Status |
| --- | --- | --- | --- |
| C61 | Fart i modulene | `codex/modulfart` | påbegynt |
| C63 | Hva som gjør lagringen stor | `codex/lagringsstoerrelse` | påbegynt |
| C64 | Det store kartet gjennom ti år | `codex/stort-kart` | påbegynt |
| C65 | Gjennomgang av håndverk og farer | `codex/gjennomgang-farer` | påbegynt |
| C66 | Gjennomgang av hverdagen | `codex/gjennomgang-hverdag` | ledig |
| C67 | Gjennomgang av utseendet | `codex/gjennomgang-utseende` | ledig |
| C89 | En stor by gjennom tjue år | `codex/storby-hundre-aar` | påbegynt |
| C108 | Kortere koblingsprøver | `codex/korte-koblinger` | ledig |
| C109 | Raskere veisøk | `codex/raskere-vei` | Claude tar den før 0.9 låses |
| C110 | To feil i skolen | `codex/skolefeil` | Claude tar den før 0.9 låses |
| C111 | Skarpere prøver for byråd, bestand og lærling | `codex/skarpe-prover-1` | ledig |
| C112 | Skarpere prøver for slekt, skikker og bryllup | `codex/skarpe-prover-2` | ledig |
| C113 | Hele regelprøven på halve tiden | `codex/raskere-prover` | ledig |
| C114 | Det tregeste tikket | `codex/verste-tikk` | ledig |
| C115 | Bekjentskaper som ikke vokser | `codex/bekjente` | ledig |
| C116 | Koble lærlinger | `codex/kobl-laerling` | ledig |
| C117 | Koble bryllup | `codex/kobl-bryllup` | ledig |
| C118 | Koble skikker | `codex/kobl-skikker` | ledig |
| C119 | Koble slekter med makt | `codex/kobl-slektsmakt` | ledig |
| C120 | Koble byråd | `codex/kobl-byraad` | ledig |
| C121 | Koble rotter | `codex/kobl-skadedyr` | ledig |
| C122 | Koble mat som blir dårlig | `codex/kobl-holdbarhet` | ledig |
| C123 | Koble vær | `codex/kobl-vaer` | ledig |
| C124 | Koble avlinger | `codex/kobl-avling` | ledig |
| C125 | Koble dyr og fisk | `codex/kobl-bestand` | ledig |
| C126 | Båtbyggeriet | `codex/baatbygg` | ledig |
| C127 | Mannskapet deler fangsten | `codex/baatlag` | ledig |
| C128 | Garn og fiskebanker | `codex/garn` | ledig |
| C129 | Tidevann og drivgods | `codex/tidevann` | ledig |
| C130 | Lyn og bøttekjede | `codex/bottekjede` | ledig |
| C131 | Skogen som kommer tilbake | `codex/gjengrodd` | ledig |
| C132 | Det stengte huset | `codex/isolasjon` | ledig |
| C133 | Bygda reiser seg | `codex/gjenreising` | ledig |
| C134 | Nødmat og såkorn | `codex/nodmat` | ledig |
| C135 | Gjeld | `codex/gjeld` | ledig |
| C136 | Beleiring | `codex/beleiring` | ledig |
| C137 | Under en mektig herre | `codex/herre` | ledig |
| C138 | Fangebytte og flukt | `codex/fangebytte` | ledig |
| C139 | Øving og kaptein | `codex/ovelse` | ledig |
| C140 | Utposter | `codex/utpost` | ledig |
| C141 | Fyrtårn | `codex/fyrtaarn` | ledig |
| C142 | Dykking | `codex/dykking` | ledig |
| C143 | Kunnskap som kan dø | `codex/kunnskap` | ledig |
| C144 | Mesterstykker og rivaler | `codex/mesterstykke` | ledig |
| C145 | Søsken | `codex/sosken` | ledig |
| C146 | Navn og fadder | `codex/navnevalg` | ledig |
| C147 | Naboer over gjerdet | `codex/naboer` | ledig |
| C148 | Feiljakt i 0.9 | `codex/feiljakt-0-9` | ledig |
| C149 | Modulene sammen | `codex/modulsamspill` | ledig |
| C150 | Hvem har det kjedelig | `codex/kjedelig` | ledig |
| C151 | Hvorfor velger de det | `codex/hvorfor-velger` | ledig |
| C152 | To hundre folk i en vanlig by | `codex/stor-vanlig-by` | ledig |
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

### Utkastene som gjenstår

En gjennomgang tar bare med feil du har gjenskapt, med den minste koden som viser dem, hva spilleren merker, og et forslag til retting. Høyst ti funn, viktigst først.

**C61: fart i modulene** (`codex/modulfart`). Lag `Verktoy/modulfart.cpp`, som måler `Nabo` med mange byer, `Statistikk` etter mange år, `Syn`, `Kart`, `Feide` og `Behov` med 30, 100 og 300 folk. Ta ikke `Bygd` på nytt. **Ferdig når:** de tre dyreste står i pull requesten med tall, fil og et forslag.

**C63: hva som gjør lagringen stor** (`codex/lagringsstoerrelse`). Lag `Verktoy/lagringsstorrelse.cpp`, som viser hvor mange byte hver del av `Lagre()` bruker etter 1, 10 og 50 år, og med 10 og 100 folk. **Ferdig når:** de delene som vokser uten at bygda gjør det, står i pull requesten med fil og linje.

**C64: det store kartet gjennom ti år** (`codex/stort-kart`). Lag `Verktoy/stortkart.cpp`, som spiller `NyVerden` i ti år med en spiller som bygger når det er fullt, på minst 20 frø. Vis folk, mat, ved, utflyttinger, og hvor mye av landet som er sett. **Ferdig når:** tabellen står i pull requesten, med frø for bygdene som gikk under, og hvorfor.

**C65: gjennomgang av håndverk og farer** (`codex/gjennomgang-farer`). For `Smie`, `Ulv`, `Herjing`, `Krigsfolk` og `Hevn`. Skriv `Dokumenter/Gjennomgang/farer.md`. **Ferdig når:** hvert funn kan gjenskapes med kommandoen som står der. Finner du ingen, skriv hva du prøvde.

**C66: gjennomgang av hverdagen** (`codex/gjennomgang-hverdag`). For `Behov`, `Dagligliv`, `Arbeidsplass`, `Husbygg` og `Veiledning`. Skriv `Dokumenter/Gjennomgang/hverdag.md`. **Ferdig når:** som C65.

**C67: gjennomgang av utseendet** (`codex/gjennomgang-utseende`). For `Drakt`, `Utseende`, `Katalog` og `Innbyggere`. Skriv `Dokumenter/Gjennomgang/utseende.md`. **Ferdig når:** som C65.

**C89: hundre år i en stor by** (`codex/storby-hundre-aar`). Lag `Verktoy/storby.cpp`, som spiller 200 folk i tjue år på tre frø, ett frø om gangen, og hundre år på ett frø til slutt hvis PC-en er ledig. Se etter tall som vokser uten grense, slekter som dør ut, alder som samler seg, jobber ingen velger, og en by som låser seg. **Ferdig når:** `Dokumenter/Gjennomgang/storby.md` forklarer de tre viktigste mønstrene med årsak i koden, ikke bare tall.

### C108 til C115: det som finnes, blir raskere og tryggere

Her er det lov å endre filene som står i oppgaven.

**C108: kortere koblingsprøver** (`codex/korte-koblinger`). Prøvene for koblingene C91 til C97 bruker 40 til 140 sekunder hver, og grensen er 30. Vent til de er slått sammen, og endre bare de sju prøvene: færre frø og kortere tid uten argumenter, og hele målingen med et argument. **Ferdig når:** hver tar under 20 sekunder på to kjerner, og de samme innlagte feilene fortsatt oppdages.

**C109: raskere veisøk** (`codex/raskere-vei`). Legg inn de to beste endringene fra C85 (PR 334): flat tabell i `Vei.cpp` og hopp over husfordelingen i `Bygd.cpp`. Bare de linjene. Begge skal gi helt samme spill. **Ferdig når:** `avtrykk` i `ytelse_test` og hele lagringen er like før og etter på minst ti frø i både `storbygd.h` og `NyVerden`, `vei_test` er grønn, og tiden før og etter står i pull requesten.

**C110: to feil i skolen** (`codex/skolefeil`). Rett sak 337 og 338 i `Skoledag.cpp`, slik C83 foreslår. En lærer som bytter skole, skal aldri gi en klasse over åtte, og et barn skal ikke vente på en lærer som er borte. Legg prøvene i `skoledag_test.cpp`. **Ferdig når:** begge feilene er røde uten rettelsen og grønne med.

**C111: skarpere prøver for byråd, bestand og lærling** (`codex/skarpe-prover-1`). Snur jeg én sammenligning om gangen i modulen, merker prøven 62 av 95 i `Byraad`, 26 av 41 i `Bestand` og 38 av 68 i `Laerling`. Se særlig på reglene for når en by krever varer, angriper eller søker forbund, og på `Ledig` og valget mellom to like mestre. Endre bare de tre prøvene. **Ferdig når:** minst fire av fem oppdages i hver, og resten er forklart som like gode.

**C112: skarpere prøver for slekt, skikker og bryllup** (`codex/skarpe-prover-2`). Som C111, for `Slektsmakt` (16 av 29), `Skikker` og `Bryllup`. Prøv lik vekt, avrunding, grensen på nøyaktig halvparten, og sorg hos paret selv.

**C113: hele regelprøven på halve tiden** (`codex/raskere-prover`). `Tester/bygg.sh` bruker rundt tjue minutter på GitHub, og alle venter på den. Mål hver prøve på GitHub, ikke på PC-en til Mathias. Finn de ti tregeste, og gjør dem kortere uten å miste noe: færre like frø, mindre kart, eller deler av `Bygd` som bygges én gang. Ikke endre hva som kreves. **Ferdig når:** tiden for hver prøve før og etter står der, og `Tester/innlagte_feil.js` finner like mange feil som før.

**C114: det tregeste tikket** (`codex/verste-tikk`). C85 fant et tikk på 182 ms med 300 folk. Lag `Verktoy/verstetikk.cpp`, som finner de tjue tregeste tikkene i et døgn, og sier hva som skjedde i dem: hvem som søkte vei, hvor langt, og hvor mange ganger. **Ferdig når:** `Dokumenter/Gjennomgang/verste-tikk.md` forklarer de tre vanligste årsakene, med en liten diff for hver som er prøvd i en kopi.

**C115: bekjentskaper som ikke vokser** (`codex/bekjente`). C89 målte at `person.kjente` sto for 92 prosent av det lagringen vokste med i en by på 200. Finn i en kopi hvilke bekjentskaper som kan glemmes uten at noen mister venner, uvenner, familie eller sorg. **Ferdig når:** `Dokumenter/Gjennomgang/bekjente.md` har en diff, størrelsen før og etter ti år, og hva som endrer seg for folkene. Endre ingen regler.

### C116 til C125: flere koblinger

Hver leser bygda ved siden av spillet, og viser om modulen passer der.

**Felles:** lag bare `Kjerne/<Navn>kobling.h`, `.cpp` og `Tester/<navn>kobling_test.cpp`. Koblingen tar inn `const Bygd&` og leser det som er offentlig. Den endrer aldri bygda, bruker aldri `Slump()` i `Bygd`, og endrer ikke modulen. Trenger den noe som ikke kan leses, skriv nøyaktig hvilken linje `Bygd` mangler i pull requesten, og gjør resten. Lagringen skal få sin egen navngitte del i `Deler.cpp`. Endre ikke den filen, men skriv linjene i pull requesten. Vent hvis modulen ikke er slått sammen, og ta neste oppgave. **Ferdig når:** prøven spiller en vanlig bygd i to år på minst ti frø med koblingen ved siden av, bygda går helt likt med og uten, lagring midt i gir samme fortsettelse, og pull requesten viser de linjene `Bygd` trenger, og tallene som ser feil ut i en ekte bygd. Prøven skal bruke under 20 sekunder uten argumenter. Er modulen ikke slått sammen ennå, ta neste oppgave.

**C116: koble lærlinger** (`codex/kobl-laerling`). `Laerling`. La unge voksne velge mester. Vis hvor mange som får en, hvor lenge det varer, og hvor mye fortere de blir flinke.

**C117: koble bryllup** (`codex/kobl-bryllup`). `Bryllup`. Følg par som finner hverandre, og regn ut når de ville giftet seg. Vis hvor lenge de venter, og hva maten koster bygda.

**C118: koble skikker** (`codex/kobl-skikker`). `Skikker`. Meld sultevintre, dødsfall og fred fra bygda. Vis hvilke skikker ti bygder har etter ti år.

**C119: koble slekter med makt** (`codex/kobl-slektsmakt`). `Slektsmakt`. Tell levende slektninger, hus og arbeid. Bruk slektene fra `Slektsbok`. Vis om den samme slekten alltid blir størst.

**C120: koble byråd** (`codex/kobl-byraad`). `Byraad`. Fyll `By` og `Forhold` fra naboene i `Nabo`, med bare det byen selv vet. Vis hva byene ville gjort gjennom ti år, mot det de gjør i dag.

**C121: koble rotter** (`codex/kobl-skadedyr`). `Skadedyr`. Bruk maten på lageret og null katter. Vis hvor mye mat som ville forsvunnet i løpet av året på hver vanskelighet, og om en ny bygd tåler det.

**C122: koble mat som blir dårlig** (`codex/kobl-holdbarhet`). `Holdbarhet`. Følg alt som går inn og ut av matlageret. Vis hvor mye som ville blitt dårlig, og om tørking redder vinteren.

**C123: koble vær** (`codex/kobl-vaer`). `Vaer`. Sammenlign med været bygda har i dag. Vis hvor mange dager med uvær, tørke og flom ti år gir, og hva det ville gjort med avlingen.

**C124: koble avlinger** (`codex/kobl-avling`). `Avling`. La de samme rutene som i dag vokse med hvert slag. Vis hvor mye mat hvert slag gir per dags arbeid, og hvilket som alltid er best eller aldri lønner seg.

**C125: koble dyr og fisk** (`codex/kobl-bestand`). `Bestand`. Del kartet i områder, og trekk fra det folk fanger. Vis hvor fort fisken nær bygda tar slutt, og hvor langt folk må gå etter fem år.

### C126 til C147: nye regler som egne moduler

Alt er godkjent av Mathias eller hører til planen, men ligger i senere versjoner. Id-ene viser til [Godkjent-fra-idebanken.md](Godkjent-fra-idebanken.md) og [Godkjent-fra-idebanken-2.md](Godkjent-fra-idebanken-2.md). Når modulen er ferdig, kobler planteamet hos Claude den inn.

**Felles for alle:**

- Lag bare `Source/Gardsspill/Kjerne/<Navn>.h`, `<Navn>.cpp` og `Tester/<navn>_test.cpp`. Ikke rør `Bygd`, `Spill`, `Verden`, `Flate`, `Tall.h` eller andre filer. Ingen grafikk, og ingen kobling til skjermen.
- Eget navnerom, `gard::<navn>`. Modulen kjenner ikke `Bygd`: den tar inn enkle verdier i små `struct`-er, og et tall fra `Slump()` der noe er tilfeldig. Den bruker aldri klokka eller `rand()`. `Rasjon.h`, `Smie.h` og `Sykdom.h` viser stilen. Legg også hjelpefunksjoner i navnerommet, for Unreal slår `.cpp`-filer sammen.
- Alle tall som kan endres, og all tekst spilleren ser, står i navngitte konstanter eller tabeller øverst. Tallene under er startverdier. Et nytt slag skal være én ny linje i en tabell, ikke en ny gren i koden.
- Modulen har `Skriv(std::ostream&, …)` og `Les(std::istream&, …)` med eget versjonstall først. `Les` svarer nei på en versjon den ikke kjenner. Tall fra lagringen holdes innenfor lovlige grenser.
- Norsk kode og kommentarer, engelsk tekst til spilleren, etter `Dokumenter/Sprak.md`.
- Varer regnes i hele tall. Gir eller tar modulen varer, returnerer den nøyaktig hvor mange, så bygda kan føre dem som `laget` eller `brukt`.
- Folkene velger selv. Spilleren kan gi råd og jobb, ikke styre livene deres.
- **Ferdig når:** alt under «Prøv» er dekket av prøven, lagring midt i gir samme fortsettelse, samme frø gir samme svar, `Tester/uekte.sh` er grønn, og minst to innlagte feil i en kopi er oppdaget. Skriv øverst i pull requesten hvilke funksjoner bygda skal kalle, og når på dagen.

**C126: båtbyggeriet** (`codex/baatbygg`, versjon 0.17, `r6-038`). `Baatbygg.*`. En båt bygges i steg av ved og arbeid, får et navn, slites av turer, og må lappes. Robåt og seilbåt som linjer i en tabell. **Prøv:** veden er lik det som ble brukt, også når byggingen stoppes, og to båter i bruk har aldri samme navn.

**C127: mannskapet deler fangsten** (`codex/baatlag`, versjon 0.17, `r6-037`, `r6-039` og `r6-044`). `Baatlag.*`. Hvem som blir med, hvordan fangsten deles mellom mannskapet og lageret, hvem som venter på bryggen når båten er sen, og sjøsyke som gir seg etter mange turer. **Prøv:** summen av delene er lik fangsten, og ingen er på to båter samtidig.

**C128: garn og fiskebanker** (`codex/garn`, versjon 0.10 og 0.17, `r6-045`, `r6-047` og `r7-035`). `Garn.*`. Garn settes, trekkes og rives på steiner, og må bøtes. Sel viser hvor det er fisk, men tar også av garnet. Fakkel om natten krever to. **Prøv:** et revet garn gir mindre, og selen tar aldri mer enn det som er i garnet.

**C129: tidevann og drivgods** (`codex/tidevann`, versjon 0.18, `r6-042` og `r6-046`). `Tidevann.*`. Flo og fjære to ganger i døgnet, hva som kan nås ved lavvann, og hva som ligger på stranden etter storm. **Prøv:** båter står aldri fast for alltid, drivgods kommer bare etter storm, og den samme tingen finnes bare én gang.

**C130: lyn og bøttekjede** (`codex/bottekjede`, versjon 0.18, `r10-001`). `Bottekjede.*`. En brann vokser og sprer seg til nære hus med vinden. Folk danner en rekke fra vannet, og flere folk og kortere vei slukker fortere. Bruk ikke brannene i `Herjing`, men skriv hvordan de kan bruke det samme. **Prøv:** flere folk er aldri verre, regn hjelper, og en brann tar alltid slutt.

**C131: skogen som kommer tilbake** (`codex/gjengrodd`, versjon 0.18, `r2-134` og `r1-051`). `Gjengrodd.*`. Et forlatt hus gror til i steg, faller sammen, og blir til slutt skog. Rives det, får bygda igjen mindre jo lenger det har stått. **Prøv:** huset gir aldri mer enn det kostet, og et hus noen flytter inn i, slutter å gro.

**C132: det stengte huset** (`codex/isolasjon`, versjon 0.16, `r16-002` og `r9-025`). `Isolasjon.*`. En syk familie velger om den holder seg inne, og naboer setter mat på trappen. Hver urt virker mot noe bestemt, og en ny lege kan ta feil. **Prøv:** familien går aldri uten mat når det finnes nok, og valget blir gjort av dem selv, etter trekkene.

**C133: bygda reiser seg** (`codex/gjenreising`, versjon 0.16). `Gjenreising.*`. Etter store tap finner folk ut hva som haster: tak, mat, ved eller hender. Noen vil dra, og naboer kan få dem til å bli. **Prøv:** en bygd med to voksne har alltid noe å gjøre, og ingen drar samme dag som de er overtalt.

**C134: nødmat og såkorn** (`codex/nodmat`, versjon 0.12, `r8-016`, `r8-021` og `r1-028`). `Nodmat.*`. Suppe på bark metter litt og gjør folk svake. Såkornet kan spises, men da blir våren vanskelig. Folk velger selv når det er tomt. **Prøv:** nødmat velges aldri når det finnes vanlig mat, og såkornet blir aldri under null.

**C135: gjeld** (`codex/gjeld`, versjon 0.12). `Gjeld.*`. En husstand kan låne varer av en annen og skylde dem tilbake. Den som ikke kan betale, kan få utsettelse, arbeide det av, eller miste tillit. Arves av boet, ikke av barn. **Prøv:** summen av varer er uendret, gjeld blir aldri negativ, og ingen skylder seg selv.

**C136: beleiring** (`codex/beleiring`, versjon 0.15, `r13-001`, `r13-006`, `r13-009` og `r13-012`). `Beleiring.*`. Begge sider har mat for et antall dager, og vinteren er verst for dem i telt. Veiene er stengt, og noen kan snike seg ut etter hjelp. **Prøv:** en beleiring tar alltid slutt, vann innenfor muren hjelper, og mat går aldri inn av seg selv.

**C137: under en mektig herre** (`codex/herre`, versjon 0.15, `r18-037`, `r18-040`, `r18-042` og `r18-045`). `Herre.*`. En tidel av maten hvert år, vern når fiender kommer, folk som teller for lavt og kan bli tatt, og en ny herre når den gamle dør. **Prøv:** avgiften er aldri mer enn det som finnes, og et dårlig år kan gi lavere avgift.

**C138: fangebytte og flukt** (`codex/fangebytte`, versjon 0.15, `r12-015`, `r12-019`, `r12-020` og `r12-023`). `Fangebytte.*`. Krav om varer, bytte av fanger, flukt hjem, og noen som velger å bli. Se på `Fangeleir.h` og ikke gjenta det som er der. **Prøv:** en person er aldri begge steder, og varene som betales, er like dem den andre byen får.

**C139: øving og kaptein** (`codex/ovelse`, versjon 0.15, `r11-013`, `r11-015`, `r11-018` og `r11-024`). `Ovelse.*`. De som øver sammen, holder stand lenger. De velger en kaptein de stoler på, og mister mot hvis kapteinen faller. **Prøv:** mer øving er aldri verre, og øvelsen koster arbeidstid som returneres til bygda.

**C140: utposter** (`codex/utpost`, versjon 0.19). `Utpost.*`. Noen få bor langt unna i en periode, får mat fra bygda, og sender varer hjem. De melder fra hvis de ser fremmede. **Prøv:** mat som sendes, er lik mat som kommer fram pluss tapt, folk skiftes ut før de er utslitt, og en utpost uten mat går hjem.

**C141: fyrtårn** (`codex/fyrtaarn`, versjon 0.19). `Fyrtaarn.*`. Fyret brenner ved om natten, og en vokter passer det. Båter finner hjem i mørke og tåke, og færre går på land. **Prøv:** uten ved eller vokter er det mørkt, og fyret gjør aldri en tur farligere.

**C142: dykking** (`codex/dykking`, versjon 0.19, `r6-040`). `Dykking.*`. Luft, dybde, øvelse og kulde avgjør hva en dykker finner. Den som er ivrig, kan trenge hjelp fra båten. Bruk samme varetall for perler som `Seilas`. **Prøv:** ingen dykker alene, barn aldri, og luften tar aldri slutt uten varsel.

**C143: kunnskap som kan dø** (`codex/kunnskap`, versjon 0.20, `r6-051` og `r5-051`). `Kunnskap.*`. Et fag eller en oppskrift finnes hos noen få. Den læres bort, skrives ned, eller blir borte med den siste. **Prøv:** det som er skrevet ned, forsvinner ikke, og en bygd mister aldri det alle må kunne for å overleve.

**C144: mesterstykker og rivaler** (`codex/mesterstykke`, versjon 0.20, `r18-013`, `r18-014` og `r8-038`). `Mesterstykke.*`. En mester lager av og til noe helt spesielt, med navn og historie, som går i arv. To i samme fag kan bli rivaler og gjøre hverandre bedre, eller bitre. **Prøv:** et mesterstykke har alltid én eier eller ligger på lageret, og er sjeldent.

**C145: søsken** (`codex/sosken`, versjon 0.21, `r13-013`, `r13-014`, `r13-018` og `r13-024`). `Sosken.*`. Eldre passer på yngre, de krangler og blir venner igjen, og to som arbeider sammen, er raskere. **Prøv:** halvsøsken er med, en krangel tar alltid slutt eller blir et gammelt nag med en grunn, og små barn får aldri ansvar alene.

**C146: navn og fadder** (`codex/navnevalg`, versjon 0.21, `r14-051`, `r14-052` og `r14-060`). `Navnevalg.*`. Foreldrene velger navn, gjerne etter noen de har mistet, og en venn som fadder. Nye foreldre er trøtte, og naboer kan hjelpe. **Prøv:** to levende i samme familie får ikke samme navn, og fadderen er voksen og lever.

**C147: naboer over gjerdet** (`codex/naboer`, versjon 0.21, `r17-025`, `r17-030`, `r17-033` og `r17-034`). `Gjerde.*`. Lån som ikke kommer tilbake, gjerder som flytter seg, og naboer som passer på huset. Små ting blir til vennskap eller en krangel ingen husker starten på. **Prøv:** en krangel uten ny grunn blir svakere, og det som lånes, finnes alltid ett sted.

### C148 til C152: oppgaver for den sterkeste modellen

Ett funn teller bare når det kan gjenskapes med frø og en liten prøve. Skriv også hva du prøvde uten å finne noe. Kort dem ned etter «Skån PC-en til Mathias».

**C148: feiljakt i 0.9** (`codex/feiljakt-0-9`). Som C83, for alt som er nytt i `Kjerne/` siden 0.8 (`7d9b8d3`): allianser, drap, feber, mur, minner, avgjørelser og tegn. Se etter folk og varer som blir borte når to av dem skjer samtidig. Legg funnene i `Dokumenter/Gjennomgang/feiljakt-0-9.md` med prøver i `Tester/feiljakt2_test.cpp`.

**C149: modulene sammen** (`codex/modulsamspill`). Lag `Tester/modulsamspill_test.cpp`, som bruker modulene som venter, i samme by gjennom tjue år uten `Bygd`: eie, verdi, marked, kunnen, mening, bytrinn, lærling, bryllup og skikker. Finn regler som motarbeider hverandre, for eksempel en bonus som gjør en annen meningsløs. **Ferdig når:** de fem viktigste er forklart med tall.

**C150: hvem har det kjedelig** (`codex/kjedelig`). Mathias er redd for at det blir kjedelig når spilleren styrer lite. Lag `Verktoy/kjedelig.cpp`, som spiller tre år på tjue frø, og måler hvor lenge det går mellom hver gang spilleren kan velge noe som betyr noe, og mellom hver ting som er verdt å se. **Ferdig når:** `Dokumenter/Gjennomgang/kjedelig.md` viser de lengste stille periodene, når på året de kommer, og hvilke godkjente idéer som passer der.

**C151: hvorfor velger de det** (`codex/hvorfor-velger`). Folk velger selv, så spilleren må forstå hvorfor. Gå gjennom valgene i `Avgjorelse`, `Feide`, `Familie`, `Skoledag` og `Dagligliv`, og sjekk at grunnen spilleren får lese, er den som faktisk avgjorde. Lag `Tester/grunner_test.cpp`. **Ferdig når:** hvert valg er prøvd, og grunner som ikke stemmer, står som kjente feil.

**C152: to hundre folk i en vanlig by** (`codex/stor-vanlig-by`). `storbygd.h` starter med 200 voksne i ferdige hus. Lag `Verktoy/voks200.cpp`, som lar en spiller bygge en bygd i `NyVerden` så lenge den klarer å vokse, på ti frø, ett om gangen. **Ferdig når:** `Dokumenter/Gjennomgang/voks200.md` sier hva som stopper veksten, i hvilken rekkefølge, og hvor mange folk en flink spiller når på ti år.

## Reserven som aldri blir tom

Er det ingen ledige oppgaver over, gjør du én runde her, henter samlegrenen, ser etter nye oppgaver i tabellen, og gjør en ny runde hvis det fortsatt ikke er noen. Rundene nummereres R1, R2 og videre. Se på titlene til pull requestene for å finne neste nummer. Bytt mellom disse tre:

1. **Nye frø.** Kjør prøvene fra C38 og verktøyene i `Verktoy/` med 1000 frø ingen har brukt. Runde n bruker frø fra n × 10 000. Følg opp det rareste tallet, ikke bare røde prøver.
2. **Det siste som kom inn.** Ta den nyeste sammenslåtte pull requesten som endret `Kjerne/` og ikke er prøvd i en tidligere runde. Hent den i en kopi, les endringen, kjør prøvene, også `tilfeldig_test`, `langtid_test` med 100 år, `lik_test` og `generasjon_test`, og prøv det nye på måter prøvene i pull requesten ikke gjør.
3. **Innlagte feil.** Kjør `Tester/innlagte_feil.js` med et nytt tall (se C37), og lag en prøve for det viktigste hullet.

Skriv resultatet i `Dokumenter/Gjennomgang/reserve-<nummer>.md`, høyst 20 linjer: hva du kjørte, frøene, og funnene med gjenskaping. Fant du ingenting, legg runden til i den forrige reserve-filen din hvis pull requesten fortsatt er åpen, så det ikke blir en ny pull request for hver tomme runde.
