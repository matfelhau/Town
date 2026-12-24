# Rekkefølgen inn i 0.10

Ingenting her slås sammen før [Status.md](Status.md) sier «0.9 låst». Etter det tas delene ovenfra, én om gangen, med alle fem jobbene grønne. Den som eier delen, fletter den mot samlegrenen når delen over er inne, og retter prøvene den selv gjør røde. Er en del ikke klar når turen kommer, går neste foran.

| Nr. | Del | Eier | Merknad |
|---|---|---|---|
| 1 | PR 388, leveransene fra Codex | plantråden | bare nye filer |
| 2 | PR 329, nesten voksen | folk | |
| 3 | Bunten for 0.10 (bytrinn, avlinger, eierskap, meninger) | lydtråden | Erstatter 283, 285, 287, 293, 297, 298, 301 og 307. Mot a7eed45 ble `folk_test`, `naboskap_test` og `innflytter_test` røde. De rettes av den som eier bunten, før den sendes. I Bygd.h: samlegrenens linjer for Hjemmene og Navnene, og behold FlytterHit |
| 4 | Steinveier og bruer, med PR 331 | gruvetråden og balansetråden | Med ulvebitt på 24 fryser én av åtte bygder i `glemsk_test`. Tallet må ned, eller målingen gjøres om. Prøven skal ikke svekkes. `Bygd::veier` er alt i bruk i 0.9 for folk på reise (PR 412), så steinveiene trenger et annet navn. Slitasjen skal heller ikke telle på steinvei (`Sporbart`) |
| 5 | Prøvene for stier på steinvei | gruvetråden | Stiene selv er i 0.9. `stikobling_test` fra 388 leser det gamle formatet og rettes når 388 går inn |
| 6 | PR 332, lyd til kro og veier, og så kroa | lydtråden og behovstråden | |
| 7 | PR 330, og jobbvalg (hvilke jobber folk liker) | behovstråden | |
| 8 | PR 348, personkort og klikk på hus | personkorttråden | |
| 9 | Byhandel, og så allierte som hjelper i kamp | byertråden | sendes på nytt, 345 er lukket |
| 10 | PR 305 brygge, plass og hustrinn | figurteamet | |
| 11 | Åkeråret og den runde bakken | figurteamet | passer med stiene, se LES.md der |
| 12 | PR 403, frøet til kartet i testpanelet | testpaneltråden | |
| 13 | E8, ferdigheter med bonuser | avtales med behovstråden | `Folk::evne` og `Person::ferdighet` blir ett sett først |
| 14 | Rotter, vinterstorm og brann | balansetråden | |
| 15 | PR 436, drap med årsaker og tvister | mordtråden | etter at balansetråden har målt det sammen med nummer 14 |
| 16 | Bygninger kan ikke settes på graver | plantråden | liten rettelse i `Hindret()` |

PR 302 venter på svar fra Mathias.
