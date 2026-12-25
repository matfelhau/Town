#pragma once
// Ett sådd felt. Bygda velger såtid, vanner og fører det Host gir i vareregnskapet.
#include "Tall.h"
#include <iosfwd>
#include <iterator>

namespace gard::avling
{
constexpr int VAAR = 0, SOMMER = 1, HOST = 2, VINTER = 3;
constexpr int TORKETID = 2 * DOGN; // så lenge uten vann før planten visner
constexpr int GOD_KVALITET = 90;   // av 100
constexpr int KAAL = 0;
struct Slag
{
	const char* navn;
	bool saa[4];
	int vekst, vann; // tikk i fuktig jord til høst, og hvor mange tikk én vanning varer
	int gir, hoster, ekstra; // per høst, antall høster og tillegg ved god kvalitet
};

// Nummeret i tabellen brukes i lagringer. Nye slag legges sist.
inline constexpr Slag SLAG[] = {
	{"Cabbage", {true,true,true,false}, tall::MODEN, DOGN, tall::GIR_KAAL, 1, 0},
	{"Carrot", {true,false,true,false}, 2600, DOGN, 2, 1, 1},         // fort ferdig, men tåler ikke sommervarmen
	{"Potato", {true,true,false,false}, 8000, 2*DOGN, 3, 1, 1},       // lite stell, men tar plassen lenge
	{"Onion", {true,true,true,false}, 2*DOGN, 2*DOGN, 3, 1, 1},
	{"Peas", {true,true,false,false}, 2*DOGN, DOGN, 3, 2, 1},
	{"Beans", {false,true,false,false}, 2*DOGN, DOGN, 4, 2, 1},
	{"Pumpkin", {true,false,false,false}, 6*DOGN, DOGN, 12, 1, 2},
	{"Barley", {true,true,false,false}, 4*DOGN, 2*DOGN, 6, 1, 1},
	{"Rye", {true,false,false,false}, 5*DOGN, 2*DOGN, 5, 1, 1},       // minst stell, og hele sommeren på samme jorde
	{"Flax", {true,true,false,false}, 3*DOGN, DOGN, 5, 1, 1},
};
constexpr int ANTALL = int(std::size(SLAG)), GULROT = 1, POTET = 2, RUG = 8;
inline constexpr int JORDENE[] = {KAAL, GULROT, POTET, RUG}; // det som dyrkes i bygda, se Aakeren.cpp. De andre er bare i tabellen

struct Plante
{
	int slag = KAAL, alder = 0, vann = 0, tort = 0, hoster = 0;
	bool operator==(const Plante&) const = default;
};

bool KanSaa(int slag, int aarstid);
// Vann én gang ved starten hvis vannet er sann. Del opp ved årstidsskifte.
// Vinteren tar umodne planter. En moden avling venter til den blir høstet.
void Voks(Plante& p, bool vannet, int aarstid, int tikk);
bool Moden(const Plante& p);
int Host(Plante& p, int kvalitet); // varer laget nå. Null hvis det ikke var noe å høste
bool Visner(const Plante& p); // så på nytt når den er visnet eller ferdig høstet
void Skriv(std::ostream& o, const Plante& p);
bool Les(std::istream& i, Plante& p);
}
