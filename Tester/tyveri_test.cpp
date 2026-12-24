#include "../Source/Gardsspill/Kjerne/Tyveri.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::tyveri;

static int fro = 0, sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Tilstand Last(const Tilstand& t)
{
	std::stringstream s; Skriv(s,t); Tilstand ny;
	KREV(Les(s,ny) && ny == t);
	return ny;
}

static void Grenser()
{
	for (const Regel& r : REGLER)
	{
		Liv liv; liv.*r.plage = true;
		Tilstand t; Lager eier{0}, egen{7}; eier.varer.fill(1);
		const auto start = eier.varer; const Vare v = r.valg.front();
		for (int d = 1; d < r.dager; ++d) { KREV(!Morgen(t,d,liv,eier,egen,false).antall); t = Last(t); }
		KREV(eier.varer == start);
		const auto h = Morgen(t,r.dager,liv,eier,egen,true);
		KREV((h == Handling{r.grunn,0,7,v,1,true}));
		KREV(eier.varer[v] == 0 && egen.varer[v] == 1);
		const auto kopi = Last(t); Lager feil{9};
		KREV(!Morgen(t,r.dager,liv,eier,egen,false).antall && t == kopi);
		KREV(!Natt(t,r.dager-1,100,0,eier,egen,true).antall && t == kopi);
		KREV(!Natt(t,r.dager,100,0,feil,egen,true).antall && t == kopi);
		KREV(!Natt(t,r.dager,100,0,eier,feil,true).antall && t == kopi);
		t = Last(t);
		KREV((Natt(t,r.dager,100,99,eier,egen,true) == Handling{r.grunn,7,0,v,1,true}));
		KREV(eier.varer == start && egen.varer[v] == 0);
		KREV(!Natt(t,r.dager,100,0,eier,egen,true).antall && eier.varer == start);
	}
}

static void Valg()
{
	Tilstand t; Lager a{3}, b{4}; a.varer[VED] = 10;
	const Liv sult{true,false,false}, alt{true,true,true};
	for (int d = 1; d <= 8; ++d) KREV(!Morgen(t,d,sult,a,b,false).antall);
	a.varer[BAER] = 1; KREV(!Morgen(t,9,{},a,b,false).antall);
	KREV(!Morgen(t,10,sult,a,b,false).antall && !Morgen(t,12,sult,a,b,false).antall);
	KREV(!Morgen(t,13,sult,a,b,false).antall);
	KREV(Morgen(t,14,sult,a,b,false).vare == BAER);
	--b.varer[BAER]; // spist og ført som brukt utenfor modulen
	KREV(!Natt(t,14,100,0,a,b,true).antall && !a.varer[BAER] && !b.varer[BAER]);
	for (int d = 15; d < 18; ++d) KREV(!Morgen(t,d,alt,a,b,false).antall);
	a.varer[FISK] = 2; a.varer[KRYSTALL] = 1;
	KREV(Morgen(t,18,alt,a,b,false).grunn == Grunn::Sult);
	KREV(!Natt(t,18,0,0,a,b,true).antall && !Natt(t,18,100,0,a,b,true).antall);
	KREV(b.varer[FISK] == 1 && a.varer[FISK] == 1);
	KREV(Morgen(t,19,alt,a,b,true).vare == KRYSTALL);
	KREV(!Natt(t,19,50,50,a,b,false).antall && b.varer[KRYSTALL] == 1);
	KREV(Morgen(t,20,alt,a,b,false).grunn == Grunn::Urett);
	KREV((Natt(t,20,50,49,a,b,true) == Handling{Grunn::Urett,4,3,VED,1,true}));
	KREV(a.varer[VED] == 10 && !b.varer[VED]);
	b.varer[FISK] = INT_MAX;
	KREV(!Morgen(t,21,sult,a,b,false).antall && a.varer[FISK] == 1);
	KREV(!Morgen(t,22,sult,a,a,false).antall && a.varer[FISK] == 1);
	b.varer[FISK] = 0;
	KREV(Morgen(t,23,sult,a,b,false).antall == 1);
	a.varer[FISK] = INT_MAX;
	KREV(!Natt(t,23,100,0,a,b,false).antall && b.varer[FISK] == 1 && a.varer[FISK] == INT_MAX);
}

static void Innlesing()
{
	Tilstand t; t.dag = 7; t.dager[0] = 1; const auto foer = t;
	for (const char* feil : {"2 3 0 0 0 1 0 1 2 1 1","1 -1 0 0 0 0 -1 -1 8 0 0","1 3 -1 0 0 1 0 1 2 1 1",
		"1 3 0 4 0 1 0 1 2 1 1","1 8 4 0 0 1 0 1 2 1 1","1 3 0 0 0 4 0 1 2 1 1","1 3 0 0 0 1 -1 1 2 1 1",
		"1 3 0 0 0 1 0 0 2 1 1","1 3 0 0 0 1 0 1 8 1 1","1 3 0 0 0 1 0 1 0 1 1","1 3 0 0 0 1 0 1 2 2 1",
		"1 3 0 0 0 1 0 1 2 1 2","1 2 0 0 0 1 0 1 2 1 1","1 3 1 0 0 1 0 1 2 1 1","1 3 0 0 0 0 -1 -1 8 1 0","1 3 0 0 0 1 0 1 2 1"})
	{
		std::istringstream s(feil); KREV(!Les(s,t) && t == foer);
	}
}

int main()
{
	Grenser(); Valg(); Innlesing();
	int tatt = 0, levert = 0;
	for (fro = 1; fro <= 100; ++fro)
	{
		Lager a{1}, b{2}; a.varer.fill(5); auto c = a, d = b; Tilstand t, kopi;
		uint32_t n = uint32_t(fro);
		for (int dag = 1; dag <= 120; ++dag)
		{
			n = n * 1664525u + 1013904223u; Liv liv{bool(n & 256),bool(n & 512),bool(n & 1024)};
			auto h = Morgen(t,dag,liv,a,b,n & 2048); tatt += h.antall;
			KREV(h == Morgen(kopi,dag,liv,c,d,n & 2048)); kopi = Last(kopi);
			for (int j = 0; j < VARER; ++j) KREV(a.varer[j] + b.varer[j] == 5 && a.varer[j] >= 0 && b.varer[j] >= 0);
			h = Natt(t,dag,60,n,a,b,n & 4096); levert += h.antall;
			KREV(h == Natt(kopi,dag,60,n,c,d,n & 4096));
			KREV(t == kopi && a.varer == c.varer && b.varer == d.varer);
			for (int j = 0; j < VARER; ++j) KREV(a.varer[j] + b.varer[j] == 5 && a.varer[j] >= 0 && b.varer[j] >= 0);
		}
	}
	KREV(tatt > levert && levert > 0);
	std::cout << sjekker << " sjekker, " << tatt << " tyverier, " << levert << " levert tilbake\n";
}
