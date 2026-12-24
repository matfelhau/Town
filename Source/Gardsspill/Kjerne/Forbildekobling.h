#pragma once
// Leses etter morgenens skole og jobber, uten å endre bygda. Se Forbilde.h for valgene.
#include "Forbilde.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::forbildekobling
{
struct Bok
{
	int sist = 0;
	std::map<int, forbilde::Ungdom> unge; // bare dem som fortsatt er barn
	bool operator==(const Bok&) const = default;
};
std::map<int, forbilde::Dag> Morgen(Bok& bok, const Bygd& g);
void Skriv(std::ostream& o, const Bok& bok);
bool Les(std::istream& i, Bok& bok);
}
