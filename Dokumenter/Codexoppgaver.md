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
| C6 | Ødelagte lagringer | `codex/oedelagte-lagringer` | ferdig, PR 118 |
| C7 | Teksten i «What's new» | `codex/versjonstekst` | utgår, dekket av `Tester/nyheter_test.cpp` |
| C8 | Tilfeldige handlinger | `codex/tilfeldig` | ferdig, PR 119 |
| C9 | Minnefeil og udefinert oppførsel | `codex/minnefeil` | Claude tar den |
| C10 | Mange år | `codex/mange-aar` | ferdig, PR 120 |
| C11 | Samme start, samme bygd | `codex/samme-bygd` | ferdig, PR 121 |
| C12 | Veifinning mot fasit | `codex/veifinning` | ferdig, PR 122 |
| C13 | Bildearket | `codex/bildeark` | ferdig, PR 123 |
| C14 | Tegn og replikker | `codex/tegn-og-replikker` | ferdig, PR 124 |
| C15 | Gjennomgang av reglene | `codex/gjennomgang-regler` | ferdig, PR 125 |
| C16 | Gjennomgang av folk og byer | `codex/gjennomgang-folk` | ferdig, PR 126 |
| C17 | Tabell til balansen | `codex/balansetabell` | ferdig, PR 128 |
| C18 | Hvor fort det vokser | `codex/vekst` | ferdig, PR 129 |
| C19 | Fanger prøvene feil? | `codex/innlagte-feil` | ferdig, PR 130 |
| C20 | Bilde- og tekstsjekkene på GitHub | `codex/sjekker-paa-github` | ledig |
| C21 | Hull i prøvene, de viktigste | `codex/hull-viktige` | ledig |
| C22 | Hull i prøvene, resten | `codex/hull-resten` | ledig |
| C23 | Familier gjennom mange år | `codex/generasjoner` | ledig |
| C24 | Ulike måter å spille på | `codex/spillestiler` | ledig |
| C25 | Engelsk språkvask | `codex/spraakvask` | ledig |
| C26 | Gjennomgang av kart, syn og statistikk | `codex/gjennomgang-kart` | ledig |
| C27 | Gjennomgang av skjermen | `codex/gjennomgang-skjerm` | ledig |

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

### C9: minnefeil og udefinert oppførsel (`codex/minnefeil`)
- Lag `Tester/sikker.sh`, som bygger regelprøvene med `-fsanitize=address,undefined`, og de som bruker tråder med `-fsanitize=thread` for seg. Skriptet tar navn på prøver som argument, for alle tar lang tid.
- **Ferdig når:** alle prøvene er kjørt én gang, og funnene står i pull requesten med fil og linje.

### C20: bilde- og tekstsjekkene på GitHub (`codex/sjekker-paa-github`)
- `Tester/bildenavn.js`, `spilltekst.js`, `bildeark.js` og `replikker.js` kjøres ikke av seg selv i dag. Legg til en jobb `innhold` i `.github/workflows/regler.yml` som kjører alle fire, også når en av dem feiler. Ikke endre de andre jobbene.
- Finner de avvik på samlegrenen, rett bare skriptene hvis de tar feil. Ekte avvik skrives i pull requesten.
- **Ferdig når:** jobben er grønn, og en prøvegren med et bildenavn som ikke finnes, ga rød jobb.

### C21: hull i prøvene, de viktigste (`codex/hull-viktige`)
- PR 130 viser endringer ingen prøve oppdaget. Lag `Tester/hull_test.cpp` for disse: `Arkiv.cpp:52`, `Bygd.cpp:536`, `Herjing.cpp:223`, `Statistikk.cpp:198` og `Smie.cpp:171`.
- Prøv det spilleren merker, ikke hvordan koden er skrevet: hvilken lagring som er igjen, hvem som får sove i huset, når brannen er slukket, hva statistikken viser, og hvem som beholder redskapet.
- **Ferdig når:** hver av de fem endringene gir rød prøve i en kopi.

### C22: hull i prøvene, resten (`codex/hull-resten`)
- Som C21, i `Tester/hull2_test.cpp`, for de andre 20 som ga et annet svar i PR 130. Lyd (`Klang`, `Stemme`) hoppes over, for lydene lages om.
- Er en endring uten betydning for spilleren, skriv det i pull requesten i stedet for å lage en prøve.
- **Ferdig når:** hver endring er enten oppdaget eller forklart.

### C23: familier gjennom mange år (`codex/generasjoner`)
- I C10 var det ingen barn ved noen av målingene på hundre år. Finn ut hvorfor, for eksempel mangel på sengeplass, og om det kan skje en vanlig spiller også. Les `Tester/slekt_test.cpp` først, og ikke gjenta den.
- Lag `Tester/generasjon_test.cpp`, der spilleren bygger nye hus når bygda er full. Bygda skal få barn, barna skal bli voksne, og noen av dem skal få egne barn.
- Sjekk underveis at barn aldri er del av et par, at søsken, foreldre og besteforeldre aldri blir par, og at utseende og evner kommer fra foreldrene. At besteforeldre glemmes når mellomleddet flytter, er en kjent feil fra C16.
- **Ferdig når:** minst tre generasjoner er født i minst fem bygder, og svaret på hvorfor står i pull requesten.

### C24: ulike måter å spille på (`codex/spillestiler`)
- Utvid `Verktoy/balanse.cpp` med minst fire måter å spille på: rolig, god planlegger, en som glemmer vinteren, og en som bygger så fort som mulig. Kjør alle med de tre verdiene av `Vanskelighet`. Tallene i `Kjerne/Tall.h` skal stå.
- **Ferdig når:** pull requesten har en tabell med median, dårligste og beste bygd for hver kombinasjon, og sier hvor vanskelighetsgradene er for like eller for ulike. Balanseteamet bestemmer hva som endres.

### C25: engelsk språkvask (`codex/spraakvask`)
- Les all teksten `Tester/spilltekst.js` skriver ut, sammen med `Dokumenter/Sprak.md`, som er ordlisten og tonen. Skriv `Dokumenter/Gjennomgang/tekst.md` med feil, uklare setninger og ord som brukes ulikt: hvor teksten står, hva som står der, og forslaget. Endre ikke teksten i koden.
- Forslag som er lengre enn teksten i dag, merkes, for plassen på skjermen er trang.
- **Ferdig når:** alle tekstene er lest, og de viktigste står først.

### C26: gjennomgang av kart, syn og statistikk (`codex/gjennomgang-kart`)
- Som C15 og C16, for `Kart`, `Syn`, `Byplan`, `Innbyggere`, `Statistikk`, `Rasjon` og `Sykdom`. Skriv `Dokumenter/Gjennomgang/kart.md`. Ta bare med feil du har gjenskapt, med den minste koden som viser dem, hva spilleren merker, og et forslag til retting. Høyst ti funn, viktigst først.
- **Ferdig når:** hvert funn kan gjenskapes med kommandoen som står der.

### C27: gjennomgang av skjermen (`codex/gjennomgang-skjerm`)
- Kjør `Tester/skjerm.sh`, eller hent skjermbildene fra jobben `selvtest` på GitHub, og sammenlign dem med `Dokumenter/Stilguide.md`: tekst som går utenfor, ting som dekker hverandre, ulik avstand, og knapper uten forklaring. Skriv `Dokumenter/Gjennomgang/skjerm.md`. Endre ikke skjermfilene, for andre team bygger på dem.
- **Ferdig når:** hvert funn har navnet på skjermbildet, stedet i koden og et forslag.
