#pragma once
#include <cstdint>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::samler
{
constexpr int PROSENT = 100, SAMLER = 25, HYLLE = 8, EGET_HUS = 40, MAKS_FUNN = 100000;
struct Slag { const char* navn; int sjelden; }; // prosent. Radnummeret lagres.
inline constexpr Slag SLAG[] = {
	{"Feather",10},
	{"Button",15},
	{"Stone shaped like a face",5}
};

struct Person { int id, liker; }; // -1 i liker betyr ingen samling
struct Funn
{
	int slag, eier;
	bool sjelden;
	bool operator==(const Funn&) const = default;
};
struct Samlinger
{
	std::map<int,Funn> ting; // ett varig funnnummer per fysisk ting
	bool operator==(const Samlinger&) const = default;
};
struct Svar
{
	int eier = -1; // -1 ved ugyldig eller tidligere registrert funn
	bool gave = false;
	bool operator==(const Svar&) const = default;
};

int Liker(uint32_t fro); // fast personfrø, også etter lasting
Svar Fant(Samlinger& s, int nr, int finner, int slag, uint32_t slump, const std::vector<Person>& her);
int Arv(Samlinger& s, int fra, int til); // antall ting flyttet
enum class Plass { Hylle, FlereHyller, EgetHus };
Plass Trenger(const Samlinger& s, int eier);
int Antall(const Samlinger& s, int eier);
void Skriv(std::ostream& o, const Samlinger& s);
bool Les(std::istream& i, Samlinger& s);
}
