#pragma once
#include <cstdint>
#include <iosfwd>
#include <vector>

namespace gard::leteaksjon
{
constexpr int UTGAVE = 1, MAKS_STEDER = 128, MAKS_LETERE = 12;
constexpr int SAMMEN = 2, HUND = 2, ROP = 8, VIL_LETE = 2;
struct Nabo
{
	int id = -1;
	bool voksen = false, ledig = false, forelder = false, kjenner = false;
	int omsorg = 0; // fra -1 til 1
};
struct Sok
{
	int barn = -1, runder = 0, undersokt = 0, mal = -1;
	std::vector<int> steder; // trygge ruter, målet skal ikke vises før barnet er funnet
	bool operator==(const Sok&) const = default;
};
struct Rapport
{
	std::vector<int> leter;
	bool spor = false, pause = false;
	int funnet = -1, sted = -1;
	bool operator==(const Rapport&) const = default;
};
bool Start(Sok& s, int barn, std::vector<int> steder, uint32_t slump);
Rapport Steg(Sok& s, const std::vector<Nabo>& naboer, bool morkt, bool hund, bool plagg);
void Skriv(std::ostream& o, const Sok& s);
bool Les(std::istream& i, Sok& s);
}
