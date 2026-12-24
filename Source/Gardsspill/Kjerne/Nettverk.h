#pragma once
// Hvem som er venner, uvenner, par og familie i bygda, samlet så hele bygda kan vises på én side. Leser bare, og husker ingenting selv.
#include "Slektsbok.h"

namespace gard::nett
{
enum class Slags : int { Slekt, Par, NaerVenn, Venn, Uvenn, Fiende, Antall };
struct Baand // mellom to som bor her, a < b. De kan være både i slekt og noe mer
{
	int a = 0, b = 0; Slags slag = Slags::Slekt; bool slekt = false, par = false;
	int tall = 0;                                // det de føler for hverandre, lagt sammen: fra -200 til 200
	person::Aarsak aarsak = person::Aarsak::Ingen;
	int bare = 0;                                // den eneste av dem som føler det slik, eller 0 når de er enige
	bool Godt() const { return slag == Slags::Par || slag == Slags::NaerVenn || slag == Slags::Venn; } bool Vondt() const { return slag == Slags::Uvenn || slag == Slags::Fiende; }
	bool operator==(const Baand&) const = default;
};
struct Nett
{
	std::map<std::pair<int, int>, Baand> baand;  // alle, med den laveste id-en først
	std::vector<int> folk;                       // de som får plass, slik at de som hører sammen, står ved siden av hverandre
	int utelatt = 0;                             // de med færrest bånd, når det ikke er plass til alle
	std::vector<Baand> vennskap, uvennskap;      // det sterkeste først. Par er ikke med i vennskapene
	std::vector<int> alene;                      // voksne uten én venn eller partner her
	const Baand* Mellom(int a, int b) const { const auto i = baand.find({a < b ? a : b, a < b ? b : a}); return i == baand.end() ? nullptr : &i->second; }
};
Nett Nettverket(const Bygd& b, int plass);       // også de som er på reise
const char* Slagnavn(Slags s);                   // «Close friends»
std::string Hvorfor(const Baand& q);             // «After working together», eller tomt
}
