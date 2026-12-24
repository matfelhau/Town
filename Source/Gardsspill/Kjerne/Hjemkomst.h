#pragma once
#include "Feide.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::hjemkomst
{
constexpr int INGEN = -1;
struct By
{
	int id;
	bool lever, arbeid, venn, kjentBesok; // noen som kjenner igjen rømlingen, er der i dag
};
struct Spor
{
	int romte, tidligst, sist;
	int by = INGEN;
	bool gjenkjent = false;
	bool operator==(const Spor&) const = default;
};
using Bok = std::map<int, Spor>; // samme person-id som i Feider::romt
struct Svar
{
	int bosatt = INGEN; // bynummer til simuleringen, ikke til spilleren
	int sett = INGEN; // bynummer ved første gjenkjennelse
	bool operator==(const Svar&) const = default;
};

// Ved en ny flukt fra spillerens bygd. Feide eier fortsatt navn, offer og beslutningen om å rømme.
bool Registrer(Bok& b, const feide::Romling& person, uint32_t slump);
// Én gang per morgen for hver levende rømling. Send bare andre byer, med de samme id-ene fra dag til dag.
Svar Morgen(Bok& b, int id, int dag, const std::vector<By>& byer);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
