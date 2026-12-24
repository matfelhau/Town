# Stilguide for skjermene

Alt spilleren ser av paneler, knapper og varsler, skal se ut og virke som ett spill. Les dette før du lager eller endrer en skjerm. Fargene, gruppene og jobbene står i `Source/Gardsspill/Tegnehjelp.h`. Bruk navnene derfra, og skriv ikke fargekoder inn på nytt.

Navn i `kode` etter **godkjent** er forslag Mathias har godkjent i idékontrollpanelet. Der ligger det bilder av hvordan det skal se ut.

Statistikken, forsidemenyen og F2 og F3 er laget, men ikke alle er på samlegrenen ennå. Guiden gjelder dem også.

## Fire regler

1. **Vis lite, og la spilleren åpne resten.** Bare varer, dag, fart, mål og varsler står fast på skjermen. Alt annet ligger i et panel.
2. **Ett panel om gangen.** Å åpne et nytt lukker det forrige. Et nytt panel får en plass i `EPanel`.
3. **Samme ting ser lik ut overalt.** En jobb, en vare eller en person har samme ikon, navn og farge på alle skjermer.
4. **Farge er aldri den eneste forskjellen.** Ha alltid et ikon, et ord eller et tall i tillegg.

## Farger

| Bruk | Farge |
|---|---|
| Bakgrunn i paneler og linjer | `Morkt` 0x18213f |
| Knapper, rader og felter | `Panelfarge` 0x2b3d68, under musa 0x3a4f86 |
| Valgt fane, åpen knapp, tittel | `Gull` 0xffc83d, med `Morkt` tekst på gull bakgrunn |
| Vanlig tekst | `Krem` 0xfff6dc |
| Svak tekst og hjelpetekst | 0x8f9cc4 |
| Skillelinjer | 0x3a4a78 |
| Bra / dårlig, som tekst | 0x8ff0b4 / 0xff8a7c |
| Fare, som varsel eller kant | `Rodt` 0xf4554a |
| Knapp som sletter noe | 0xb23a34, under musa 0xd84a40 |

Hvor tett bakgrunnen er: linjer 0.88, varsler 0.92, paneler 0.94, menyer 1.0. Bare kartet og menyene gjør spillet bak mørkere (0.55 til 0.6).

**Gruppene** har samme farge i folkelisten, jobbpanelet, byggemenyen, på portretter og på kartet:

| Gruppe | Farge |
|---|---|
| Food | 0x3fbf7a |
| Materials, og Storage i byggemenyen | 0xe0833a |
| Building & crafts, og Crafts i byggemenyen | 0xc76bd0 |
| Safety & travel, og Safety i byggemenyen | 0x4da6ee |
| Homes, bare i byggemenyen | 0xf0786a |

Gruppefargen er en strek, en prikk eller en overskrift. Den viser aldri hva som er valgt; det gjør gull. Linjene i grafer har egne farger i fast rekkefølge, som også er valgt med tanke på fargeblinde: 0x338ced, 0xe76624, 0x00a888, 0xd28e05, 0xe24d8b, 0x0aac23, 0x9887ef, 0xeb6263.

## Oppbygning av et panel

- Toppen er lik i alle paneler (**godkjent**, `like-paneler`): navnet i gull til venstre, så fanene, så hjelpetekst, hurtigtast og × til høyre. Bruk `Paneltopp`, `Tegnfane` og `Kryss`.
- Høyst fem faner. Trengs det flere, legg valg under fanen (**godkjent**, `faerre-faner-i-statistikken`).
- Tekst om det musa peker på, skal ikke dekke raden ved siden av. Legg den i toppen, eller i et fast felt i panelet.
- Tomme grupper og låste ting vises ikke, eller vises svakt med én setning om hva som mangler.

**Plasser:** varer og mål øverst til venstre, tid og vinterlager øverst til høyre, folk nederst til venstre, verktøyene og bygging nederst til høyre, varsler øverst i midten. Knapper til store skjermer (Statistics, Map, What happened) står ved siden av varene. En ny får neste plass med `Radknapp`, og viser navn og tast under musa.

## Avstander og skrift

- Skjermen er 540 enheter høy, uansett skjermstørrelse. Bredden varierer, så regn fra kantene. 960 er vanlig.
- 12 fra kanten av skjermen (`MARG`), 4 mellom knapper (`MELLOM`), 8 mellom grupper.
- Store knapper er 40 x 44, faner 18 høye, rader 24 til 29 høye. Ingenting man skal klikke på, er lavere enn 18.
- Skriftstørrelse 1 brukes nesten overalt. Størrelse 2 er bare for titler i menyer. Ikke bruk størrelser imellom til ny tekst; pikslene blir ujevne.
- Bruk gull, ikke størrelse, for å løfte fram noe.

## Knapper

- Fire tilstander: vanlig, under musa (lysere), valgt (gull) og av (svak, og den sier hvorfor når man peker).
- Ikon og ord sammen på store knapper. Bare ikon er greit når navnet og tasten vises under musa.
- Det som ikke kan angres, spør i samme rad: en rød «Yes, delete» og en vanlig «No, keep it». Ikke bruk et eget vindu.
- Folk klikkes på. De dras aldri.

## Musepekeren

