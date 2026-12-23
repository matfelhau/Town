# Utviklingsplan

Plan for det Mathias har bestilt: vinter og mat, par og barn, flere karakterer, og et stort kart med ulike biomer. Navn på felter, funksjoner og figurer står i [Kontrakt.md](Kontrakt.md). Nye idéer kommer inn her når Mathias har godkjent dem i idékontrollpanelet. Mens Mathias er borte, kan små forbedringer innenfor det bestilte tas inn uten godkjenning. Større ting venter.

## Retning

Mathias ser for seg et spill med elementer fra Minecraft, Stardew Valley, Banished og Stonehearth. Bruk det når du velger mellom to løsninger: forråd som teller, folk man blir glad i, og en verden man rydder og bygger selv. Vi kopierer ikke grafikk, navn eller figurer derfra. Helt nye systemer venter på Mathias.

## Oversikt

| Oppgave | Hva | Gren | Venter på | Hvem |
| --- | --- | --- | --- | --- |
| **P1** | Klikk på folk og større lager | `klikk-paa-folk` | slått sammen 23. desember | utvikler på PC-en |
| **O1** | Lagerstrek og ingen svart kartkant | `smaa-forbedringer` | slått sammen 23. desember | utvikler på PC-en |
| **F1** | 24 voksne og 8 barn som bilder | `figurer` | slått sammen 23. desember | Claude i skyen |
| **F2** | Vinterbilder: snø og ikoner, tørr jord og omriss | `vinterbilder` | slått sammen 23. desember | Claude i skyen |
| **R1** | Regler for årstider, mat, ved og kulde | `vinterregler` | slått sammen 23. desember | Claude i skyen |
| **R2** | Regler for par, arv og oppvekst i egen modul | `familieregler` | slått sammen 23. desember | Claude i skyen |
| **C1** | Regelprøver som kjører av seg selv på GitHub | `regelproever` | ingenting | **Codex** |
| **C2** | Replikker for alle 24 voksne og barna | `replikker` | slått sammen 23. desember | Claude i skyen |
| **R3** | Par og barn koblet inn i bygda | `familie-i-bygda` | slått sammen 23. desember | Claude i skyen |
| **B1** | Kartet lages: størrelse, elver og biomer i egen modul | `kart` | slått sammen 23. desember | Claude i skyen |
| **B2** | Det store kartet koblet inn i reglene | `kart-i-bygda` | ingenting | Claude i skyen |
| **R4** | Sultne folk kan avbryte arbeidet for å spise | `spis-foerst` | B2 | Claude i skyen |
| **B3** | Bakkebilder for hvert biom, også om vinteren | `bakkebilder` | slått sammen 23. desember | Claude i skyen |
| **O2** | Tryggere meny, lydstyrke og feilretting | `meny` | slått sammen 23. desember | utvikler på PC-en |
| **S1** | Vinteren på skjermen | `vinter-paa-skjermen` | slått sammen 23. desember | utvikler på PC-en |
| **S2** | Familier og nye figurer på skjermen | `familie-paa-skjermen` | ingenting | utvikler på PC-en |
| **B4** | Det store kartet på skjermen | `kart-paa-skjermen` | S2 og B2 | utvikler på PC-en |
| **E1** | Barna plukker bær og sopp | `barna-plukker` | B4 | utvikler på PC-en |

Den lengste kjeden er S2, B4. **Ikke pakk en utgave til Mathias før S2 er inne**, for barn født i bygda blir ikke tegnet riktig før det. C1 er lagt til Codex og holder ingen andre igjen, i tilfelle Codex ikke er koblet til ennå.

S1, S2 og B4 bør gå til samme utvikler som P1, fordi de endrer de samme filene og må bygges på PC-en.

## Hvem eier hvilke filer

Bare eieren endrer filen. Trenger du noe i en annens fil, skriv det i pull requesten din.

