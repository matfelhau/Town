#pragma once
#include "Gjeld.h"
#include "Person.h"

namespace gard::kausjon
{
struct Lofte
{
	int venn;
	bool stukketAv = false;
	bool operator==(const Lofte&) const = default;
};
struct Bok
{
	gjeld::Bok laan;
	std::map<gjeld::Krav, Lofte> lofter;
	bool operator==(const Bok&) const = default;
};
struct Oppgjor
{
	gjeld::Oppgjor fraLaaner;
	int venn = -1, fraVenn = 0;
	bool operator==(const Oppgjor&) const = default;
};

// Etter at giver og låner har sagt ja. Vennen velger ut fra forholdet til låneren og egne varer.
int Laan(Bok& b, gjeld::Krav k, int antall, int dag, int venn, person::Forhold forhold);
// Bruk disse også ved tidlig oppgjør så løftet følger kravet helt til det slettes.
int Betal(Bok& b, gjeld::Krav k, int antall);
int Arbeid(Bok& b, gjeld::Krav k, int okter);
// Ved flukt straks, ellers ved forfall. Prøv igjen ved rest. mistetTillit varsler bruddet én gang.
Oppgjor Forfall(Bok& b, gjeld::Krav k, int dag, bool girUtsettelse, bool stukketAv);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
