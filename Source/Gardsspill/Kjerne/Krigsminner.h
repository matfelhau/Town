#pragma once
#include "Krigsfolk.h"
#include <iosfwd>

namespace gard::krigsminner
{
// Én per person. Krigsfolk eier fortsatt minnene, nattens kast og bedringen fra dag til dag.
constexpr int UTGAVE = 1, MAKS_TYNGDE = 100, TIKK_PER_POENG = 2, RO = 1, STOTTE = 2;
constexpr int MAKS_URO = MAKS_TYNGDE*TIKK_PER_POENG;
struct Sovn
{
	int uro = 0; // hvor lenge det tar å sovne igjen
	bool operator==(const Sovn&) const = default;
};
// Send inn svaret fra krigsfolk::Vaakner én gang om natta. Høye lyder kan komme flere ganger.
bool Forstyrret(Sovn& s, const krigsfolk::Krigsfolk& k, int id, bool vaaknet, bool hoyLyd);
bool MisterSovn(Sovn& s, bool vennHos); // ett tikk der personen ellers ville sovet
void Morgen(Sovn& s);
void Skriv(std::ostream& o, const Sovn& s);
bool Les(std::istream& i, Sovn& s);
}
