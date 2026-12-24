#pragma once
#include <iosfwd>

namespace gard::svindel
{
constexpr int UTGAVE = 1, TAP = 3, MAKS_GJELD = 2*TAP, DEL = 4;
enum class Knep { Ingen, Tommel, Sand, Kur, Antall };
struct Selger
{
	int tillitsgjeld = 0; // så mange åpne, ærlige handler trengs for å bli trodd igjen
	bool flyttet = false;
	bool operator==(const Selger&) const = default;
};
struct Tilbud
{
	Knep knep;
	int lovet;
	bool iNod, omreisende;
};
struct Kjoper
{
	bool vilKjope, kontrollveier, sjekkerBunn, syk;
	bool friskAvSegSelv; // utfallet fra sykdomsregelen, uavhengig av kuren
};
struct Svar
{
	int levert = 0;
	bool avslort = false, anbefaler = false;
	bool operator==(const Svar&) const = default;
};
// Avgjør avtalen før oppgjøret. Bare virkelig vare telles, aldri sand eller feil utslag på vekten.
Svar Handel(Selger& s, Tilbud t, Kjoper k);
bool Flytt(Selger& s);
void Skriv(std::ostream& o, const Selger& s);
bool Les(std::istream& i, Selger& s);
}
