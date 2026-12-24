#pragma once
#include "Holdbarhet.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::holdbarhetkobling
{
using Varer = std::array<int, VARER>;
using Teller = std::array<long long, VARER>;
struct Forsok
{
	holdbarhet::Lager lager;
	Teller svinn{}, manglet{}, vintermangel{};
	bool operator==(const Forsok&) const = default;
};
struct Tilstand
{
	std::map<int, Varer> sist;
	Teller inn{}, ut{};
	Forsok vanlig, tork;
	bool operator==(const Tilstand&) const = default;
};

// Les ved start, etter hvert tikk og etter spillerens endringer. Inn og ut er målt per lager.
void LesAv(Tilstand& s, const Bygd& g);
void Skriv(std::ostream& o, const Tilstand& s);
bool Les(std::istream& i, Tilstand& s);
}
