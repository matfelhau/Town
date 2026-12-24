#pragma once
#include "Gjenreising.h"
#include <iosfwd>

namespace gard { class Bygd; }
namespace gard::gjenreising
{
struct Kobling
{
	int dag = 0, flest = 0; // største antall voksne hittil, også de på reise
	bool operator==(const Kobling&) const = default;
};
struct Raad
{
	Bygda naa, etter;
	int tapt = 0; // tenkt tap av voksne hjemme, null når det ikke kan måles
};

// Leser bygda én gang om morgenen. Tenkte tap blir aldri tatt med videre.
Raad Morgen(Kobling& k, const Bygd& g);
void Skriv(std::ostream& o, const Kobling& k);
bool Les(std::istream& i, Kobling& k);
}
