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
| 4 | Steinveier og bruer (PR 483, med PR 331) | gruvetråden og balansetråden | **inne** i femte bolk |
| 4b | Smale stier, og rettelser for bruer og veiarbeid | gruvetråden | **inne**. Grusvei, og at folk selv oppgraderer veiene, går **til 0.11** |
| 5 | Prøvene for stier på steinvei | gruvetråden | Stiene selv er i 0.9. `stikobling_test` fra 388 leser det gamle formatet og rettes når 388 går inn |
| 6 | Kroa (PR 524) | behovstråden | **inne** i femte bolk |
| 7 | PR 330, og jobbvalg (hvilke jobber folk liker) | behovstråden | **inne** |
| 8 | PR 348, personkort og klikk på hus | personkorttråden | **inne** |
| 8b | Kartet: piler til byer utenfor, leselige bynavn og beskjeder som ikke dekker topplinjen | byertråden | **inne** |
| 9 | Byhandel, og så allierte som hjelper i kamp | byertråden | **inne** |
| 9b | PR 475, krøniken i byoversikten, og skjermen de første 30 minuttene | byoversikttråden og personkorttråden | **inne**. Bytrinnene i krøniken kommer i en egen PR |
| 10 | PR 305 brygge, plass og hustrinn | figurteamet | **inne**. Brygga og plassen er bare bilder til noen kobler dem på |
| 11 | Åkeråret, soppene, snøen og den runde bakken (`sopper`), og flammene i lageret (`lagerbrann`) | figurteamet | **inne** |
| 12 | PR 403, frøet til kartet i testpanelet | testpaneltråden | **inne** |
| 13 | E8, ferdigheter med bonuser (`bonus`) | behovstråden | **inne** i femte bolk |
| 14 | Rotter, vinterstorm og brann | balansetråden | **inne** |
| 15 | PR 436, drap med årsaker og tvister | mordtråden | **inne**, med tvistene |
| 16 | Bygninger kan ikke settes på graver (`gravvern`) | karttråden | **inne** |
| 17 | PR 302, varer og farer langt ute | karttråden | **inne** |
| 18 | Handelsfolk oftere, også om vinteren (`besok`) | balansetråden | **inne**. Drap, hendelser og besøk er nå samlet, så hele 0.10 kan måles |
| 19 | En alliert som er truet, ber oss om folk (PR 544) | byertråden | **Til 0.11**, så 0.10 ikke vokser mer. Slås sammen når 0.10 er låst |
| 20 | Lydene fra PR 332 til steinveier og bruer. Kroa har sin, og lyd til farene (PR 539) er inne | lydtråden | **Turen er kommet.** Bare kallene, ikke reglene for veiene. Dette er det siste nye til 0.10 |
| 21 | Husene og plassen rundt bålet følger byens trinn (PR 305), bare på skjermen (PR 558) | figurteamet | **inne** i sjette bolk |
| 22 | Brygga fra PR 305 på skjermen, der folk fisker | lydtråden | **Til 0.11**. Bygg den gjerne nå, men slå den ikke sammen før 0.10 er låst |

## Før 0.10 låses

Etter sjette bolk tas bare rettelser, rad 20 og det som står her. Nye funksjoner går til 0.11.

| Hva | Hvem | Merknad |
|---|---|---|
| Mål balansen med alt samlet: drap, sult, kulde, ulver, fødsler og vekst, på alle vanskelighetene | balansetråden | Kan begynne når sjette bolk er på samlegrenen. Bonusene, kroa og farligere ulver er nye siden sist |
| Bygg samlegrenen i Unreal og kjør alle selvtestene | lagertråden | Kro, veier, bonuser, lyd til farene, og husene etter bytrinnet er ikke bygget der ennå |
| Hakket ved døgnskiftet (sak 489), og 200 folk med alt samlet | optimaliseringstråden | Mål først. Er det under grensen fra 0.9, kan det vente |
| Folk som står stille i over en dag (sak 328) | testtråden | Gjenskap det på sjette bolk. Skjer det ikke lenger, skriv det i saken |
| «What's new» for 0.10, og versjonstallet | forsidemenytråden | Kort, på engelsk, og bare det spilleren merker |
| To lagringer fra 0.9 i `Tester/utgaver` | plantråden | Når 0.9 er gitt ut |
| Spill et helt år i den bygde utgaven | testtråden | Etter låsingen, før pakking |
