#pragma once
// Les av ved dagens slutt. Ingen skjulte dødsfall eller endringer i bygda.
#include "Skikker.h"
#include <set>

namespace gard { class Bygd; }
namespace gard::skikkerkobling
{
constexpr int VERSJON = 1, MAKS_KRIGER = 10000;
struct Bok
{
	skikker::Skikker skikker;
	std::set<int> krig;
	int graver = 0;
	bool sult = false; // noen har gått uten mat denne vinteren
	bool operator==(const Bok&) const = default;
};
struct Nytt
{
	int dode = 0, fred = 0;
	bool sultevinter = false;
	bool operator==(const Nytt&) const = default;
};
// Ved daggry kan bygda vise markeringene. Kall Kveld siste tikk før neste daggry.
std::vector<skikker::Skikk> Morgen(const Bygd& g, const Bok& b);
Nytt Kveld(const Bygd& g, Bok& b);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
