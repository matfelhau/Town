# Bo går helt til en fjernet åker

På samlegrenen `3ea632b` gir spilleren Bo en åker å dyrke og fjerner den etter ett tikk. Bo fortsetter til den tomme ruta (19, 12). Han kunne ha tatt en annen oppgave 83 tikk tidligere.

I `Kjerne/Bygd.cpp` linje 958–963 kaller `Fjern` funksjonen `TaBort` i `Vei.cpp` linje 49–54. Den oppdaterer kartet, men lar planen stå. Så lenge banen er åpen går Bo videre i `Tikk` på linje 896–899. Først i `Utfor` på linje 619 oppdager han at målet er borte.

**Forslag**

Når en åker eller tomt fjernes, avbryt planene som har den som mål og rydd også opp i leveranser med samme `tilTomt`. Behold varer som allerede er hentet. Prøv både en person på vei ut og en som bærer materialer, og sjekk vareregnskapet.

Prøven skriver `2 2 1 2` og `84 19 12`. Første linje viser åkerens id, målet før fjerning, om fjerningen lyktes og målet etterpå. Andre linje viser når målet ble forlatt og hvor Bo sto. Etter retting skal siste id i første linje være −1.

## Gjenskap fra prosjektroten

```bash
k=Source/Gardsspill/Kjerne
bygg=$(mktemp -d)
cat > "$bygg/prov.cpp" <<'CPP'
#include "Bygd.h"
#include <iostream>
using namespace gard;
int main(){
    Bygd g; g.Start(24,16);
    int id=g.NyFolk("Bo",1,1), a=g.Bygg(Slag::Aaker,19,12);
    g.GiOppgave(id,19,12); g.Tikk();
    auto& f=g.folk[0];
    std::cout<<a<<" "<<f.plan.maal<<" "<<g.Fjern(a)<<" "<<f.plan.maal<<"\n";
    while(f.plan.maal==a && g.tikk<200) g.Tikk();
    std::cout<<g.tikk<<" "<<f.x<<" "<<f.y<<"\n";
}
CPP
g++ -std=c++20 -O2 -pthread -I"$k" "$bygg/prov.cpp" "$k"/*.cpp -o "$bygg/prov" && "$bygg/prov"
```
