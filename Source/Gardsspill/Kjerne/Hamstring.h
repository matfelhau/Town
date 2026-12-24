#pragma once
#include "Rykte.h"
#include "Vare.h"
#include <array>
#include <iosfwd>

namespace gard::hamstring
{
constexpr int UTGAVE = 1, SKREMMENDE = 3, HOY_ANDEL = 50, PROSENT = 100;
constexpr int FRA_AVLING = 1, AV_FRYKT = 2;
constexpr Vare MAT[] = {KAAL, FISK, BAER};
using Lager = std::array<int, VARER>;
struct Gjemme
{
	int person = -1;
	int avling = 0; // kål holdt tilbake før deling
	Lager frykt = {}; // annen mat gjemt på grunn av ryktet, også kål
	bool operator==(const Gjemme&) const = default;
};
struct Flytting
{
	Lager gjemt = {}, tilbake = {};
	bool operator==(const Flytting&) const = default;
};
// Før også innholdet i gjemmene i beholdningen. Ingen av flyttingene er produksjon eller forbruk.
Lager Innhold(const Gjemme& g);
// Ett gjemme per person. Før deling om morgenen og ved avkreftelse. Ved død eller avreise
// brukes her=false til alt er tilbake. Behold gjemmet dersom lageret ikke har plass.
Flytting Morgen(Gjemme& g, Lager& lager, const rykte::Historie& mangel, int andel, bool avkreftet, bool her = true);
void Skriv(std::ostream& o, const Gjemme& g);
bool Les(std::istream& i, Gjemme& g);
}
