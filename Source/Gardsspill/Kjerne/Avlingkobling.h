#pragma once
#include "Avling.h"
#include <array>
#include <map>

namespace gard { class Bygd; }
namespace gard::avlingkobling
{
struct Jord
{
	bool saadd = false, vaat = false, moden = false;
	std::array<avling::Plante,avling::ANTALL> planter{};
	bool operator==(const Jord&) const = default;
};
struct Utbytte
{
	long long mat = 0, arbeid = 0;
	bool operator==(const Utbytte&) const = default;
};
struct Forsok
{
	std::map<int,Jord> jord;
	std::array<Utbytte,avling::ANTALL> sum{};
	bool operator==(const Forsok&) const = default;
};

// Etter hver Tikk. Samme ruter og arbeidstidspunkter for alle vekster.
void Folg(Forsok& f, const Bygd& g, int kvalitet);
void Skriv(std::ostream& ut, const Forsok& f);
bool Les(std::istream& inn, Forsok& f);
}
