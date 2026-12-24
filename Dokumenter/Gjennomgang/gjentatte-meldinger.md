# Gjentatte meldinger på tre år

I én bygd kom 165 meldinger fram til meldingskøen. To like beskjeder om ulvebitt på samme person kom med bare ti tikk mellom. Også et mattyveri ga to helt like beskjeder på ti tikk. Der viste oppsummeringen at begge uttakene faktisk fant sted.

## De vanligste typene

| Meldinger før køen slår sammen navn | Antall |
| --- | ---: |
| Andre nyheter (`Nytt`, blant annet konflikter, rotter og brann) | 27 |
| Ulver | 15 |
| Innflyttere | 14 |
| Utbygging og oppgradering | 13 |
| Slitte hus | 12 |
| Reisende sett på vei til bygda | 11 |
| Handelstilbud | 11 |
| Fødsler | 10 |
| Nye par | 8 |
| Mestret fag | 7 |
| Talent | 5 |
| Øvrige | 32 |

Den vanligste ordrette setningen blant ferdigskrevne meldinger var «Wolves are howling nearby» fem ganger. Deretter kom meldingene om to og tre fremmede fra Sulphur Springs, fire ganger hver. Hver av de fem ulvenettene fikk én melding om hyl.

## Hva som ser dobbelt ut

| Tikk | Observasjon | Tolkning |
| --- | --- | --- |
| 53 275 og 53 285 | «Wolves took 8 food» to ganger ved (977, 696). Tikk 53 362 oppsummerte 16 mat. | To reelle uttak og deretter summen. Hvis uttakene samles, må begge åtte telles med. |
| 155 707 og 155 717 | «Kai was bitten by a wolf» to ganger for person 2988 på (966, 684). | To bitthendelser ser like ut. Det er ikke påvist at samme skade er trukket to ganger. |
| 145 800 | Ida snakket Ned til rette, deretter kom egen beskjed om at Ned ikke lenger hatet Ada. | Én forsoning med to perspektiver. Tilsvarende for Ada ved 156 600 og Astrid ved 183 600. |
| 10 480 og 10 800 | Reisende fra Sulphur Springs ble sett før det kom et konkret tilbud. | Forvarsel og valg har ulike formål. Det samme mønsteret gjentok seg ved flere besøk. |

Ingen to logglinjer med identisk tikk, type, person, motpart, posisjon, navn og tekst var like. Det utelukker ikke at samme hendelse forklares to ganger med ulike ord. Den tydeligste kandidaten for én kortere melding er forsoningen. Ta med både den som hjalp og hvem som ble forsonet.

## Avgrensning og gjenskaping

Bruk 6eeac9f8, `NyVerden(1,41)`, vanlig vanskelighet og `Provespiller::Tikk(g,100)` før hvert spilltikk i 36 døgn. Les og tøm `hendelser` og `bynytt` etter hvert tikk. Tell etter filtrene i Hendelsesflate.cpp og LesBynytt i Nabolag.cpp. Utelat rene lyder, ta med vennskapsbeskjeder bare til og med åtte hjemme, samle slitasje per tikk og bruk `byskjerm::Gjelder` på bynytt. Sammenlign både tekst og hvem den gjelder.

Tellingen gjelder det reglene sender til køen. Meldingsflate.cpp kan samle navn, fornye en setning og forkaste meldinger ved kø. Hvor mange linjer spilleren faktisk rakk å lese, avhenger av hastighet og åpne paneler. Klikksvar, skjermens egne påminnelser om folk som står stille og andre kart er ikke målt.
