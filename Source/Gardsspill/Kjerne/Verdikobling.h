#pragma once
#include "Verdi.h"
#include <array>
#include <map>

namespace gard { class Bygd; }

namespace gard::verdikobling
{
using Varer = std::array<verdi::Lager, VARER>;
struct Oversikt
{
	Varer felles{};
	std::map<int, Varer> hus; // husets id. Familier som deler hus, regnes sammen som i Bygd::Bor
	bool operator==(const Oversikt&) const = default;
};

Oversikt Morgen(const Bygd& g);
void Skriv(std::ostream& o, const Oversikt& v);
bool Les(std::istream& i, Oversikt& v);
}
