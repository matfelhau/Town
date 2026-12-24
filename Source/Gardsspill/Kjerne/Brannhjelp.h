#pragma once
#include <array>
#include <cstdint>
#include <iosfwd>

namespace gard::brannhjelp
{
constexpr int UTGAVE = 1, GRENSE = 100, MIN_MOT = 40, GRUNN = 30, MAKS_SAMLIV = 10;
enum class Skatt { Ku, Brev, Redskap, Antall };
struct Brann
{
	int hjem = -1, inne = -1, hjelper = -1; // hvem som var inne, også etterpå
	bool ute = false;
	std::array<int,int(Skatt::Antall)> reddet = {-1,-1,-1}; // hvem som valgte hver ting
	bool slukket = false;
	int vert = -1, samliv = 0;
	bool operator==(const Brann&) const = default;
};
bool Tenn(Brann& b, int hjem, int inne = -1);
// Ja betyr at forsøket ble gjort. ute sier om begge kom ut.
bool Hent(Brann& b, int hjelper, int mot, bool vilInn, uint32_t slump);
bool Berg(Brann& b, int person, Skatt valg);
bool Slukk(Brann& b);
bool Husly(Brann& b, int vert, int ledig, int trenger, bool inviterer, bool takkerJa);
void Morgen(Brann& b, bool trives);
void Skriv(std::ostream& o, const Brann& b);
bool Les(std::istream& i, Brann& b);
}
