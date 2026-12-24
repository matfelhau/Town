# C229 – Vakt ved stengt post

Prøvd på `c1202333` med Clang 20 og C++20 uten Unreal. **Den frie vakten holdt vakt der den sto. En vakt knyttet til et utilgjengelig tårn sto uten plan i alle nattens 900 tikk.** Ulvene oppfattet fortsatt personen som vakt.

## 1. Tårnvakten får aldri en reservepost

| Oppsett | Tikk med vaktplan | Av disse i gang | Tikk med lys i tårnet | Tikk med ulv ute |
|---|---:|---:|---:|---:|
| Fri vakt, åpent | 874 | 828 | – | 0 |
| Åpent tårn | 874 | 836 | 836 | 0 |
| Tårn bak mur | 0 | 0 | 0 | 0 |
| Fri vakt, lager og bål bak mur | 803 | 803 | – | 0 |
| Samme, med ulver | 803 | 803 | – | 62 |
| Tårn bak mur, med ulver | 0 | 0 | 0 | 261 |

[Arbeidsplass.cpp, linje 67](../../Source/Gardsspill/Kjerne/Arbeidsplass.cpp#L67) sender den ansatte til `VelgVakt` med tårnet. [Vakthold.cpp, linje 56](../../Source/Gardsspill/Kjerne/Vakthold.cpp#L56) returnerer med en gang hvis `Naa` ikke finner en vei. Valget av egen rute på linje 68 gjelder dermed bare frie vakter. En eventuell reservepost må være uten tårnets id som mål, ellers kan [Lyser](../../Source/Gardsspill/Kjerne/Vakthold.cpp#L17) gi lys i et tomt tårn.

I begge prøvene med sperret lager og bål kom den første vaktplanen 72 tikk etter nattens start. Vakten sto da på (33,18) og fikk nettopp (33,18) som post. I alle 803 tikk med vaktplan var målruten lik ruten personen sto på.

Begge nettene med ulv fikk varsel, ingen mat ble tatt og ingen vakt sov. [Ulvenatt](../../Source/Gardsspill/Kjerne/Vakthold.cpp#L41) tildeler rollen etter `jobb` selv uten vaktplan. Dette viser at den manglende planen ikke fjerner hele vernet. Kartene er forskjellige, så de 62 og 261 tikkene kan ikke brukes til å måle effekten av reservepost alene.

### Gjenskaping

Bruk `Start(70,50)` med standardfrø 1. Som i [vakthold_test.cpp](../../Tester/vakthold_test.cpp) plasseres bål på (40,25), lager 3 × 2 på (30,16) med 140 kål og 140 ved og seks voksne med navn F0–F5 på (38 + i % 5, 27 + i / 5). Sett `tikk = 7 * DOGN + NATT - 1`, `ulver.netter = 1` og `fare = 0` eller 1000 for nettene med ulv.

- Fri vakt får `GiJobb(id, Jobb::Vakt)`. Når postene skal sperres, flytt alle seks personene seks ruter sørover ved å øke både y og ty med seks. Sett mur langs ytterkanten av rektanglene (28,14)–(34,19) og (34,20)–(46,30).
- Tårnvakten får `GiOppgave(id,35,16)` etter at et tårn 2 × 2 er satt der. Steng det deretter ved å sette mur langs ytterkanten av (33,14)–(38,19).
- Lag murene med `NyTing(Slag::Mur,x,y)` for å tvinge fram stengt vei. Dette prøver situasjonen etter sperring. Jeg har ikke undersøkt om spilleren får bygge hele ringen i vanlig spill.
- Kjør 900 tikk. Tell `plan.jobb == Jobb::Vakt`, deretter også `plan.begynt`, samt `Lyser` på tårnet og `ulver.ute`. Lagre etter 150 tikk og følg en innlastet kopi parallelt. Alle seks par ga identisk lagring ved nattens slutt.

## Angrep og ulver samtidig

`NyVerden(fro,41)`, frø 1–4. Legg til fire voksne med `Juks::NyVoksen(g,i%2,false,0,0)`, gi første person vaktjobb og sett `tikk = 6 * DOGN - 1`, `ulver.netter = 1`, `fare = 1000`. Bestill `Juks::Angrep(g,8,true)` og kjør ett tikk. Flytt så klokken `NATT - 1` tikk fram uten å avslutte slaget og kjør ett tikk. Det tvinger fram samtidig skumring og angrep. Lagre her og følg 900 tikk videre.

Ulver og slag var aktive samtidig i henholdsvis 764, 827, 517 og 529 tikk. **Ingen endring i ulvetilstanden i noen av disse 2 637 tikkene.** [Bygd.cpp, linje 1042](../../Source/Gardsspill/Kjerne/Bygd.cpp#L1042) venter med ulvene til slaget er over. Ulvene var fortsatt ute i 136, 73, 362 og 371 tikk etterpå. Vakten overlevde på frø 1 og 3 og var borte på 2 og 4. Alle fire lagringene ble like med og uten mellomlasting.

## Dødsfall og gamle lagringer

- Bruk åpent kart med fri vakt som i første rad. På siste tikk før morgenen, med aktiv vaktplan, sett `liv.sult = livslop::KRITISK`, `sult = 0`, `doegn.sulten = DOGN` og `doegn.maaltider = 0` på vakten. Ett tikk senere var vakten borte, én grav registrert og lagringen kunne leses.
- Last `Tester/lagringer/GARD2.txt` til `GARD16.txt` etter tur. Sett `tikk = NATT - 1`, gi første person vaktjobb, kjør 100 tikk, last en kopi og kjør begge i 100 tikk til. Alle 15 hadde vaktplan og ga parvis identisk lagring.
