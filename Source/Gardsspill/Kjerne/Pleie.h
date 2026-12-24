#pragma once
#include "Krigsfolk.h"
#include "Lege.h"

namespace gard::pleie
{
constexpr int UTGAVE = 1;
struct Vakt
{
	int dag = -1, lege = -1; // én post per lege, hindrer ny runde etter lasting
	bool operator==(const Vakt&) const = default;
};
struct Runde
{
	std::vector<int> egne; // send videre som stelt i lege::Dogn
	std::vector<krigsfolk::Hendelse> svar; // Lege har allerede endret fangen og forholdene
};
// Én samlet kø om morgenen. Fjern egne som fikk hjelp før neste lege tar sin runde.
Runde Morgen(Vakt& v, int dag, int id, int plasser, const std::vector<lege::Pasient>& egne,
	krigsfolk::Krigsfolk& k, std::vector<hevn::En>& folk, const hevn::Hevner& h);
void Skriv(std::ostream& o, const Vakt& v);
bool Les(std::istream& i, Vakt& v);
}
