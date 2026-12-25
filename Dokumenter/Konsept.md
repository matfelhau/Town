# Clockwork Acres: konsept

**Valgt idé:** Clockwork Acres. Den bygges nå. Navnet er en arbeidstittel, og vi har ikke sjekket om det er ledig.

Felles for alle ideene: pikselstilen fra Card Wardens, spilltekst på engelsk, klikk på folk, dra bygninger, få knapper og ingen kort. Fiender, dyr og flere biomer er ønsket av brukeren, se [Status.md](Status.md).

## Spillet i korte trekk

Fire folk blir satt av om natten og våkner rundt et bål i en tykk skog. De må rydde plass og bygge en by. Du er ingen figur selv, men styrer bygda ovenfra: du drar folk til oppgaver og plasserer hus, jorder og maskiner. Resten gjør de selv.

1. **Dag 1:** Ida, Bo, Ned og Ada har bål, litt mat og 10 ved. De må ha tak over hodet og mat før vinteren.
2. **De første årene:** Hogg, dyrk, fisk og bygg. Nye folk kommer til brua. Du velger hvem som får bli, og de trenger et sted å bo.
3. **Familier:** To voksne som trives sammen og har eget hus, kan få barn. Barna arver utseende og egenskaper, leker, følger etter en voksen de liker, og velger yrke når de blir store.
4. **Generasjoner:** Folk blir eldre, jobber roligere og lærer bort det de kan. Til slutt dør de, og bygda minnes dem.
5. **Automatisering (venter til folk og oppgaver sitter):** Under eføyen står et gammelt urverkstårn. Når det repareres, kan bygda lage renner, vannhjul og urverkshjelpere, matet av ved, malm og kull.

**Mål:** Få den gamle klokken til å gå igjen, og få en bygd som klarer seg over flere generasjoner.

**Balansen:** Flere folk trenger mer mat, ved og hus. Maskiner sparer arbeid, men sliter på jorda og lager støy.

**Tapt:** Mangler det mat eller varme, blir folk syke og flytter eller dør. Spillet varsler i god tid.

## Folkene

- **Gi oppgaver:** Klikk på en person og velg jobben fra ikonene, eller klikk rett på et tre, et jorde, en stein eller et lager. Da blir det hovedjobben.
- **Flere jobber:** Hver person har opptil tre jobber i rekkefølge. Er den første umulig, tar de neste.
- **Jobbene:** dyrke, hogge og plante trær, bære, gruve, fiske, sanke, stelle dyr, bygge og reparere, lage mat.
- **Nok er nok:** «Keep 50 wood» gjør at de stopper når lageret har nok, så skogen ikke tømmes.
- **Øvelse:** Alle kan gjøre alt, men de blir raskere i det de gjør ofte.
- **Synlig:** De viser alltid hva de gjør, eller hvorfor de står fast, som «No seeds» eller «Chest full».
- **De henger sammen med maskinene:** ved blir kull, malm og kull blir tannhjul, fisk blir mat og gjødsel.

### Personlighetene

Ida, Bo, Ned og Ada er de fire første. Mira kommer senere. Hver person har egen kropp, eget ansikt, egne replikker og én egenskap som merkes i spillet. Egenskapen gjør dem raskere, tregere eller annerledes, men hindrer dem aldri i å jobbe.

| Hvem | Slik er de | I spillet |
| --- | --- | --- |
| **Ida** | Sterk og stolt. Tar aldri to turer. «Two trips? Never!» | Bærer mye mer enn andre |
| **Bo** | Svær, snill tømmerhogger med en fugl på skulderen. «Sorry, tree.» | Hogger raskt og planter alltid nytt tre |
| **Ned** | Nervøs nybegynner med digre briller. «It hates me!» | Lærer dobbelt så fort, men jobber tregere nær maskiner |
| **Ada** | Gretten gammel sjømann som vil ha ro. «Shh. Fish.» | Best på fiske, tregere når det er mange rundt |
| **Mira** | Sotete gruvearbeider som ler høyt. «SHINY!» | Finner av og til ekstra malm |

### Regler som gjør at de fungerer

- En oppgave har alltid samme oppskrift: finn mål, sett det av, hent varer, gå, arbeid, lever. En ny jobb er data, ikke spesialkode.
- To personer tar aldri samme oppgave.
- Blir veien stengt eller målet borte, legger de varene trygt fra seg og tar neste oppgave.
- Det som er satt av, regnes ut fra planene deres. Derfor kan ingenting bli stående som opptatt etter at noen har gitt opp.

### Slik bevises det

Reglene er ren C++ uten grafikk. Automatiske tester spiller mange dager i rask fart med stengte veier, fulle kister, manglende varer og flere arbeidere. Testen feiler hvis:

- noen står uten oppgave når det finnes en de kunne tatt
- noen har en oppgave, men ikke kommer videre
- grunnen de oppgir, ikke stemmer
- to har samme oppgave
- varer forsvinner eller dobles (alt som er laget, minus alt som er brukt, skal være lik alt som finnes)
- et lagret spill går annerledes videre enn det som ikke ble lagret

## De to andre ideene

- **Rootworks:** Fabrikken er levende planter, og ranker frakter varer. Gartnere du ansetter, klipper, vanner og høster. Den visner om vinteren, og du starter med bedre frø. Mål: vekk et dødt kjempetre.
- **Good Habits:** Du lærer dyrene vaner ved å vise dem ruten. Røktere du ansetter, hogger, fisker og gir dyrene mat, og hver røkter passer noen dyr. Mål: få i gang markedet i en forlatt landsby.

## Utseendet

Håndtegnet pikselkunst i 2D med dype farger, glød og myk, fjærende bevegelse. Ingen gammel skjerm-effekt. Trærne har stamme og løvklaser i lag som svaier hver for seg, og lyset slipper inn på bakken når de hogges.

Hva som er laget, prøvd og gjenstår, står i [Status.md](Status.md).
