#pragma once
// Én dom per oppgjør. Arbeid og bot måles i samme enhet. Varelagrene eies og lagres av bygda.
#include <array>
#include <iosfwd>
#include <vector>

namespace gard::soning
{
enum class Vare : int { Korn, Ved, Dyr, Antall };
constexpr int VARER = int(Vare::Antall);
using Lager = std::array<int, VARER>;
struct Dom
{
	int hvem = -1, eier = -1, dommer = -1, dag = 0;
	int skade = 0, krav = 0; // hvor alvorlig det var, og hvor mye dommen krever
	bool operator==(const Dom&) const = default;
};
struct Sak
{
	Dom dom; int sist = -1, arbeid = 0; Lager betalt = {};
	int ferdig = -1, jobbHos = -1, venn = -1; // dagen oppgjøret var ferdig, og hvem som ga en ny sjanse
	bool operator==(const Sak&) const = default;
};
struct Nabo { int id, tillit; bool harJobb; }; // tillit til den dømte fra 0 til 100
struct Dagen
{
	bool her = false, eierHer = false, vedSkaden = false; // vedSkaden når begge står ved det som skal repareres
	int tid = 0; Lager trenger = {}; // tid og det husstanden må beholde
	std::vector<Nabo> naboer;
};
struct Svar
{
	int arbeid = 0; Lager flyttet = {}; // fra den dømte til eieren, allerede overført
	int medfolelse = 0, dommertillit = 0; // endring bare første dagen
	bool ferdig = false; int jobbHos = -1, venn = -1; // bare det nye i dag
	bool operator==(const Svar&) const = default;
};

bool Start(Sak& s, const Dom& dom); // krever en tom sak
int Igjen(const Sak& s);
Svar Morgen(Sak& s, int dag, const Dagen& d, Lager& egne, Lager& hosEier);
void Skriv(std::ostream& o, const Sak& s);
bool Les(std::istream& i, Sak& s);
}
