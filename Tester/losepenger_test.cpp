#include "../Source/Gardsspill/Kjerne/Losepenger.h"
#include <iostream>
#include <limits>
#include <sstream>

namespace fb = gard::fangebytte;
using namespace gard::losepenger;
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)
constexpr fb::Hvem a{7,3}, b{9,2};

int main()
{
	for (int vare = 0; vare < fb::SLAG; ++vare)
	{
		fb::Register r; Innsamling p; Hus hus;
		SJEKK(!Start(p,r,a) && fb::Fanget(r,a,9,vare) && Start(p,r,a) && !Start(p,r,a));
		for (int id : {5,4,3,2,1}) hus[id].lager = {40,40,40};
		hus[1].tillit = 39; hus[2].tillit = 40; hus[3].tillit = 74; hus[4].tillit = 75;
		hus[5].familie = true; hus[5].trenger[vare] = 39;
		int mottatt = 0;
		for (int dag = 0; dag < 8; ++dag)
		{
			const auto s = Morgen(p,dag,r,hus); mottatt += s.betalt.antall;
			if (s.betalt.antall) SJEKK(s.betalt.vare == vare);
			if (!dag)
			{
				SJEKK(hus[1].lager[vare] == 40 && hus[2].lager[vare] == 39 && hus[3].lager[vare] == 39);
				SJEKK(hus[4].lager[vare] == (vare == 1 ? 39 : 38) && hus[5].lager[vare] == (vare == 1 ? 40 : 39));
			}
			auto kopi = p; SJEKK(!Morgen(p,dag,r,hus).samlet && kopi == p);
			for (int j = 0; j < fb::SLAG; ++j)
			{
				int n = j == vare ? Antall(p) + mottatt : 0;
				for (const auto& [id,h] : hus) n += h.lager[j];
				SJEKK(n == 200);
			}
			SJEKK(hus[5].lager[vare] >= 39);
		}
		SJEKK(mottatt == fb::KRAV[vare].antall && p == Innsamling{} && r[a].sted == fb::Sted::Hjemme);
	}
	fb::Register r; Innsamling p; Hus hus;
	SJEKK(fb::Fanget(r,a,9,0) && Start(p,r,a));
	for (int id = 1; id <= 5; ++id) { hus[id].familie = true; hus[id].lager[0] = 2; }
	SJEKK(Morgen(p,1,r,hus).samlet == 10 && Antall(p) == 10);
	std::stringstream fil; Skriv(fil,p); fb::Skriv(fil,r);
	Innsamling q; fb::Register t; auto nabo = hus;
	SJEKK(Les(fil,q) && fb::Les(fil,t) && q == p && r == t);
	for (const char* feil : {"", "2 7 3 9 0 1 0", "1 7 3 9 0 1 2 1 2 1 1", "1 7 3 9 0 1 1 2 12",
		"1 7 3 9 0 1 2 1 2", "1 7 3 9 0 1 1 2 -1", "1 7 3 9 3 1 0", "1 7 3 7 0 1 0"})
	{
		std::istringstream inn(feil); SJEKK(!Les(inn,q) && q == p);
	}
	for (int grunn = 0; grunn < 6; ++grunn)
	{
		auto g = r; auto h = hus; auto k = p;
		switch (grunn)
		{
		case 0: fb::Nekt(g[a]); break;
		case 1: SJEKK(fb::Flukt(g[a],0)); break;
		case 2: SJEKK(fb::Fanget(g,b,7,1) && fb::Bytt(g,a,b,true,true)); break;
		case 3: SJEKK(fb::VilBli(g[a],20,100)); break;
		case 4: g.erase(a); break;
		case 5: g[a].hos = 8; break;
		}
		h.erase(1); h[2].lager[0] = std::numeric_limits<int>::max()-1;
		const auto s = Morgen(k,1,g,h);
		SJEKK(k == Innsamling{} && s.tilbake == 10 && s.felles == 3 && !s.betalt.antall);
		SJEKK(h[2].lager[0] == std::numeric_limits<int>::max() && h[3].lager[0]+h[4].lager[0]+h[5].lager[0] == 6);
		SJEKK(Morgen(k,2,g,h) == Svar{});
	}
	SJEKK(fb::Forhandle(r[a],0) && fb::Forhandle(t[a],0));
	const auto s = Morgen(p,1,r,hus);
	SJEKK(s.betalt.antall == 9 && s.tilbake == 1 && hus[5].lager[0] == 1);
	SJEKK(Morgen(q,1,t,nabo) == s && t == r && nabo == hus && p == q && !Antall(p));
	std::stringstream tom; Skriv(tom,p); SJEKK(Les(tom,q) && q == Innsamling{});
	std::cout << "OK: tre varer, seks avbrudd, lavere krav, regnskap og lasting\n";
}
