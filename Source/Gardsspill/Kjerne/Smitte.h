#pragma once
// Et spillmerke følger personen mellom husene. Først hoster hen, så blir det stille en spilledag.
// Et møte den stille dagen kan gi en ny bølge neste morgen. Bare faktiske møter teller.
#include "Isolasjon.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::smitte
{
enum class Sted { Besok, Torg, Stell };
struct En { int id, hus; bool forsiktig = false; uint32_t slump = 1; }; // hus -1 når personen er uten hjem. Én verdi fra Slump() per person per dag
struct Mote { int a, b; Sted sted; };
struct Tilstand
{
	int forsteDag = -1, sist = -1; bool hostet = false; // første host og sist fullførte dag
	std::map<int, int> start; // id og første hostedag. Også de som er blitt friske, blir husket
	bool operator==(const Tilstand&) const = default;
};
struct Dagen
{
	std::vector<int> hoster, omvei, hjelper, nye; // nye hoster først i morgen
	int forst = -1; bool nyBolge = false;
	bool operator==(const Dagen&) const = default;
};
const char* Forklaring(); // ved det første hostet
bool Start(Tilstand& t, int dag, int id); // før familien velger, bare i en ny bygd
bool FriskIgjen(const Tilstand& t, int id, int dag);
bool Hoster(const Tilstand& t, int id, int dag); // før familien velger i isolasjon::Morgen
// Kall en gang om dagen etter familiens valg. folk er alle som fortsatt er med.
Dagen Dag(Tilstand& t, int dag, const std::vector<En>& folk, const std::map<int, isolasjon::Hus>& hus, const std::vector<Mote>& moter);
void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
