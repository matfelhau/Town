# Oppgaver til Codex

Køen for Codex. Alt Codex trenger, står her og i [AGENTS.md](../AGENTS.md). C1 til C7 er beskrevet i [Utviklingsplan.md](Utviklingsplan.md), resten her. Ta dem i rekkefølge, én gren og én pull request per oppgave. Grenen heter `codex/` og navnet i parentes. Alle oppgavene er prøver og verktøy, så de kolliderer ikke med det de andre bygger, og ingen av dem trenger Unreal.

## Slik går du fram

Mathias skriver bare «ta neste oppgave». Da gjør du dette. C28 til C34 har ingen egen gren, se beskrivelsen deres:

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
| C20 | Bilde- og tekstsjekkene på GitHub | `codex/sjekker-paa-github` | ferdig, PR 137 |
| C21 | Hull i prøvene, de viktigste | `codex/hull-viktige` | ferdig, PR 141 |
| C22 | Hull i prøvene, resten | `codex/hull-resten` | ferdig, PR 143 |
| C23 | Familier gjennom mange år | `codex/generasjoner` | ferdig, PR 146 |
| C24 | Ulike måter å spille på | `codex/spillestiler` | ferdig, PR 147 |
| C25 | Engelsk språkvask | `codex/spraakvask` | ferdig, PR 149 |
| C26 | Gjennomgang av kart, syn og statistikk | `codex/gjennomgang-kart` | ferdig, PR 150 |
| C27 | Gjennomgang av skjermen | `codex/gjennomgang-skjerm` | ferdig, PR 151 |
| C28 | Prøv PR 158: F1 og F2, dødsfall og matrasjoner | ingen, svar på PR 158 | ledig |
| C29 | Prøv PR 145: H1, husutbygging | ingen, svar på PR 145 | ledig |
| C30 | Prøv PR 155: slekten som huskes | ingen, svar på PR 155 | ledig |
| C31 | Prøv PR 154: snu når målet er borte | ingen, svar på PR 154 | ledig |
| C32 | Prøv PR 136: W4 og W5, gruve, smie og ulver | ingen, svar på PR 136 | ledig |
| C33 | Prøv PR 156: M4, vanskelighet og lagring | ingen, svar på PR 156 | ledig |
| C34 | Prøv PR 108: personkortet | ingen, svar på PR 108 | ledig |
| C35 | Prøv alt som venter, samlet | `codex/flett` | ledig |
| C36 | Tekst som ikke får plass | `codex/tekstplass` | ledig |
| C37 | Nye hull i prøvene | `codex/hull-3` | ledig |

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

### C28 til C34: prøv det som venter på å slås sammen

Det som er laget, skal bli spillbart før noe nytt begynner. Disse oppgavene finner feilene før de når spillet. De har ingen egen gren, og svaret er én kommentar på pull requesten.

- **Ta oppgaven:** se etter en kommentar som begynner med oppgavens nummer, for eksempel «C28:». Finnes den, er oppgaven tatt eller ferdig. Er pull requesten slått sammen eller lukket, hopp over oppgaven.
- **Gjør:** flett pull requesten med siste samlegren i en kopi. Kjør prøvene som finnes, også `tilfeldig_test`, `langtid_test` med 100 år, `lik_test`, `generasjon_test` og `oedelagt_test`. Les endringen, og prøv det nye på måter prøvene i pull requesten ikke gjør. Bruk punktene under Code Review Rules i AGENTS.md.
- **Svar:** begynn med nummeret, hvilken commit du prøvde, og om den kan slås sammen. Ta bare med feil du har gjenskapt, viktigst først: hva spilleren merker, frø og handlinger, fil og linje, og et forslag. Fant du ingen, skriv det og hva du prøvde. Lar den seg ikke flette, skriv hvilke filer det gjelder, og prøv grenen alene.
- **Ikke** push til grenen, og ikke slå den sammen. Eieren retter.
- **Ferdig når:** kommentaren står der. Er den samme pull requesten endret mye siden, legger Claude en ny oppgave i køen.

Se særlig etter:

- **C28, PR 158:** 115 er samme arbeid i reglene, så prøv dem sammen.
- **C29, PR 145:** Bygg ut hus mens folk bor og bygger i dem, fjern dem midt i, og lagre og last underveis.
- **C30, PR 155:** Prøv funnet fra C16, og at gamle lagringer gir samme slekt som før.
- **C31, PR 154:** Prøv funnene fra C8 og C15. Når den er inne, skal den kjente feilen i `tilfeldig_test` bort. Sjekk at noen gjør det.
- **C32, PR 136:** Følg regnskapet for malm, stein og redskaper, og se etter folk som dør eller drar med redskap i hendene.
- **C33, PR 156:** Prøv at valget følger med i lagringen, og at en avbrutt lagring aldri tar med seg den forrige.
- **C34, PR 108:** Se skjermbildene: lange navn, mange venner, og tekst som ikke får plass.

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
