#pragma once
#include <iosfwd>

namespace gard::nodmat
{
constexpr int UTGAVE = 1, HELT_MAALTID = 100, SUPPE = 30, SVEKKELSE = 15;
constexpr int SULTEN = 50, UTSULTET = 90, KORN_PER_RUTE = 1;
enum class Slag { Bark, Rot, Laer, Saakorn };
struct Forraad
{
	int bark = 0, rot = 0, laer = 0, saakorn = 0;
	bool operator==(const Forraad&) const = default;
};
struct Rett { Slag slag; int Forraad::*vare; int metthet, svakhet; };
constexpr Rett RETTER[] = {
	{Slag::Bark,&Forraad::bark,SUPPE,SVEKKELSE},
	{Slag::Rot,&Forraad::rot,SUPPE,SVEKKELSE},
	{Slag::Laer,&Forraad::laer,SUPPE,SVEKKELSE},
	{Slag::Saakorn,&Forraad::saakorn,HELT_MAALTID,0}
};
struct Maaltid
{
	Forraad brukt;
	int metthet = 0, svakhet = 0;
	bool operator==(const Maaltid&) const = default;
};
// Forrådet er de avsatte varene. Bygda fører brukt, uten å trekke fra forrådet på nytt.
Maaltid Spis(Forraad& f, int vanligMat, int sult);
int KanSaa(const Forraad& f, int ruter);
void Skriv(std::ostream& o, const Forraad& f);
bool Les(std::istream& i, Forraad& f);
}
