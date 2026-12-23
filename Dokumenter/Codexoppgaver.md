# Oppgaver til Codex

Køen for Codex. Alt Codex trenger, står her og i [AGENTS.md](../AGENTS.md). C1 til C7 er beskrevet i [Utviklingsplan.md](Utviklingsplan.md), resten her. Ta dem i rekkefølge, én gren og én pull request per oppgave. Grenen heter `codex/` og navnet i parentes. Alle oppgavene er prøver og verktøy, så de kolliderer ikke med det de andre bygger, og ingen av dem trenger Unreal.

## Slik går du fram

Mathias skriver bare «ta neste oppgave». Da gjør du dette:

1. Hent siste `claude/project-thread-fu2nlc`, og les denne filen på nytt.
2. Har du en åpen pull request med en ubesvart kommentar, gjør den ferdig først. Det gjelder ikke oppgaver som er merket «Claude tar den».
3. Ta den øverste oppgaven som er **ledig**. Lag en ny gren fra samlegrenen, og åpne pull requesten som utkast mot samlegrenen.
4. Gjør oppgaven, kjør prøvene, skriv resultatet i pull requesten, og merk den som klar.
5. Begynn på punkt 1 igjen, uten å vente på svar.

### Velg selv, ikke spør

Mathias er ofte borte, så et spørsmål stopper arbeidet. Endrer noe seg underveis, velg slik og skriv valget i pull requesten:

- **Oppgaven er tatt av andre, eller gjort ferdig:** la den ligge, og ta den neste ledige. Har du upubliserte endringer til den, legg dem på din egen gren hvis den er åpen. Ellers dropper du dem.
- **Denne filen sier noe annet enn chatten eller Utviklingsplan.md:** denne filen gjelder for C-oppgavene, hvis ikke Mathias nettopp har bestemt noe annet i chatten.
- **Oppgaven er uklar:** ta den enkleste tolkningen som oppfyller «Ferdig når».
- **Du får ikke gjort oppgaven:** skriv hvorfor, og ta den neste.

Spør bare hvis valget kan slette noe eller endre `main`.

## Status

**Ledig** kan tas. **Tatt** har en gren eller en pull request som utkast. **Levert** venter på gjennomgang. **Ferdig** er slått sammen. Codex-tråden hos Claude holder tabellen ved like, men GitHub gjelder hvis de er uenige: finnes grenen eller en pull request med nummeret, er oppgaven tatt. Er ingen ledige, sjekk igjen senere. Køen fylles på.

| Oppgave | Hva | Gren | Status |
| --- | --- | --- | --- |
| C1 | Regelprøver på GitHub | `codex/regelproever` | ferdig, PR 54 |
| C3 | Spilltekst på engelsk | `codex/spilltekst` | ferdig, PR 68 |
| C4 | Gamle lagringer | `codex/gamle-lagringer` | ferdig, PR 70 |
| C5 | Bildenavn | `codex/bildenavn` | ferdig, PR 73 |
| C6 | Ødelagte lagringer | `codex/oedelagte-lagringer` | levert av Claude, bygger på PR 80 |
| C7 | Teksten i «What's new» | `codex/versjonstekst` | venter på S4, hopp over |
| C8 | Tilfeldige handlinger | `codex/tilfeldig` | ledig |
| C9 | Minnefeil og udefinert oppførsel | `codex/minnefeil` | Claude tar den |
| C10 | Mange år | `codex/mange-aar` | ledig |
| C11 | Samme start, samme bygd | `codex/samme-bygd` | ledig |
| C12 | Veifinning mot fasit | `codex/veifinning` | ledig |
| C13 | Bildearket | `codex/bildeark` | ledig |
| C14 | Tegn og replikker | `codex/tegn-og-replikker` | ledig |
| C15 | Gjennomgang av reglene | `codex/gjennomgang-regler` | ledig |
| C16 | Gjennomgang av folk og byer | `codex/gjennomgang-folk` | ledig |
| C17 | Tabell til balansen | `codex/balansetabell` | ledig |
| C18 | Hvor fort det vokser | `codex/vekst` | ledig |
| C19 | Fanger prøvene feil? | `codex/innlagte-feil` | ledig |

