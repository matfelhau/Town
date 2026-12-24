# Fletting til 0.10

På `b0b335d3` gir **#465, #331, #330, #436** færrest konflikter i de prøvde rekkefølgene. #329 og #302 ligger allerede i samlegrenen. [Utgaver](../Utgaver.md) angir innholdet. [Rekkefølgen for 0.10](../Rekkefolge-0.10.md) setter #465 i stedet for de eldre utkastene. Her er bare oppgavene fra C180–191 og erstatningen deres med.

## Det som må løses

| Utkast | Revisjon | Resultat i anbefalt rekkefølge |
| --- | --- | --- |
| #465 | `d2eaff5e` | Flettet |
| #331 | `ac454325` | Konflikt i `Dokumenter/Kontrakt.md`, `Bygd.cpp`, `Bygd.h` og `Ferdsel.cpp` |
| #330 | `e112b2cc` | Flettet etter at #331 ble hoppet over |
| #436 | `a3c3f6d1` | Konflikt i `Bygd.cpp`, `Bygd.h` og `Tester/statistikk_test.cpp` |

Filnavn uten mappe ligger i `Source/Gardsspill/Kjerne/`. Alle 24 rekkefølger endte med #465 og #330 inne og de to andre utelatt. Hver fil med konflikt teller én gang per utkast. Seks rekkefølger ga sju slike treff, seks ga åtte, seks ga ti og seks ga elleve. I den anbefalte rekkefølgen gjelder de sju treffene fem ulike filer.

Prøv #331 før #330, ellers kommer også `Paafunn.cpp` i konflikt. Prøv #436 etter #465 for å unngå konflikter i `Deler.cpp`, `Livsgang.cpp` og `Tester/slekt_test.cpp`. Kjør på nytt etter hver rettelse. Når #331 faktisk er med, kan både #330 og #436 få andre konflikter.

## Den opprinnelige listen

Jeg prøvde også numrene i rekkefølgen fra [sak 430](https://github.com/matfelhau/Town/issues/430). Alle sju eldre utkast under fikk konflikt i `Bygd.cpp`, `Bygd.h` og `Deler.cpp`. Tabellen viser resten.

| Utkast | Andre filer med konflikt |
| --- | --- |
| #283 | `Source/Gardsspill/Hendelsesflate.cpp` |
| #285, #287, #293 | Samme som #283 og dessuten `Livsgang.cpp` og `Vei.cpp` |
| #297, #301 | Samme som #285 og dessuten `Tester/slekt_test.cpp` |
| #307 | `Innbyggere.cpp` og `Nabo.cpp` |

#330 gikk inn. #331 fikk fem treff og #436 seks, med tilleggsfilene nevnt over. #436 ble først prøvd på `8b978596`. Ny kontroll på `a3c3f6d1` ga de samme filene.

## Slik ble det prøvd

Jeg kjørte flettedelen av [Tester/flett.sh](../../Tester/flett.sh) i midlertidige kopier med argumentene `329 302 465 331 330 436` og `283 285 287 293 297 301 307 329 330 331 302 436`. Flettinger med konflikt ble avbrutt som i skriptet. Deretter prøvde jeg alle rekkefølgene med `git merge-tree --write-tree`, der hver vellykket fletting fikk begge foreldrene med videre.

Jeg hoppet over bygg, skjermprøver og Node-prøver etter hvert trinn for å holde meg innenfor tidsgrensen på PC-en. Resultatet gjelder Git-konflikter. Det finnes ennå ingen komplett spillbar 0.10 fra denne prøven.
