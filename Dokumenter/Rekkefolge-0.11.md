# Rekkefølge for 0.11: en leder styrer byen

Samlegrenen er åpen for 0.11 fra 25. desember. 0.10 er låst på `34ae9c76`. Samme regler som før: én oppgave per pull request, utkast tidlig, og klar når alle fem jobbene på GitHub er grønne. Planteamet slår sammen i rekkefølgen under.

| Nr | Hva | Hvem | Stand |
|---|---|---|---|
| 1 | Plass til flere bilder på arket (PR 606) | lydtråden | **inne** |
| 2 | Allierte ber oss om folk (PR 544) | byertråden | **inne** |
| 3 | Brygge, fiskere og handelsbåt (PR 597) | lydtråden | **inne** |
| 4 | Avskjed på torget før folk drar i krig (PR 604) | lydtråden | **inne** |
| 5 | Folk oppgraderer veiene selv: sti, grus og stein (PR 598) | gruvetråden | **inne** |
| 6 | «Who decides?» (PR 578) | behovtråden | **inne** |
| 7 | Fanen Council i byoversikten (PR 567) | statistikktråden | **inne** |
| 8 | Lover, holdninger og avstemning (PR 488) | folketråden | **inne** |
| 9 | Den som styrer byen (PR 603) | mordtråden | **inne** |
| 10 | Koble lovene (PR 488) og fanen Council (PR 567) til bygda, og la krigsloven gjelde også når allierte ber om hjelp | folketråden kobler lovene, statistikktråden slår på fanen | Neste. Bare de fire lovene. Straffen for drap er stengt til 0.13 |
| 11 | Familier mister hjemmet når de får barn, og ingen ledige hus har nok senger | mordtråden | Ferdig, kommer i neste bolk |
| 12 | Kameraet finner historien på Film (h4-022, resten av PR 578) | behovtråden | Viktigst av de tre nye idéene i PR 609 |
| 13 | Folk samler støtte fra dør til dør (h2-046) | mordtråden, etter nr. 11 | Se den sammen med PR 587 om taler. Kan flyttes til 0.12 |
| 14 | Folkene vil styre det selv (h4-023) | behovtråden, etter nr. 12 | Kan flyttes til 0.12 |
| 15 | Angrep på andre byer, og skatt med uro | byertråden | Skissen er godkjent. Både spilleren og innbyggerne kan foreslå krig, og flertallet avgjør. En by med mye uro slutter først å betale, og gjør så opprør. Angrepet først, skatten i en egen pull request |
| 16 | Brolagte gater og torg, og lykter med levende lys langs gatene | gruvetråden | Bygger på nr. 5. Blir den ikke ferdig før låsing, går den til 0.12 |

## Pass på

- `ark.png` ble pakket på nytt i nr. 1. Grener som legger til bilder, fletter samlegrenen inn og kjører `node Verktoy/skog.js` på nytt.
- En lagring fra 0.11 kan ikke åpnes i 0.10. Lagringer fra 0.9 og 0.10 skal åpnes i 0.11, se `Tester/utgaver/`.
- Et nytt system får egne filer, egen prøve, egen selvtest og egen del i lagringen.
