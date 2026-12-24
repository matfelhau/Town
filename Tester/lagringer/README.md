# Små bygder fra gamle utgaver

Hver fil er direkte utdata fra den oppgitte utgavens `Bygd::Lagre()`, uten endringer i merket eller innholdet. Bruk samme oppsett for nye merker.

| Fil | Commit |
| --- | --- |
| GARD2.txt | 101429a3996c4fb6e83cf6afefc2a8baa9b4ea1d |
| GARD3.txt | 9eaece0b89ea622dc8ef1871acfbaae5b1a58b36 |
| GARD4.txt | 871aebd00421ad67a03579e28565be9be0a223d5 |
| GARD5.txt | a3ee75e21ed98f66d938c6271f32049c0703b641 |
| GARD6.txt | 68ae4b093617bc5fa5897df6a67c149be1b34971 |
| GARD7.txt | 76d563a66c9a95c0a1cf785cefe5ee82abc21e16 |
| GARD8.txt | ba6f3c2cb9f882995d50f4c44aa09c4343c7d0ed |
| GARD9.txt | 76db5f05d8c269962c042ea57372c92cd94e17c4 |
| GARD10.txt | 16777c2a004073a4470d9b54dee9bdd9ca8e7dbe |
| GARD11.txt | 19d063df15299e9c603e23a30d9891a219b55349 |
| GARD12.txt | 3065b705aa723c87fe3f535e629e7cb33707b21b |
| GARD13.txt | 29b3b4983bc763462c71a9563a8e9952105c9cfe |
| GARD14.txt | f989a538453d1d5b80069ace9be2aaa638dca456 |
| GARD15.txt | 6ccb4190df2aeffdd0ddfb7cae46e1736123f4bd |
| GARD16.txt | 9c51790dfc397865c4912773966bc137cd7cef88 |

`GARD12-tomt.txt` er fra samme commit som GARD12, men en større bygd: to hus, åtte folk og en hustomt som har fått den første veden. Den brukes av `husarbeid_test`.

Legg denne koden i `lag.cpp` utenfor repoet.

```cpp
#include "Bygd.h"
#include <iostream>
using namespace gard;
int main() {
    Bygd g; g.Start(16, 12);
    g.NyTing(Slag::Baal, 8, 6);
    g.NyTing(Slag::Hus, 2, 2, 4, 3);
    int l = g.NyTing(Slag::Lager, 10, 3, 3, 2);
    g.GiVarer(l, VED, 11); g.GiVarer(l, STEIN, 7);
    g.GiVarer(l, FISK, 9); g.GiVarer(l, KAAL, 15);
    g.NyFolk("Ida", 7, 6); g.NyFolk("Bo", 9, 6);
    for (int i = 0; i < 180; ++i) g.Tikk();
    std::cout << g.Lagre();
}
```

Fra prosjektroten, med `ref` satt til committen i tabellen og `kilde` til full sti til lag.cpp, kjør i Bash. Resultatet havner i en egen midlertidig mappe.

```bash
d=$(mktemp -d)
git archive "$ref" Source/Gardsspill/Kjerne | tar -x -C "$d"
k=$d/Source/Gardsspill/Kjerne
g++ -std=c++20 -pthread -I"$k" "$kilde" "$k"/*.cpp -o "$d/lag"
"$d/lag" > "$d/ut"
head -c5 "$d/ut"
```

Sammenlign med `cmp "$d/ut" Tester/lagringer/GARD2.txt` for GARD2, og tilsvarende for de andre merkene.
