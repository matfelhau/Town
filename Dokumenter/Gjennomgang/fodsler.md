# Fødsler, søsken og par i 0.10

C204 i [sak 430](https://github.com/matfelhau/Town/issues/430). Målt på [b0b335d3](https://github.com/matfelhau/Town/tree/b0b335d3), med reglene om [hvem som kan bli par](https://github.com/matfelhau/Town/commit/4655ef6b) og [flere fødsler i store bygder](https://github.com/matfelhau/Town/commit/03fd1a9f).

**Resultat.** 722 barn ble født i ti bygder over ti år. Ingen av de 279 parene var i nær slekt. Tre delte en fjernere ane. En egen kontroll viste at en reise kan gjøre det mulig for nær slekt å bli par.

## En reise kan skjule at to personer er i nær slekt

I en egen prøve med en konstruert familie ble en voksen nevø og tanten hans par mens moren var på en gavereise. Da moren kom hjem, var de fortsatt par. Spilleren kan dermed få et par som ville blitt avvist om alle var hjemme. [Sak 172](https://github.com/matfelhau/Town/issues/172) gjaldt døde og utflyttede slektninger. Her er moren fortsatt bosatt.

| Hvor moren er | `Bygd::KanBliPar` | `familie::Slekt` med historikk | Ble de par? |
| --- | --- | --- | --- |
| Hjemme | Nei | Ja | Nei |
| På reise | Ja | Nei | Ja, også etter hjemkomst |
| Død | Ja | Ja | Nei |

[SendUt](../../Source/Gardsspill/Kjerne/Naboskap.cpp#L113) flytter moren fra `folk` til `ferder`. Når [Kjenner](../../Source/Gardsspill/Kjerne/Bygd.cpp#L358) spør om paret er i slekt, finner den verken moren i `Liste()` eller i [Foer()](../../Source/Gardsspill/Kjerne/Livsgang.cpp#L27). Den siste listen dekker gravlagte, savnede og utflyttede. [Slektskontrollen](../../Source/Gardsspill/Kjerne/Familie.cpp#L63) kommer da ikke fra nevøen via moren til mormoren, som også er tantens mor.

Den siste raden viser en annen forskjell. [KanBliPar](../../Source/Gardsspill/Kjerne/Bygd.h#L328) spør uten historikk. [Replikk](../../Source/Gardsspill/Kjerne/Replikk.cpp#L272) bruker det svaret ved valg av flørt. Prøven viser avviket i svaret. Den måler ikke hvilke replikker som faktisk vises.

**Forslag til retting.** La `Foer()` også levere id og begge foreldre for folk på reise. Bruk den samme historikken i `Bygd::KanBliPar`. Behold en prøve som krever nei i alle tre tilfeller, også etter lasting under reisen.

<details>
<summary>Gjenskap med frø 1 og fire voksne</summary>

I en egen kjøring uten figurkatalogen er de fire første mor (2922), sønn (2923), tante (2924) og mormor (2925). Familiebånd og legning er satt for å isolere slektskontrollen. [Juks::FinnPartner](../../Source/Gardsspill/Kjerne/Juks.cpp#L77) gir fullt bekjentskap, men går gjennom det vanlige partnervalget. En gave på én ved sender moren til naboby 0. Resultatet viser forsøksnummer, svar fra `KanBliPar` og om tanten står som partner etter forsøket.

```cpp
#include "Juks.h"
#include <cstdio>
using namespace gard;
int main()
{
    for (int valg : {0,1,2})
    {
        Bygd g; g.NyVerden(1,41);
        const int by = Juks::NaermesteBy(g); Juks::FinnBy(g); g.Tikk();
        Folk &m = g.folk[0], &a = g.folk[1], &b = g.folk[2], &e = g.folk[3];
        m.alder = 54; a.alder = 26; b.alder = 44; e.alder = 84;
        m.gammel = a.gammel = b.gammel = false; e.gammel = true;
        m.kvinne = b.kvinne = e.kvinne = true; a.kvinne = false;
        unsigned f = 1;
        while (familie::Legningen(f) != familie::Legning::Andre) ++f;
        a.utseende.fro = b.utseende.fro = f;
        a.mor = m.id; m.mor = b.mor = e.id;
        const int mor = m.id, gutt = a.id, tante = b.id;
        if (valg == 1)
        {
            byskjerm::Svar s; s.hva = byskjerm::Svar::Sendt; s.by = by;
            s.flokk = g.utland.nesteFlokk; s.folk = 1; s.tar[nabo::Ved] = 1;
            if (!nabo::Gave(g.utland,g.Vi(),by,s.tar,1)) return 1;
            g.Gjennomfor(s); if (!g.Borte(mor)) return 2;
        }
        if (valg == 2 && !Juks::Do(g,mor,person::Dodsfall::Alder)) return 3;
        const bool kan = g.KanBliPar(gutt,tante);
        Juks::FinnPartner(g,gutt);
        for (int t = 0; g.Borte(mor) && t < 5*DOGN; ++t) g.Tikk();
        if (g.Borte(mor)) return 4;
        std::printf("%d %d %d\n",valg,kan,g.Finn(gutt)->partner == tante);
    }
}
```

Lagre som `kontroll.cpp` utenfor repoet. Eksempel for Linux, fra repoets rot.

```sh
k=Source/Gardsspill/Kjerne
g++ -std=c++20 -O2 -pthread -I"$k" /tmp/kontroll.cpp "$k"/*.cpp -o /tmp/kontroll
/tmp/kontroll
```

```text
0 0 0
1 1 1
2 1 0
```

</details>

## Ti vanlige bygder

De ti bygdene startet med 40 personer til sammen. Etter ti år bodde det 867 der, 77–96 i hver bygd. Det ble født 722 barn og 146 personer flyttet inn. 41 var døde eller hadde flyttet ut ved siste telling.

### Hvem ble par?

Ingen av de 279 parene hadde et slektskap som [regelen](../../Source/Gardsspill/Kjerne/Familie.cpp#L63) forbyr. Det betyr slekt i rett linje eller en person som er forelder eller besteforelder til begge. Tre par hadde en fjernere felles ane. I hvert tilfelle var en besteforelder til den ene partneren oldeforelder til den andre. Jeg fulgte kjente foreldre bakover også etter dødsfall og utflytting. Slekt før innflytting er ukjent.

Id-ene i tabellen gjelder bare det enkelte frøet. Døgn 1 er de første 5 400 tikkene. Tabellen viser den nærmeste felles anen til hvert par som delte en ane.

| Frø | Døgn | Partnere | Felles ane | Ledd opp fra hver partner |
| --- | --- | --- | --- | --- |
| 5 | 108 | 7339 og 7348 | 4744 | 2 og 3 |
| 8 | 96 | 3306 og 3586 | 3146 | 2 og 3 |
| 10 | 120 | 5396 og 6249 | 3670 | 2 og 3 |

Åtte av 279 par var av samme kjønn (2,9 %). Alle parene besto av to voksne som var registrert som hverandres partnere og oppfylte kravene til gjensidig tiltrekning. Ved slutten var 135 av 625 voksne uten partner (21,6 %). Det omfatter også dem som har mistet en partner.

### Søsken og par etter ti år

Et søskenpar teller én gang uansett alder. To felles foreldre gir helsøsken, én gir halvsøsken. Kolonnen «Med søsken» teller personer med minst ett annet bosatt søsken. 666 av 867 (76,8 %) hadde det.

| Frø | Født | Inn | Borte | Bosatte | Par nå | Enslige voksne | Helsøskenpar | Halvsøskenpar | Med søsken |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 74 | 15 | 8 | 85 | 23 | 15 | 120 | 3 | 67 |
| 2 | 80 | 16 | 6 | 94 | 24 | 19 | 107 | 12 | 73 |
| 3 | 76 | 15 | 4 | 91 | 27 | 13 | 129 | 3 | 72 |
| 4 | 69 | 15 | 2 | 86 | 25 | 10 | 105 | 0 | 62 |
| 5 | 69 | 14 | 2 | 85 | 24 | 11 | 109 | 0 | 66 |
| 6 | 66 | 13 | 6 | 77 | 20 | 13 | 90 | 10 | 59 |
| 7 | 72 | 15 | 1 | 90 | 29 | 14 | 106 | 0 | 65 |
| 8 | 65 | 14 | 6 | 77 | 22 | 8 | 83 | 10 | 60 |
| 9 | 72 | 14 | 4 | 86 | 24 | 14 | 102 | 14 | 68 |
| 10 | 79 | 15 | 2 | 96 | 27 | 18 | 119 | 0 | 74 |
| Sum | 722 | 146 | 41 | 867 | 245 | 135 | 1070 | 52 | 666 |

### Alder i døgn ved siste telling

Grensene følger [Familie.h](../../Source/Gardsspill/Kjerne/Familie.h#L10). De tre første gruppene utgjorde 27,9 % av de bosatte.

| Frø | 0–7 | 8–17 | 18–23 | 24–83 | 84 og eldre | Alle |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 7 | 10 | 7 | 41 | 20 | 85 |
| 2 | 9 | 10 | 8 | 43 | 24 | 94 |
| 3 | 5 | 11 | 8 | 44 | 23 | 91 |
| 4 | 8 | 11 | 7 | 36 | 24 | 86 |
| 5 | 8 | 9 | 9 | 34 | 25 | 85 |
| 6 | 8 | 10 | 6 | 35 | 18 | 77 |
| 7 | 6 | 4 | 8 | 44 | 28 | 90 |
| 8 | 7 | 10 | 8 | 34 | 18 | 77 |
| 9 | 8 | 8 | 8 | 38 | 24 | 86 |
| 10 | 6 | 11 | 7 | 45 | 27 | 96 |
| Sum | 72 | 94 | 76 | 394 | 231 | 867 |

### Vekst, hus og mat

| Etter år | Bosatte | Født dette året | Flyttet inn dette året | Hus | Senger | Par nå | Enslige voksne |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 93 | 17 | 36 | 18 | 106 | 29 | 18 |
| 2 | 174 | 31 | 50 | 27 | 190 | 51 | 24 |
| 3 | 239 | 35 | 30 | 37 | 256 | 76 | 21 |
| 4 | 316 | 52 | 25 | 47 | 332 | 99 | 31 |
| 5 | 389 | 69 | 5 | 58 | 410 | 116 | 36 |
| 6 | 468 | 80 | 0 | 71 | 484 | 143 | 33 |
| 7 | 552 | 85 | 0 | 84 | 566 | 167 | 53 |
| 8 | 663 | 111 | 0 | 101 | 672 | 195 | 77 |
| 9 | 769 | 120 | 0 | 119 | 782 | 217 | 104 |
| 10 | 867 | 122 | 0 | 136 | 880 | 245 | 135 |

[Fødselsgrensen](../../Source/Gardsspill/Kjerne/Familie.h#L12) øker fra én til to fødsler på to døgn ved 30 personer. Fra 60 kan to bli født samme morgen. Det ble født flere barn samme morgen 107 ganger, alltid to om gangen. Ingen forelder fikk et nytt barn før det var gått 12 døgn siden det forrige. Jeg fulgte hver forelder, også ved partnerbytte.

Ved 13 av 900 tellinger utenom vinteren lå det mindre enn seks matvarer per hjemmeværende på lager. Ved 129 tellinger var det ingen ledig seng. Ved 768 var begge kravene oppfylt. Jeg leste av bygda etter morgenens hendelser. En fødsel eller innflytting kan allerede ha tatt den siste sengen. Dette viser hvor ofte det var plass og mat til én til. Antallet fødsler som ble hindret kan ikke leses ut av disse tallene.

## Slik ble bygdene fulgt

1. Last `Content/Bilder/folk.txt` i `Bygd::Deler`. Start en ny `Bygd` og en ny `Provespiller` for hvert frø fra 1 til 10. Bruk `g.NyVerden(fro,5)` og vanlig vanskelighet. Registeret begynner med de fire første.
2. Kjør 120 døgn med 5 400 tikk per døgn. Kall `p.Tikk(g,100)` før `g.Tikk()`. Det gir spilleren et valg hvert 101. tikk. [Prøvespilleren](../../Source/Gardsspill/Kjerne/Provespiller.h#L106) bygger og utvider hus, fordeler arbeid og skaffer mat og ved. Ingen varer, folk eller bygninger ble lagt til med juks i denne serien.
3. Tell hver `Fodt`, `Kom` og `Par` før hendelsene tømmes. Ved slike hendelser og etter hvert døgn, les [Bosatte](../../Source/Gardsspill/Kjerne/Slektsbok.cpp) og behold foreldrenes id for alle som er sett. Ta med personer på reise. Lagre par som minste og største id og noter første dag. Sammenlign antall unike par med antall parmeldinger. Gå bakover fra hver partner i bredden gjennom begge foreldre til ingen nye id-er finnes. Sammenlign de to listene uavhengig av spillets egen slektskontroll.
4. Etter hvert tolvte døgn, tell alle bosatte etter alder, voksne uten partner og par. Sammenlign foreldre for hvert uordnet par av bosatte for å telle søsken. Kontroller ved hvert årsskifte at aldersgruppene summerer til antallet bosatte, at to personer per par pluss enslige gir alle voksne, og at fire pluss fødte og innflyttede minus dem som er borte gir samme folketall.

Dette er ti forløp med samme måte å spille på. De viser hvordan reglene virker sammen, men måler ikke forskjellen fra 0.9.
