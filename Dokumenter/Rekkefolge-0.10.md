# Rekkefølgen inn i 0.10

0.9 er låst. Delene tas ovenfra, én om gangen, med alle fem jobbene grønne. Den som eier delen, fletter den mot samlegrenen når delen over er inne, og retter prøvene den selv gjør røde. Er en del ikke klar når turen kommer, går neste foran.

| Nr. | Del | Eier | Merknad |
|---|---|---|---|
| 1 | PR 388, leveransene fra Codex | plantråden | **inne** |
| 1b | Rettelser fra Codex sin gjennomgang (PR 432): sengeliggende med feber blir ikke bud, og halvsøsken får sorg og minne | plantråden | **inne** |
| 2 | PR 329, nesten voksen | folk | **inne** |
| 2b | Mann og kvinne som det klart vanligste paret (`legning.bundle`) | folk | **inne** |
| 2c | Fødslene følger størrelsen på bygda (`flerefodsler`) | balansetråden | **inne** |
| 3 | PR 465, bunten for 0.10 (bytrinn, avlinger, eierskap, meninger) | lydtråden | **inne** |
| 3b | PR 451, reisende går utenom trær, stein og hus | byertråden | **inne** |
| 4 | **Turen er kommet.** Steinveier og bruer (PR 483, med PR 331) | gruvetråden og balansetråden | `glemsk_test` tåler i 483 to døde på vanlig der den før tålte ingen. Det er å svekke prøven: ta heller ned `SKADE` i Ulv.h til ingen dør, og sammenlign andelen som frøs, ikke antallet, når utvalget er større |
| 4b | Smale stier (`stier-smale`), så grusvei og at folk selv oppgraderer veiene | samme tråd som 4 | Rett etter 4. Smale stier er ferdig, resten er ikke bygget |
| 5 | Prøvene for stier på steinvei | gruvetråden | Stiene selv er i 0.9. `stikobling_test` fra 388 leser det gamle formatet og rettes når 388 går inn |
| 6 | Kroa (`kroa`) | behovstråden | Turen er kommet. Lydene til kro og veier (332) er inne. Flett mot samlegrenen: konfliktene er flest i Folkeflate, Spill.h, Kartbilde og arket |
| 7 | PR 330, og jobbvalg (hvilke jobber folk liker) | behovstråden | **inne** |
| 8 | PR 348, personkort og klikk på hus | personkorttråden | **inne** |
| 8b | Kartet: piler til byer utenfor, leselige bynavn og beskjeder som ikke dekker topplinjen | byertråden | **inne** |
| 9 | Byhandel, og så allierte som hjelper i kamp | byertråden | **inne** |
| 9b | PR 475, krøniken i byoversikten, og skjermen de første 30 minuttene | byoversikttråden og personkorttråden | **inne**. Bytrinnene i krøniken kommer i en egen PR |
| 10 | PR 305 brygge, plass og hustrinn | figurteamet | **inne**. Brygga og plassen er bare bilder til noen kobler dem på |
| 11 | Åkeråret, soppene, snøen og den runde bakken (`sopper`), og flammene i lageret (`lagerbrann`) | figurteamet | **inne** |
| 12 | PR 403, frøet til kartet i testpanelet | testpaneltråden | **inne** |
| 13 | E8, ferdigheter med bonuser | avtales med behovstråden | `Folk::evne` og `Person::ferdighet` blir ett sett først |
| 14 | Rotter, vinterstorm og brann | balansetråden | **inne** |
| 15 | PR 436, drap med årsaker og tvister | mordtråden | **inne**, med tvistene |
| 16 | Bygninger kan ikke settes på graver (`gravvern`) | karttråden | **inne** |
| 17 | PR 302, varer og farer langt ute | karttråden | **inne** |
| 18 | Handelsfolk oftere, også om vinteren (`besok`) | balansetråden | **inne**. Drap, hendelser og besøk er nå samlet, så hele 0.10 kan måles |
| 19 | En alliert som er truet, ber oss om folk (allianser, trinn 2, andre halvdel) | byertråden | **Ja, til 0.10**, slik Utgaver.md sier. Egen prøve og selvtest. Rekker den ikke resten, går den til 0.11 |
| 20 | Lydene fra PR 332 til steinveier og bruer. Kroa har sin | lydtråden | **Turen er kommet** når femte bolk er sendt. Bare kallene, ikke reglene for veiene |
| 21 | Husene og plassen rundt bålet følger byens trinn (PR 305), bare på skjermen | figurteamet | **I gang.** Ja, ta den til 0.10 |
| 22 | Brygga fra PR 305 på skjermen, der folk fisker | lydtråden | Rett etter 20. Den skal ikke stenge en vei eller et felt som er i bruk |
