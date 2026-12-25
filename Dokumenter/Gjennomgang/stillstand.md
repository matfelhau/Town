# C283 – Tomter, hauger og smia på ti frø

**Øksa kan bli liggende i kø selv om alt jernet kom fram.** I to av tjue forsøk med fire jern sprakk emnet. Smeden satt igjen med tre skrap og manglet ett jern. Begge bestillingene sto fortsatt etter tre døgn. Ingen av de to feilslagene ga melding til spilleren.

## Hvor stopper det?

Målt i tikk fra start. Ett døgn er 5 400 tikk. Alle frø fikk samme husbestilling, en haug med seks stein og en bestilling på en øks. I den første serien lå fire jern i haugen, i den andre på lager. Den tredje startet uten jern.

| Frø | Tomta har alt | Haugen tømt | Fire jern i smia | Øks fra haug | Øks fra lager |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 159 | 301 | 333 | 887 | 699 |
| 2 | 159 | 201 | 258 | 808 | 693 |
| 3 | 146 | 193 | 233 | Stopp | 692 |
| 4 | 159 | 373 | 439 | 978 | 697 |
| 5 | 159 | 218 | 258 | 816 | Stopp |
| 6 | 146 | 196 | 236 | 792 | 693 |
| 7 | 145 | 217 | 290 | 840 | 694 |
| 8 | 141 | 215 | 286 | 832 | 692 |
| 9 | 159 | 202 | 260 | 808 | 693 |
| 10 | 159 | 211 | 275 | 826 | 697 |

De tre første målekolonnene gjelder serien med jern i haugen.

- **Tomta.** Det manglet ved i 118–125 tikk og stein i 140–158. Stein kom sist på alle ti frø. Lengste sammenhengende ventetid uten endring i materialbehov var 20 tikk. Alle ti hus sto ferdige innen tikk 1 000.
- **Haugen.** Ingen ble liggende. Lengste opphold uten nedgang i antall varer var 155 tikk med jern og stein. Med jern på lager var haugen bare stein, og lengste opphold var 235 tikk. Det var tilgjengelige bud.
- **Smia.** Med jern på lager fikk smia fire jern ved tikk 108 på alle ti frø. Uten jern kom ingen øks på 16 200 tikk i noen av de ti bygdene. Ingen av de 30 løpene hadde vareavvik ved døgnslutt.

## To bestillinger som stanset

På frø 3 med jern i haugen sprakk emnet ved tikk 780. Legg ett jern på lager før første tikk i andre døgn. Øksa blir ferdig ved tikk 5 975. På frø 5 med jern på lager sprakk emnet ved tikk 696. Ett ekstra jern før andre døgn ga enda et mislykket forsøk. Med to ekstra jern kom den andre sprekken ved tikk 5 970 og ferdig øks ved 6 598.

[Smi](../../Source/Gardsspill/Kjerne/Smie.cpp) fører det tapte jernet, legger resten i skrap og setter bestillingen først i køen igjen. Teksten for `Sprakk` finnes. [Haandverk.cpp](../../Source/Gardsspill/Kjerne/Haandverk.cpp) sender bare `Laget` videre fra dette kallet. Spilleren ser dermed den samme bestillingen og trenger nytt jern uten å få forklart hva som hendte.

## Oppsett

Tre `184bee12` med identisk kjerne i `3e9c3e34`. Start `Juks::Lag(g,Juks::Oppsett::Liten,fro,5)` for frø 1–10. Søk i kvadratiske ringer rundt bålet, radvis fra nordvest på hver ring. Sett ferdig smie på første lovlige plass fra avstand 4, bestill hus fra 7 og legg haugen på første lovlige åkerrute fra 14. Fjern lagerjernet med `Juks::Ta` før fordelingen. Bestill én øks og send første voksne hogger til smia med `GiOppgave`.

Les tomtas `Trengs` og `Kommet`, haugens sum, smias jern, kø, skrap, tap og redskap etter hvert tikk. Sjekk `Juks::Avvik` for alle varer hver kveld. Oppsettet måler et bestemt leveringsforløp med folk og lagerplass. Det gir ingen øvre grense for ventetid i andre bygder.
