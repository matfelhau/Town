#pragma once
#include "Vare.h"
#include <array>
#include <cstdint>
#include <iosfwd>

namespace gard::herre
{
constexpr int TIDEL = 10, LETTELSE = 2, PROSENT = 100;
struct Regel { int oppsyn, tale, vern; }; // prosent kontroll, minste taleevne for lettelse, høyst så mange hjelpere
constexpr Regel regler[] = {{15, 30, 3}, {35, 50, 4}, {60, 80, 5}}; // mild, vanlig, hard
constexpr int VANLIG = 1;

struct Styre
{
	int herre = 1, slag = VANLIG, sistAar = 0, sistAngrep = 0;
	bool avtale = false;
	bool operator==(const Styre&) const = default;
};
using Varer = std::array<int, VARER>;
struct Telling
{
	Varer lager{};
	int vinterbehov = 0, tale = 0; // bygda sender en som ber om lettelse når maten ikke rekker
	int teller = -1, skjult = 0; // hvem som på eget initiativ meldte for lite, og hvor mye
};
struct Avgift
{
	Varer brukt{}; // hele avgiften, med eventuell bot
	int tatt = -1, bot = 0;
	bool lettet = false;
	bool operator==(const Avgift&) const = default;
};

bool Avtal(Styre& s, int herre); // når begge sider har godtatt avtalen
Avgift Krev(Styre& s, int aar, const Telling& t, uint32_t slump);
int Vern(Styre& s, int angrep, int fiender); // stigende angrepsnummer. Svarer med antall hjelpere.
bool Dod(Styre& s, int herre, uint32_t slump);
void Skriv(std::ostream& o, const Styre& s);
bool Les(std::istream& i, Styre& s);
}
