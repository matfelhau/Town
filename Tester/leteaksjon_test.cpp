#include "../Source/Gardsspill/Kjerne/Leteaksjon.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::leteaksjon;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Linje " << __LINE__ << ": " #__VA_ARGS__ "\n"; std::exit(1); } } while (false)

static Sok Last(const Sok& s)
{
	std::stringstream fil; Skriv(fil,s); Sok kopi;
	KREV(Les(fil,kopi) && kopi == s);
	return kopi;
}

static int Finn(unsigned fro, bool hund, bool plagg)
{
	std::vector<int> steder{19,6,7,13,1,4,8,11,3,5,17,2,14,9,10,12,15,16,18,7};
	std::vector<Nabo> folk{{3,true,true,false,true,1},{0,true,false,true,false,-1},{1,true,true,true},
		{2,false,true,true},{4,true,false,false,false,-1},{3,true,true,false,true,1}};
	Sok s, lik;
	KREV(Start(s,1,steder,fro));
	std::reverse(steder.begin(),steder.end());
	KREV(Start(lik,1,steder,fro) && lik == s && !Start(s,2,steder,fro));
	for (int i = 1; i <= ROP; ++i)
	{
		lik = Last(lik);
		const auto r = Steg(s,folk,true,hund,plagg);
		std::reverse(folk.begin(),folk.end());
		KREV(Steg(lik,folk,true,hund,plagg) == r && lik == s);
		KREV(r.leter == std::vector<int>{0,3} && r.spor == (hund && plagg) && !r.pause);
		if (r.funnet >= 0)
		{
			KREV(r.funnet == 1 && r.sted == 1+int(fro%19) && s == Sok{});
			KREV(Steg(s,folk,false,true,true) == Rapport{});
			return i;
		}
		KREV(r.sted == -1);
	}
	std::exit(1);
}

int main()
{
	int raskere = 0;
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		const int vanlig = Finn(fro,false,false), spor = Finn(fro,true,true);
		KREV(vanlig == Finn(fro,true,false) && spor <= vanlig);
		raskere += spor < vanlig;
	}
	KREV(raskere > 0);
	Sok s = Last({});
	KREV(!Start(s,1,{},0) && !Start(s,1,{-1},0) && !Start(s,-1,{3},0));
	KREV(Start(s,0,{25},0));
	for (int i = 1; i <= ROP; ++i)
	{
		auto r = Steg(s,{{7,true,false,true}},true,true,true);
		KREV(r.pause && !r.spor && r.leter.empty());
		KREV(r.funnet == (i == ROP ? 0 : -1) && r.sted == (i == ROP ? 25 : -1));
	}
	KREV(Start(s,0,{3},0));
	KREV(Steg(s,{{1,true,false,true}},false,false,false).funnet == 0);
	KREV(Start(s,0,{1,2},1));
	for (auto tekst : {"2 1 0 0 0 1 2","1 1 0 0 1 1 1","1 1 0 0 0 2 1 1","1 1 0 1 1 2 1 2","1 1 0 0 0 1"})
	{
		const auto foer = s;
		std::istringstream f(tekst); KREV(!Les(f,s) && s == foer);
	}
	std::vector<int> alle;
	for (int id = 0; id < MAKS_STEDER; ++id) alle.push_back(id);
	Sok fullt;
	KREV(Start(fullt,0,alle,MAKS_STEDER-1) && Last(fullt) == fullt);
	KREV(!Start(fullt,1,{2},0) && fullt.barn == 0);
	std::vector<Nabo> folk;
	for (int id = MAKS_LETERE+1; id >= 1; --id) folk.push_back({id,true,true,false,true,0});
	folk.front().omsorg = 1;
	const auto r = Steg(fullt,folk,false,true,true);
	KREV(r.leter.size() == MAKS_LETERE && r.leter.front() == MAKS_LETERE+1);
	for (int j = 1; j < MAKS_LETERE; ++j) KREV(r.leter[j] == j);
	KREV(fullt.undersokt == (MAKS_LETERE+SAMMEN-1)/SAMMEN+HUND && Last(fullt) == fullt);
	fullt.runder = ROP-1;
	KREV(Last(fullt) == fullt && Steg(fullt,{},true,false,false).sted == MAKS_STEDER-1);
	alle.push_back(MAKS_STEDER);
	KREV(!Start(fullt,0,alle,0) && fullt == Sok{});
	auto avvis = [&](const Sok& feil) {
		std::stringstream f; Skriv(f,feil);
		const auto foer = s;
		KREV(!Les(f,s) && s == foer);
	};
	avvis({0,0,0,0,alle});
	avvis({-1,0,0,0,{1}});
	avvis({0,-1,0,0,{1}});
	avvis({0,ROP,0,0,{1}});
	avvis({0,1,-1,0,{1}});
	avvis({0,1,1,0,{1}});
	avvis({0,0,0,0,{-1}});
	std::cout << "OK 100 frø, raskere med hund i " << raskere << "\n";
}
