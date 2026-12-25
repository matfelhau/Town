# Rekkefølge for 0.11: en leder styrer byen

Samlegrenen er åpen for 0.11 fra 25. desember. 0.10 er låst på `34ae9c76`. Samme regler som før: én oppgave per pull request, utkast tidlig, og klar når alle fem jobbene på GitHub er grønne. Planteamet slår sammen i rekkefølgen under.

| Nr | Hva | Hvem | Stand |
|---|---|---|---|
| 1 | Plass til flere bilder på arket (PR 606) | lydtråden | **inne** |
| 2 | Allierte ber oss om folk (PR 544) | byertråden | **inne** |
| 3 | Brygge, fiskere og handelsbåt (PR 597) | lydtråden | **inne** |
| 4 | Avskjed på torget før folk drar i krig (PR 604) | lydtråden | Har konflikt med nr. 2 i `Naboskap.cpp`, og flettes av lydtråden |
| 5 | Folk oppgraderer veiene selv: sti, grus og stein (PR 598) | gruvetråden | Utkast |
| 6 | «Who decides?» (PR 578) | behovtråden | Utkast. Valgt av Mathias, og alt kommer samlet i 0.11 |
| 7 | Fanen Council i byoversikten (PR 567) | statistikktråden | Utkast |
| 8 | Lover, holdninger og avstemning (PR 488) | folketråden | Utkast |
| 9 | Den som styrer byen (PR 603) | den som eier PR 603 | Utkast. Etter nr. 6, for den avgjør hva lederen får bestemme |
| 10 | Familier mister hjemmet når de får barn, og ingen ledige hus har nok senger | mordtråden | Måles først. Er det alvorlig, tas det også med i 0.10 |

## Pass på

- `ark.png` ble pakket på nytt i nr. 1. Grener som legger til bilder, fletter samlegrenen inn og kjører `node Verktoy/skog.js` på nytt.
- En lagring fra 0.11 kan ikke åpnes i 0.10. Lagringer fra 0.9 og 0.10 skal åpnes i 0.11, se `Tester/utgaver/`.
- Et nytt system får egne filer, egen prøve, egen selvtest og egen del i lagringen.
