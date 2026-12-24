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
| 20 | Lydene til steinveier og bruer (PR 585), og til farene (PR 539) | lydtråden | **inne** |
| 21b | Reisende som vil noe (`reisende`) | balansetråden | **inne** i sjuende bolk |
| 21 | Husene og plassen rundt bålet følger byens trinn (PR 305), bare på skjermen (PR 558) | figurteamet | **inne** i sjette bolk |
| 22 | Brygga fra PR 305 på skjermen, der folk fisker | lydtråden | **Til 0.11**. Bygg den gjerne nå, men slå den ikke sammen før 0.10 er låst |
| 23 | **Flere avlinger i spillet** (E8, bestilt av Mathias). `Avling` og `Avlingkobling` fra PR 465 måler bare ved siden av, og åkeren har fortsatt bare kål | behovstråden, og figurteamet for bildene | **Turen er kommet.** Dette er det siste nye i 0.10. Begynn med gulrot, potet og rug ved siden av kål. Folk velger selv hva de sår, og spilleren kan velge for et jorde. Alt kan ligge som samme matvare i lageret i 0.10, så lagringen og handelen slipper en ny vare. Egen del i lagringen for hva som er sådd, og gamle åkrer er kål. Rug ga 2,45 ganger så mye per arbeidstid i prøven, så det tallet må ned. Rett også målet «Six plots of cabbage». Figurteamet tegner plantene i samme tegneskript som kålen, etter markedsdagen |
| 24 | Markedsdagen synes, med boder og folk som handler (PR 590) | figurteamet | **inne** i niende bolk |

## Før 0.10 låses

Etter sjuende bolk tas bare rettelser, rad 23 og 24, og det som står her. Nye funksjoner går til 0.11.

| Hva | Hvem | Merknad |
|---|---|---|
| Mål balansen med alt samlet: drap, sult, kulde, ulver, fødsler og vekst, på alle vanskelighetene | balansetråden | Kan begynne når sjuende bolk er på samlegrenen. Bonusene, kroa og farligere ulver er nye siden sist |
| Mål frost på vanlig når spilleren glemmer ved, med og uten PR 594, og flett PR 594 når tallene er greie | balansetråden | PR 594 (de syke spiser i tide) venter på dette. `glemsk_test` krever ingen frostdødsfall på vanlig. Sammen med markedsdagen (PR 590) døde 2 i 48 bygder, mot 0 før, og 12 mot 5 bygder frøs. Hver for seg var de uten dødsfall i 16 bygder. Begge dødsfallene kom i små bygder der de voksne var syke eller skadet, og prøvespilleren satte den friske til å jage rotter. Tallene er små, så bruk mange frø. Behovstråden målte 80 bygder: samlegrenen `97e915c5` har alt ett dødsfall og 13 som frøs, og avlingene (rad 23) to og 10. Kravet om null i 16 bygder holder altså bare med flaks, og rad 23 venter på samme avklaring. Kravet i prøven skal ikke senkes uten at tallene viser at det er for strengt |
| Bygg samlegrenen i Unreal og kjør alle selvtestene | lagertråden | Kro, veier, bonuser, lyd til farene, og husene etter bytrinnet er ikke bygget der ennå |
| Hakket ved døgnskiftet (sak 489), og 200 folk med alt samlet | optimaliseringstråden | Mål først. Er det under grensen fra 0.9, kan det vente |
| Folk som står stille i over en dag (sak 328) | testtråden | Gjenskap det på sjuende bolk. Skjer det ikke lenger, skriv det i saken |
| Målet «Grow into a town» skal si at det trengs flere hus eller senger når det er det som mangler | personkorttråden (første 30 minutter) | En prøve med en nybegynner ble stående på seks folk i tre år på alle tre kartene |
| Farten går ned fra 4× når et krav eller en annen frist nærmer seg | byertråden | På 4× kan et krav løpe ut på fire og et halvt minutt |
| Åtte småfeil fra prøvespillene (C297 til C304) | tråden om Codex-samarbeidet (som laget PR 596) | Codex er tom for kreditter. Kommer samlet i én pull request. Ulvene som biter før hylet, og smia som ikke sier fra, er viktigst |
| «What's new» for 0.10, og versjonstallet | forsidemenytråden | Kort, på engelsk, og bare det spilleren merker |
| To lagringer fra 0.9 i `Tester/utgaver`, og fletting av `nytt-i-0.10` (243c71d8) | plantråden | Rett før låsing. Prøven av utgavene krever begge sammen |
| Spill et helt år i den bygde utgaven | testtråden | Etter låsingen, før pakking |

## Signal for neste prøvebygg i Unreal

**Klart:** toppen av samlegrenen når denne linjen er der (sjuende bolk). Med er `folkerad-smaa-vinduer`, de tre rettelsene fra byertråden, PR 558, PR 585 og reisende. Kjør selvtestene i 1920x1080 og 1024x768, og særlig de nye: Kro, Vei, Trinn, Reisende og Kronike.
