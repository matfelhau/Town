#pragma once
#include <array>
#include <iosfwd>
#include "Tall.h"

namespace gard::tidevann
{
constexpr int PERIODE = DOGN/2, LAVT = PERIODE/2, PLASSER = 8, UTGAVE = 1;
enum class Sted { Strand, Fjaere, Skjaer };
enum class Funn { Tom, Planke, Tonne, Ukjent };
constexpr Funn DRIVGODS[] = {Funn::Planke,Funn::Planke,Funn::Tonne,Funn::Ukjent};
struct Strand
{
	int sisteStorm = 0;
	std::array<Funn,PLASSER> plass{};
	bool operator==(const Strand&) const = default;
};
bool Lavvann(int tikk);
bool TilFots(Sted sted, int tikk);
bool KanSeile(bool stor, int tikk);
// Nummer fra 1 i tidsrekkefølge. Et nytt uvær fyller bare ledige plasser.
void EtterStorm(Strand& s, int nummer, unsigned slump);
Funn Sank(Strand& s, int plass);
void Skriv(std::ostream& o, const Strand& s);
bool Les(std::istream& i, Strand& s);
}
