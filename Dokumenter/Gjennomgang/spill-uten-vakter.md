# C276 – Tre år uten vakter eller fakler på hard

**På fire av åtte netter med bitt kom det første bittet før teksten om ulvehyl.** Lyden kan komme tidligere. I det raskeste tilfellet ga selv den bare ett tikk til å reagere. Ved rotter og brann rakk bygda å sette inn nok bud hver gang.

| Frø | Folk etter år 1 / 2 / 3 | Ulvenetter | Bitt / døde | Mat tatt av ulv / rotter / brann | Ved brent | Mat / ved igjen |
|---|---|---:|---|---|---:|---|
| 7919 | 8 / 14 / 20 | 12 | 2 / 0 | 352 / 224 / 190 | 258 | 150 / 610 |
| 1234 | 8 / 14 / 20 | 11 | 15 / 1 | 256 / 199 / 272 | 329 | 353 / 614 |
| 4567 | 7 / 14 / 21 | 12 | 7 / 0 | 354 / 157 / 314 | 217 | 361 / 365 |

## Det spilleren merker

1. **Når meldingen kommer, kan noen alt være bitt.** På alle 35 ulvenetter kom `Kommer` ved tikk 4500 i døgnet og «Wolves are howling nearby» ved 4619. Ingen vakt varslet. [Hendelsesflate.cpp](../../Source/Gardsspill/Hendelsesflate.cpp#L46) ber om lyd ved begge hendelsene. Den første har tom tekst. De fire tidlige bittene kom ved 4501 (7919, dag 36), 4561 (1234, dag 31), 4573 og 4555 (4567, dag 12 og 36). På 7919 ble Cyrus skremt og bitt i samme tikk, 0,1 sekund etter første lydsignal ved normal fart. På 4567, dag 26, ble Florence bitt bare to tikk etter teksten. [Ulv.cpp](../../Source/Gardsspill/Kjerne/Ulv.cpp#L168) venter til ulvenes tikk 120 med hylet, men de kan allerede bite. En tekst ved ankomst ville gitt 119 tikk mer. For Cyrus måtte advarselen kommet før mørket.
2. **Fire bitt i samme tikk tok livet av Birgit.** Frø 1234, dag 34. Hun ble skremt ved 4683 og fikk fire bitt på 23, 30, 28 og 19 ved 4701. Dødsmeldingen navnga henne. Ved 4785 meldte sluttrapporten at fem ulver kom og ikke fikk mat. Den utelot dødsfallet. [Vakthold.cpp](../../Source/Gardsspill/Kjerne/Vakthold.cpp#L105) kaller `ulv::Tekst(ulver.rapport)` uten navnet. Den som går glipp av dødsmeldingen kan tro at natten gikk bra.
3. **Maten lå utsatt før alle 35 besøkene.** `Utsatt()` ga ett sted rett før mørket hver gang. Ulvene tok til sammen 962 måltider på 34 netter. Første tap av mat kom 38 til 358 tikk etter teksten. Korteste frist var 3,8 sekunder ved normal fart, blant annet dag 11 på 7919. Å vise hvor maten ligger mørkt mens det ennå er dag gir mer tid enn å vente på hylet.
4. **Rådet om bud hjelper, men lover for mye.** På alle tre frø kom rottevarslet 10 200 tikk før første tap. Alle ni nettene var det nok bud til maksimal hjelp. Likevel tok rottene 580 måltider. På 7919 kom «Couriers can keep them away» dag 32, så tok rottene 97, 76 og 51 på dag 33–35. [Vinterfare.cpp](../../Source/Gardsspill/Kjerne/Vinterfare.cpp#L28) reduserer tapet fra 60 til 15 prosent. «Couriers can save some of the food» beskriver virkningen.
5. **To farer kan ramme samme lager samtidig.** Røykvarslet kom 1 200 tikk før alle seks brannene. Nok bud reduserte tapet fra 75 til 25 prosent uten vakter. På frø 1234, dag 20, var begge nødvendige bud på plass. Ved tikk 4800 tok rottene 98 måltider, så brannen 140 måltider og 162 ved. På 7919, dag 35, forsvant 51 og 73 måltider i samme tikk. [Vinterfarene.cpp](../../Source/Gardsspill/Kjerne/Vinterfarene.cpp) teller de samme budene for begge farene og trekker rottetapet først.

**Angrep.** På 108 døgn kom ingen krav, ingen fiendtlige angrepsflokker på vei hit og ingen slag. Fremmede på vei ble meldt, men en slik melding alene er ikke et angrepsvarsel. Prøven gir ingen svartid for angrep.

## Gjenta prøven

Bruk #557 (`9a4a34bc`) med `a15d7e41` flettet inn, tre `184bee12`. Last `Content/Bilder/folk.txt` i `Bygd::Deler`, kall `NyVerden(frø, 41)` og sett `Vanskelighet::Hard`. I en midlertidig kopi av Provespiller.h utelot jeg bare `if (!plasser) Fakkel(g);`. Kjør `p.Tikk(g,100)` før hver `g.Tikk()` i 36 døgn à 5400 tikk. Behold svar på varsler. Ingen andre ordre eller gratis varer. Hvert tikk ble det kontrollert at ingen hadde vaktjobb og ingen fakkel sto der.

Les `hendelser` og `bynytt` før listene tømmes hvert tikk. Sammenlign tikk for første bitt og mattap med hylet samme natt. Tell hvert bitt, også flere på samme person. Mål `Farehjelp` mot `Trengs` ved `SKJER`. Les tapt mat fra `tall` og brent ved fra meldingen. Se etter `krav.by`, innkommende angrepsflokker og `strid.flokk`. `Juks::Avvik` var null for hver vare ved alle 108 døgnskifter. Clang 20 med C++20 og -O2, ett frø om gangen. Målingene gjelder hendelser i reglene. Lyd, visning og menneskelig reaksjonstid er ikke prøvd i Unreal.
