#include "../Source/Gardsspill/Kjerne/Hamstring.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
using namespace gard;
using namespace gard::hamstring;
#define KREV(x) do { if (!(x)) throw std::runtime_error("Linje " + std::to_string(__LINE__) + ": " #x); } while (false)

static Flytting Flytt(Gjemme& g, Lager& lager, const rykte::Historie& h, int andel, bool avkreftet, bool her = true)
{
	const auto forrige = lager, foer = Innhold(g);
	const auto f = Morgen(g,lager,h,andel,avkreftet,her);
	const auto etter = Innhold(g);
	for (int v = 0; v < VARER; ++v)
	{
		KREV(lager[v] >= 0 && etter[v] >= 0);
		KREV(0LL + forrige[v] + foer[v] == 0LL + lager[v] + etter[v]);
		KREV(forrige[v]-lager[v] == f.gjemt[v]-f.tilbake[v]);
	}
	return f;
}

static void Prov()
{
	rykte::Historie h;
	KREV(rykte::Start(h,1,2));
	KREV(rykte::Fortell(h,{1,2,rykte::Sted::Baal,0,true,true},0));
	KREV(rykte::Fortell(h,{2,3,rykte::Sted::Bronn,rykte::MISTRO,true,false},0));
	Lager mat{}; mat[KAAL] = mat[FISK] = mat[BAER] = 1; mat[VED] = 9;
	const auto start = mat;
	for (int id : {1,3,4})
	{
		Gjemme rolig{id}; KREV(Flytt(rolig,mat,h,50,false) == Flytting{} && mat == start);
	}
	Gjemme g{2};
	auto f = Flytt(g,mat,h,51,false);
	KREV(f.gjemt[KAAL] == 1 && f.gjemt[FISK] == 1 && f.gjemt[BAER] == 1 && mat[VED] == 9);
	KREV(Flytt(g,mat,h,51,false) == Flytting{});
	std::stringstream fil; Skriv(fil,g); rykte::Skriv(fil,h);
	Gjemme kopi; rykte::Historie k; auto annet = mat;
	KREV(Les(fil,kopi) && rykte::Les(fil,k) && kopi == g && k == h);
	for (auto feil : {"2 1 0 0 0 0", "1 2 0 1 1 1", "1 2 2 0 0 0", "1 -1 1 0 0 0", "1 2 0 0 -1 1", "1 2 1 0"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,kopi) && kopi == g);
	}
	f = Flytt(g,mat,h,51,true);
	KREV(f.tilbake[KAAL] == 0 && f.tilbake[FISK] == 1 && f.tilbake[BAER] == 1 && g.avling == 1);
	KREV(Flytt(kopi,annet,k,51,true) == f && annet == mat && kopi == g);
	KREV(Flytt(g,mat,h,50,true).tilbake[KAAL] == 1 && mat == start);
	KREV(Flytt(g,mat,h,50,true) == Flytting{});

	// Maten som ikke får plass, venter i gjemmet selv om eieren er borte.
	Lager lite{}; lite[KAAL] = 1;
	KREV(Flytt(g,lite,h,0,false).gjemt[KAAL] == 1);
	lite[KAAL] = 4;
	KREV(Flytt(g,lite,h,0,false).gjemt[KAAL] == 1 && lite[KAAL] == 3);
	KREV(Flytt(g,lite,h,0,false) == Flytting{});
	lite[KAAL] = std::numeric_limits<int>::max()-1;
	KREV(Flytt(g,lite,h,100,false,false).tilbake[KAAL] == 1 && Innhold(g)[KAAL] == 1);
	lite[KAAL] = 0;
	KREV(Flytt(g,lite,h,100,false,false).tilbake[KAAL] == 1 && Innhold(g) == Lager{});

	for (unsigned fro = 0; fro < 100; ++fro)
	{
		rykte::Historie historie; KREV(rykte::Start(historie,1,3));
		const bool hort = rykte::Fortell(historie,{1,2,rykte::Sted::Sti,0,true,false},fro);
		auto a = start, b = start; Gjemme x{2}, y{2};
		const auto svar = Flytt(x,a,historie,0,false);
		KREV(Flytt(y,b,historie,0,false) == svar && a == b && x == y);
		KREV((a != start) == hort);
		Flytt(x,a,historie,0,true); KREV(a == start && Innhold(x) == Lager{});
	}
}

int main()
{
	try { Prov(); }
	catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
	std::cout << "OK: 100 frø, avling, rykte, retur, regnskap og lasting\n";
}
