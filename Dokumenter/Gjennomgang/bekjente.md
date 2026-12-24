# Hvilke bekjentskaper tåler å bli glemt?

**Behold poengene.** På frø 7 etter ti år sparte det 518 byte å fjerne bare nøytrale poster med null poeng. Å utelate navnekopier sparte 3 167 byte og ga identisk lagring etter at navnene ble satt tilbake. Ingen av grepene hindrer at antallet par kan vokse med folketallet.

## Samme by før og etter endringen

På `a7eed45` brukte jeg `Juks::Lag(g,Juks::Oppsett::Stor,7,41)`, som starter med NyVerden. Jeg kjørte 120 døgn à 5 400 vanlige tikk uten ny hjelp. Ved slutten av hvert år målte jeg en ny kopi av samme by for hvert forslag. Originalen gikk videre uten endringer. Alle tall er byte fra hele `Lagre()`. Ved start var det 30 folk og 182 429 byte.

| År | Folk | Poster | Uendret | Null poeng | Inntil 10 poeng | Inntil 39 poeng | Uten like navn |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | 34 | 986 | 216 259 | 215 766 | 213 286 | 205 050 | 213 359 |
| 10 | 34 | 973 | 224 949 | 224 431 | 223 936 | 222 384 | 221 782 |

En post går én vei. Etter ti år var det 233 vennskap og 57 uvennskap telt slik. 15 personer sørget. Ved lasting sjekket jeg antall venner og uvenner for hver person, begge foreldre, partner og alle fire tapsfeltene. Ingen endret seg. Original og kopiene med grensene 0 og 10 gikk ett døgn videre etter lasting. Da var alle forholdsnivåer like og resten av lagringen identisk når selve tabellene med bekjente ble holdt utenfor.

## Hvorfor det likevel kan endre et vennskap

Jeg ga hver glemt forbindelse 35 poeng for hjelp i en egen kopi, med samme handling i originalen. Dette er en grenseprøve. Vennskap starter ved 40. En person med fem poeng blir venn etter hjelpen, mens en som starter på nytt med null, mangler fem. `Person.cpp` bruker tidligere verdi både i `Endre` og når to prater. `Savn` fjerner allerede posten når noen dør eller drar.

| Grense | Poster fjernet etter ti år | Ulikt nivå etter hjelpen |
|---|---:|---:|
| 0 | 20 | 0 |
| 10 | 40 | 16 |
| 39 | 100 | 76 |

## Forslag prøvd i kopi

Her er selve uttaket før lagring, med `folk` satt sammen av id, mor og far for alle i bygda og `foer = b.Foer()`. Samme filter med absoluttverdien av poengene opptil 10 og 39 ga de to andre kolonnene. Jeg lot alle par med en sørgende, en partner eller slektskap være. En tidligere venn eller en som fortsatt bærer nag blir heller ikke glemt.

```diff
+for (auto& f : b.folk) for (auto& a : b.folk) if (a.id > f.id) {
+    auto& x = f.person; auto& y = a.person;
+    if (f.partner == a.id || a.partner == f.id || person::Sorger(x,b.Dag()) || person::Sorger(y,b.Dag())) continue;
+    auto fri = [&](auto& p,int id) {
+        auto i = p.kjente.find(id);
+        if (i == p.kjente.end()) return true;
+        auto& k = i->second;
+        return k.nivaa == person::Forhold::Bekjent && !k.venn && !k.hat && !k.tall && !k.vekt
+            && k.aarsak == person::Aarsak::Ingen && (!k.sist || b.Dag()-k.sist >= person::NAG_HVILE);
+    };
+    if (!fri(x,a.id) || !fri(y,f.id) || familie::Slekt(folk,f.id,a.id,foer)) continue;
+    x.kjente.erase(a.id); y.kjente.erase(f.id);
+}
```

I navneforsøket tømte jeg i stedet bare `k.navn` når det var likt et ikke-tomt navn hos en annen nålevende id i bygda. Etter lasting satte jeg inn navnet fra samme id og sammenlignet alle byte. Det fungerte alle ti år. Et ekte format må skille utelatt fra opprinnelig tomt navn og fortsatt lese eldre filer. Ekstra merking er ikke medregnet. Med 34 folk ble det ikke flere bekjentskaper fra år én til ti. Dette forsøket alene sier lite om hvor mye en by med 200 folk kan spare.
