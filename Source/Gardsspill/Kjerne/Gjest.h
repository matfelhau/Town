#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::gjest
{
constexpr int AVTALT = 2, SISTE = 5, MALTID = 2, TAKK = 2;
constexpr int PROSENT = 100, BLIR = 40, OVERSER = 15, HJELPER = 50;
enum class Plan { SomAvtalt, VenterPaaHint, OverserHint };
enum class Beskjed { Ingen, Hint, Reis };

struct Besok
{
	int vert = -1, gjest = -1; // husnummer, én plass hos verten
	int netter = 0, gode = 0;
	Plan plan = Plan::SomAvtalt;
	bool operator==(const Besok&) const = default;
};

struct Morgen
{
	int brukt = 0; // mat som må tas fra lageret og føres som brukt
	bool hjelper = false, blirLenger = false, drar = false, inviterer = false;
	bool operator==(const Morgen&) const = default;
};

bool Kom(Besok& b, int vert, int gjest, uint32_t slump);
// Én gang etter hver natt. Beskjeden kommer fra verten. Ved avreise er plassen ledig igjen.
Morgen NyDag(Besok& b, int mat, bool husly, Beskjed beskjed, uint32_t slump);
void Skriv(std::ostream& o, const Besok& b);
bool Les(std::istream& i, Besok& b);
}
