#include "../Source/Gardsspill/Kjerne/Nodmat.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::nodmat;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

int main()
{
	for (int n = 0; n < 256; ++n)
	{
		const Forraad start{n%4,n/4%4,n/16%4,n/64};
		auto f = start;
		for (int sult = 0; sult <= 100; ++sult)
		{
			KREV(Spis(f,1,sult) == Maaltid{} && f == start);
			if (sult < SULTEN) KREV(Spis(f,0,sult) == Maaltid{} && f == start);
		}
		Forraad kopi;
		for (int dag = 0; dag < 15; ++dag)
		{
			if (dag == 2)
			{
				std::stringstream s; Skriv(s,f); KREV(Les(s,kopi) && f == kopi);
			}
			const auto foer = f;
			const int sult = dag%2 ? UTSULTET : SULTEN;
			const auto m = Spis(f,0,sult);
			if (dag >= 2) KREV(Spis(kopi,0,sult) == m && kopi == f);
			int antall = 0;
			for (const auto& r : RETTER)
			{
				KREV(f.*r.vare >= 0 && foer.*r.vare-f.*r.vare == m.brukt.*r.vare && m.brukt.*r.vare >= 0);
				antall += m.brukt.*r.vare;
			}
			KREV(antall == (foer != Forraad{}));
			KREV(KanSaa(f,10) == foer.saakorn-m.brukt.saakorn);
			if (foer == Forraad{}) KREV(m == Maaltid{});
			else if (foer.saakorn && (sult >= UTSULTET || !(foer.bark || foer.rot || foer.laer)))
				KREV(m.brukt.saakorn == 1 && m.metthet == HELT_MAALTID && !m.svakhet);
			else KREV(!m.brukt.saakorn && m.metthet > 0 && m.metthet < HELT_MAALTID && m.svakhet > 0);
		}
		KREV(f == Forraad{});
	}
	Forraad f{1,2,3,4};
	KREV(KanSaa(f,2) == 2);
	for (auto tekst : {"2 1 2 3 4","1 0 0 0 -1","1 1 2"})
	{
		const auto foer = f;
		std::istringstream s(tekst); KREV(!Les(s,f) && f == foer);
	}
	std::cout << "OK 256 forråd\n";
}
