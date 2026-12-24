#pragma once
#include <iosfwd>

namespace gard::lederstil
{
constexpr int VANLIG = 100, MAKS_RESPEKT = 6;
enum class Stil { Snill, Streng, Graadig, Antall };
struct Tilstand
{
	int dag = 0, leder = -1, respekt = 0;
	Stil stil = Stil::Antall;
	bool operator==(const Tilstand&) const = default;
};
struct Utslag
{
	int arbeid = VANLIG, humor = 0, respekt = 0; // prosent av vanlig arbeid, tillegg til humør, opptjente poeng
	const char* sagt = "";
};

// Én tilstand per lederplass. Ved dagens slutt, etter utført arbeid. Bare egen innsats teller.
bool Kveld(Tilstand& t, int dag, int leder, Stil stil, bool bidro);
Utslag Virkning(const Tilstand& t); // neste dags virkning for dem som følger lederen
void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
