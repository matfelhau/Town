#pragma once
// Hvem som passer til hva: det spilleren trenger å vite når noen skal få en jobb. Bare det bygda alt vet om personen. Et talent ingen har oppdaget, røpes aldri
#include "Bygd.h"

namespace gard::jobbvalg
{
struct Syn
{
	int smak = 0;         // 1 når personen liker arbeidet, -1 når hen misliker det
	int stjerner = 0;     // 0 til 3, etter hvor flink personen er
	int poeng = 100;      // til å finne det som passer best. 100 er en nybegynner uten mening om arbeidet
	std::string grunn;    // engelsk, for spilleren
};
Syn Se(const Folk& f, Jobb j);
bool Finnes(const Bygd& b, Jobb j);                    // om jobben kan gjøres i bygda nå. Noen krever en bygning
std::vector<Jobb> Beste(const Bygd& b, const Folk& f, int antall); // det som passer best, først. Aldri noe personen misliker, og tomt når ingenting skiller seg ut
}
