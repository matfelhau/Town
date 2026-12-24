#include "../Source/Gardsspill/Kjerne/Nekter.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::nekter;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Innkalling Last(const Innkalling& t)
{
	std::stringstream s; Skriv(s,t); Innkalling ny; KREV(Les(s,ny) && ny == t); return ny;
}

struct Lag
{
	krigsfolk::Krigsfolk k; hevn::Hevner h; std::vector<person::Person> folk;
	std::vector<krigsfolk::En> alle;
	explicit Lag(uint32_t fro) : folk(7)
	{
		k.rng = fro;
		for (int id = 0; id < int(folk.size()); ++id)
		{
			krigsfolk::En e; e.id = id; e.hvem = &folk[id]; e.navn = std::to_string(id);
			e.voksen = id != 3; alle.push_back(e); folk[id].trekk[int(person::Akse::Mot)] = id == 0 || id == 4 ? -1 : 1;
		}
		person::Endre(folk[1],0,"0",90,person::Aarsak::Ingen,1); // venn
		person::Endre(folk[5],0,"0",-100,person::Aarsak::Ingen,1); // kan ikke tape mer
		folk[6].trekk[int(person::Akse::Mot)] = 0; h.folk[4].by[0] = hevn::HEVN;
	}
};

int main()
{
	Innkalling lagret = Last({}); int ute = 0, hjemme = 0;
	for (uint32_t fro = 1; fro <= 128; ++fro)
	{
		Lag a(fro), b(fro), c(fro); Innkalling t, lokal; std::vector<int> n, fasit, her;
		auto raad = [](int) { return -krigsfolk::RAAD; };
		const auto nytt = Kall(t,a.k,a.alle,a.h,{0,0,2,3,4},0,false,1,n,raad);
		const auto vanlig = krigsfolk::Kalt(b.k,b.alle,b.h,{0,2,3,4},0,false,1,fasit,raad);
		KREV(n == fasit && a.k == b.k && a.folk == b.folk && nytt.size() == vanlig.size());
		Kall(lokal,c.k,c.alle,c.h,{0,2,3,4},0,true,1,her,raad);
		hjemme += int(lokal.svar.size()); KREV(lokal.hjemme && Last(lokal) == lokal);
		KREV(!t.svar.contains(3) && !t.svar.contains(4)); // barnet blir hjemme, den hevngjerrige går
		if (t.svar.empty()) { KREV(n == std::vector<int>{3}); continue; }
		++ute; KREV(t.svar.size() == 1 && t.svar.contains(0) && n.size() == 2);
		const auto& s = t.svar.at(0); KREV(s.skjultAv == 1 && s.mistetTillit == (std::set<int>{2,4}));
		KREV(a.folk[0].kjente.at(1).tall == krigsfolk::SKJULER && a.folk[2].kjente.at(0).tall == -krigsfolk::FEIG);
		lagret = Last(t); Innkalling kopi = lagret;
		Kall(t,a.k,a.alle,a.h,{0,2},0,false,2,n);
		Kall(kopi,b.k,b.alle,b.h,{0,2},0,false,2,fasit);
		KREV(t == kopi && a.k == b.k && a.folk == b.folk && n == fasit);
		Kall(t,a.k,a.alle,a.h,{2,3,4},0,false,3,n);
		KREV(t.svar.empty() && t.dag == 3 && Last(t) == t);
	}
	KREV(ute > hjemme && hjemme > 0 && ute < 128);
	for (const char* feil : {"","2 0 -1 0 0","1 -1 0 0 0","1 0 0 0 0","1 1 -1 0 0","1 1 1 -1 0","1 1 1 2 0","1 1 1 0 -1","1 1 1 0 100001",
		"1 1 1 0 1 -1 -1 0","1 1 1 0 1 1 -2 0","1 1 1 0 1 1 -1 -1","1 1 1 0 1 1 -1 100001","1 1 1 0 1 1 -1 1",
		"1 1 1 0 1 1 1 0","1 1 1 0 1 1 2 1 2","1 1 1 0 1 1 -1 1 1","1 1 1 0 1 1 -1 2 2 2","1 1 1 0 2 1 -1 0 1 -1 0","1 1 1 0 2 1 2 0 2 -1 0"})
	{
		std::istringstream i(feil); Innkalling u = lagret; KREV(!Les(i,u) && u == lagret);
	}
	std::cout << "Nekter OK. Ute " << ute << ", hjemme " << hjemme << " av 128\n";
}
