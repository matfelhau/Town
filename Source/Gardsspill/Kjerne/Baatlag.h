#pragma once
#include "Seilas.h"

namespace gard::baatlag
{
constexpr int MOT_VED_SJOSYKE = 50, MAKS_MOT = 100, DELER = 2;
struct Person
{
	int id = -1, mot = MOT_VED_SJOSYKE;
	bool ledig = true, vilUt = true;
	int naer = -1; // en hen særlig venter på
};
struct Brygge
{
	std::map<int, int> lys; // turen og den som venter
	bool operator==(const Brygge&) const = default;
};
struct Valg
{
	std::vector<seilas::Deltaker> lag;
	std::vector<int> bryggefiske; // de som heller vil fiske fra land
	bool operator==(const Valg&) const = default;
};
struct Fangst
{
	int lager = 0;
	std::map<int, int> lott; // fisk per person, resten går til lageret
	bool suppe = false;
	bool operator==(const Fangst&) const = default;
};

// Etter Flaate::Morgen og før nye turer. Gi bare de som vil vente, i ventelisten.
void Morgen(Brygge& b, const seilas::Flaate& f, const std::vector<Person>& venteliste);
// Velg på nytt etter hver Flaate::LaUt. Den siste sjekker også om noen er ute.
Valg Velg(const Brygge& b, const seilas::Flaate& f, const std::vector<Person>& folk, int plasser);
Fangst Del(const seilas::Hjemkomst& hjem); // én gang per hjemkomst
void Skriv(std::ostream& o, const Brygge& b);
bool Les(std::istream& i, Brygge& b);
}
