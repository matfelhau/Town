#include "../Source/Gardsspill/Kjerne/Loefter.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::loefter;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Lofte Last(const Lofte& l)
{
	std::stringstream f;
	Skriv(f,l);
	Lofte kopi;
	KREV(Les(f,kopi) && kopi == l);
	return kopi;
}

int main()
{
	Lofte l = Last({});
	KREV(!Lov(l,-1,Sak::Mat,1,1) && !Lov(l,0,Sak::Antall,1,1));
	KREV(!Lov(l,0,Sak::Mat,0,1) && !Lov(l,0,Sak::Mat,1,0) && !Hor(l,0));
	for (auto sak : {Sak::Mat,Sak::Senger,Sak::Vakttaarn})
	{
		Lofte a;
		KREV(Lov(a,0,sak,2,3) && !Lov(a,1,sak,1,1));
		KREV(!Hor(a,0) && !Hor(a,-1) && Hor(a,1) && !Hor(a,1));
		KREV(!Husker(a,1,0) && !Kveld(a,3,{2,2,2}));
		auto tap = Last(a);
		KREV(!Valg(tap,-1,1) && !Valg(tap,0,0) && !Valg(tap,0,4));
		KREV(Valg(tap,1,3) && !Kveld(tap,3,{0,0,0}) && !Husker(Last(tap),1,0));
		KREV(Valg(a,0,1) && !Valg(a,1,1) && !Hor(a,2));
		KREV(!Kveld(a,2,{8,8,8}) && !Kveld(a,4,{0,0,0}) && !Husker(a,1,0));
		for (int n : {1,2,3})
		{
			auto b = Last(a);
			Opptelling by{0,0,0};
			if (sak == Sak::Mat) by.mat = n;
			if (sak == Sak::Senger) by.senger = n;
			if (sak == Sak::Vakttaarn) by.vakttaarn = n;
			KREV(Kveld(b,3,by) && !Kveld(b,3,{0,0,0}));
			KREV(Husker(Last(b),1,0) == (n < 2 ? BROT : HOLDT));
			KREV(!Husker(b,2,0) && !Husker(b,1,2) && !Lov(b,0,sak,1,4));
		}
	}
	KREV(Lov(l,0,Sak::Mat,1,1));
	for (int j = 1; j <= MAKS_VELGERE; ++j) KREV(Hor(l,j));
	KREV(!Hor(l,MAKS_VELGERE+1) && Last(l) == l);
	Lofte foer;
	KREV(Lov(foer,1,Sak::Senger,2,4));
	for (auto tekst : {"2 -1 0 0 0 0 0","1 -1 0 0 0 0 1 3","1 0 0 1 1 6 0","1 0 0 1 1 1 -1",
		"1 0 0 1 1 1 10001","1 0 3 1 1 1 0","1 0 0 1 1 1 2 1 1","1 0 0 1 1 1 1 0","1 0 0 1 1 1 1"})
	{
		auto kopi = foer;
		std::istringstream f(tekst);
		KREV(!Les(f,kopi) && kopi == foer);
	}
	std::cout << "OK, tre saker, ni utfall ved fristen og " << MAKS_VELGERE << " tilhørere\n";
}
