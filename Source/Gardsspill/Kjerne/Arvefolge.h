#pragma once
#include <iosfwd>
#include <vector>

namespace gard::arvefolge
{
constexpr int SLITEN = 3, FRI = -1;
struct Verv
{
	int leder = FRI, sist = 0, sliten = 0;
	int forrige = FRI, foreslaatt = FRI; // mens folk tenker over anbefalingen
	bool operator==(const Verv&) const = default;
};
struct Kandidat
{
	int id;
	bool voksen, vil, lederbarn, erfaren;
};
struct Velger
{
	int id;
	bool voksen, stolerPaaLeder, kjennerKandidaten, motFordeler;
};
struct Svar
{
	int gikkAv = FRI, anbefalt = FRI, valgt = FRI;
	int ja = 0, nei = 0, protester = 0; // protester mot familiefortrinn inngår i nei
	bool faltBort = false;
	bool operator==(const Svar&) const = default;
};

// Én gang om morgenen, med dagens folk. Lederbarn betyr voksent eller ungt barn av den avtroppende.
// Dagen etter avgangen får de andre voksne svare. Uten flertall står vervet åpent for vanlig valg.
Svar Morgen(Verv& v, int dag, bool utslitt, const std::vector<Kandidat>& kandidater, const std::vector<Velger>& velgere);
void Skriv(std::ostream& o, const Verv& v);
bool Les(std::istream& i, Verv& v);
}
