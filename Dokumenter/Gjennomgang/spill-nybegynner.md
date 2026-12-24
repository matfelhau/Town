# C272 – To døgn uten hjelp, så én beskjed om gangen

**Ja, alle tre bygdene overlevde. Ingen døde og matlageret ble aldri tomt.** På to kart gikk veden tom siste natt i andre vinter. Den vanskeligste beskjeden å følge var «Grow into a town». Alle tre ble stående med seks senger og seks hjemme, halvveis til målet.

## Etter tre år

| Frø | Ordre | Hjemme etter vinter 1, 2 og 3 | Mat igjen | Ved igjen | Vintertikk uten ved |
| --- | ---: | --- | ---: | ---: | ---: |
| 1 | 21 | 6, 6, 6 | 90 | 112 | 293 |
| 2 | 40 | 6, 6, 6 | 108 | 16 | 101 |
| 3 | 26 | 5, 6, 6 | 96 | 94 | 0 |

## Det spilleren møter

1. **Det går an å komme sent i gang.** På alle tre kart kom «Nobody is making food» på tikk 3 000 og 6 000. Ved starten av dag 3 var det fortsatt 17 måltider og 24 ved. Bo startet med hogst. Da den samme beskjeden kom på tikk 11 400, gikk Ida til fiske. Ingen fikk tom mage i løpet av de tre årene.
2. **Fiskemålet kan være over før det vises.** Alle tre hadde allerede fått seks fisk da første hus sto ferdig på dag 3. Huset og fiskemålet ble godkjent i samme sjekk, på henholdsvis tikk 15 100, 14 800 og 15 200. En nybegynner som fulgte matvarselet tidlig får dermed ikke nødvendigvis se rådet om å rydde vei til vannet.
3. **På frø 2 konkurrerte huset og matlageret om Ida.** På tikk 14 300 sa panelet at det trengtes mat i dag. Ida gikk fra bygging til fiske. Hundre tikk senere sto hun igjen som beste bygger ved tomta. På tikk 14 500 gikk hun tilbake til fiske med ni måltider på lager. I hele løpet ble det elleve bytter fra bygging til fiske på råd fra panelet. Hvem som fikk fiske når ingen var ledige var mitt valg. En annen spiller kunne ha flyttet gruvearbeideren.
4. **Brann og kulde ga motstridende råd på frø 1.** Da røyken ble meldt på tikk 127 800, ble hoggeren Ida bud. På neste sjekk fikk hun hogst igjen fordi vedpanelet fortsatt ba om ved og ingen hogger var igjen. Brannen tok 50 matvarer og 13 ved. På frø 3 fikk budet stå gjennom brannen. Der meldte spillet at brannen var slukket med tap av 20 matvarer og 15 ved. Forholdene var forskjellige, så tallene isolerer ikke virkningen av budet.
5. **Å ansette én hogger da panelet åpnet var ikke alltid nok.** På frø 1 og 2 sto det 34 ved igjen ved starten av dag 24. Ida begynte å hogge i begge bygdene. Lageret ble tomt på tikk 129 307 og 129 499 før våren på 129 600. På frø 3 gikk veden tom allerede om sommeren, men der fylte hoggeren opp til 104 ved ved utgangen av dag 19.
6. **Det konkrete rådet om ledige senger forsvant.** Første høst på frø 3 ble «Spare beds and food bring new people» godkjent med fire hjemme. Høsten er nok i [mål 6](../../Source/Gardsspill/Flate.cpp). Fra andre vår sto det «Grow into a town» med mål om tolv. Ingen ny beskjed i de fulgte rådene ba om flere hus. På alle kart sto det fortsatt tre hus med seks senger etter tredje vinter, selv med minst 90 måltider på lager.

## Slik kan det gjentas

Jeg brukte [9a4a34bc i #557](https://github.com/matfelhau/Town/tree/9a4a34bc) ved oppgavestart, vanlig vanskelighet og `NyVerden(fro,41)`. Hvert frø gikk 36 døgn à 5 400 tikk. Ingen inngrep før tikk 10 800. Fra da av høyst én ordre hvert hundrede tikk. Dagens ordre kunne ikke bygge på noe som ennå ikke var meldt. En åkerrute, en husplassering og én jobb teller hver som én ordre.

- Les [hendelser](../../Source/Gardsspill/Hendelsesflate.cpp) og overgangen til spareråd med positiv tid til våren i [Rasjonflate.cpp](../../Source/Gardsspill/Rasjonflate.cpp) etter hvert tikk. Legg nye råd i kø i mottatt rekkefølge fra dag 3. Matvarsel eller beskjed om fiske gir én fisker, rotter og røyk ett bud, lekkasje én bygger. Samle lekkasjer samme tikk. Velg første ledige voksne, ellers første voksne i listen som har en annen jobb.
- Når køen er tom, bruk [Forraadhaster, Forraad og Raad](../../Source/Gardsspill/Flate.cpp) med lukket meny. Sett én person til fiske eller hogst hvis panelet ber om det og ingen har jobben. Når noen allerede gjør det, gå til målet.
- Sjekk mål hver hundrede tikk med [Provespiller::Naadd](../../Source/Gardsspill/Kjerne/Provespiller.h). Bruk den flinkeste som skjermen navngir, og første ledige til stein. Bruk Til og Sett for plassering. Lag én åkerrute per valg til seks. Legg ut hus og velg bygger ved neste anledning. Gjenta for «Spare beds» så lenge ingen seng er ledig. Ved «Store food and wood» skaff først en fisker, så en hogger hvis jobben mangler. Vent på nye råd når målet bare sier å overleve eller vokse.
- Tell beholdning og tom mage etter hvert tikk og sjekk `Juks::Avvik` per vare ved hvert daggry. Ingen avvik i 108 kontroller av bygdene. Ingen gratis varer. Ingen automatisk drift fra prøvespilleren.

Dette er et prøvespill i C++ med skjermens vilkår. Jeg prøvde ikke køens visningstid eller klikk i Unreal. Nyheter uten konkret arbeidsoppgave, som «Keep them apart», utløste ingen egen ordre. Nye spillregler etter 9a4a34bc er ikke målt.
