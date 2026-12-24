#pragma once
#include <cstdint>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::bottekjede
{
constexpr int TIKK = 30, BRENNETID = 12, GNISTER = 3, NAER = 4;
constexpr int START = 12, VEKST = 2, REGN = 4, VANN = 12;
struct Tak { int id = -1, x = 0, y = 0; };
struct Hus
{
	int x = 0, y = 0, flamme = 0, alder = 0, verst = 0;
	bool nede = false;
	bool operator==(const Hus&) const = default;
};
struct Brann
{
	std::map<int, Hus> hus;
	int vindX = 0, vindY = 0; // retningen vinden blåser mot under brannen
	bool operator==(const Brann&) const = default;
};
struct Kjede { int hus = -1, vei = 0; std::vector<int> folk; }; // ruter langs vannveien og frivillige i rekkefølge
struct Ledd { int id, hus, rute; bool operator==(const Ledd&) const = default; }; // rute 0 er ved vannet

Brann Lyn(const std::vector<Tak>& tak, int vindX, int vindY, uint32_t slump);
bool Brenner(const Brann& b);
// Hvert TIKK så lenge det brenner. Én kjede per hus. Svaret er hvor folk stilte seg dette steget.
std::vector<Ledd> Steg(Brann& b, const std::vector<Kjede>& kjeder, bool regn);
void Skriv(std::ostream& o, const Brann& b);
bool Les(std::istream& i, Brann& b);
}
