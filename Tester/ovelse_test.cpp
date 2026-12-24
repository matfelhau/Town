#include "../Source/Gardsspill/Kjerne/Ovelse.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::ovelse;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Lag Last(const Lag& l)
{
	std::stringstream s; Skriv(s,l); Lag ny; KREV(Les(s,ny) && ny == l);
	return ny;
}

static void Grenser()
{
	Lag tom;
	KREV(Last(tom) == tom);
	Fall(tom,0); KREV(tom == Lag{});
	const Tropp feil{{0,9},{1,1}};
	Velg(tom,feil);
	KREV(tom == Lag{} && !Mot(tom,feil) && !Ov(tom,feil,2*ARBEID_PER_PERSON));
	Lag lag; KREV(Ov(lag,{{1,0},{2,0}},2*ARBEID_PER_PERSON));
	for (auto tekst : {"1 0 0 1 0 2 1","1 0 0 1 1 2 0","1 0 0 -1","1 -1 0 0","1 0 -1 0","1 0 2 0"})
	{
		const auto foer = lag;
		std::istringstream s(tekst); KREV(!Les(s,lag) && lag == foer);
	}
}

int main()
{
	Grenser();
	for (int n = 2; n <= MAKS_LAG; ++n)
	{
		Tropp folk;
		for (int id = 1; id <= n; ++id) folk[id] = 0;
		Lag l;
		Velg(l,folk); KREV(!l.kaptein);
		folk[n] = 8; folk[1] = 8;
		Velg(l,folk); KREV(l.kaptein == 1);
		folk[n] = 9; Velg(l,folk); KREV(l.kaptein == n);
		const int pris = n*ARBEID_PER_PERSON;
		KREV(!Ov(l,folk,pris-1) && l.sammen.empty());
		auto kopi = l;
		for (int uke = 0; uke <= MAKS_OKTER; ++uke)
		{
			if (uke == MAKS_OKTER/2) kopi = Last(l);
			const int brukt = Ov(l,folk,pris);
			KREV(brukt == (uke < MAKS_OKTER ? pris : 0));
			KREV(Ov(kopi,folk,pris) == brukt && kopi == l);
			const int bonus = (uke < MAKS_OKTER ? uke+1 : MAKS_OKTER)*PER_OKT;
			KREV(Mot(l,folk) == GRUNNMOT+MED_KAPTEIN+bonus);
			auto slag = l;
			Fall(slag,1); KREV(slag == l);
			Fall(slag,n); KREV(Mot(slag,folk) == GRUNNMOT-TAP+bonus);
			KREV(Mot(Last(slag),folk) < Mot(l,folk));
			Velg(slag,folk); KREV(slag == l);
		}
	}
	Lag l;
	KREV(!Ov(l,{{1,5}},ARBEID_PER_PERSON) && !Mot(l,{}));
	KREV(Ov(l,{{1,0},{2,0}},2*ARBEID_PER_PERSON));
	KREV(Mot(l,{{1,0},{3,0}}) == GRUNNMOT);
	KREV(Mot(l,{{1,0},{2,0},{3,0}}) == GRUNNMOT+PER_OKT/3);
	for (auto tekst : {"2 0 0 0","1 1 1 0","1 0 0 1 3 3 1","1 0 0 1 1 2 999","1 0 0 2 1 2 1 1 2 1","1 0 0 1"})
	{
		const auto foer = l;
		std::istringstream s(tekst); KREV(!Les(s,l) && l == foer);
	}
	std::cout << "OK 31 lagstørrelser\n";
}
