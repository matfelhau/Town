#pragma once
#include "Kunnen.h"
#include <map>
#include <vector>

namespace gard { class Bygd; }
namespace gard::kunnenkobling
{
struct Tilstand { std::map<int, kunnen::Kunnen> folk; };
struct Valg
{
	int id; person::Fag fag; int grense; kunnen::Slag slag;
	bool operator==(const Valg&) const = default;
};
// Ved start og etter hvert tikk. Gir bare valgene som ble gjort denne gangen.
std::vector<Valg> Tikk(Tilstand& t, const Bygd& g);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
