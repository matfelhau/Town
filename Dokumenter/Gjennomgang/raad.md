# C227 – Kommer rådene om mat og skog tidsnok?

Prøvd på `c1202333`. **To dager holdt for å få i gang fiske på frø 1. Den som allerede hadde under tre dagers mat, fikk likevel ingen egen vintermelding.** Skogvarselet kunne utebli hele høsten med null hogstklare trær.

Jeg kjørte reglene i C++20 med Clang 20. For meldingen på skjermen brukte jeg vilkåret i [Rasjonflate.cpp, linje 14](../../Source/Gardsspill/Rasjonflate.cpp#L14) med forrige verdi av `bSparte`. Jeg prøvde ikke visningen i Unreal. For skogen telte jeg faktiske `Hendelse::Nytt` med tekst som begynner med «The forest is running out», separat fra svaret fra `Skogvarsel()`.

## 1. Vintermeldingen uteblir ved størst mangel

Bruk `NyDal(1)` på vanlig med fire voksne og fulle porsjoner. Sett lagerets kål til tallet i tabellen med `GiVarer(lager, KAAL, antall - g.Mat())`. Sett `tikk = 7 * DOGN - 1`, les rådet, kjør én `Tikk()` og les på nytt. Dag 8 begynner med fem døgn igjen til vår.

| Måltider | Hele døgn med mat | Spar dag 7 | Spar dag 8 | Ny vintermelding dag 8 |
|---:|---:|:---:|:---:|:---:|
| 28 | 2 | ja | ja | nei |
| 36 | 3 | nei | ja | ja |
| 59 | 4 | nei | ja | ja |
| 60 | 5 | nei | nei | nei |

[Rasjon.cpp, linje 44–45](../../Source/Gardsspill/Kjerne/Rasjon.cpp#L44) ber om sparing også utenfor vinteren når maten varer under tre døgn. Skjermen husker denne tilstanden selv om `tilVaar` var null. Dermed mangler overgangen som skulle utløst fiskerådet. Med 28 måltider, lagring på dag 8 og lasting i en ny bygd var rådet det samme. Med en ny skjermtilstand (`bSparte = false`) slo meldingsvilkåret da inn. Det er forskjell på å fortsette med gammel skjermtilstand og å begynne med ny.

**Tid til å handle.** Start på dag 8 med 36 måltider som over. Kjør 10 800 tikk uten andre ordre. Uten fiskere var lageret tomt i 1 947 tikk. Med `jobb = Jobb::Fiske` på de to første fra starten av dag 8 ble det laget 50 fisk. Lageret var aldri tomt, det lå 45 måltider igjen ved vinterstart og sparerådet var borte. Dette er én dal med tilgang på fisk.

## 2. Meldingen sier at maten tar slutt selv når den rekker til våren

På samme frø, begynn med 36 måltider og fulle porsjoner. Sett `tikk = 10 * DOGN` og les rådet. Senk beholdningen til 24 og les igjen. Gjenta på `11 * DOGN` med 36 og deretter 12. Fire voksne trenger 12 om dagen. Med to døgn og 24 måltider, og med ett døgn og 12, kom meldingen om at maten ikke ville rekke til våren. I begge tilfeller var `DagerMat(Full, b) == b.tilVaar`.

Begge matfunnene kan prøves med ett eget vilkår for vintermeldingen. Husk om vinterunderskuddet var der sist, og sammenlign hele døgn med mat direkte med `tilVaar`. Det vanlige sparerådet kan fremdeles bruke tre døgn.

## 3. En tomt uten materialer slår av skogvarselet

Skogprøvene bruker `Start(80,60)` med standardfrø 1, vanlig vanskelighet, bål på (40,30), fire `NyFolk` på (36–39,33) og lager 3 × 2 på (30,24) med 140 kål. Ingen jobber, trær, ved eller stein. Behovet var 12 ved per natt i tre netter.

`Skogvarsel()` ba først om en hytte. Kall `Bygg(Slag::Skogvokterhytte,18,16)`. Varselet ble straks tomt. Etter 22 802 tikk sto fortsatt én tomt, null ferdige hytter og ingen melding. `Fjern(id)` fikk straks rådet tilbake i kjernen, men neste melding kom ved tikk 33 600. [Skogvarsel.cpp, linje 16–17](../../Source/Gardsspill/Kjerne/Skogvarsel.cpp#L16) godskriver også en ubemannet tomt 200 ved per vinter. Å unngå flere byggeordre er rimelig. En fastlåst tomt trenger heller et råd om det som mangler.

## 4. Nyplantet skog skjuler at det ikke finnes ved til denne vinteren

Bruk samme oppsett uten hyttetomt. Sett 36 `Slag::Plante` på (17–52,8) med `NyTing`, sett `tikk = 6 * DOGN` og kjør tre døgn. Varselet var tomt både ved starten av høsten og på dag 10. Ved vinterstart var det fremdeles 36 planter, null trær og null ved.

[Skogvarsel.cpp, linje 19](../../Source/Gardsspill/Kjerne/Skogvarsel.cpp#L19) teller 36 × 4 = 144 ved, akkurat fire vintre. Veksten trenger ni døgn utenom vinteren ([Bygd.cpp, linje 1007](../../Source/Gardsspill/Kjerne/Bygd.cpp#L1007)). De 16 200 tikkene fra høststart er bare en tredel av dette. En hytte alene redder heller ikke den første vinteren her. Skillet mellom langsiktig skog og ved som faktisk kan hogges før vinteren bør komme fram i rådet.

## 5. Første vår hoppes over

Kjør det samme tomme skogkartet fra tikk 0 uten tomt eller planter i 12 døgn. `Skogvarsel()` ga utslag straks, men meldingene kom bare på tikk 17 400 og 33 600 (første sommerdag og første høstdag). [Livsgang.cpp, linje 175](../../Source/Gardsspill/Kjerne/Livsgang.cpp#L175) krever ny årstid. `Tid(0)` og `Tid(1)` blir begge vår. Første melding ga dermed bare 31 200 tikk til vinteren, mot 48 600 tikk vekst selv om noen hadde plantet med én gang.

## Kontroller

- På frø 1 lå starten av vinterrådet på dag 9, 8 og 6 for rolig, vanlig og hard. Det var henholdsvis fire, fem og sju døgn til vår, alltid to til vinteren.
- Ved overgangen til dag 8 med 45 måltider satte jeg siste voksnes `liv.sult = livslop::KRITISK`, `sult = 0`, `doegn.sulten = DOGN` og `doegn.maaltider = 0`. Etter samme tikk var det én grav og tre voksne. Rådet brukte straks tre voksne. 45 måltider var nok til fem døgn, så ingen advarsel.
- Alle 15 filene `Tester/lagringer/GARD2.txt` til `GARD16.txt` lot seg laste. Sett tiden til dag 8 som over, lagre og last igjen. Alle hadde 24 måltider, fem døgn til vår, spareråd og skogvarsel. Begge rådene var like før og etter ny lasting.
