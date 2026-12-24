# Slektskontrollen glemmer en besteforelder

På `3ea632b` godtar `KanBliPar` en besteforelder og et voksent barnebarn som par når forelderen mellom dem ikke lenger står i folkelisten. Spilleren kan dermed få et par i rett oppstigende linje hvis de øvrige vilkårene for par er oppfylt. Prøven viser beslutningen i familiemodulen, ikke en gjennomspilt romanse.

I `Kjerne/Familie.cpp` linje 49–73 går `Aner` oppover i familien ved å slå opp hver person i dagens folkeliste. Barnebarnet husker fortsatt morens id, men når moren flytter, stopper søket før mormoren. `Bygd.cpp` linje 348 bruker dette svaret ved pardannelse.

**Forslag**

Behold foreldrenes id-er i et slektsregister også etter utflytting. La `Slekt` bruke registeret og ta det med i både lagring og lasting. Prøv med et mellomledd som flytter før paret møtes, også etter lasting.

Prøven skriver `0 1`. Første tall er svaret med alle tre i bygda. Andre tall er svaret etter at moren flytter. Begge skal være 0.

## Gjenskap fra prosjektroten

```bash
k=Source/Gardsspill/Kjerne
bygg=$(mktemp -d)
cat > "$bygg/prov.cpp" <<'CPP'
#include "Familie.h"
#include <iostream>
using namespace gard::familie;
int main(){
    Folkeliste by(3);
    for(int i=0;i<3;++i){ by[i].id=i+1; by[i].alder=60-18*i; }
    by[1].mor=1; by[2].mor=2;
    std::cout<<KanBliPar(by,1,3)<<" ";
    by.erase(by.begin()+1);
    std::cout<<KanBliPar(by,1,3)<<"\n";
}
CPP
g++ -std=c++20 -O2 -pthread -I"$k" "$bygg/prov.cpp" "$k"/*.cpp -o "$bygg/prov" && "$bygg/prov"
```
