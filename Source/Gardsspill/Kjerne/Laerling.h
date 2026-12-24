#pragma once
// Alle ferdigheter oppgis i poeng fra Person. Bygda eier folkene og fører økningen.
#include "Person.h"

namespace gard::laerling
{
using person::Fag;
constexpr int PLASSER = 2;
struct Person
{
	int id = -1; Fag fag = Fag::Ingen; int ferdighet = 0;
};
struct Kandidat
{
	Person mester;
	bool slekt = false, venn = false; // i forhold til den som velger
};
struct Avtale
{
	int mester = -1; Fag fag = Fag::Ingen;
	bool operator==(const Avtale&) const = default;
};

class Laeretid
{
public:
	// Om morgenen for hver søker. Kandidatene er voksne som bor i bygda.
	int Velg(Person elev, bool ungVoksen, const std::vector<Kandidat>& kandidater);
	const Avtale* Hos(int elev) const;
	void Borte(int id); // straks noen dør eller drar
	// Ved øvelse i lærefaget. Returnerer hele framgangen, med bonus bare når de arbeider sammen.
	int Ov(Person elev, Person mester, bool sammen, int vanlig) const;
	bool operator==(const Laeretid&) const = default;
private:
	std::map<int, Avtale> avtaler;
	bool Ledig(int mester) const;
	friend void Skriv(std::ostream&, const Laeretid&);
	friend bool Les(std::istream&, Laeretid&);
};
void Skriv(std::ostream& o, const Laeretid& l);
bool Les(std::istream& i, Laeretid& l);
}
