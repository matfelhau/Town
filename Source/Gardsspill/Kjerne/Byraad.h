#pragma once
// Én vurdering per by hver morgen. Bygda sender inn bare det byen vet om naboene sine.
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::byraad
{
constexpr int INGEN = -2, SPILLER = -1, MINSTE_TID = 3, MARGIN = 12, SULT = 2;
struct Lynne { int stolthet = 50, forsiktighet = 50, graadighet = 50, troskap = 50; }; // 0 til 100
struct By
{
	int folk = 0, voksne = 0, vakter = 0, matdager = 0, hus = 0;
	Lynne lynne;
	int dag = 1;
};
struct Forhold
{
	int by = SPILLER, tillit = 0, frykt = 0, avstand = 0, styrke = 0, handler = 0, sisteUrett = 0;
	// Tillit fra -100 til 100, frykt fra 0 til 100. Avstand i dagsreiser, styrke i vakter.
	// sisteUrett er dagen det skjedde, eller 0. Én rad per kjent by.
};
enum class Valg { Vokse, SamleMat, Handle, Forbund, Ruste, Kreve, Angripe, Hjelp, Antall };
enum class Grunn { Plass, Mat, Bytte, Venn, Frykt, Overtak, Urett, Sult, Vent, Antall };
struct Plan
{
	Valg hva = Valg::Antall;
	int mot = INGEN, siden = 0;
	Grunn hvorfor = Grunn::Vent;
	bool operator==(const Plan&) const = default;
};
Plan Tenk(By b, const std::vector<Forhold>& forhold, Plan gammel, uint32_t slump);
bool KanUtfore(Plan p); // sjekk før folk sendes av sted. Planen kan ligge på vent de første dagene
std::string Hvorfor(Plan p, const std::string& navn = "The town");
void Skriv(std::ostream& ut, Plan p);
bool Les(std::istream& inn, Plan& p);
}
