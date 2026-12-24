#pragma once
// Mat på lager og tørkestativ. Dag 1 er første dag. Dag og antall kalde døgn følger maten.
#include "Vare.h"
#include <array>
#include <iosfwd>
#include <vector>

namespace gard::holdbarhet
{
enum Behandling : int { Fersk, Torket, Roykt, Antall };
constexpr int VINTER = 3, TORKEDAGER = 2;
struct Parti
{
	int vare = FISK, antall = 0, dag = 1, behandling = Fersk;
	int kalde = 0, torking = 0; // døgn i kulde siden dag, og døgn på stativet
	bool operator==(const Parti&) const = default;
};
struct Torkestativ { int plass = 0; std::vector<Parti> partier; bool operator==(const Torkestativ&) const = default; };
struct Lager
{
	int dag = 1; bool kjeller = false;
	std::vector<Parti> partier;
	Torkestativ stativ;
	bool operator==(const Lager&) const = default;
};

int Legg(Lager& l, Parti p);                    // antall lagt inn. 0 ved ugyldig eller utgått parti
int Ta(Lager& l, int vare, int antall);         // antall tatt ut, eldste først. Det på stativet er ikke klart
int Tork(Lager& l, int vare, int antall);       // antall hengt opp, begrenset av ledig plass
int Royk(Lager& l, int vare, int antall);       // antall ferdig røykt. Behandler bare fersk mat
std::array<int, VARER> Morgen(int aarstid, Lager& l); // én gang ved daggry. Før svinn per vare som brukt
void Skriv(std::ostream& o, const Lager& l);
bool Les(std::istream& i, Lager& l);
}
