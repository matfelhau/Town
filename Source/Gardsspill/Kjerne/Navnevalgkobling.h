#pragma once
// Navn ved fødselen. Verken barnets egentlige navn eller forholdene i bygda endres.
#include "Navnevalg.h"
#include <map>
#include <vector>

namespace gard { class Bygd; }
namespace gard::navnevalgkobling
{
constexpr int VERSJON = 1, MAKS_BARN = 100000, MAKS_NAVN = 256;
struct Bok
{
	std::map<int, navnevalg::Valg> barn; // navn og fadder slik de var ved fødselen
	bool operator==(const Bok&) const = default;
};
// Etter fødslene hver morgen. Returnerer bare nye barn. Eget frø, ikke bygdens tilfeldige tall.
std::vector<int> Fodte(const Bygd& g, Bok& bok, uint32_t fro);
void Skriv(std::ostream& o, const Bok& bok);
bool Les(std::istream& i, Bok& bok);
}
