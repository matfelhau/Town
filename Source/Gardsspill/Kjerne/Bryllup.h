#pragma once
#include "Familie.h"
#include <iosfwd>

namespace gard::bryllup
{
constexpr int VERSJON = 1, PAR = 2, MAALTIDER = 1, RESERVE = 3, VENTEDAGER = 3;
struct Plan { int a = -1, b = -1, dag = -1; bool operator==(const Plan&) const = default; };
struct By
{
	familie::Folkeliste her, foer;
	std::vector<int> sorg; // id til dem som sørger
	int mat = 0;
	bool sultevinter = false;
};

// Begge har valgt hverandre, men partner settes først ved vielsen.
Plan Avtal(const By& by, int a, int b, int dag, uint32_t slump);
std::vector<int> Gjester(const By& by, const Plan& p); // uten paret
int Mat(const std::vector<int>& gjester); // med paret
// Ved vielse føres svaret som brukt. Oppdater begge partnere før neste par prøves.
int Morgen(Plan& p, const By& by, int dag);
void Skriv(std::ostream& ut, const Plan& p);
bool Les(std::istream& inn, Plan& p);
}
