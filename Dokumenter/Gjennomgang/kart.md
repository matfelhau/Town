# To leveringer i samme tikk

I `Source/Gardsspill/Kjerne/Statistikk.cpp:255–260` beregnes straksleveringer ut fra netto økning per lager. Koden leter etter én person som ga fra seg hele økningen. Begge feilene nedenfor oppstår uten kartfrø, med to personer som allerede står på lager ved dagens start. Vareregnskapet stemmer.

Programmet skriver ved på lager, «Goods carried home», Bos leveranser og Idas leveranser, i den rekkefølgen. Begge linjer skulle vist `6 6 3 3`.

1. **Samme lager gir null leveranser.** Første linje viser `6 0 0 0`. Bygda har fått seks ved. Ingen bar seks alene, så både totalen og begge personene mangler leveransene.
2. **Hvert sitt lager gir Bo æren for alt.** Andre linje viser `6 6 6 0`. Når begge leverer tre, velges første treff to ganger. Dette påvirker sammenligningen av folk selv om totalen er riktig.

Registrer hver faktisk overføring med person, mottakende lager og antall. Bruk den også for leveranser som starter og slutter i samme tikk. La samme overføring telle bare én gang på tvers av denne koden og den ordinære opptellingen på linje 236.

## Gjenskap fra prosjektroten

```bash
k=Source/Gardsspill/Kjerne
bygg=$(mktemp -d)
cat > "$bygg/prov.cpp" <<'CPP'
#include "Statistikk.h"
#include <iostream>
using namespace gard;
static void Lever(bool delt)
{
	Bygd g; g.Start(12,12); g.NyTing(Slag::Lager,2,2,3,2);
	if (delt) g.NyTing(Slag::Lager,7,2,3,2);
	g.NyFolk("Bo",2,3); g.NyFolk("Ida",delt ? 7 : 3,3);
	for (auto& f : g.folk) { f.vare = VED; f.antall = 3; g.laget[VED] += 3; }
	gard::stat::Statistikk s; s.Start(g); g.Tikk(); s.Folg(g);
	std::cout << g.Antall(VED) << " " << s.Alt(gard::stat::R_LEVERT);
	for (auto& f : g.folk) std::cout << " " << s.folk.at(f.id).levert;
	std::cout << "\n";
}
int main() { Lever(false); Lever(true); }
CPP
g++ -std=c++20 -O2 -pthread -I"$k" "$bygg/prov.cpp" "$k"/*.cpp -o "$bygg/prov" && "$bygg/prov"
```