- Ni figurer i `Verktoy/pekere.js`, valgt i `FPeker::Velg()` (`Peker.cpp`): pil til vanlig, hånd over folk og alt som kan klikkes, øks over trær, hakke over berg, fiskestang over vann, kikkert i tåken, hammer og rødt kryss når noe bygges, og gripende hånd når kartet dras.
- Øks, hakke, fiskestang og kikkert vises bare når en voksen er valgt og et klikk gir jobben. Ellers er pekeren en pil.
- Alle figurene har samme gule farge (`FARGE` i `pekere.js`), valgt av Mathias. Bare krysset er rødt. Den brede mørke kanten gjør at de synes på sand, høst og snø, og den tynne lyse ytterst gjør det samme mot natt og mørke paneler.
- Størrelsen er omtrent halvannen gang den vanlige pekeren i Windows, 26 til 33 piksler uten kantene, og følger aldri vinduet eller grensesnittet. Bare skaleringen Windows oppgir, teller (`FPeker::Storrelse`), i hele tall. «Mouse pointer» under Settings gir Normal eller Large, og valget ligger i `pointer.txt`.
- Nye knapper og paneler må med i `FPeker::Knapp()`, ellers blir pekeren en pil der. Menyen og testpanelet svarer selv, med `Pekes()`.
- Windows tegner pekeren, så den er aldri med på skjermbilder. `-Peker` til `Tester/uekte/Kjor.cpp` tegner den på bildene uten Unreal.

## Ikoner

- Piksler i spillets egen stil, fra arkene i `Content/`. Ikke tegn av andre spill, og ikke bruk emoji.
- Finnes ikonet, bruk det samme. Jobbene har sitt i `Yrker`, varene i `Varefigur`, bygningene i `Byggverk`.
- Et portrett er alltid personens eget ansikt. Merket i hjørnet viser jobben.

## Tekst

- Engelsk, enkle ord, korte setninger. Stor bokstav bare først: «Winter in 5 days». Ordliste og tone står i [Sprak.md](Sprak.md).
- Ikke hold spilleren i hånda. Mathias svarte «Man trenger ikke støttehjul» på et forslag om tips, og nei til velkomstkort og årstidskort.
- Si hva spilleren kan gjøre: «Fish or harvest 13 food today», ikke bare «Food low».
- Ett ord betyr én ting. `Free` er en person uten jobb. Det som ikke koster noe, heter `No cost`.

## Hurtigtaster

| Tast | Gjør |
|---|---|
| WASD, piltaster | Flytter kameraet |
| Musehjul | Zoomer, eller ruller i et panel |
| Mellomrom | Pause |
| M | Kart |
| N | Det som har skjedd |
| P | Statistikk |
| O | Byoversikten |
| T | Andre byer |
| H, Home | Hjem til bygda |
| Shift | Sett ned flere på rad, eller velg flere folk (klikk, eller dra en firkant) |
| Esc | Ett steg tilbake, se under |
| F1, F2, F3 | Utviklerverktøy, feilrapport, målinger. Ikke bruk dem til noe annet |
| Alt | Navn og jobb over alle, så lenge den holdes |
| 1 til 7 | Verktøyene: Select, Cut, Mine, Field, Wall, Gate, Remove. Samme tast legger verktøyet bort |
| F | Følg den valgte personen, eller slutt å følge |
| J, B | Folkelisten og byggemenyen. J virker når bygda er stor nok til å ha en liste |

Trenger en ny skjerm en tast, legg den inn i tabellen i samme pull request. En tast skal alltid kunne byttes med en knapp på skjermen.

## Hva som lukker et panel

- **Esc** går ett steg tilbake: først kartet, så det du holder på å bygge eller dra, så verktøyet, så valgt person, så åpent panel. Er ingenting åpent, kommer pausemenyen.
- **Høyreklikk** avbryter eller lukker, og er «Back» i menyer.
- **Et klikk utenfor** lukker panelet.
- **Samme tast eller knapp** som åpnet det, lukker det.
- **×** øverst til høyre (**godkjent**, `like-paneler`).

Et klikk på et panel skal aldri gå gjennom til bygda bak.

## Varsler

- Rødt er fare for liv. Gult er noe som bør gjøres. Vanlig kant er nyheter.
- Et varsel sier hvem og hva: «Rosa is starving». Portrettet eller ikonet står først, og de røde har rød kant.
- Varsler ligger over alle paneler og kartet, mellom varene og dagen når det er plass. Like varsler slås sammen: «Rosa and 2 others are starving». Dødsfall slås aldri sammen. Alt ligger i `Meldingsflate.cpp`.
- Saker med frist, som et krav fra en annen by, står som en lapp under dagen øverst til høyre til spilleren svarer. Høyst tre, farene først, og et klikk åpner saken. De ligger i `Sakflate.cpp`. Et klikk på en beskjed går dit den gjelder, og åpner personen eller det som står der. Gi derfor alltid `FMelding` en person eller et sted når det finnes. Den som trenger hjelp utenfor bildet, får et ansikt i kanten.
- Det som varer, hører hjemme i panelet eller på personen. Varsler er for det som nettopp skjedde.
- Høyst tre om gangen. Fare går foran nyheter.

## Én side om hver person

Jobb, behov, venner og livshistorie samles i ett personkort med faner, ikke i hvert sitt vindu. Vis få og tydelige behov, og bruk varselfarge bare når noe er galt. Kortet ligger i `Personkort.cpp`.

## Før du leverer en ny skjerm

- [ ] Fargene kommer fra `Tegnehjelp.h`, og valgt er gull
- [ ] Den har navn, og Esc, høyreklikk og klikk utenfor lukker den
- [ ] Den kan åpnes med en knapp, ikke bare en tast
- [ ] Varsler synes mens den er åpen
- [ ] Teksten er på engelsk og får plass på 960 enheters bredde
- [ ] Lange lister kan rulles, også med 100 folk
- [ ] Bilde av skjermen er med i pull requesten
