# Fart og lagring etter andre del av 0.10

På denne PC-en brukte c1202333 mindre tid per tikk enn 0.9 (c2085a10). Etter ett døgn skilte det under 0,04 % i lagringsstørrelse. Med 30 folk overlappet tidene mellom forsøkene. Med 100 folk var alle seks forsøkene på c1202333 raskere enn det raskeste på 0.9.

## Tid i mikrosekunder per tikk

Hver måling er gjennomsnittet for ett døgn på 5 400 tikk. Tabellen viser medianen av seks slike målinger med minste og største gjennomsnitt i parentes.

| Folk ved start | 0.9 | Andre del av 0.10 | Endring |
| ---: | ---: | ---: | ---: |
| 30 | 15,45 (14,94–18,44) | 13,60 (11,53–16,02) | −12,0 % |
| 100 | 124,42 (117,93–153,02) | 98,21 (88,11–113,85) | −21,1 % |

## Byte i Lagre()

| Folk ved start → slutt | Start, begge | 0.9 etter ett døgn | 0.10 etter ett døgn | Forskjell |
| --- | ---: | ---: | ---: | ---: |
| 30 → 31 | 1 683 027 | 1 695 564 | 1 696 230 | +666 |
| 100 → 100 | 1 715 332 | 1 767 863 | 1 767 769 | −94 |

Alle seks forsøkene ga samme størrelse per revisjon og folketall. Forskjellen omfatter både hva som lagres og hvordan bygda utviklet seg i løpet av døgnet.

## Gjenta målingen

Bruk samme [måleprogram](../../Verktoy/fart_bolk_2.cpp) i begge arbeidskopier. Kopier bare programmet til den eldre revisjonen. Begge har identisk `Tester/storbygd.h`. Fra prosjektroten i Bash med Clang 20 kan programmet bygges slik.

```bash
clang++ -std=c++20 -O2 -pthread Verktoy/fart_bolk_2.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/bolk
/tmp/bolk kort
/tmp/bolk
```

Jeg brukte Windows, Clang 20 med C++20 og -O2, lav prosessprioritet og samme ene logiske kjerne. Først 300 tikk per størrelse for begge utgaver. Deretter seks par med ny prosess hver gang. 0.9 startet i oddetallsparene og 0.10 i partallsparene.

Som i ytelse_test.cpp er det 81 utforskede felt (432 × 306 ruter), frø 7 og en ferdig bygd per størrelse. Klokken går bare rundt `Bygd::Tikk()`. Hendelsene tømmes etter hvert tikk. Kartbygging, lagring og skjermtegning inngår ikke. Andre programmer kan påvirke tidene. Målingen sier ikke hvor raskt store lagringer vokser over mange år.