## Felles for alle

- Lag bare nye filer, de som står i oppgaven. Finner du en feil i spillet, rett den ikke. Skriv i pull requesten hvordan den gjenskapes, med frø og handlinger, og hvilken fil og linje den kommer fra.
- Finner prøven en ekte feil, skal samlegrenen likevel ikke bli rød. Legg tilfellet i en kort, forklart liste over kjente feil i prøven. Lista skrives ut hver gang, og prøven feiler når et tilfelle på lista ikke lenger feiler, så lista blir ryddet.
- `Tester/bygg.sh` kjører alle `Tester/*_test.cpp`. En ny prøve skal bruke høyst 30 sekunder uten argumenter der. Lengre kjøringer velges med et argument. Tid på klokka skal aldri avgjøre om en prøve er grønn.
- Vis i hver pull request at prøven virker: legg inn en feil i en kopi utenfor repoet, og skriv hva som ble oppdaget.
- Bruk faste frø. Skriv ut frøet når noe feiler.
- Node-skript bruker ingen pakker.
- Er noe alt dekket av en prøve som finnes, skriv det i pull requesten og prøv det som mangler.

## Køen

### C8: tilfeldige handlinger (`codex/tilfeldig`)
- Lag `Tester/tilfeldig_test.cpp`. Den spiller mange små og store bygder og kaller alt spilleren kan gjøre i `Bygd`, i tilfeldig rekkefølge og med både gyldige og ugyldige verdier: folk som ikke finnes, ruter utenfor kartet, bygg oppå hverandre, og fjerning av noe som er i bruk.
- Etter hver handling: regnskapet stemmer, alle folk står på kartet, og ingen peker på en person eller ting som er borte.
- Når noe feiler, kortes rekkefølgen av handlinger ned til den minste som fortsatt feiler, og skrives ut.
- **Ferdig når:** prøven finner en feil i regnskapet som du har lagt inn i en kopi, og viser under ti handlinger.

### C9: minnefeil og udefinert oppførsel (`codex/minnefeil`)
- Lag `Tester/sikker.sh`, som bygger regelprøvene med `-fsanitize=address,undefined`, og de som bruker tråder med `-fsanitize=thread` for seg. Skriptet tar navn på prøver som argument, for alle tar lang tid.
- **Ferdig når:** alle prøvene er kjørt én gang, og funnene står i pull requesten med fil og linje.

### C10: mange år (`codex/mange-aar`)
- Lag `Tester/langtid_test.cpp`, som spiller bygder i minst 20 år uten argument og 100 år med argument.
- Sjekk at regnskapet stemmer, at slekten henger sammen, at navn er unike, at lagringen ikke vokser uten at bygda gjør det, og at ingen tall nærmer seg grensen for `int`.
- Skriv en kort tabell per tiende år: folk, barn, mat, ved og størrelsen på lagringen.
- **Ferdig når:** tabellen står i pull requesten.

### C11: samme start, samme bygd (`codex/samme-bygd`)
- Lag `Tester/lik_test.cpp`. To bygder med samme frø og samme handlinger skal gi samme `Lagre()` hver dag. Lagre og last på tilfeldige tikk, også midt i arbeid, frakt og søvn, og sjekk at bygda går likt videre.
- Lag også `Tester/lik.sh`, som sammenligner resultatet bygget med `-O0`, `-O2` og, hvis den finnes, clang.
- **Ferdig når:** prøven oppdager et felt som er glemt i `Lagre()` i en kopi.

