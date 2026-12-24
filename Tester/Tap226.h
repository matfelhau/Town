#pragma once
#include "Vare.h"

namespace tap226
{
enum Grunn { Spist, Varme, IngenPlass, Gruve, Smie, Bygg, Salg, Sendt, Ran, Fakkel, Ulver, Rotter, Brann, Antall };
struct Tall { long long sum[Antall][gard::VARER] = {}; };
inline Tall tall;
inline void Tell(Grunn g, int vare, int n) { tall.sum[g][vare] += n; }
}
