#pragma once
#include "Slektsmakt.h"

namespace gard { class Bygd; struct Plan; namespace slekt { class Bok; } }
namespace gard::slektsmakt
{
// Jobbene følger personen også når boken gir en ny stamfar. Bare bosatte gir poeng.
struct Kobling
{
	std::map<int, int> jobber;
	bool operator==(const Kobling&) const = default;
};
using Paabegynt = std::map<int, Plan>;
Paabegynt Foer(const Bygd& b); // rett før Tikk, ingen tilstand mellom tikk
void Etter(Kobling& k, const Bygd& b, const Paabegynt& foer);
Slekter Tell(const Kobling& k, const Bygd& b, const slekt::Bok& bok); // etter Bok::Folg
void Skriv(std::ostream& ut, const Kobling& k);
bool Les(std::istream& inn, Kobling& k);
}
