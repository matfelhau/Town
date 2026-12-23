# Testdata

Spillet skriver tall om hver økt til CSV-filer på PC-en. Ingenting sendes noe sted. Mappen er `Testdata` ved siden av lagringene, og knappen «Open folder» under Test i verktøyet (F1) åpner den. «Record» eller `-NoTestData` slår det av.

Hver start av spillet gir filer som begynner med dato og klokkeslett:

| Fil | Innhold |
| --- | --- |
| `_days.csv` | én rad per døgn i spillet |
| `_samples.csv` | en rad seks ganger i døgnet, med ytelse |
| `_events.csv` | alt som skjedde, i rekkefølge |
| `_townN.txt` | lagringen slik den var da målingen av bygd N begynte. Den kan legges inn som `skogen.txt` og spilles om igjen |

## Felles

- `seconds`: virkelig tid siden start.
- `mode`: `normal`, `dev` når utviklerverktøyet har endret bygda, eller `selftest`. **Bruk bare `normal` når balansen skal vurderes.**
- `town`: nytt nummer hver gang en annen bygd åpnes. En rad kan ikke sammenlignes med en rad fra en annen bygd.
- `step`: tikk siden bygda begynte. `*_made` og `*_used` er regnskapet i reglene.

## Døgn

- `full_day` er 0 når målingen begynte eller sluttet midt i døgnet, eller når noen hoppet i tid. Ta bare med rader med 1 i snitt.
- `day_steps`, `night_from` og `season_days` er DOGN, NATT og AARSDAGER i utgaven som ble spilt.
- `paused_s`, `speed1_s`, `speed4_s`, `other_speed_s`: virkelig tid på hver fart. Menyen er ikke med.
- `choices`: ganger spilleren ga en jobb eller bygde noe. `choice_gap_*_s` er virkelig tid mellom dem.
- `idle_pct`: andel av dagen (ikke natten) de voksne sto uten noe å gjøre. `idle_reasons` deler den tiden etter grunnen de selv oppgir.
- `hungry_*` er metthet under grensen der folk går for å spise, så litt sult er vanlig hver dag. `*_most` er flest samtidig, `*_pct` andel av tiden, og `*_longest_steps` den lengste tiden én person hadde det slik uten at det ble bedre.
- `free_beds`, `adults_*`, `goal` og `*_stored` er tatt når døgnet var over. `*_made` og `*_used` gjelder bare dette døgnet.

## Målinger

- Bildetidene gjelder tiden siden forrige rad. `frames` er antall bilder. Er den 0, ble tiden spilt fort, og feltene er tomme.
- `frame_ms_slowest_1pct` er snittet av den tregeste hundredelen. `rules`, `changes`, `draw_world`, `draw_ui` og `dev_tool` måles hver for seg. `game_thread`, `draw_thread` og `gpu` er motorens egne tall. Målepunktene er de samme som i ytelsesprøven.
- `time_*` er andelen av tiden siden forrige rad folk brukte på hver ting, og går opp i 100.

## Hendelser

`start` (utgave, kart og tall), `job`, `build`, `goal`, `couple`, `born`, `grown_up`, `arrived`, `left`, `winter`, `spring`, `froze`, `starving`, `new_land`, `dev` (en knapp i verktøyet), `bug_report`, `error` og `end`. Grunnen ved `left` er lest av hvordan personen hadde det rett før, for reglene sier den ikke. `error` er feil fra motoren, som ikke finnes i den pakkede utgaven, og varer som ikke går opp.

Fanger ikke: en krasj skriver ingen `end`, og det siste sekundet kan mangle.
