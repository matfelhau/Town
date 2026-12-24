#pragma once
#include <iosfwd>

namespace gard { class Bygd; }
namespace gard::nodmatkobling
{
struct Maaling
{
	int sist = -1, vakter = 0, tomt = 0, mangel = 0;
	long long sultne = 0, supper = 0; // personer uten vanlig mat summert over matvaktene, samme person kan telles igjen
	int dager = 0, barkdager = 0, sisteBarkdag = 0;
	bool operator==(const Maaling&) const = default;
};

// Én avlesning ved hver matvakt. Antatt bark er tilgjengelige enheter akkurat ved denne vakten.
// Ingen suppe tilsettes bygda. Returnerer antall som ville valgt bark denne gangen.
int LesAv(Maaling& m, const Bygd& g, int bark);
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
