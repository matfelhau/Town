#include "../Source/Gardsspill/Kjerne/Raadgivere.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::raadgivere;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

int main()
{
	Par p{{{0,0},{7,100}}};
	auto a = Sporr(p,5,{-9,-2});
	KREV(a && (*a)[0] == Raad{0,Svar::Ja,false} && (*a)[1] == Raad{7,Svar::Nei,true});
	std::stringstream f;
	Skriv(f,p);
	Par q;
	KREV(Les(f,q) && q == p);
	for (int nytte : {-1,0,1})
	{
		KREV(Sporr(p,nytte,{1,-1}) == Sporr(q,nytte,{1,-1}));
		auto b = Sporr(q,nytte,{0,nytte});
		KREV(b && !(*b)[0].egeninteresse && !(*b)[1].egeninteresse);
	}
	for (int v = 0; v <= 100; ++v)
	{
		Par to{{{11,v},{17,100-v}}};
		auto b = Sporr(to,-1,{1,1});
		KREV(b && (*b)[0] == Raad{11,v < 50 ? Svar::Nei : v == 50 ? Svar::Aapen : Svar::Ja,v >= 50});
		KREV((*b)[1] == Raad{17,v > 50 ? Svar::Nei : v == 50 ? Svar::Aapen : Svar::Ja,v <= 50});
	}
	auto c = Sporr(p,2147483647,{0,-2147483647});
	KREV(c && (*c)[0].svar == Svar::Ja && (*c)[1].svar == Svar::Nei);
	KREV(!Sporr(Par{{{1,0},{1,1}}},0,{0,0}));
	for (auto tekst : {"0 0 0 1 0","2 0 0 1 0","1 -1 0 1 0","1 0 -1 1 0","1 0 0 1 101",
		"1 1 1 1 2","1 0 5 1","1 0 5 -1 2"})
	{
		std::istringstream inn(tekst);
		KREV(!Les(inn,q) && q == p);
	}
	std::cout << "OK, alle 101 vekter\n";
}
