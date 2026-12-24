#pragma once
// Én felles avlesning per morgen. Modellen disponerer ingen varer fra bygda.
#include "Samler.h"
#include "Barnestrek.h"
#include "Gjest.h"

namespace gard
{
class Bygd;
namespace samlerkobling
{
constexpr int VERSJON = 1, FUNN_HVER = 8, MAKS_BARN = 100000;
struct Maaling
{
	int dag = 0;
	samler::Samlinger samlinger;
	std::map<int,barnestrek::Barn> barn;
	gjest::Besok besok;
	bool operator==(const Maaling&) const = default;
};
struct Dagstall
{
	int funn = 0, gaver = 0, arvet = 0, barn = 0, kaker = 0, rop = 0, trodd = 0, oppfinnsomme = 0;
	int besok = 0, netter = 0, mat = 0, hjalp = 0, invitasjoner = 0;
	bool operator==(const Dagstall&) const = default;
};
// Kaker er en antatt felles bakst i dag. Spillet har ingen slik vare ennå.
Dagstall Se(Maaling& m, const Bygd& g, int kaker = 0);
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
}