| Filer | Eier |
| --- | --- |
| `Spill.*`, `Tegning.cpp`, `Pensel.*`, `Selvtest.cpp` | O2, så S1, så S2, så B4 |
| `Kjerne/Bygd.*` | B2, så R4 |
| `Tester/folk_test.cpp` | P1. R1, R3 og B2 endrer bare det de nye reglene krever, etter at P1 er slått sammen. Codex rører den ikke |
| `Kjerne/Familie.*`, `Tester/familie_test.cpp` (nye) | R2 |
| `Kjerne/Tall.h` | balanseteamet, som også får rette `vinter_test.cpp` når et tall endres |
| `Tester/vinter_test.cpp` (ny) | R1 |
| `Verktoy/innbyggere.js`, `kunst.js`, `skog.js`, `Content/Bilder/ark.*` | F1, så F2 |
| `Verktoy/vinter.js` (ny) | F2 |
| `Kjerne/Kart.*`, `Tester/kart_test.cpp` (nye) | B1 |
| `Verktoy/bakke.js`, `Content/Bilder/bakke_*.png` (nye) | B3 |
| `Tester/bygg.sh`, `.github/workflows/regler.yml` (nye) | C1 |
| `Source/Gardsspill/Replikker.h` (ny) | C2 |
| `Lyd.*`, `Kjerne/Klang.*`, `Tester/lyd_test.cpp` | lydteamet. O2 får legge til det lydstyrken trenger i `Lyd.*` |

`ark.png` kan ikke flettes. Kommer det konflikt, kjør `node Verktoy/skog.js` på nytt.

## Felles krav

- **Samlegrenen er `claude/project-thread-fu2nlc`.** Start fra den, og send pull requesten dit, ikke til `main`. En gren og en pull request per oppgave.
- Planteamet går gjennom pull requestene og slår dem sammen til samlegrenen når prøvene er grønne. `main` står urørt til Mathias har sett på arbeidet.
- Kommentarer og navn på norsk, i samme stil som koden rundt. Tekst spilleren ser, er på engelsk.
- Regelkoden i `Kjerne` bruker ikke noe fra Unreal. Den bygges og prøves på Linux:
  `g++ -std=c++20 -O2 -pthread Tester/folk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/folk && /tmp/folk`
- Prøvd 23. desember på koden i `main`: den bygger med 1 feil, «fullt lager». P1 rettet den, så alle prøver skal være grønne på samlegrenen.
- Bildene tegnes med `node Verktoy/skog.js`, som også er prøvd på Linux.
- Forbedringsteamet har laget et verktøy som kjører spillets tegnekode og selvtest på Linux: `/mnt/project-files/forbedringer/tegneverktoy/LES.md`. Bruk det gjerne til å se på bilder underveis. Det erstatter ikke prøving i Unreal.
- Bare PC-en kan bygge Unreal. Skriv i pull requesten hva som ikke er prøvd i selve spillet.

## Tall å begynne med

Fra balanseteamet, 23. desember. Vintertallene er delvis anslag og må prøves på nytt når vinteren kan spilles.

| Hva | Tall |
| --- | --- |
| Ved per vinternatt | 6 for bålet, 8 for hvert hus i bruk |
| Sult | halv fart under 800, drar etter ett døgn (1800 tikk) med sult 0 |
| Kulde | halv fart og dobbel sult dagen etter en kald natt, kan dra etter to kalde netter på rad |
| Fødsler | høyst ett barn per par per år og én fødsel i bygda annenhver dag, ikke om vinteren |
| Krav for barn | ledig seng og 6 mat per person på lager |
| Barn | spiser halvparten av en voksen, blir voksne etter 12 dager |

## Oppgavene

De små forslagene fra forbedringsteamet er tatt inn der de passer. Før- og etterbilder ligger i idékontrollpanelet. Skissekoden bygger på gammel `main`, så skriv den inn på nytt.

### O1: lagerstrek og kartkant
- `lager-hvor-fullt`: en tynn strek under hver vare. Grønn, gul over 60 prosent og rød når det nesten er fullt. Den måler mot plassen i alle lagrene til sammen.
- `svart-kartkant`: kameraet stopper der skogen slutter, uansett zoom og vindu. Bruk kartets egen størrelse, ikke faste tall, så det også virker på det store kartet.
- **Ferdig når:** selvtesten i Unreal går uten feil, med bilde av hjørnet på ytterste zoom.

