#pragma once
#include "Tyveri.h"
#include <map>
#include <vector>

namespace gard { class Bygd; }
namespace gard::tyverikobling
{
struct Maaling
{
	int dag = 0;
	std::map<int,tyveri::Tilstand> folk;
	bool operator==(const Maaling&) const = default;
};
struct Rad
{
	int id;
	tyveri::Liv liv;
	tyveri::Handling tatt;
};
// Etter Meningsmorgen. Dagens lagre leses på nytt. Ingen kveld eller tilbakelevering i denne målingen.
std::vector<Rad> Morgen(Maaling& m, const Bygd& g);
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
