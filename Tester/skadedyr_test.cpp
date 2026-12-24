#include "../Source/Gardsspill/Kjerne/Skadedyr.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard::skadedyr;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Aaret(unsigned fro)
{
	std::mt19937 r(fro); Tilstand t, kopi; int mat = 0, lagt = 0, spist = 0;
	for (int dag = 1; dag <= 1000; ++dag)
	{
		const int inn = int(r()%25), katter = int(r()%3); const uint32_t kast = r();
		lagt += inn; mat += inn;
		const int tap = Morgen(t,mat,katter,kast);
		KREV(tap >= 0 && tap <= mat / 10 && t.rotter >= 0 && t.rotter <= TAK);
		KREV(tap == Morgen(kopi,mat,katter,kast) && kopi == t);
		mat -= tap; spist += tap; KREV(mat + spist == lagt);
		if (dag == 500)
		{
			std::stringstream s; Skriv(s,t); kopi = {};
			KREV(Les(s,kopi) && kopi == t);
		}
	}
}

int main()
{
	Tilstand t;
	KREV(Morgen(t,MINSTE_LAGER-1,0,0) == 0 && t.rotter == 0);
	KREV(Morgen(t,MINSTE_LAGER,0,SJANSE) == 0);
	KREV(Morgen(t,MINSTE_LAGER,0,SJANSE-1) == 1 && t.rotter == 1);
	t.rotter = TAK; KREV(Morgen(t,19,0,0) == 1);
	for (int dag = 0; dag < 20; ++dag) KREV(Morgen(t,0,0,0) == 0);
	KREV(t.rotter == 0);
	for (int folk : {10,49,50,51,100,200,1000})
	{
		const int mat = folk * 4 * 3, katter = (folk+49)/50;
		Tilstand med{TAK}, uten;
		int tap = 0;
		for (int dag = 0; dag < 120; ++dag)
		{
			KREV(Morgen(med,mat,katter,0) == 0);
			tap += Morgen(uten,mat,0,0);
		}
		KREV(med.rotter == 0 && tap > 0);
	}
	KREV(Morgen(t,1200,1,0) > 0);
	KREV(Morgen(t,INT_MAX,INT_MAX,0) == 0 && Morgen(t,INT_MIN,0,0) == 0);
	for (int i = 1; i <= 100; ++i) Aaret(i);
	std::istringstream s("1 -1 1 2147483647 2 1");
	KREV(Les(s,t) && !t.rotter && Les(s,t) && t.rotter == TAK && !Les(s,t) && t.rotter == TAK);
	std::cout << "Skadedyr OK\n";
}
