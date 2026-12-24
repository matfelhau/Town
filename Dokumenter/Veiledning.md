# De første 30 minuttene

**Avvist av Mathias 24. desember:** «Man trenger ikke støttehjul». Modulen `Kjerne/Veiledning.*` blir liggende, men skal ikke kobles inn i spillet.

Hvordan en ny spiller lærer spillet. Planen gjelder normal fart: et døgn er 9 minutter, natten kommer etter 7,5 minutter, og den første vinteren etter 81 minutter.

## Det en ny spiller møter i dag

Tidene er målt med en prøvespiller som følger målene øverst til venstre og ser på skjermen hvert 10. til 60. sekund.

| Minutt | Det som skjer | Det som er uklart |
| --- | --- | --- |
| 0 | Fire folk, ett bål, 10 ved og 16 kål. Målet sier «Click Bo, then click a tree» | Hvem Bo er, og hvilket tre som menes. Den som ikke ser målet, får ingen hjelp |
| 1 | Første ved, og så «Build a Field on open ground» | At ingen dyrker jordet før noen får jobben |
| 2–5 | Jordet får bonde, noen hogger stein | At folk uten jobb ikke gjør noe. At kålen bruker mer enn et døgn |
| 4–7 | Første hus, og den første natten | Hvor mye som mangler på tomten. At natten kan gå fortere |
| 7–13 | Rydd vei til vannet, så Ada kan fiske | Hvilke trær som sperrer |
| 10–54 | Målet er seks folk, og siden vinterlageret | **Her er det stille i nesten tre kvarter.** Ingenting forteller om hytter, bud, kart, utforsking eller fullt lager |
| 13–18 | Den som ikke har ordnet mat, er tom etter 13 minutter, og alle sulter etter 18 | At det haster før noen sulter |
| 54–81 | Høst: «Store food and wood for winter» | Lite. Vinterpanelet sier hva som mangler |

I tillegg står navnene Bo, Ned, Ida og Ada fast i målene. Når folkene lages av reglene (A2), finnes de ikke lenger, og da må målene bruke noen som faktisk bor der.

## Slik skal det læres

- Målene øverst til venstre er fortsatt veien gjennom spillet. Tipsene fyller hullene.
- Ett kort tips om gangen, og bare når det trengs. Det forsvinner når spilleren gjør det, når det ikke gjelder lenger, eller etter 40 sekunder.
- Tipsene sier hva spilleren kan gjøre, med navn på en som bor der.
- Den som alt kan det, får ikke tipset. Tips om det helt første kommer aldri etter de første dagene.
- Et tips om noe som er galt, kommer høyst to ganger, på hver sin dag. Alle andre kommer én gang.
- Sier målet det samme, venter tipset tre ganger så lenge.
- Tipsene kan slås av i menyen, og hvert tips kan lukkes med krysset.

## Tipsene

| Når | Teksten |
| --- | --- |
| Ingen er valgt | Click a person to see what they can do |
| Ingen har jobb | Pick a job, or click a tree, a rock or a field |
| Ikke noe er bygget | Open Build and place a field on open ground |
| Kameraet er ikke flyttet | Move with WASD and zoom with the mouse wheel |
| Jorde uten bonde | The field needs a farmer. Click someone, then the field |
| Tomt uten byggmester | The site needs a builder. Click someone, then the site |
| Tomten mangler varer, og ingen skaffer dem | The site needs 6 more stone. Click someone, then a rock |
| Trær sperrer veien til vannet | Trees block the way to the water. Chop a path for Ada |
| Mat til under to dager, og ingen skaffer mat | Only 12 food left. Let someone fish or farm |
| Bare kål, og snart tomt | Cabbage takes more than a day. Let someone fish until then |
| Noen har stått uten jobb i et minutt | Ned has no job. Click to choose one |
| Fire hauger på bakken | Goods lie on the ground. A courier brings them in |
| Fullt lager | No room for more wood. Give Ida a new job or build storage |
| Første natt | People sleep at night. Use the arrows by the day to go faster |
| Dag 2, nok mat, ingen ledig seng | New people come when there is a free bed. Build a house |
| Dag 2, nok mat og ved | A hut in the forest gives berries. Look under Food in Build |
| Full hytte uten bud | The hut is full. A courier can bring the berries home |
| Dag 3, nok mat | Press M to see the map |
| Dag 3, mat til to dager | Beyond the fog is new land. Send an explorer |
| Høst, og for lite på lager | Winter comes in 3 days. Store 20 more food and 14 more wood |
| Vinter, og noen har en jobb som må vente | Nothing grows in winter. Bo can fish or chop wood |

## Koblingen

`Kjerne/Veiledning.*` er ferdig og prøvd, men ikke koblet inn. Den leser `Bygd` og endrer aldri noe i den, så lagringen av bygda er uendret.

- `ASkog` får et felt `veiledning::Veileder`. Kall `Folg(Bygd, Dt)` hvert bilde med sekunder på klokka, og 0 i pause, på forsiden og mens menyen er åpen.
- Si fra med `Gjorde(...)` når spilleren velger noen, flytter kameraet, bytter fart, åpner byggemenyen eller åpner kartet.
- `Naa()` er det som skal stå på skjermen, eller `nullptr`. `haster` gir rød strek i stedet for gul. `folk` og `ting` er hvem og hva det gjelder, og kan brukes av de nummererte merkene i `mal-peker`.
- Tipset står under målet øverst til venstre, og krysset kaller `Lukk()`. Med statistikkikonet ved siden av målet må plassen sjekkes i spillet.
- Menyen får «Tips: On/Off» (`paa`) og kan ha «Show tips again» (`Glem()`).
- Det spilleren har lært, lagres med `Skriv` og `Les` i en egen fil, for eksempel `tips.txt` ved siden av `lyd.txt`. Det følger spilleren, ikke bygda.
- Endres en tast eller et navn på skjermen, må teksten her følge med: WASD, M, Build, Food.
- Tipset om hytta sier «Look under Food in Build». Sankerhytta må stå i byggemenyen før tipsene kobles inn.
