#pragma once
#include "Tall.h"
#include <iosfwd>

namespace gard::gjengrodd
{
constexpr int AAR = 4 * tall::AARSDAGER;
enum class Steg { Hus, Mose, Efoey, Smaatraer, Ruin, Skog, Revet };
struct Tilstand { Steg steg; int dager, prosent; const char* navn; };
inline constexpr Tilstand FORFALL[] = {
	{Steg::Hus,       0,       80, "House"},
	{Steg::Mose,      AAR,     65, "Moss"},
	{Steg::Efoey,     2 * AAR, 50, "Ivy"},
	{Steg::Smaatraer, 3 * AAR, 35, "Saplings"},
	{Steg::Ruin,      4 * AAR, 15, "Collapsed house"},
	{Steg::Skog,      5 * AAR,  0, "Forest"}
};
inline constexpr Tilstand REVET{Steg::Revet, 0, 0, "Demolished"};

struct Tomt
{
	int tommeDager = 0; // dager uten folk til sammen
	bool revet = false;
	bool operator==(const Tomt&) const = default;
};
struct Materialer { int ved = 0, stein = 0; bool operator==(const Materialer&) const = default; };

const Tilstand& Naa(const Tomt& t);
bool KanBo(const Tomt& t);
Steg Morgen(Tomt& t, bool bebodd); // før innflytting. En ruin kan ikke bebos
Materialer Riv(Tomt& t, Materialer kostet); // én gang, med det som faktisk gikk med til huset
void Skriv(std::ostream& o, const Tomt& t);
bool Les(std::istream& i, Tomt& t);
}