### O2: tryggere meny, lydstyrke og feilretting
- **Først:** «New forest» skal spørre før bygda forsvinner ([sak 14](https://github.com/matfelhau/Town/issues/14)). Knappen må trykkes to ganger, og andre gang står det at bygda blir borte. Ta i tillegg vare på den gamle lagringen som `skogen_forrige.txt`, og ikke overskriv den kopien med en tom ny skog.
- Kan ikke lagringen lastes, starter spillet i dag en ny skog og skriver over filen. Ta kopi også da.
- Høyreklikk skal ikke gjøre noe bak menyen ([sak 15](https://github.com/matfelhau/Town/issues/15)).
- Lydstyrke og «lyd av» i menyen, som huskes til neste gang. Ikke legg det i `Bygd`, for det er ikke en regel.
- Flett inn grenen `testrapport`, som har en ekstra prøve av fiske og meny (`-Selvtest -Ekstra`). Slett filene i `Tester/Feil` for de to feilene når de er rettet.
- Plantene vokser saktere og nye folk krever mer mat etter R1, så ventetidene i `Selvtest.cpp` må kanskje økes.
- **Ferdig når:** selvtesten, også med `-Ekstra`, går uten feil, og menyen er vist på bilde.

### F1: 24 voksne og 8 barn
- Tegn de 12 nye voksne: mira, freya, noor, signe, yara, astrid, leo, erik, kai, omar, nils og mateo. Tegn `barn0` til `barn7` som egne barnefigurer; `barn()` og fire barn finnes i `innbyggere.js`.
- Gjør de 12 gamle penere. Kvinner og menn skal være attraktive: tydelige ansikter, flott hår, god holdning og klær som skiller dem. Alle er påkledd. Barna er vanlige barn i lek.
- Hver voksen har de samme ni bildene som i dag: ``, `_b`, `_m`, `_1`, `_2`, `_f`, `_o`, `_s`, `_t`. Barna har de samme, unntatt at `_f` kan utelates.
- Liv bærer en baby i dag. Fjern den, for nå blir barn egne personer.
- Arket har god plass: figurer og ting bruker 479 av 1848 piksler i høyden.
- **Ferdig når:** `skog.js` går uten feil, alle navn finnes i `ark.txt`, og pull requesten har et før- og etterbilde.

### F2: vinterbilder
- Lag `Verktoy/vinter.js` med snø på gran og løvtrær, stubbe, berg, hus og lager, og ikoner for vår, sommer, høst, vinter og kulde. Bakken lages i B3, ikke her.
- Bruk samme størrelse og fotpunkt som originalen, og navn med `_v` til slutt, for eksempel `hus_v`. Ikonene heter `t_vaar`, `t_sommer`, `t_host`, `t_vinter` og `t_kald`.
- Lag også en lysere, sprukken `jordtorr`, en dråpe som heter `draape`, og et lyst omriss av hvert folkebilde. Omrisset har samme navn med `_k` til slutt. Blir arket fullt, holder det med omriss av stående, gående og sittende.
- Koble modulen inn i `skog.js` og lag arket på nytt etter at F1 er slått sammen.
- **Ferdig når:** alle navn finnes i `ark.txt`, og pull requesten viser en vinterscene satt sammen av bildene.

### R1: årstider, mat, ved og kulde
- Lag årstidene, `DagerTilVinter`, `MatPerDag`, `VedPerNatt`, `kulde`, `sultet` og `hendelser` fra kontrakten. Legg alle tall som styrer vanskeligheten i `Kjerne/Tall.h`.
- **Vinter:** ingenting vokser, sås eller vannes. Umodne planter dør når vinteren kommer, modne kan fortsatt høstes. Folk på jordet sier «Too cold to grow».
- **Ved:** bålet og hvert hus der noen sover, brenner ved fra lageret hver vinternatt. Er det tomt, fryser de som sover der.
- **Følger:** kalde og sultne folk jobber saktere. Varer det for lenge, drar de fra bygda. Ingen dør. Høyst én voksen drar per morgen, og det blir alltid minst to voksne igjen.
- **Varsel:** `Kaldt` og `Sulten` kommer minst én dag før noen kan dra.
- La `Last` ta hensyn til versjonsnummeret felt for felt, for B2 legger til mer senere. Lagringen får merket `GARD3`. `GARD2` skal fortsatt kunne lastes, så Mathias beholder bygda si.
- Ved som brennes, må telles i `brukt`, ellers feiler regnskapet i prøvene.
- Fiskere som er stengt ute av skog, sier i dag «No water I can reach». La teksten si at det må ryddes en vei til vannet.
- **Ferdig når:** `vinter_test.cpp` viser at en forberedt bygd klarer vinteren, at en uforberedt får varsel før noen drar, og at gammel lagring kan lastes. `folk_test.cpp` går uten feil.

### R2: familieregler i egen modul
- Lag `Kjerne/Familie.h` og `.cpp` uten å ta med `Bygd.h`. Modulen tar inn enkle verdier og et tilfeldig tall, og gir svar. Da kan den bygges nå og kobles inn i R3.
- Innhold: listen over de 24 voksne (navn, figur, kvinne, gammel), hvem som kan bli par, om et par får barn, hva barnet arver, valg av navn og barnefigur, og valg av voksen figur når barnet blir stort.
- **Par:** bare to voksne uten partner, og aldri foreldre, barn eller søsken. Et barn kan aldri være del av et par.
- **Barn:** paret må ha en ledig seng og bygda nok mat. Barnet arver evner fra begge, med litt tilfeldig variasjon.
- **Voksen:** barnet får en voksen figur som ikke er i bruk. Er alle i bruk, kan en figur brukes på nytt med et annet navn. Navn i bygda er alltid unike og uten mellomrom.
- **Ferdig når:** `familie_test.cpp` prøver hver regel, også mange tilfeldige slekter over flere generasjoner.

### C1: regelprøver på GitHub (Codex)
- Lag `Tester/bygg.sh`, som bygger og kjører alle `Tester/*_test.cpp` på Linux, og en arbeidsflyt som kjører den på hver pull request.
- Kjør også med `-DGARD_FEIL=1` og `2`. Da skal `folk_test` feile, ellers er prøven ødelagt.
- **Ferdig når:** en pull request viser grønt eller rødt av seg selv.

### C2: replikker
- Lag `Replikker.h` med tre til fem korte replikker på engelsk for hver av de 24 voksne, og fem felles for barn. Høyst 22 tegn hver. Behold replikkene som finnes i `Tegning.cpp`.
- **Ferdig når:** alle figurnavnene i kontrakten er med. S2 kobler filen inn.

### R3: par og barn i bygda
- Koble `Familie` inn i `Bygd`. Voksne som prater ofte, blir par og sover i samme hus. Barn blir født om morgenen, og teller med i senger og mat.
- Behold `mor` og `far` når en forelder drar, ellers glemmes det hvem som er søsken. Sett `partner` til -1 hos den som blir igjen.
- Øk `alder` hver morgen, også for voksne, før `FaarBarn` spørres. Legg barnet i listen før neste par spørres, bytt på hvilket par som er først, og bruk et nytt `Slump`-tall til hvert kall.
- `Tester/bygg.bat` må også bygge `Familie.cpp`.
- Barn leker, spiser og sover, men tar ikke jobber: `GiJobb` og `GiOppgave` gir `false`. Når de er gamle nok, blir de voksne og kan få jobb.
- Drar en forelder, blir barnet hvis den andre er igjen. Ellers drar barnet sammen med forelderen. Et barn blir aldri alene.
- Nye folk som kommer til bygda, velges blant alle 24.
- `figur` må aldri lagres som tom tekst, for lagringen deles ved mellomrom.
- Lagringen får merket `GARD4`. Ta også med `int maalnr = 0;` i `Bygd`: hvor langt spilleren er kommet i målene ([sak 16](https://github.com/matfelhau/Town/issues/16)). Reglene bruker det ikke, bare lagrer det. `GARD2` og `GARD3` skal fortsatt kunne lastes.
- **Ferdig når:** regelprøvene kjører flere år med familier uten feil, og lagring midt i et barns oppvekst går likt videre.

### S1: vinteren på skjermen
- Vis årstid og dager til vinter ved siden av dagen. Vis hvor mange dager maten og hvor mange netter veden varer, og ett konkret råd. Skisse: [skisse-vinterpanel.jpg](../Skjermbilder/skisse-vinterpanel.jpg). Tallene i den er eksempler.
- Bytt til `_v` for alt som har en vinterutgave, la det snø med `snofnugg`, og vis kulde over folk som fryser.
- Gjør bakken hvit ved å blande inn snøfarge over `bakke.png`. Ikke lag en ny stor bakke, for B4 bytter ut hele bakken.
- `torr-jord`: vis den nye tørre jorden og en dråpe ved planter som mangler vann.
- Vis hendelsene som korte beskjeder. Legg til et mål om å lagre mat og ved før vinteren.
- **Ferdig når:** spillet er bygd på PC-en, og selvtesten går gjennom en hel vinter uten feil og tar bilder. I dag stopper den på dag 7, så vinteren er aldri spilt i Unreal.

### S2: familier og nye figurer på skjermen
- Tegn folk etter `figur` i stedet for navn, og ta inn `Replikker.h`. Slett da den gamle `Replikk` i `Tegning.cpp`, og Livs linje «Shh, she sleeps.», for babyen er borte. `Skulder` i `Tegning.cpp` trenger mål for nye figurer.
- Bruk `Bygd.maalnr` i stedet for `Malnr`, så nådde mål forblir nådd etter lasting (sak 16).
- S1 la til to mål i midten av rekken. Bruk de nye numrene når `maalnr` tas i bruk. En gammel lagring uten `maalnr` teller seg opp fra 0, som i dag.
- La bålet slukke på skjermen når det er tomt for ved om vinteren (`Ting::varme` om natten, ved på lager om dagen).
- Portrettene og `folk-bak-hus` trenger ikke R3 og kan lages først.
- Menyen: en knapp som henter tilbake forrige bygd fra `skogen_forrige.txt`, og som bytter plass på de to bygdene så ingen går tapt. La `skogen_ulest.txt` få et nytt navn når filen finnes fra før.
- Røde beskjeder skal ikke forsvinne når det kommer mange på én gang. Hvert par får sin egen beskjed med begge navnene.
- Klikk på et barn viser navn, alder og foreldre, men ingen jobber. Vis hvem som er par, og feir fødsler og barn som blir voksne.
- `folk-bak-hus`: huset beholder fargene, og personen bak vises med omrisset fra F2.
- Portrettene nederst går inn under byggeknappene fra omtrent person nummer 19 i et vanlig bredskjermvindu. Lag en løsning for flere.
- **Ferdig når:** selvtesten viser et par, et barn og et barn som blir voksent, og hele spillet er pakket og prøvd.

### Stort kart med biomer: hva det betyr
Kartet er 48 x 34 ruter i dag. Første store kart blir **144 x 102**, altså ni ganger så stort.

- **Stifinning:** målt på reglene 23. desember, på Linux og uten Unreal. Med 12 folk tar et tikk 0,7 ms i snitt på det store kartet, mot 0,1 ms i dag. Verste tikk tok 5 ms. Med 30 folk er snittet 2,2 ms og verste 10 ms. Det holder å begynne med, men `Bane` regner ut veien en gang til etter `Velg`, og det bør B2 fjerne.
- **Lagring:** filen vokser fra omtrent 34 til 380 kB og lastes på under 20 ms. Det er greit.
- **Bakken er det som må bygges om:** `bakke.png` er ett ferdig bilde av hele kartet, med elven tegnet inn. Ni ganger så stort blir for tungt. B3 lager derfor små bilder som gjentas, og B4 legger dem etter biomet.
- **Tegning:** `SeEtterEndringer` går gjennom alle ting i hvert bilde, og på det store kartet er det rundt 10 000. B4 må måle dette i Unreal.
- **Kamera:** grensene følger kartstørrelsen allerede. Det trengs et lite oversiktskart og en tast som går hjem til bålet.
- **Gamle lagringer:** de beholder det lille kartet som ren skog. Det store kartet kommer i nytt spill.

De fire første biomene kan bruke mye av det som alt er tegnet:

| Biom | Hva det er godt for | Hva det mangler |
| --- | --- | --- |
| Skog (start) | ved | åpen plass |
| Eng | plass til jorder og hus | ved og stein |
| Fjell | mye stein | trær og jord |
| Myr og innsjø | fisk | tørr byggegrunn |

### B1: kartet i egen modul
- Lag `Kjerne/Kart.h` og `.cpp` uten å ta med `Bygd.h`. Inn: tilfeldig tall og størrelse. Ut: biom og vann per rute, plassering av trær og berg, og startstedet.
- `enum class Biom : int { Skog, Eng, Fjell, Myr };`
- Biomene er store, sammenhengende områder med myke grenser. Startstedet er en lysning i skogen med ved og stein i nærheten.
- Alle fire biomene og vann må kunne nås til fots fra start, om nødvendig ved å hogge trær. Elver trenger vadesteder.
- **Ferdig når:** `kart_test.cpp` viser dette for minst 200 kart, at samme tall alltid gir samme kart, og et kart tegnet som bilde ligger i pull requesten.

### B2: det store kartet i reglene
- Legg til `NyVerden(fro)` ved siden av `NyDal(fro)`, så spillet virker som før til B4 er klar. Biomene lagres som `GARD5`, og `GARD2`, `GARD3` og `GARD4` skal fortsatt kunne lastes som ren skog.
- `LagKart(fro)` fra B1 gir alt som trengs. Bålet står på `sx, sy`, og lageret kan stå på `sx - 5, sy - 2`. Vadesteder har `vann` 0 og `vad` 1. Legg trær og berg rett inn i `ting`, for `NyTing` kaller `Oppdater` hver gang.
- Fjern dobbel utregning av veier, og sørg for at `Oppdater` ikke går over hele kartet når bare én ting endres.
- **Ferdig når:** regelprøvene også går uten feil på det store kartet, og tiden per tikk er målt før og etter.

### R4: spis først
- Folk avbryter ikke et arbeid for å spise. Et fiskekast om vinteren tar 440 tikk, og den som er kald, jobber i halv fart og blir sulten dobbelt så fort. Da kan noen bli helt sultne med mat på lageret. Balanseteamet har regnet det ut, men ikke gjenskapt det.
- Lag først en prøve som viser det. La så den som er under `SULT_SPISER`, avbryte og spise når det finnes mat å nå. Arbeid som er gjort på en ting, skal ikke gå tapt hvis det kan unngås, og ingen skal bli gående fram og tilbake.
- **Ferdig når:** den nye prøven og alle de gamle går uten feil.

### B3: bakkebilder
- Lag `Verktoy/bakke.js`, som tegner `bakke_skog.png`, `bakke_eng.png`, `bakke_fjell.png`, `bakke_myr.png` og `bakke_vann.png`, hver på 512 x 512 piksler, altså 16 ruter. De skal kunne gjentas uten synlige skjøter. Lag også en vinterutgave av hver, med `_v` til slutt.
- Samme penselstrøk og farger som `bakke.png` i dag. Ikke endre `bakke.png` eller `skog.js`.
- Mathias har ikke svart på forslaget om roligere gress. Hold mønsteret i én funksjon, så det er lett å bytte senere.
- Hvert biom skal ha sin egen palett, så man ser forskjell fra langt unna. Fjellet er grå stein uten snø om sommeren, ellers ser det ut som vinter hele året.
- **Ferdig når:** pull requesten viser hvert bilde gjentatt 3 x 3, og et eksempel på overgangen mellom to biomer.

### B4: det store kartet på skjermen
- Bakkebildene fra B3 må ha `TA_Wrap` i `Pensel.cpp` for å kunne gjentas. Oppskriften på strand og overganger står nederst i `Verktoy/bakke.js`.
- `KANT` i `Spill.h` sier hvor mange ruter skog som tegnes utenfor kartet, og kameraet stopper der. Sørg for at vannet passer med reglene også utenfor kartkanten; i dag synes en stripe strand øverst og nederst.
- Tegn bakken etter biom med myke overganger, og bytt til vinterbildene om vinteren. Bytt til `NyVerden` i nytt spill.
- Lag oversiktskartet og hjemtasten. Selvtesten har faste steder på det gamle kartet og må finne startstedet selv.
- **Ferdig når:** selvtesten går uten feil på det store kartet og holder kravet om 17 ms per bilde, med bilde av hvert biom.

## Venter på Mathias

- Tørkestativ for mat. Forslaget er lite å se til, men gir en ny bygning, en ny vare og mat som blir dårlig. Det gjør vinteren vanskeligere, så Mathias bør velge det i panelet.
- De store forslagene i panelet, også roligere gress, tråkkede stier og hus med særpreg.
- Skogen vokser ikke tilbake når den er hogd. Balanseteamet foreslår planting av trær før bygda blir stor. Det haster ikke, for det er omtrent 3400 ved i dalen, og det store kartet får mer.

### E1: barna plukker bær og sopp
- Lite forslag fra idéteamet, innenfor par og barn. Barn som leker, finner av og til litt mat og tar den med hjem. Det er ikke en jobb, og barna kan fortsatt ikke få oppgaver.
- Maten telles i `laget` og er så liten at vinteren ikke blir lettere. Balanseteamet setter tallet. Ingen bær om vinteren.
- **Ferdig når:** regelprøvene går uten feil, og selvtesten viser et barn som plukker.

## Valg som er tatt i planen

Mathias kan endre alle disse senere:

- Året er 12 dager, og vinteren er 3 av dem. Det kommer fra den tidligere planen.
- Folk som sulter eller fryser lenge, drar. De dør ikke.
- To voksne kan bli par uansett kjønn, og alle par kan få barn.
- Et barn blir voksent etter 12 dager, altså ett år. Balanseteamet kan justere det.
- Det store kartet er 144 x 102 ruter, med skog, eng, fjell og myr først. Biomene gir ulike råvarer og plass, men ingen nye regler eller varer ennå.
- Kartet kommer på skjermen sist, så vinteren og familiene ikke blir forsinket.
- Ingen dør av alder. Det er ikke bestilt.
