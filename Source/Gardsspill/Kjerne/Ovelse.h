#pragma once
#include <iosfwd>
#include <map>
#include <utility>

namespace gard::ovelse
{
constexpr int UTGAVE = 1, MAKS_LAG = 32, MAKS_OKTER = 10, ARBEID_PER_PERSON = 10000;
constexpr int GRUNNMOT = 20, PER_OKT = 5, MED_KAPTEIN = 10, TAP = 15;
using Tropp = std::map<int,int>; // personnummer og tillit fra de andre
struct Lag
{
	std::map<std::pair<int,int>,int> sammen;
	int kaptein = 0;
	bool falt = false;
	bool operator==(const Lag&) const = default;
};
// Kall ved ukas fellesøvelse. Hele troppen må ha tid. Svaret er brukt arbeid.
int Ov(Lag& l, const Tropp& folk, int ledig);
void Velg(Lag& l, const Tropp& folk); // før slaget
void Fall(Lag& l, int person);
int Mot(const Lag& l, const Tropp& folk); // hvor lenge de holder stand
void Skriv(std::ostream& o, const Lag& l);
bool Les(std::istream& i, Lag& l);
}
