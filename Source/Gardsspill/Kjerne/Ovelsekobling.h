#pragma once
// Måler ved siden av bygda. Arbeid er poeng som måtte ha gått til øvelsen, ikke et trekk i bygda.
#include "Ovelse.h"

namespace gard { class Bygd; }
namespace gard::ovelsekobling
{
constexpr int VERSJON = 1, UKE = 7, NORMALFART = 100;
struct Bok
{
	ovelse::Lag lag;
	int dag = 0; // sist avlest, så samme øvelse aldri betales to ganger
	bool operator==(const Bok&) const = default;
};
struct Dag
{
	ovelse::Tropp vakter;
	int kaptein = 0, arbeid = 0, mulig = 0, mot = 0;
	bool operator==(const Dag&) const = default;
};
// Kall ved tall::VAKT_SOVER, når vaktene er oppe. Kapteinen er den laget ville valgt ved slag i dag.
Dag LesDag(const Bygd& g, Bok& bok);
void Skriv(std::ostream& o, const Bok& bok);
bool Les(std::istream& i, Bok& bok);
}
