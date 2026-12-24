#pragma once
#include "Vare.h"
#include <array>
#include <compare>
#include <iosfwd>
#include <map>

namespace gard::gjeld
{
constexpr int LAANEDAGER = 6, UTSETTELSE = 3;
struct Konto
{
	std::array<int, VARER> varer{};
	bool bo = false; // samme konto etter dødsfall. Barn har egne kontoer.
	bool operator==(const Konto&) const = default;
};
struct Krav
{
	int giver, laaner, vare;
	auto operator<=>(const Krav&) const = default;
};
struct Avtale
{
	int rest = 0, frist = 0;
	bool utsatt = false, brutt = false;
	bool operator==(const Avtale&) const = default;
};
struct Bok
{
	std::map<int, Konto> hus;
	std::map<Krav, Avtale> krav;
	bool operator==(const Bok&) const = default;
};
struct Oppgjor
{
	int betalt = 0, slettet = 0; // bare betalt flytter varer
	bool utsatt = false, mistetTillit = false;
	bool operator==(const Oppgjor&) const = default;
};

// Bare når begge husstandene har sagt ja. Lån er alt eller ingenting, betaling kan være delvis.
int Laan(Bok& b, Krav k, int antall, int dag);
int Betal(Bok& b, Krav k, int antall);
int Arbeid(Bok& b, Krav k, int okter); // utført arbeid etter avtale, én økt per enhet. Flytter ingen varer.
bool Dodsbo(Bok& b, int hus); // når den siste voksne dør. Gjør opp fra boet før resten arves.
Oppgjor Forfall(Bok& b, Krav k, int dag, bool girUtsettelse);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
