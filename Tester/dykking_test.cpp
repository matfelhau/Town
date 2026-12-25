#include "../Source/Gardsspill/Kjerne/Dykking.h"
#include <iostream>
#include <sstream>

using namespace gard::dykking;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)
static_assert(VARE == gard::seilas::Perler);

static bool Grenser()
{
	const Folk null{0, true}, en{1, true};
	for (bool forst : {false, true})
	{
		Dykk d;
		if (!Start(d, forst ? null : en, forst ? en : null, 1, 0, false, false)) return false;
		std::stringstream s; Skriv(s, d); Dykk lest;
		if (!Les(s, lest) || lest != d || Start(d, en, null, 1, 0, true, true)) return false;
		if (Let(d, 0).oppe || d.luft != PUST-SOK) return false;
	}
	Dykk tom;
	std::stringstream s; Skriv(s, tom);
	if (!Les(s, tom) || tom != Dykk{}) return false;
	for (int luft : {SOK, 2*SOK})
	{
		Dykk d;
		if (!Start(d, null, en, 1, 0, false, false)) return false;
		d.luft = luft;
		const auto n = Let(d, 0);
		if (!n.varsel || n.oppe || d.luft != SOK || d.skjell != (luft == 2*SOK ? 1 : 0)) return false;
	}
	// Ett tall på hver side av grensene for skjell og perle ved én meters dybde.
	const int sjanse = SKJELL + PER_METER;
	for (int a : {sjanse-1, sjanse}) for (int b : {PERLE-1, PERLE})
	{
		Dykk d;
		if (!Start(d, en, null, 1, 0, false, false)) return false;
		Let(d, uint32_t(b*PROSENT+a));
		if (d.skjell != int(a < sjanse) || d.perler != int(a < sjanse && b < PERLE)) return false;
	}
	Dykk full;
	if (!Start(full, en, null, 1, 0, false, false)) return false;
	full.skjell = MAKS_SKJELL;
	std::stringstream fil; Skriv(fil, full);
	Dykk lest;
	if (!Les(fil, lest)) return false;
	Let(lest, 0);
	return lest.skjell == MAKS_SKJELL && !lest.perler;
}

int main()
{
	PROV(Grenser());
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
