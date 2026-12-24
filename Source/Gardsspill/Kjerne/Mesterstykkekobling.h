#pragma once
// Følg varearbeid fra planen før et tikk til varen ligger i hendene på den som laget den.
#include "Mesterstykke.h"

namespace gard { class Bygd; }
namespace gard::mesterstykkekobling
{
constexpr int VERSJON = 1;
struct Arbeid
{
	int id, vare, bar; long long laget;
	person::Fag fag;
};
struct Spor { int tikk = -1; std::vector<Arbeid> arbeid; }; // brukes bare rundt ett tikk
struct Bok
{
	mesterstykke::Bok samling;
	int sist = -1;
	long long ferdig = 0, forsoek = 0;
	bool operator==(const Bok&) const = default;
};
void Foer(const Bygd& g, Spor& s);
void Etter(const Bygd& g, const Spor& s, Bok& b, uint32_t fro);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
