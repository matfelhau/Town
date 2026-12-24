#include "../Source/Gardsspill/Kjerne/Samler.h"
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <sstream>
using namespace gard::samler;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Samlinger Last(const Samlinger& s)
{
	std::stringstream fil; Skriv(fil,s); Samlinger ny; KREV(Les(fil,ny) && ny == s); return ny;
}

static void Gave()
{
	Samlinger s;
	for (int slag = 0; slag < int(std::size(SLAG)); ++slag)
	{
		KREV(Liker(slag*PROSENT) == slag && Liker(slag*PROSENT+SAMLER) == -1);
		int gaver = 0;
		for (int kast = 0; kast < PROSENT; ++kast)
		{
			const int nr = slag*PROSENT+kast;
			const auto svar = Fant(s,nr,0,slag,kast,{{0,slag},{-1,slag},{1,-1},{2,slag}});
			KREV(svar.gave == (kast < SLAG[slag].sjelden));
			KREV(svar.eier == (svar.gave ? 2 : 0) && s.ting.at(nr).eier == svar.eier);
			gaver += svar.gave;
		}
		KREV(gaver == SLAG[slag].sjelden);
	}
	KREV(Fant(s,0,9,1,1,{}) == Svar{} && s.ting.at(0).eier == 2);
	KREV(Fant(s,-1,0,0,0,{}) == Svar{} && Fant(s,900,-1,0,0,{}) == Svar{});
	KREV(Fant(s,900,0,-1,0,{}) == Svar{} && Fant(s,900,0,int(std::size(SLAG)),0,{}) == Svar{});
	KREV(Fant(s,900,3,0,0,{{3,0}}).eier == 3);
	const auto foer = s;
	for (const char* feil : {"2 0","1 -1","1 100001","1 1 -1 0 0 0","1 1 0 -1 0 0","1 1 0 9999 0 0","1 1 0 0 -1 0",
		"1 1 0 0 0 2","1 1 0 0 0","1 2 0 0 0 0 0 1 1 1"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,s) && s == foer);
	}
}

static void Arven()
{
	Samlinger s, kopi;
	for (int nr = 0; nr < EGET_HUS*2; ++nr)
	{
		if (nr == HYLLE) kopi = Last(kopi);
		const auto svar = Fant(s,nr,0,0,0,{{2,0},{1,0},{2,0}});
		KREV(svar == Fant(kopi,nr,0,0,0,{{1,0},{2,0}}) && s == kopi);
		KREV(svar.gave && svar.eier == 1+nr%2);
		KREV(Fant(s,nr,5,0,0,{}) == Svar{} && s == kopi);
		const int n = (nr+2)/2;
		KREV(Trenger(s,1) == (n <= HYLLE ? Plass::Hylle : n < EGET_HUS ? Plass::FlereHyller : Plass::EgetHus));
	}
	KREV(Arv(s,1,1) == 0 && Arv(s,1,-1) == 0 && s == kopi);
	kopi = Last(kopi);
	for (auto* p : {&s,&kopi})
	{
		KREV(Arv(*p,1,2) == EGET_HUS && Arv(*p,1,3) == 0);
		KREV(!Antall(*p,1) && Antall(*p,2) == 2*EGET_HUS);
		KREV(Arv(*p,2,3) == 2*EGET_HUS && !Antall(*p,2));
		KREV(p->ting.size() == 2*EGET_HUS);
		for (int nr = 0; nr < 2*EGET_HUS; ++nr) KREV((p->ting.at(nr) == Funn{0,3,true}));
	}
	KREV(Last(s) == kopi);
}

int main()
{
	Gave(); Arven();
	std::cout << "100 kast per slag, gaver, hyller og to generasjoner med arv OK\n";
}
