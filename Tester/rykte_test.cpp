#include "../Source/Gardsspill/Kjerne/Rykte.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::rykte;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Historie Last(const Historie& h)
{
	std::stringstream f;
	Skriv(f,h);
	Historie kopi;
	KREV(Les(f,kopi) && kopi == h);
	return kopi;
}

int main()
{
	Historie h = Last({});
	KREV(!Start(h,-1,0) && !Start(h,0,-1) && !Start(h,0,MAKS_ALVOR+1));
	KREV(Start(h,0,0) && !Start(h,1,0) && Avvik(h,0) == 0 && Avvik(h,1) == -1);
	for (int j = 1; j <= MAKS_ALVOR+1; ++j)
	{
		auto kopi = Last(h);
		Mote m{j-1,j,Sted::Baal,MISTRO-1,true,true};
		KREV(Fortell(h,m,0) && Fortell(kopi,m,0) && kopi == h);
		KREV(Avvik(h,j) == (j > MAKS_ALVOR ? MAKS_ALVOR : j));
		KREV(h.hort.back().fra == j-1 && h.hort.back().trodd);
	}
	KREV(h.hort.front().alvor == 0 && h.hort[1].person == 1);
	KREV(Fortell(h,{0,20,Sted::Bronn,MISTRO,true,false},0));
	KREV(!h.hort.back().trodd && Avvik(h,20) == 0);
	const auto foer = Last(h);
	KREV(!Fortell(h,{20,21,Sted::Bronn,0,true,true},0));
	KREV(!Fortell(h,{1,0,Sted::Sti,0,true,true},0));
	KREV(!Fortell(h,{0,21,Sted::Sti,0,false,false},0));
	KREV(!Fortell(h,{0,21,Sted::Antall,0,true,true},0));
	KREV(!Fortell(h,{0,21,Sted::Baal,-1,true,true},0) && h == foer);
	KREV(Fortell(h,{0,21,Sted::Sti,0,true,false},0) && Avvik(h,21) == 0);

	int antall[int(Sted::Antall)]{};
	for (Sted sted : {Sted::Sti,Sted::Bronn,Sted::Baal})
		for (unsigned fro = 0; fro < 100; ++fro)
		{
			Historie a;
			KREV(Start(a,0,1));
			antall[int(sted)] += Fortell(a,{0,1,sted,0,true,false},fro);
		}
	KREV(antall[1] > antall[0] && antall[2] > antall[0]);
	for (int j = 0; j < int(Sted::Antall); ++j) KREV(antall[j] == SJANSE[j]);

	for (auto tekst : {"2 0","1 -1","1 513","1 1 0 1 0 1","1 1 0 -1 0 0","1 1 0 -1 0 2",
		"1 2 0 -1 0 1 0 0 1 1","1 2 0 -1 0 1 1 2 0 1","1 2 0 -1 0 1 1 0 2 1",
		"1 2 0 -1 1 1 1 0 0 1","1 3 0 -1 0 1 1 0 0 0 2 1 0 1","1 1 0 -1 0"})
	{
		std::istringstream f(tekst);
		auto kopi = h;
		KREV(!Les(f,kopi) && kopi == h);
	}
	Historie full;
	KREV(Start(full,0,MAKS_ALVOR));
	for (int j = 1; j < MAKS_FOLK; ++j) KREV(Fortell(full,{0,j,Sted::Baal,0,true,true},0));
	KREV(!Fortell(full,{0,MAKS_FOLK,Sted::Baal,0,true,false},0) && Last(full) == full);
	std::cout << "OK, 100 trekk per sted, " << MAKS_FOLK << " personer og lagring etter hvert ledd\n";
}
