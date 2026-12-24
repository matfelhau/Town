#pragma once
// Det bygda må huske om landene langt ute: hva som vokser i hvert felt noen har vært i, det som er plukket, og hvordan folk som er eller nettopp var der, har det.
// Reglene står i Villvarer.h og Villfare.h. Er alt tomt, lagres ingenting, og bygda går som før.
#include "Villfare.h"
#include "Villvarer.h"
#include <map>
#include <utility>

namespace gard::villmark
{
using Felt = std::pair<int, int>;                // i startkartets egne tall, som i LagFelt
struct Tilstand
{
	std::map<Felt, std::vector<villvarer::Sted>> felt; // også felt der det ikke vokser noe, så de ikke lages på nytt
	villvarer::Bod bod;
	std::map<int, villfare::Kropp> kropper;      // bare de som ikke er helt friske og utørste. Alle andre er Kropp{}
	bool Tom() const { return felt.empty() && kropper.empty() && bod == villvarer::Bod{}; }
	const villfare::Kropp& Kroppen(int id) const; // endres gjennom Sett
	void Sett(int id, const villfare::Kropp& k);
	std::vector<villvarer::Sted>& Vokser(uint32_t fro, Felt f, const std::array<int, ALLE_BIOMER>& ruter); // lager feltet første gang noen kommer dit
	int NyMorgen(bool vinter);                   // det vokser og råtner. Gir hvor mange som råtnet
	bool operator==(const Tilstand&) const = default;
};
void Skriv(std::ostream& o, const Tilstand& t); bool Les(std::istream& i, Tilstand& t);
}
