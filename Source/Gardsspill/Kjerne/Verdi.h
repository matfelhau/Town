#pragma once
// Bytte uten penger. Bruk vareindeksene fra Vare.h og regn fra hver husstands eget lager.
#include "Vare.h"
#include <iosfwd>

namespace gard::verdi
{
struct Vareinfo { int grunnverdi, dagsbehov, dager, reserve; }; // per person. 0 dager betyr fram til våren
struct Lager { int antall = 0, folk = 0, dagerTilVaar = 0; bool operator==(const Lager&) const = default; };
struct Parti { int vare, antall; Lager lager; }; // lager hos den som vurderer handelen, før byttet

int Verdi(int vare, Lager l);                   // én enhet, 0 ved ukjent vare eller ugyldig lager
int Rettferdig(int gir, int faar);              // forskjell i verdi. 0 er jevnt, positivt er godt for denne siden
int Rettferdig(Parti gir, Parti faar);          // hele partier, med endret verdi for hver enhet. Ulovlig bytte gir negativt svar
void Skriv(std::ostream& o, const Lager& l);
bool Les(std::istream& i, Lager& l);
}
