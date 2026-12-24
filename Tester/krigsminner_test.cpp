#include "../Source/Gardsspill/Kjerne/Krigsminner.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::krigsminner;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Sovn Last(const Sovn& s)
{
	std::stringstream f;
	Skriv(f,s);
	Sovn kopi;
	KREV(Les(f,kopi) && kopi == s);
	return kopi;
}

static int Tap(Sovn s, bool venn)
{
	int tap = 0;
	while (MisterSovn(s,venn)) KREV(++tap <= MAKS_URO);
	return tap;
}

int main()
{
	krigsfolk::Krigsfolk k;
	Sovn s = Last({});
	KREV(!Forstyrret(s,k,0,true,true));
	for (int n = 0; n <= MAKS_TYNGDE; ++n)
	{
		k.minner[0] = {n,n};
		const auto foer = k.rng;
		KREV(!Forstyrret(s,k,0,false,false));
		KREV(Forstyrret(s,k,0,false,true) == (n >= krigsfolk::PLAGET));
		KREV(Forstyrret(s,k,0,true,false) == (n >= krigsfolk::PLAGET));
		KREV(k.rng == foer);
		const int t = n >= krigsfolk::PLAGET ? n*TIKK_PER_POENG : 0;
		KREV(Tap(Last(s),false) == t && Tap(s,true) == t/2);
		if (t)
		{
			KREV(MisterSovn(s,false) && Tap(Last(s),true) == t/2);
			KREV(Forstyrret(s,k,0,true,true) && s.uro == t);
		}
		Morgen(s); KREV(!MisterSovn(s,false));
	}
	// Like tunge minner, men bare den ene har en nær venn.
	krigsfolk::Person p[3];
	std::vector<krigsfolk::En> folk(3);
	for (int j = 0; j < 3; ++j) { folk[j].id = j; folk[j].hvem = &p[j]; }
	person::Endre(p[0],2,"Bo",90,person::Aarsak::Ingen,1);
	k.minner[0] = k.minner[1] = {60,60};
	int netter[2] = {}, tapt[2] = {};
	for (int dag = 1; dag <= 60; ++dag)
	{
		for (int id : {0,1})
		{
			const bool vaknet = krigsfolk::Vaakner(k,id);
			netter[id] += Forstyrret(s,k,id,vaknet,true);
			tapt[id] += Tap(s,id == 0);
			Morgen(s);
		}
		krigsfolk::NyMorgen(k,folk,{},dag);
	}
	KREV(k.minner.empty() && netter[0] < netter[1] && tapt[0] < tapt[1]);
	s.uro = 1;
	for (auto tekst : {"2 0","1 -1","1 201","1"})
	{
		std::istringstream f(tekst);
		KREV(!Les(f,s) && s.uro == 1);
	}
	std::cout << "Ved torden hver natt, med venn og alene: " << netter[0] << " og " << netter[1]
		<< " netter, " << tapt[0] << " og " << tapt[1] << " tikk\n";
}
