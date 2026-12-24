#pragma once
#include "Nabo.h"
#include <array>

namespace gard::handelsbaat
{
constexpr int UTGAVE = 1, MIN_DAGER = 2, MAKS_DAGER = 4, ANLOP_AV = 5, MAKS_PARTIER = 6;
using Last = std::array<int,nabo::GODS>;
struct Handel
{
	int selger = nabo::Mat, antall = 0, vil = nabo::Ved, pris = 0;
	bool operator==(const Handel&) const = default;
};
struct Baat
{
	int by = -1, dager = 0;
	Handel handel;
	Last last{};
	bool operator==(const Baat&) const = default;
};
struct Reise
{
	int by = -1;
	Last ut{}, hjem{}; // sett fra byen båten kommer fra
	bool operator==(const Reise&) const = default;
};
// Én gang hver morgen, også når brygga er borte. Byen velger varer og pris.
// Ledig er det byen kan avse, og trekkes ved anløp. Før hjemlasten tilbake ved avreise.
Reise Morgen(Baat& b, bool brygge, int by, const Handel& handel, Last& ledig, uint32_t slump);
// Flytter varene begge veier. Svaret er den utførte handelen sett fra båten, eller null ved avslag.
Handel Bytt(Baat& b, Last& bygda, int partier);
void Skriv(std::ostream& o, const Baat& b);
bool Les(std::istream& i, Baat& b);
}
