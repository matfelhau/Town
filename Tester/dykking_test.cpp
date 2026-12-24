#include "../Source/Gardsspill/Kjerne/Dykking.h"
#include <iostream>
#include <sstream>

using namespace gard::dykking;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)
static_assert(VARE == gard::seilas::Perler);

int main()
{
	const Folk a{1, true}, b{2, true}, barn{3, false};
	Dykk d;
	PROV(!Start(d, a, {}, 1, 0, false, false));
	PROV(!Start(d, a, a, 1, 0, false, false));
	PROV(!Start(d, barn, b, 1, 0, false, false));
	PROV(!Start(d, a, barn, 1, 0, false, false));
	PROV(!Start(d, a, b, MAKS_DYBDE + 1, 0, false, false));
	PROV(d == Dykk{} && Let(d, 0) == Nytt{});

	int antall = 0;
	for (int dybde = 1; dybde <= MAKS_DYBDE; ++dybde)
		for (int ovelse = 0; ovelse <= MAKS_OVELSE; ++ovelse)
			for (bool kaldt : {false, true})
				for (bool ivrig : {false, true})
				{
					Dykk lik;
					PROV(Start(d, a, b, dybde, ovelse, kaldt, ivrig));
					PROV(Start(lik, a, b, dybde, ovelse, kaldt, ivrig));
					PROV(!Start(d, b, a, 1, 0, false, false) && d == lik);
					bool varslet = false;
					for (int steg = 0; ; ++steg)
					{
						PROV(steg < 40 && d.dykker == a.id && d.vakt == b.id && d.luft > 0);
						std::stringstream fil;
						Skriv(fil, d);
						Dykk lest;
						PROV(Les(fil, lest) && lest == d);
						uint32_t fro = uint32_t(antall * 997 + steg * 47);
						auto n = Let(d, fro);
						PROV(Let(lest, fro) == n && Let(lik, fro) == n && lest == d && lik == d);
						if (n.oppe)
						{
							PROV(varslet && !n.varsel && n.hjulpet == ivrig);
							PROV(n.perler >= 0 && n.perler <= n.skjell);
							PROV(d == Dykk{} && Let(d, 0) == Nytt{});
							break;
						}
						PROV(!varslet && !n.hjulpet && !n.perler && !n.skjell);
						varslet = n.varsel;
					}
					++antall;
				}

	Dykk kald, dyp, flink;
	PROV(Start(d, a, b, 1, 0, false, false) && Start(kald, a, b, 1, 0, true, false));
	PROV(Start(dyp, a, b, 10, 0, false, false) && Start(flink, a, b, 1, 10, false, false));
	Let(d, 35); Let(kald, 35); Let(dyp, 50); Let(flink, 50);
	PROV(kald.luft < d.luft && dyp.luft < d.luft && flink.luft > d.luft);
	PROV(kald.skjell == 0 && d.skjell == 1 && dyp.skjell == 1 && flink.skjell == 1);
	Let(d, 9900);
	PROV(d.skjell == 2 && d.perler == 1);
	while (!d.varslet) Let(d, 99);
	PROV(Let(d, 0) == Nytt{false, true, false, 2, 1});
	PROV(Let(d, 0) == Nytt{});

	for (auto tekst : {"99", "1 1", "1 1 -1 4 2 4 1 0 0 1 1", "1 1 1 4 2 4 1 0 0 1 1"})
	{
		std::istringstream fil(tekst);
		PROV(!Les(fil, d) && d == Dykk{});
	}
	std::istringstream fil("1 1 2 999 -1 -1 1 9 0 1 0");
	PROV(Les(fil, d) && d.dybde == MAKS_DYBDE && !d.ovelse && d.luft == 1 && d.perler == 1);
	PROV(Let(d, 0).varsel && d.luft == 1);
	PROV(Let(d, 0).hjulpet);
	std::cout << "OK: " << antall << " dykk med varsel, retur, perler og lagring ved hvert steg.\n";
}
