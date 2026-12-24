#pragma once
#include "Bestand.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::bestand
{
// Nøkkel er laveste vannrute i området. Områder uten oppføring er fulle.
struct Kobling
{
	std::map<int, int> fisk;
	bool operator==(const Kobling&) const = default;
};
struct Kast { int id, strand, antall; };
struct Foer { long long laget = 0; std::vector<Kast> kast; };
struct Fangst { int omraade, onsket, tatt, igjen; };
struct Vei { int strand = -1, medFisk = -1; }; // skritt fra bålet, -1 når det ikke finnes noen kjent vei
Foer Se(const Bygd& b); // rett før tikk
std::vector<Fangst> Trekk(Kobling& k, const Bygd& b, const Foer& foer); // rett etter tikk
void Daggry(Kobling& k, const Bygd& b);
Vei Avstand(const Kobling& k, const Bygd& b);
void Skriv(std::ostream& ut, const Kobling& k);
bool Les(std::istream& inn, Kobling& k);
}
