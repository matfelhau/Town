# C244 – Ett besøk hver morgen

**Brannvarselet kom for sent for en spiller som ser innom hver morgen. Det første matvarselet kom tidsnok i alle tre bygdene.** På frø 1 sto én person med tom mage 114 tikk etter besøket på dag 11. Da hadde lageret allerede vært tomt i 1 941 tikk.

## Slik spilte jeg

Samlegren `c1202333` ved start. Vanlig vanskelighet, `NyVerden(fro,41)` som i [Meny.cpp](../../Source/Gardsspill/Meny.cpp#L88), tre år à tolv døgn. Jeg kjørte den innebygde [prøvespilleren](../../Source/Gardsspill/Kjerne/Provespiller.h) med standardvalg én gang ved hvert daggry. Den følger startmålene og tar senere hensyn til varsler. Ingen gratis varer, ingen ordre resten av dagen. Målingene gjelder hendelser i kjernen. Jeg har ikke prøvd hvor lenge meldinger står på skjermen i Unreal.

```cpp
Bygd g; g.NyVerden(fro, 41);
Provespiller p;
for (int d = 1; d <= 36; ++d)
{
    p.Tikk(g, DOGN - 1);
    for (int t = 0; t < DOGN; ++t)
    {
        g.Tikk();
        // Tell tomt matlager, folk med sult == 0 og meldinger her.
        g.hendelser.clear();
    }
}
```

| Frø | Nabobyer | Første tomme matlager | Tikk uten mat av 194 400 | Folk ved slutt | Mat / ved ved slutt |
|---:|---:|---|---:|---:|---:|
| 1 | 4 | Dag 10, tikk 3 459 | 23 496 | 8 | 136 / 11 |
| 2 | 5 | Aldri | 0 | 20 | 85 / 53 |
| 3 | 4 | Aldri | 0 | 20 | 72 / 24 |

Ingen dødsfall eller utflyttinger i disse tre kjøringene. Ingen fikk frost. Et tomt lager betyr ikke at noen allerede sulter.

## 1. Maten er første fare, og det er tid til å handle

Alle tre startet med fire voksne og 28 måltider. På tikk 3 000 kom «Nobody is making food». Ved besøket på tikk 5 400 var det fortsatt 20 måltider i alle bygdene. Prøvespilleren satte opp åkre. På frø 2 og 3 var lageret nede i ni måltider på tredje morgen før det tok seg opp.

Jeg gjentok de første seks døgnene med én ekstra ordre ved andre besøk. Etter `p.Tikk` på dag 2 fikk den tredje i `Provespiller::DeFire(g)` fiske med `GiJobb(id,Jobb::Fiske)`. Tredje morgen lå det **27, 26 og 28 måltider** på lager mot **17, 9 og 9** uten ordren. Det er fortsatt mulig å skaffe mat ved neste besøk. Denne kontrollen måler bare de første seks døgnene.

## 2. På frø 1 var vinterlageret tomt før første personvarsel

På dag 10 var det fem måltider igjen ved daggry og ingen med jobb som ga mat om vinteren. Lageret gikk tomt på tikk 52 059. På tikk 54 000 kom spilleren tilbake til tomt lager. Første person nådde null metthet på 54 114. Først på 59 400 fikk alle fire navngitte varsler om svakhet. På 64 800 fikk alle fire varsel om livsfare. De overlevde.

Spilleren kunne reagere på matlageret og de tidlige rådene. Den som venter på et personlig varsel, må håndtere sult som allerede har vart en stund.

## 3. Røyk og brann mellom to besøk

På frø 2 og 3 kom røykvarselet på tikk 192 600, på dag 36. Brannen tok varer på 193 800. Neste daggry var 194 400, altså **600 tikk for sent**. Frø 2 mistet 32 mat og 35 ved med hjelp på plass. Frø 3 mistet 72 mat og 63 ved uten hjelp.

[Brannregelen](../../Source/Gardsspill/Kjerne/Vinterfare.h#L22) setter røyk til `NATT - 900` og tap til `NATT + 300`. Tiltak må derfor være på plass før varselet når spilleren bare kommer om morgenen. Til sammenligning kom rottevarselet på frø 2 på tikk 172 800, akkurat ved et besøk. Hvis spilleren skal kunne svare på røyk ved daglige besøk, kan et varsel ved daggry eller en fast ordre til vaktene gi den muligheten.
