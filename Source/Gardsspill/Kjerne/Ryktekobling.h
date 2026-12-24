#pragma once
#include "Rykte.h"
#include <set>
#include <utility>

namespace gard { class Bygd; }
namespace gard::ryktekobling
{
struct Bok
{
	rykte::Historie historie;
	uint32_t fro = 0;
	int sist = -1;
	std::set<std::pair<int,int>> samtaler; // dagens par, også fra før de hørte historien
	bool operator==(const Bok&) const = default;
};
struct Nytt
{
	int forsok = 0, vedBaal = 0, horte = 0;
	bool operator==(const Nytt&) const = default;
};
bool Start(const Bygd& g, Bok& b, int vitne, int alvor, uint32_t fro);
Nytt EtterTikk(const Bygd& g, Bok& b);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
