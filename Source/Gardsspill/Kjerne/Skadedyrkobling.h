#pragma once
// Ett regnskap ved siden av bygda. Maten rottene tok i går må ikke telle en gang til i dag.
#include "Skadedyr.h"

namespace gard { class Bygd; }
namespace gard::skadedyrkobling
{
constexpr int VERSJON = 1;
struct Bok
{
	skadedyr::Tilstand flokk;
	int dag = 0, borte = 0; // tidligere tap som fremdeles mangler i forhold til virkelig lager
	bool operator==(const Bok&) const = default;
};
struct Dag
{
	int lager = 0, tatt = 0, igjen = 0, udekket = 0; // udekket er tidligere tap som ikke lenger får plass i lageret
	bool underDogn = false; // ville hatt mindre enn ett døgn mat, mens bygda faktisk har nok
	bool operator==(const Dag&) const = default;
};
// Kall dag én og hver morgen etterpå med eget frø. Ingen katter.
Dag Morgen(const Bygd& g, Bok& b, uint32_t fro);
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
