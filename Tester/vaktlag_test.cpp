#include "../Source/Gardsspill/Kjerne/Vaktlag.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::vaktlag;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Lag Last(const Lag& l)
{
	std::stringstream s; Skriv(s,l); Lag ny; KREV(Les(s,ny) && ny == l); return ny;
}

static void Skiftene()
{
	// Alle par av vaktlister for seks personer, også når noen har gått hjem.
	for (int a = 0; a < 64; ++a) for (int b = 0; b < 64; ++b)
	{
		Lag l; std::vector<int> foer, naa;
		for (int i = 0; i < 6; ++i)
		{
			if (a & (1<<i)) foer.push_back(i);
			if (b & (1<<i)) naa.push_back(i);
		}
		Skift(l,foer,{}); const auto gamle = l.vakt;
		int nye = 0; for (int id : naa) if (std::count(gamle.begin(),gamle.end(),id) == 0) ++nye;
		auto liste = naa; liste.insert(liste.end(),naa.begin(),naa.end()); liste.push_back(-1);
		std::reverse(liste.begin(),liste.end());
		Skift(l,liste,{{1,0},{5,2}});
		KREV(int(l.vakt.size()) == std::min(PLASSER,int(naa.size())));
		KREV(int(l.blir.size()) == std::max(0,int(l.vakt.size())-nye));
		for (int id : l.vakt)
		{
			KREV(std::count(naa.begin(),naa.end(),id) == 1 && std::count(l.vakt.begin(),l.vakt.end(),id) == 1);
			KREV(std::count(gamle.begin(),gamle.end(),id) == std::count(l.blir.begin(),l.blir.end(),id));
		}
		Last(l);
	}
	Lag l; int antall[3]{};
	for (int n = 0; n < 30; ++n)
	{
		const auto over = l.blir; Skift(l,{0,1,2},{});
		for (int id : l.blir) KREV(std::count(over.begin(),over.end(),id) == 0);
		for (int id : l.vakt) ++antall[id];
	}
	for (int n : antall) KREV(n == 20);
}

static void Natt()
{
	Lag kjent, ny;
	KREV(!Ser(ny,0)); Skift(ny,{1,2},{}); Skift(kjent,{2,1},{{2,1}});
	KREV(Sjanse(kjent) > Sjanse(ny));
	const int foer = Sjanse(kjent);
	for (int i = 0; i < 2*MAKS_RO; ++i) Morgen(kjent,false);
	KREV(kjent.rolige == MAKS_RO && Sjanse(kjent) < foer);
	Morgen(kjent,true); KREV(Sjanse(kjent) == foer);
	Skift(kjent,{1,2},{{1,2}}); KREV(kjent.blir.size() == 2 && Sjanse(kjent) == foer - 2*OVERTID);
	Lag kopi = Last(kjent);
	for (uint32_t fro = 0; fro < 100; ++fro)
	{
		int sett = 0;
		for (uint32_t kast = 0; kast < PROSENT; ++kast) sett += Ser(kjent,kast);
		KREV(sett == Sjanse(kjent));
		const bool alarm = Ser(kjent,fro); KREV(alarm == Ser(kopi,fro));
		Morgen(kjent,alarm); Morgen(kopi,alarm);
		for (Lag* l : {&kjent,&kopi}) Skift(*l,{1,2,3,4,5},{{1,2},{3,4}});
		KREV(kjent == kopi);
	}
	for (const char* s : {"2 -1 0 0 0 0","1 -2 0 0 0 0","1 -1 -1 0 0 0","1 -1 8 0 0 0","1 1 0 1 1 0 1",
		"1 0 0 0 3 0 0 1 2","1 0 0 0 2 3 0 1","1 0 0 0 2 0 0 0","1 1 0 0 2 0 0 1","1 0 0 0 2 0 0"})
	{
		std::istringstream inn(s); KREV(!Les(inn,kopi) && kopi == kjent);
	}
}

int main()
{
	Skiftene(); Natt();
	std::cout << "4096 par av vaktlister, tre på omgang, årvåkenhet og lik fortsettelse i 100 netter OK\n";
}
