# Skjermgjennomgang mot Stilguide.md

Grunnlaget er de 134 PNG-bildene i `skjermbilder` fra [selvtest på GitHub](https://github.com/matfelhau/Town/actions/runs/51482719496/job/159099010377). Jeg så gjennom oversikter og åpnet detaljbilder for å skille klipping fra liten skrift. Bildene viser f209cc8. Linjene gjelder 2757832 under `Source/Gardsspill/`. Avstandene er i spillets skjermenheter, med 540 i høyden.

## 1. Kuldevarselet skjuler replikken

I `Vinter/36_kald_naer.png` ligger den tredje meldingen, «Ida and 3 others froze last night», over starten av den hvite snakkeboblen. Bare slutten av spørsmålet kan leses.

`Verden.cpp:358–359` holder boblene unna hverandre. `Flate.cpp:50–54` legger varslene over dem. Reserver også rektanglene til synlige varsler når boblene plasseres. Ved for lite plass kan replikken vente til varselet er borte. Prøv på nytt med tre varsler og samme zoom.

## 2. Jobbpanelet går utenfor bildet i selvtesten

I `Utvikler/62_behov.png` mangler underkanten på panelet for Bo. «Free time» og hjelpeteksten ligger helt ned mot bildekanten. Det samme skjer i `Utvikler/70_prove.png`.

`Utvikler.cpp:412,430` setter panelet direkte på (560, 330). Beregn høyden med `Folkeflate.cpp:91–95` og begrens posisjonen som i `Spill.cpp:311–319`. Legg til en sjekk av hele panelets nedre kant. Dette er påvist i testoppsettet. Vanlig personvalg bruker allerede en annen plassering.

## 3. Valgt jobb vises bare med farge

I `Hytter/76_arbeider.png` er Gatherer grønn. I `Ekstra/22g_jobbpanel.png` er Miner oransje. En spiller må forstå at gruppefargen i bakgrunnen betyr valgt. Tallet på knappen viser hvor mange som har jobben.

I `Folkeflate.cpp:348–351` på 2757832 er gruppefargen allerede erstattet med gull og mørk tekst. Legg også til et fast hakemerke ved valgt jobb så valget er synlig uten farge. Behold gruppefargen på streken ved overskriften.

## 4. Fartsknappene mangler forklaring

I `Vanlig/03_lysningen.png` vises pause og to piler øverst til høyre. Dobbeltpilen sier ikke hvor fort spillet går. I `Flate.cpp:26,98,105` endrer pekeren fargen, og dobbeltpilen setter farten til fire. Vis «Pause (Space)», «Normal speed» og «Fast (4×)» ved pekeren, på samme måte som statistikkhintet på linje 47. Mellomromstasten håndteres i `Spill.cpp:397`.

## 5. Lukkeknappen er mindre enn minstemålet

I `Utvikler/60_folk.png` ligger krysset ved F1 i øvre høyre hjørne av panelet. `Utvikler.cpp:260` gir knappen 16 × 16. Stilguiden krever minst 18 i høyden. Gi den 18 × 18 og flytt startpunktet én enhet opp og til venstre for å beholde midtpunktet.