### C12: veifinning mot fasit (`codex/veifinning`)
- Lag `Tester/vei_test.cpp` med en enkel, egen veifinning som ikke deler kode med `Kjerne/Vei.cpp`. Sammenlign på mange tilfeldige kart med vann, hus og trange åpninger: om målet kan nås, og hvor lang veien er.
- Er spillets vei lengre enn den korteste med vilje, skriv hvor mye, og sjekk at det holder seg innenfor.
- **Ferdig når:** alle avvik er forklart i pull requesten.

### C13: bildearket (`codex/bildeark`)
- Lag `Tester/bildeark.js`, som leser `Content/Bilder/ark.txt` og bildet og sjekker at alle ruter ligger inne i arket, at ingen dekker hverandre, at ingen er tomme, at ingen bilder er kuttet i kanten, og at navn er unike.
- Sjekk også at bilder som hører sammen, har samme størrelse og fotpunkt: stillingene til hver person, og vinterbildene med `_v`.
- **Ferdig når:** listen over avvik står i pull requesten. Bilder som er slik med vilje, står i en kort liste i skriptet.

### C14: tegn og replikker (`codex/tegn-og-replikker`)
- Lag `Tester/replikker.js`. Hver voksen figur i Kontrakt.md har minst tre replikker, ingen er over 22 tegn, og ingen er like.
- Sjekk også at alle tegn i spillteksten finnes i skriften, altså i linjene som begynner med `#` i `ark.txt`. Tegn som mangler, blir borte på skjermen.
- **Ferdig når:** skriptet feiler på en for lang replikk og på et tegn som mangler.

### C15: gjennomgang av reglene (`codex/gjennomgang-regler`)
- Les `Kjerne/Bygd.*`, `Vei.cpp`, `Arbeidsplass.cpp` og `Land.cpp`, og skriv `Dokumenter/Gjennomgang/regler.md`. Ta bare med feil du har gjenskapt, med den minste koden som viser dem, hva spilleren merker, og et forslag til retting. Høyst ti funn, viktigst først.
- **Ferdig når:** hvert funn kan gjenskapes med kommandoen som står der.

### C16: gjennomgang av folk og byer (`codex/gjennomgang-folk`)
- Som C15, for `Familie`, `Person`, `Livslop`, `Feide`, `Folkelag`, `Nabo` og `Herjing`. Skriv `Dokumenter/Gjennomgang/folk.md`.
- Se særlig etter regler Mathias har bestemt: barn er aldri del av et par, nære slektninger blir aldri par, og de to siste voksne dør ikke av sult eller kulde.

### C17: tabell til balansen (`codex/balansetabell`)
- Lag `Verktoy/balanse.cpp`, som spiller mange frø med en enkel spiller og skriver CSV med mat, ved, folk og hvor mange som dro, per årstid. Ta tallene i `Kjerne/Tall.h` som de er, og endre dem ikke.
- **Ferdig når:** pull requesten har en kort oppsummering med median, dårligste og beste bygd over minst 50 frø. Balanseteamet bruker tallene.

### C18: hvor fort det vokser (`codex/vekst`)
- Lag `Tester/vekst.sh` med tilhørende program i `Verktoy/vekst.cpp`. Det måler tid per tikk med 30, 100 og 300 folk og med små og store kart, og viser hvilke deler som vokser raskere enn antallet. `ytelse_test` måler én bygd, så ta ikke den på nytt.
- **Ferdig når:** de tre dyreste delene står i pull requesten med tall og fil. Rett dem ikke.

### C19: fanger prøvene feil? (`codex/innlagte-feil`)
- Lag `Tester/innlagte_feil.js`. Det kopierer repoet til en midlertidig mappe, legger inn én liten feil om gangen i `Kjerne/`, for eksempel `<` til `<=` eller et tall som er én for høyt, bygger, og ser om noen prøve slår ut.
- Ta minst 60 feil spredt på alle filene i `Kjerne/`.
- **Ferdig når:** pull requesten viser hvilke feil ingen prøve oppdaget, viktigst først. Det blir grunnlaget for de neste oppgavene.
