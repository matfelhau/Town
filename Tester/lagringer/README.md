# Små bygder fra gamle utgaver

Hver fil er direkte utdata fra den oppgitte utgavens `Bygd::Lagre()`, uten endringer i merket eller innholdet. Bruk samme oppsett for nye merker.

| Fil | Commit |
| --- | --- |
| GARD2.txt |  |
| GARD3.txt |  |
| GARD4.txt |  |
| GARD5.txt |  |
| GARD6.txt |  |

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
