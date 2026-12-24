#include "../Source/Gardsspill/Kjerne/Handelsbaat.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::handelsbaat;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Linje " << __LINE__ << ": " #__VA_ARGS__ "\n"; std::exit(1); } } while (false)

static Baat LastInn(const Baat& b)
{
	std::stringstream s; Skriv(s,b); Baat ny;
	KREV(Les(s,ny) && ny == b);
	return ny;
}

static void Tur(const Handel& h, unsigned fro)
{
	Last lager{}, by{};
	lager[h.vil] = 30; by[h.selger] = 19;
	const auto start = by, foer = lager;
	Baat b, lik;
	auto kopi = by;
	const auto tur = Morgen(b,true,7,h,by,fro);
	KREV(Morgen(lik,true,7,h,kopi,fro) == tur && b == lik && kopi == by);
	if (fro%ANLOP_AV) { KREV(b == Baat{} && tur == Reise{} && by == start); return; }
	KREV(tur.by == 7 && tur.ut == b.last && tur.hjem == Last{});
	KREV(b.dager == MIN_DAGER+int(fro/ANLOP_AV%(MAKS_DAGER-MIN_DAGER+1)));
	KREV(b.last[h.selger] == MAKS_PARTIER*h.antall);
	const auto stemmer = [&] {
		for (int j = 0; j < nabo::GODS; ++j) KREV(lager[j]+by[j]+b.last[j] == foer[j]+start[j]);
	};
	stemmer();
	const int dager = b.dager;
	for (int dag = 0; dag < dager; ++dag)
	{
		const int n = dag ? MAKS_PARTIER-1 : 1;
		const auto handel = Bytt(b,lager,n);
		if (dag < 2) KREV(handel == Handel{h.selger,h.antall*n,h.vil,h.pris*n});
		else KREV(handel == Handel{});
		stemmer();
		lik = LastInn(b);
		auto hjem = Morgen(b,true,99,{},by,0);
		KREV(Morgen(lik,true,99,{},kopi,0) == hjem && lik == b);
		if (dag+1 < dager) KREV(hjem == Reise{} && b.dager == dager-dag-1);
		else
		{
			KREV(b == Baat{} && hjem.by == 7 && hjem.hjem[h.vil] == MAKS_PARTIER*h.pris);
			for (int j = 0; j < nabo::GODS; ++j) by[j] += hjem.hjem[j];
		}
		stemmer();
	}
	KREV(Bytt(b,lager,1) == Handel{});
}

static void StorePartier()
{
	const int del = INT_MAX/MAKS_PARTIER, samlet = del*MAKS_PARTIER;
	for (int n : {1,MAKS_PARTIER})
	{
		const int mengde = n == 1 ? INT_MAX : del;
		const int sum = n*mengde;
		Baat b;
		Last by{INT_MAX}, lager{INT_MAX-sum,sum};
		KREV(Morgen(b,true,0,{0,mengde,1,mengde},by,0).ut == Last{sum});
		KREV(by == Last{INT_MAX-sum} && LastInn(b) == b);
		auto foer = b;
		auto lite = lager; --lite[1];
		KREV(Bytt(b,lite,n) == Handel{} && b == foer && lite == Last{INT_MAX-sum,sum-1});
		auto fullt = lager; ++fullt[0];
		KREV(Bytt(b,fullt,n) == Handel{} && b == foer && fullt == Last{INT_MAX-sum+1,sum});
		KREV(Bytt(b,lager,n) == Handel{0,sum,1,sum});
		KREV(lager == Last{INT_MAX} && b.last == Last{0,sum} && LastInn(b) == b);
		KREV(Morgen(b,false,0,{},by,0).hjem == Last{0,sum} && b == Baat{});
	}

	// Prisen begrenser lasten selv om byen kan avse flere partier.
	Baat b;
	Last by{MAKS_PARTIER};
	KREV(Morgen(b,true,0,{0,1,1,INT_MAX},by,0).ut == Last{1});
	KREV(by[0] == MAKS_PARTIER-1 && LastInn(b) == b);
	auto avvis = [&](Baat feil) {
		std::stringstream s; Skriv(s,feil);
		const auto foer = b;
		KREV(!Les(s,b) && b == foer);
	};
	const Handel h{0,del,1,del};
	avvis({-1,1,h,{del}});
	avvis({0,1,h,{}});
	avvis({0,1,h,{del,samlet}});
	avvis({0,1,h,{del,del-1}});
	avvis({0,1,{0,1,1,INT_MAX},{2}});
	avvis({0,1,{0,INT_MAX,1,1},{0,2}});
	avvis({0,1,{0,1,1,1},{INT_MAX,INT_MAX}});
	KREV(LastInn({0,MAKS_DAGER,h,{del,samlet-del}}).last[1] == samlet-del);
}

int main()
{
	StorePartier();
	KREV(LastInn({}) == Baat{});
	for (int a = 0; a < nabo::GODS; ++a) for (int v = 0; v < nabo::GODS; ++v) if (a != v)
		for (unsigned fro = 0; fro < 100; ++fro) Tur({a,3,v,2},fro);
	Baat b; Last by{9,0,0}, lager{0,1,0};
	const Handel h{nabo::Mat,3,nabo::Ved,2};
	KREV(Morgen(b,false,0,h,by,0) == Reise{} && by[0] == 9);
	for (auto feil : {Handel{0,1,0,2},Handel{-1,1,0,2},Handel{0,1,nabo::GODS,2},Handel{0,0,1,1},Handel{0,1,1,0}})
		KREV(Morgen(b,true,0,feil,by,0) == Reise{} && b == Baat{} && by[0] == 9);
	KREV(Morgen(b,true,0,h,by,0).ut[0] == 9 && !by[0]);
	auto gammel = b;
	KREV(Bytt(b,lager,1) == Handel{} && lager == Last{0,1,0} && b == gammel);
	lager = {INT_MAX,INT_MAX,0};
	for (int n : {-1,0,1,INT_MAX}) KREV(Bytt(b,lager,n) == Handel{} && b == gammel && lager[0] == INT_MAX);
	KREV(Bytt(b,b.last,1) == Handel{} && b == gammel);
	for (auto feil : {"2 0 1 0 3 1 2 9 0 0","1 0 5 0 3 1 2 9 0 0","1 0 1 0 3 1 2 1 0 0",
		"1 0 1 0 3 1 2 9 0 1","1 0 1 0 3 1 2 9 -1 0","1 0 1 0 3 1 2 9 0"})
	{
		std::istringstream s(feil); KREV(!Les(s,b) && b == gammel);
	}
	lager = {0,2,0};
	KREV(Bytt(b,lager,1) == h);
	KREV(Morgen(b,false,-1,{},by,0).hjem == Last{6,2,0} && b == Baat{});
	KREV(Morgen(b,true,0,h,by,0) == Reise{});
	std::cout << "OK, 600 ruter og frø\n";
}
