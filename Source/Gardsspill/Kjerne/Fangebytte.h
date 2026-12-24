#pragma once
// Ett register for begge sider. Bruk fangens opprinnelige (frø, nummer) også etter et bytte.
#include "Krigsfolk.h"
#include <iosfwd>
#include <map>

namespace gard::fangebytte
{
using Hvem = hevn::Fremmed;
constexpr int VERSJON = 1, MAKS = 10000, LANG_TID = 20, MIN_REISE = 2, MAKS_REISE = 5;
constexpr int PROSENT = 100, GODTAR = 50, AVSLAG = 4; // en fjerdedel av kravet faller bort
struct Pris { const char* navn; int antall; };
inline constexpr Pris KRAV[] = {{"Food", 12}, {"Tools", 3}, {"Coins", 20}};
constexpr int SLAG = int(sizeof KRAV / sizeof *KRAV);

enum class Sted { Fanget, Underveis, Hjemme, BleIgjen };
struct Sak
{
	uint32_t hos = 0; Sted sted = Sted::Fanget;
	int vare = 0, krav = 0, dager = 0; // dager igjen på veien
	bool svart = false;
	bool operator==(const Sak&) const = default;
};
using Register = std::map<Hvem, Sak>;

// Ved fangst. Er saken avsluttet, må bygda først ta den ut av registeret.
bool Fanget(Register& r, Hvem hvem, uint32_t hos, uint32_t slump);
bool Forhandle(Sak& s, uint32_t slump); // ett forsøk. Ja ved lavere krav
void Nekt(Sak& s); // avviser varekravet, ikke et senere fangebytte

// Før betaling eller oppmøte. Etter lang tid kan fangen selv velge et nytt hjem.
bool VilBli(Sak& s, int dagerBorte, int trives);
struct Betaling
{
	int vare = -1, antall = 0; // samme post trekkes hjemme og legges til hos motparten
	bool operator==(const Betaling&) const = default;
};
Betaling Betal(Sak& s, int vare, int paaLager);
bool Bytt(Register& r, Hvem a, Hvem b, bool vaktA, bool vaktB); // på avtalt møtested

// Ved krigsfolk::Hendelse::Rommer. Vent med å føre personen inn hjemme til Morgen melder framkomst.
bool Flukt(Sak& s, uint32_t slump);
struct Ankomst { bool fremme = false, sulten = false, utslitt = false; bool operator==(const Ankomst&) const = default; };
Ankomst Morgen(Sak& s);
void Skriv(std::ostream& o, const Register& r);
bool Les(std::istream& i, Register& r);
}
