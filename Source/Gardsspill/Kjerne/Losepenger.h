#pragma once
// Naboenes del av løsepengene. Bygda fører de innsamlede varene som en egen beholdning.
// Fangebytte beholder ansvaret for fangens valg, betalingen og hjemreisen.
#include "Fangebytte.h"
#include <array>
#include <iosfwd>
#include <map>

namespace gard::losepenger
{
using Lager = std::array<int, fangebytte::SLAG>;
struct Nabo
{
	Lager lager = {}, trenger = {}; // husstanden beholder det den selv trenger
	int tillit = 0; bool familie = false;
	bool operator==(const Nabo&) const = default;
};
using Hus = std::map<int, Nabo>; // husstandens id
struct Innsamling
{
	fangebytte::Hvem fange;
	uint32_t hos = 0; int vare = -1, sist = -1;
	std::map<int, int> gitt; // varene er trukket fra hver giver, men ennå ikke betalt
	bool operator==(const Innsamling&) const = default;
};
struct Svar
{
	int vare = -1, samlet = 0, tilbake = 0;
	fangebytte::Betaling betalt; // før dette inn hos motparten
	int felles = 0; // av tilbake: det som bygda må ta imot fordi giveren er borte eller lageret fullt
	bool operator==(const Svar&) const = default;
};

bool Start(Innsamling& p, const fangebytte::Register& r, fangebytte::Hvem hvem);
int Antall(const Innsamling& p);
// Etter dagens valg i Fangebytte, også ved avslag, bytte og flukt. Vent med å gjenbruke fangens id til potten er tømt.
Svar Morgen(Innsamling& p, int dag, fangebytte::Register& r, Hus& hus);
void Skriv(std::ostream& o, const Innsamling& p);
bool Les(std::istream& i, Innsamling& p);
}
