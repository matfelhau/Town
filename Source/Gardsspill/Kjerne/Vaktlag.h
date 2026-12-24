#pragma once
#include <cstdint>
#include <iosfwd>
#include <utility>
#include <vector>

namespace gard::vaktlag
{
constexpr int PLASSER = 2, PROSENT = 100;
constexpr int ALENE = 45, EKSTRA_OYNE = 15, KJENTE = 20, OVERTID = 10;
constexpr int FRED = 2, MAKS_RO = 7, SLAPP = 5;

struct Lag
{
	std::vector<int> vakt, blir; // hvem står nå, og hvem manglet avløser
	int sist = -1, rolige = 0; // fordel førsteplassen på omgang, husk bygdas rolige netter
	bool kjent = false;
	bool operator==(const Lag&) const = default;
};

// Ved hvert skifte. Ta med alle som vil og kan stå nå, også de som kan bli stående.
void Skift(Lag& l, const std::vector<int>& klare, const std::vector<std::pair<int,int>>& kjenner);
int Sjanse(const Lag& l);
bool Ser(const Lag& l, uint32_t slump); // ett kast fra bygda for hver fare
void Morgen(Lag& l, bool alarm);       // én gang etter nattens siste vakt
void Skriv(std::ostream& o, const Lag& l);
bool Les(std::istream& i, Lag& l);
}
