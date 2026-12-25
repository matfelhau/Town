#pragma once
// Folk samler seg av seg selv når noe har skjedd. Ingen kaller dem inn, og spilleren kan ikke be om det. Kjenner ikke Bygd.
#include <iosfwd>
#include <vector>

namespace gard::samling
{
enum class Slag : int { Begravelse, Marked, Avreise /* i krig, se Avskjed.h */, Hjemkomst, Antall }; // nye legges til sist, og får en linje i Samling.cpp
struct Regel { int fra, til, bredde; const char* gjor; }; // det de driver med, på engelsk. fra og til er klokka, der 0 er soloppgang og 100 solnedgang. bredde er ruter ut fra stedet
struct Samling
{
	Slag slag = Slag::Begravelse; int x = 0, y = 0;
	std::vector<int> hvem, kommer; bool meldt = false; // hvem er de det gjelder, som de døde. kommer er de som vil dit, i nummerorden
	bool operator==(const Samling&) const = default;
};
struct Tilstand { int sett = 0; std::vector<Samling> liste; bool operator==(const Tilstand&) const = default; }; // hvor mange graver som er sett, og samlingene i dag. Listen er ny hver morgen

const char* Gjoremaal(Slag s);
const Regel& Regelen(Slag s);
bool Naa(Slag s, int klokke);
const Samling* Finn(const Tilstand& t, int id, int klokke); // samlingen denne personen skal på nå, eller nullptr
bool Inne(const Samling& s, int x, int y);                  // står nær nok til å være med. Ikke midt på stedet

void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
