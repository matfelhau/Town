#pragma once
#include "Sosken.h"
#include <set>

namespace gard { class Bygd; }
namespace gard::sosken
{
struct Opptelling
{
	int folk = 0, medSosken = 0, par = 0, halve = 0, uvisse = 0;
	bool operator==(const Opptelling&) const = default;
};
struct Kobling
{
	int tikk = -1, krangler = 0, mellomSosken = 0, mellomHalve = 0, ukjente = 0;
	std::set<int> sett, medSosken; // unike personer ved døgnskiftene, også på reise
	Opptelling sist;
	long long pardogn = 0;
	bool operator==(const Kobling&) const = default;
};

// Én gang etter hvert tikk, før meldingene fra tikket tømmes.
// Ved døgnskiftet telles også søsken som aldri har kranglet.
void Tikk(Kobling& k, const Bygd& g);
void Skriv(std::ostream& o, const Kobling& k);
bool Les(std::istream& i, Kobling& k);
}
