# C228. Frokost, skole og vakt når bygda våkner

På `c1202333` mistet ingen en hel frokost, skoledag eller vakt i prøven. Alle 578 observerte sovende i den vanlige versjonen våknet på første mulige tikk eller inntil ni tikk senere. **Vaktlengden kunne endre seg mer enn ni tikk.**

## Kortere vakt på frø 8

Når én døde og én dro i samme tikk, holdt vakt 3148 vakt i 667 av nattens 900 tikk med spredt oppvåkning, mot 744 i kontrollen. Det er 77 tikk mindre. Dette var det største utslaget i de 40 parene av vakter. Uten dødsfallet og utflyttingen gikk utslaget på samme frø motsatt vei, 756 mot 725. En annen vakt, 3841 på frø 7 uten bortfall, fikk 872 mot 832.

Forskjellen gjelder summen av alle tikk på post. Vaktene våkner tidligst ved tikk 1500 og natten begynner ved 4500. Den forkortede vakten skyldes derfor ikke at vakten sov 77 tikk for lenge. Forsøket skiller ikke mellom senere forskjeller i valg av oppgave, pauser og veien til posten.

## Ti frø i hver variant

| Oppvåkning | Bortfall | Våken innen ti tikk | Frokost før skolen | Siste frokost, tikk | Tilstrekkelig skoletid | På vakt | Tikk på post i alt |
|---|---|---:|---:|---:|---:|---:|---:|
| Spredt | Ingen | 299/299 | 279/279 | 297 | 59/59 | 20/20 | 15 917 |
| Samlet | Ingen | 299/299 | 279/279 | 295 | 59/59 | 20/20 | 15 984 |
| Spredt | To | 279/279 | 259/259 | 297 | 59/59 | 20/20 | 15 857 |
| Samlet | To | 279/279 | 259/259 | 295 | 59/59 | 20/20 | 16 000 |

Skolen åpner ved tikk 450. På frø 7 kom siste frokost ved 297 med spredning, altså 153 tikk før åpning. Tallet gjelder en bygd med fulle lagre. Det sier ikke hva som skjer ved matmangel eller uvanlig lang skolevei.

## Gjenskaping

1. Bruk frø 1 til 10 med `Juks::Lag(g, Juks::Oppsett::Stor, fro, 3)`. Frø 6 ga 29 folk, de andre 30. Sett skolen som i `Skolen` i `Tester/skoledag_test.cpp`. Velg `g.folk[0]` til lærer, sett alderen til alle barna til 10 og kall `VelgDag(id, skole::Vil::Skole)`. Gi `g.folk[1]` og `g.folk[2]` jobb som vakt.
2. Spill til `g.tikk == DOGN - 1`. Sett mettheten til 5000 for alle unntatt vaktene, som får `tall::METT`. Spill 5400 tikk, fra daggry til rett før neste morgen. Tøm hendelser etter hvert tikk. Tikk 0 i tabellen er daggry.
3. Gjenta med bortfall. Rett etter tikk 4, ta vare på id-ene i `g.folk[8]` og `g.folk[10]` før listen endres. Kall `Juks::Do(g, a, person::Dodsfall::Alder)` og deretter `Juks::Fjern(g, b)`. Ta disse to ut av tellingen.
4. For begge serier, kjør også med en lokal kopi av `Bygd.cpp` der bare `Oppe(f) && (folk.size() < 25 || (tikk + f.id) % 10 == 0)` på linje 716 er byttet med `Oppe(f)`. Kontrollens største forsinkelse var null.

Mål oppvåkning fra første tillatte tikk for den enkelte, som i `Vakthold.cpp` linje 14. Vanlige sovende hadde `Gjor::Sov`, null i `plan.igjen`, tom bane og ingen steg før daggry. For voksne gjelder `person::Arbeidstid(f.person).start` og for barn 0. For vaktene ble søvnen lest ved tikk 1499. Tell første tikk ute av søvnplanen. Tell frokost når `doegn.maaltider` er positiv før tikk 450, uten vaktene som har en annen døgnrytme. Bruk minst 506 tikk i `skoledag.tid` for elevene etter regelen i `Skoledag.cpp`. Tell vakttikk bare om natten med påbegynt `Gjor::Arbeid` og `plan.jobb == Jobb::Vakt`.

## Lagring og omfang

I alle 40 kjøringer ble bygda lagret etter tikk 4, etter eventuelt bortfall. En ny bygd lastet lagringen og gikk ved siden av originalen. Lagrede tekster var identiske ved tikk 5, 10, 1505 og 5399 i alle par. `GARD12-tomt` og `GARD15` kunne lastes, gå 12 tikk og lagres og lastes på nytt uten endring.

Kjørt med Clang C++20 på Windows, én kjerne og laveste prioritet. Prøvekoden og kontrollkopien lå i en midlertidig mappe. Bare rapporten er lagt til. Unreal og skjermen er ikke prøvd.
