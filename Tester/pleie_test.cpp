#include "../Source/Gardsspill/Kjerne/Pleie.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::pleie;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

using namespace gard;

int main()
{
	for (int sinne : {59,60,89,90})
	for (bool god : {false,true})
	{
		Vakt v;
		krigsfolk::Krigsfolk k;
		krigsfolk::NyFange(k,{8,2},"Una",7,true,1);
		hevn::Hevner h;
		h.folk[0].by[7] = sinne;
		person::Person a{}, b{};
		if (god) a.saertrekk = person::Saer::Gavmild;
		b.saertrekk = person::Saer::Gavmild;
		std::vector<hevn::En> folk(2);
		folk[0].hvem = &a; folk[0].navn = "A";
		folk[1].hvem = &b; folk[1].id = 1;
		KREV(Morgen(v,1,0,0,{},k,folk,h).svar.empty() && v == Vakt{});
		auto r = Morgen(v,1,0,1,{{2,46,true,false}},k,folk,h);
		KREV(r.egne == std::vector<int>{2} && r.svar.empty());
		std::stringstream f;
		Skriv(f,v);
		Vakt kopi;
		KREV(Les(f,kopi) && kopi == v);
		KREV(Morgen(kopi,1,0,1,{},k,folk,h).svar.empty());
		r = Morgen(kopi,2,0,1,{{2,44,true,false}},k,folk,h);
		bool ja = sinne < (god ? 90 : 60);
		KREV(r.svar.size() == 1 && k.fanger[0].hjulpet == ja && r.egne.empty() == ja);
		KREV(b.kjente.at(0).tall == (ja ? 4 : -4));
		KREV(Morgen(kopi,2,0,1,{},k,folk,h).svar.empty() && b.kjente.at(0).tall == (ja ? 4 : -4));
		Vakt annen;
		KREV(Morgen(annen,2,1,1,{},k,folk,h).svar.empty() == ja && k.fanger[0].hjulpet);
		r = Morgen(kopi,3,0,8,{{4,10},{5,10},{4,80},{6,40},{7,30},{8,20}},k,folk,h);
		KREV(r.egne == std::vector<int>{4,6,7,8});
		for (auto feil : {"2 1 0","1 -2 -2","1 -1 0","1 0 -1","1 0"})
		{
			std::istringstream inn(feil);
			KREV(!Les(inn,kopi) && kopi == Vakt{3,0});
		}
	}
	std::cout << "OK, åtte vakter med to leger\n";
}
