#include "../Source/Gardsspill/Kjerne/Vaer.h"
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard::vaer;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)
static std::string Lagre(const Tilstand& t) { std::ostringstream ut; Skriv(ut, t); return ut.str(); }
int main()
{
	Tilstand a,b; std::mt19937 r(731); int antall[4][int(Slag::Antall)]{}, feil = 0, lyn = 0;
	for (int dag = 1; dag <= 12000; ++dag)
	{
		const int tid = (dag - 1) / 3 % 4;
		const auto varsel = Varsel(a, tid); const uint32_t kast = r();
		const auto s = Morgen(a, dag, tid, kast);
		KREV(Morgen(b, dag, tid, kast) == s && Lagre(a) == Lagre(b));
		KREV(Morgen(a, dag, tid, 0) == s && Lagre(a) == Lagre(b));
		KREV(s != Slag::Snoe || tid == 3);
		KREV(s != Slag::Uvaer || varsel == s);
		KREV(*Himmel(s) && a.rekke <= 3);
		const auto e = Virkning(a);
		KREV(!e.lyn || s == Slag::Uvaer);
		lyn += e.lyn; feil += varsel != s; ++antall[tid][int(s)];
		if (dag % 17 == 0) { std::istringstream inn(Lagre(a)); b = {}; KREV(Les(inn,b) && Lagre(a) == Lagre(b)); }
	}
	KREV(feil > 0 && feil < 2400 && lyn > 0);
	for (int tid = 0; tid < 4; ++tid)
	{
		int sum = 0;
		for (int i = 0; i < int(Slag::Antall); ++i)
		{
			const int p = typer[i].sjanse[tid]; sum += p;
			KREV(std::abs(antall[tid][i] - 30*p) <= 90);
			KREV(p || !antall[tid][i]);
		}
		KREV(sum == 100);
	}
	for (uint32_t kast : {90u,99u})
	{
		Tilstand t; Morgen(t,1,1,kast);
		for (int i = 2; i <= 4; ++i) KREV(Morgen(t,i,1,kast) == (kast == 90 ? Slag::Torke : Slag::Flom));
		KREV(Morgen(t,5,1,kast) == Slag::Klart);
	}
	Tilstand t; Morgen(t,1,0,70); KREV(Varsel(t,0) == Slag::Uvaer);
	KREV(Morgen(t,2,0,0) == Slag::Uvaer && Virkning(t).lyn);
	for (const char* s : {"2 1 0 0 0 0","1 1 0 999 0 0","1 1 0 0 -1 0","1 1 4 5 0 0","1 1 0 0 1 1","1 1 0"})
	{
		const auto forrige = Lagre(t); std::istringstream inn(s); KREV(!Les(inn,t) && Lagre(t) == forrige);
	}
	std::cout << "1000 år, " << feil << " feilvarsler og " << lyn << " lyn\n";
}
