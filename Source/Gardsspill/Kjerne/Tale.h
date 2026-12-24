#pragma once
#include <iosfwd>
#include <map>

namespace gard::tale
{
constexpr int UTGAVE = 1, DAGER = 3, MAKS = 100, UTSLAG = 10, FLEST = 10000;
struct Tale
{
	int dag = -1, leder = -1, sak = -1, evne = 0, hardhet = 0;
	std::map<int,int> tillit; // hvem som hørte talen, og tilliten til lederen da den ble holdt
	bool operator==(const Tale&) const = default;
};
// Én tale per post. En ny dag kan posten brukes om igjen hvis forrige tale skal erstattes.
// Saken og teksten til vedtaket eies av den som kaller. Evne, hardhet og tillit er 0–100.
bool Hold(Tale& t, int dag, int leder, int sak, int evne, int hardhet);
bool Hor(Tale& t, int person, int tillit);
// Legg til når personen vurderer denne saken. Ikke legg til poengene på nytt i en løpende sum hver morgen.
int Virkning(const Tale& t, int dag, int person, int sak);
void Skriv(std::ostream& o, const Tale& t);
bool Les(std::istream& i, Tale& t);
}
