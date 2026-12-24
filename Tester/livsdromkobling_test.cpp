#include "../Source/Gardsspill/Kjerne/Livsdromkobling.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

#include "../Source/Gardsspill/Kjerne/Bygd.h"
using namespace gard::livsdrom;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

using namespace gard;

static void Last(Kobling& k)
{
	std::stringstream f;
	Skriv(f,k);
	Kobling kopi;
	KREV(Les(f,kopi) && k == kopi);
	k = kopi;
}

static void Kort()
{
	Bygd g;
	g.folk.resize(3);
	for (int j = 0; j < 3; ++j) g.folk[j].id = j;
	Kobling k;
	LesBygd(k,g,1);
	g.tikk += DOGN;
	LesBygd(k,g,1,{0});
	Last(k);
	g.ferder.emplace_back().folk.push_back(g.folk.back());
	g.folk.clear();
	g.graver.emplace_back().hvem.id = 0;
	g.savnede.emplace_back().hvem.id = 1;
	g.tikk += DOGN;
	LesBygd(k,g,1);
	Last(k);
	KREV(k.dode == std::set<int>{0,1} && Naadde(k.folk.at(0)) && !Naadde(k.folk.at(1)));
	for (auto feil : {"2 0 0","1 -1 1","1 0 -1","1 0 1 0 2","1 0 1 0 0"})
	{
		std::istringstream f(feil);
		auto kopi = k;
		KREV(!Les(f,kopi) && kopi == k);
	}
}

int main(int argc, char** argv)
{
	Kort();
	const int fro = argc > 1 ? std::atoi(argv[1]) : 1;
	const int dager = argc > 1 ? 8*tall::AARSDAGER : 2;
	Bygd g,uten;
	g.NyVerden(fro,5); uten.NyVerden(fro,5);
	Kobling k,fasit;
	for (int dag = 0; dag <= dager; ++dag)
	{
		LesBygd(k,g,fro); LesBygd(fasit,g,fro);
		KREV(k == fasit);
		auto s = g.Lagre();
		KREV(s == uten.Lagre());
		if (dag == dager/2) { Last(k); KREV(g.Last(s)); }
		if (dag == dager) break;
		for (int t = 0; t < DOGN; ++t)
		{
			g.Tikk(); uten.Tikk();
			g.hendelser.clear(); uten.hendelser.clear();
		}
	}
	int hav = 0, oppfylt = 0, forDod = 0;
	for (const auto& [id,l] : k.folk)
	{
		hav += l.maal == Maal::Hav;
		oppfylt += Naadde(l);
		forDod += Naadde(l) && k.dode.contains(id);
	}
	std::cout << fro << ' ' << k.folk.size() << ' ' << hav << ' ' << oppfylt << ' ' << k.dode.size() << ' ' << forDod << '\n';
}
