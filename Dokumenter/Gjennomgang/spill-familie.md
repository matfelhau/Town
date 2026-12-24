# C275 – To slekter får samme barnebarn

**Historien hang sammen fra par til barnebarn.** I løpet av seks år fikk 69 barn de samme foreldrene i registrene som paret jeg fulgte ved fødselen. To ting er vanskeligere å følge i ettertid. Hvem som eier et hus kan skifte over natten, og graven forteller mindre om dødsårsaken enn meldingen som kom da det skjedde.

| Frø | Vinter | Folk til slutt | Fødsler | Barn med besteforeldre i bygda | Nådde nesten voksen | Ble voksne | Døde |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 7919 | Vanlig | 48 | 28 | 9 | 16 | 13 | 0 |
| 1234 | Hard | 38 | 22 | 4 | 15 | 12 | 0 |
| 4567 | Hard | 36 | 19 | 5 | 12 | 10 | 1 |

## Familiene på frø 1234

1. **Læreren ble bestefar.** Maple og Wolf ble et par dag 5, Rufus og Gerda dag 6. Gerda og Rufus fikk Sylvan dag 27. Han begynte hos Wolf dag 35. Maple og Wolf fikk Nia dag 37. Den dagen Sylvan sluttet på skolen, dag 45, begynte Nia hos faren sin. Begge fikk ti skoledager.
2. **Nia fikk to ulike råd på to dager.** Dag 55 var fiske det beste faget hennes ved skoleslutt. Dag 56 kom «Nia has a gift for Farming». Det første gjelder det hun hadde lært, det andre et talent. Hun prøvde blant annet å dyrke, bære, hogge og fiske som nesten voksen. Sylvan ble voksen dag 51, Nia dag 61. De ble et par dag 67. På morgenen etter sjette vinter, dag 73, kom Tariq. Han har Nia som mor og Sylvan som far. Begge de første parene ble dermed besteforeldre til samme barn.
3. **Et husskifte kan ligne arv.** Rufus og Gerda sto som eiere av hus 3607 dag 67. Dagen etter var det Sylvan og Nia. Dag 73 sto foreldrene på huset igjen, mens de unge sto på 4289. Ingen av disse fire døde eller dro. I `Samfunn.cpp` kan `Eiemorgen` gi huset nye eiere når de gamle har annet hjem. En eierliste alene kan derfor ikke brukes som slektshistorie.

## Skole, sorg og arv

4. **Ingen mistet skoleslutten.** Alle 43 som nådde 18 dagers alder, ble nesten voksne da og fikk én melding hver om fullført skole. Antall skoledager varierte fra 4 til 10. Alle 35 som rakk å bli voksne, ble det ved 24 dager. På 7919 fikk Bianca og Ivar Skye dag 5. Hun gikk hos moren fra dag 13, ble voksen dag 29 og ble sammen med Storm dag 32. Barna deres Zara, Tuva og Tor kom dag 37, 50 og 65.
5. **Peggy husket faren etter dødsfallet.** På 4567 fikk Agnes og Basil sønnen Milo dag 30. Han gikk hos Henry, ble voksen dag 54 og sammen med Maple dag 58. Peggy ble født dag 63. Milo døde dag 69. Neste morgen hadde Maple ingen partner, mens Peggy fortsatt hadde Milo som far. Begge, foreldrene hans og broren Edwin var blant de 15 som sørget og ville til graven. Meldingen om at folk samlet seg der kom dag 70. Den utløses når den første kommer fram, så vi vet ikke at alle 15 møtte.
6. **Graven mister opplysningen om ulvene.** Meldingen dag 69 var «Milo was killed by wolves». Gravteksten var «Milo died in an attack in year 6». `Vakthold.cpp` registrerer dødsårsaken som `Dodsfall::Angrep` og endrer teksten i den første meldingen. `Gravflate.cpp` bruker den mer generelle teksten fra `livslop::Tekst`. For den som leser senere, kan det høres ut som et angrep fra en annen by.
7. **Ingen eiendom å arve.** Milo sto aldri i eierlisten ved de daglige avlesningene. Agnes og Basil beholdt 3812. Eierne i alle seks husene var de samme før og etter dødsfallet. Dermed fikk jeg ikke prøvd fordelingen etter en huseier som dør.

## Slik ble det prøvd

Revisjon `fa80a5a9`, #557 med `a15d7e41`. Midlertidig prøve i Kjerne med `folk.txt`, `NyVerden(frø, 41)`, 72 døgn og `Provespiller::Tikk(g, 200)` før hvert spilltikk. Jeg bestilte skole dag 4, med nytt forsøk dag 7 hvis nødvendig, og prøvde å sette en ledig voksen, fisker eller gruvearbeider som lærer når skolen manglet en. Barna valgte selv.

Jeg fulgte personnumre i stedet for navn, leste meldinger hvert tikk og sammenholdt morgenens personer, foreldre, partnere, skolegang, eiere, graver og samlinger. Barn med minst én forelder født her teller én gang som barnebarn. Ingen foreldre skiftet nummer i løpet av målingen. Ingen vareavvik. Unreal, klikk på personkort og lasting ble ikke prøvd.
