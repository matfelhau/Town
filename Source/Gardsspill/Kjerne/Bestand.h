#pragma once
#include <iosfwd>
#include <iterator>
#include <vector>

namespace gard::bestand
{
// Nummeret lagres. Legg nye slag sist. Hvert slag har sitt eget kart over leveområder.
struct Slag { int tak, vekst, reserve; }; // antall ved balanse, tilvekst per dag, minst så mange blir igjen ved flytting
constexpr int VILT = 0, FISK = 1;
inline constexpr Slag SLAG[] = {
	{24, 1, 12}, // vilt
	{48, 3, 24}, // fisk
};
struct Bestand
{
	int slag = VILT;
	std::vector<int> antall; // ett tall per område, i fast rekkefølge
	bool operator==(const Bestand&) const = default;
};
struct Nabo { int a, b; }; // kan gå begge veier, for fisk bare gjennom vann
int Ta(Bestand& b, int omraade, int onsket); // gir nøyaktig det som ble tatt
void Morgen(Bestand& b, const std::vector<Nabo>& naboer);
void Skriv(std::ostream& ut, const Bestand& b);
bool Les(std::istream& inn, Bestand& b);
}
