# C273 – Tre år med fiske, handel og faste avtaler

Alle tre bygdene fikk en fast avtale. **«Trades» utelater vellykkede bytter på egne reiser.** Det er lett å undervurdere hva de som dro ut, fikk til.

| Frø | Bud om avtale | Ja | Bytter med besøkende | Faste leveranser | Egne turer hjem med mat | «Trades» | Mat og ved til slutt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 7919 | 14 | 1 | 8 | 1 | 1 | 9 | 106 og 0 |
| 1234 | 1 | 1 | 4 | 2 | 4 | 6 | 92 og 45 |
| 4567 | 11 | 2 | 12 | 7 | 0 | 19 | 106 og 0 |

## Hva spilleren merker

1. **En reise kan gi mat uten å telle som handel.** På frø 1234 sendte jeg én person til Frostholm dag 7 med 8 stein. Dag 11 kom meldingen «Our group is back from Frostholm with 1 food». Kjøpt mat økte fra 0 til 1, mens «Trades» ble stående på 1. På dag 23, 27 og 35 kom det også mat hjem. Med disse byttene blir det 10 i stedet for 6. `Statistikk.cpp` leser `teller.handler`. Den øker ved klikk på et tilbud i `Naboskap.cpp` og ved faste bytter i `Fasthandel.cpp`. Ved hjemkomst tar `Bygd::Utland` imot varene uten å øke telleren.
2. **Det går også an å selge og kjøpe tilbake sin egen stein i statistikken.** På samme frø dro en person ut dag 11 og 15 med 8 stein hver gang. Begge turene endte med de samme 8 steinene hjem. Likevel økte solgt stein fra 8 til 24. `Betal` registrerer salget ved avreise og `Motta` regner alt som kommer hjem som kjøpt. Å telle enhver retur som et bytte ville dermed også blitt feil.
3. **Budene brukte to år på å få tolv avslag.** På 7919 meldte Stonegarth matmangel dag 3. Jeg fortsatte å tilby stein mot mat så snart budet kom tilbake. Det ble 12 avslag fra dag 5 til 27. Hver gang kunne jeg straks sende en ny person med samme mengde stein. Det trettende budet kom hjem til en beskjed om at byen var forlatt. Amberwood sa ja på første forsøk dag 33.
4. **Den samme mengden stein gir ulike tilbud.** På 4567 avslo Haymoor 8 stein for 4 mat fire ganger. Da forslaget ble 8 stein for 2 mat, sa byen ja dag 15. Deretter kom det 7 leveranser med tre dagers mellomrom, også om vinteren. På frø 7919 ga Amberwood 4 mat for 8 stein.
5. **Avtalen og dagens besøk kan gå i hver sin retning.** Haymoor fant ingenting å bytte til seg dag 35 og meldte samtidig at de trengte mat. Dag 36 ga de oss likevel mat som avtalt. «Every season» var nyttig for å skille leveransen fra et vanlig besøk.
6. **Dobbelt beskjed om fraflytting.** På 7919 kom «Stonegarth has been abandoned» både dag 29 og dag 34. Den andre meldingen kom sammen med besøk fra Amberwood. Det kom ingen melding om at noen hadde flyttet tilbake mellom disse dagene.
7. **Handelen løste ikke vedmangelen.** Ingen hadde jobben Dyrk i løpet av de 108 døgnene. Ved siste avlesning hadde alle 150 stein på lager. To var helt tomme for ved. Det var 6, 6 og 5 innbyggere igjen medregnet reisende. Fiskerne skaffet også mat, så forsøket viser ikke at handelen alene kan fø bygda.

## Slik spilte jeg

Revisjon `5b7705af`, #557 sammen med `a15d7e41`. Midlertidig C++20-prøve i Kjerne med `folk.txt`, `NyVerden(frø, 41)` og vanlig vinter. Fra første morgen til morgenen dag 37, som er slutten av døgn 36. Én fisker, hogger, gruvearbeider og bygger fra start. Jeg forsøkte å sette opp ett hus hver av de tre første dagene, ga byggere fiske når tomtene var tomme og prioriterte hogst, stein og fiske for ledige folk. Prøvespilleren svarte på vintervarsler.

Hver morgen uten noen ute og med minst tre voksne hjemme prøvde jeg kjente bebodde byer i nummerorden. Først fast avtale, ellers vanlig handel med én person. Jeg tilbød 8 stein, eventuelt ved, mot mat. Ved besøk takket jeg ja til mulige bytter så lenge jeg hadde mer enn tre dagers mat eller slapp å gi fra meg mat. Valg og vareantall ble satt i `byskjerm::Valg`, og knappene brukt gjennom `Lag`, `Klikk` og `Gjennomfor`. Jeg leste nyhetskøen og tellerne i Kjerne. Varekontrollen viste null avvik ved alle 108 døgnskifter. Unreal og selve visningen av meldingene er ikke prøvd.
