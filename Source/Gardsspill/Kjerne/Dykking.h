#pragma once
// Ett dykk per båt om gangen. Begge voksne er opptatt til dykkeren er tilbake.
#include "Seilas.h"

namespace gard::dykking
{
constexpr int VERSJON = 1, MAKS_OVELSE = 10, MAKS_DYBDE = 12;
constexpr int PUST = 14, TRENING = 2, SOK = 2, PER_DYBDE = 4, KULDE = 2;
constexpr int PROSENT = 100, SKJELL = 35, PER_METER = 2, PER_OVELSE = 3, KALDT = 15, PERLE = 25;
constexpr int MAKS_SKJELL = (PUST + MAKS_OVELSE * TRENING) / SOK + 1;
constexpr auto VARE = seilas::Perler;

struct Folk { int id = -1; bool voksen = false; };
struct Dykk
{
	int dykker = -1, vakt = -1;
	int dybde = 0, ovelse = 0, luft = 0, skjell = 0, perler = 0;
	bool kaldt = false, ivrig = false, varslet = false;
	bool operator==(const Dykk&) const = default;
};
struct Nytt
{
	bool varsel = false, oppe = false, hjulpet = false;
	int skjell = 0, perler = 0; // bare ved retur. Skjell er antall undersøkt. Før kun perler som laget.
	bool operator==(const Nytt&) const = default;
};
// Ivrig kommer fra personen. Dybde i meter. Hvert kall til Let er ett søk eller returen til båten.
bool Start(Dykk& d, Folk dykker, Folk vakt, int dybde, int ovelse, bool kaldt, bool ivrig);
Nytt Let(Dykk& d, uint32_t slump);
void Skriv(std::ostream& o, const Dykk& d);
bool Les(std::istream& i, Dykk& d);
}
