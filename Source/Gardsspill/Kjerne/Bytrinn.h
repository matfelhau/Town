#pragma once
// Bygda teller opp hver morgen. Trinnet beholdes også etter uår.
#include <iosfwd>
#include <string>

namespace gard::bytrinn
{
enum class Trinn : int { Leir, Landsby, By, Storby, Antall };
constexpr int DAGER = 3; // antall morgener på rad før byen går opp ett trinn
struct Krav { int folk, hus, matdager; };
struct By { int folk = 0, senger = 0, hus = 0, matdager = 0; bool operator==(const By&) const = default; };
struct Tilstand
{
	Trinn trinn = Trinn::Leir; int dager = 0, dag = 0; // morgener på rad, og siste dag telt
	bool operator==(const Tilstand&) const = default;
};

const char* Navn(Trinn t);
By Neste(Trinn t, By b); // underskuddet for neste trinn. Én seng per person i kravet
std::string Mangler(By behov); // teksten for svaret fra Neste, tom når alt er oppfylt
bool Morgen(Tilstand& s, By b, int dag); // true ved opprykk, dagene telles fra 1
bool Truet(Trinn t, By b);
void Skriv(std::ostream& o, const Tilstand& s);
bool Les(std::istream& i, Tilstand& s);
}
