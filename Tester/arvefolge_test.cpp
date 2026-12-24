#include "../Source/Gardsspill/Kjerne/Arvefolge.h"
#include <algorithm>
#include <iostream>
#include <sstream>

using namespace gard::arvefolge;
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)

static bool Last(const Verv& v, Verv& kopi)
{
	std::stringstream s; Skriv(s, v);
	return Les(s, kopi) && v == kopi;
}

int main()
{
	const std::vector<Kandidat> folk{
		{1,true,true,true,true}, {2,false,true,true,true}, {3,true,false,true,true},
		{4,true,true,true,false}, {5,true,true,false,true}
	};
	const std::vector<Velger> bygd{
		{1,true,true,true,false}, {2,false,true,true,false}, {4,true,true,true,false},
		{6,true,true,true,true}, {7,true,true,true,true}, {8,true,true,true,false}
	};
	Verv v{1}, kopi;
	SJEKK(Last(v, kopi));
	Morgen(v, 1, true, folk, {});
	Morgen(v, 1, true, folk, {});
	SJEKK(v.sliten == 1 && v.leder == 1);
	Morgen(v, 2, false, folk, {});
	SJEKK(!v.sliten);
	Morgen(v, 3, true, folk, {});
	Morgen(v, 5, true, folk, {});
	SJEKK(v.sliten == 1);
	Morgen(v, 6, true, folk, {});
	SJEKK(v.sliten == 2 && Last(v, kopi));
	auto a = Morgen(v, 7, true, folk, {});
	SJEKK(a.gikkAv == 1 && a.anbefalt == 4 && v.leder == FRI && v.foreslaatt == 4);
	SJEKK(a == Morgen(kopi, 7, true, folk, {}) && v == kopi);
	SJEKK(Morgen(v, 7, false, folk, bygd) == Svar{} && v == kopi);

	Verv vent = v;
	auto nei = Morgen(v, 8, false, folk, bygd);
	SJEKK(nei.ja == 1 && nei.nei == 2 && nei.protester == 2 && v.leder == FRI && !nei.faltBort);
	SJEKK(Morgen(v, 9, true, folk, bygd) == Svar{} && v.foreslaatt == FRI);
	v = vent;
	auto kunnig = folk; kunnig[3].erfaren = true;
	auto ja = Morgen(v, 8, false, kunnig, bygd);
	SJEKK(ja.ja == 3 && !ja.nei && !ja.protester && ja.valgt == 4 && v.leder == 4 && !v.sliten);

	v = vent;
	auto avslag = folk; avslag[3].vil = false;
	SJEKK(Morgen(v, 8, false, avslag, bygd).faltBort && v.leder == FRI);
	v = vent;
	SJEKK(Morgen(v, 8, false, {}, bygd).faltBort && v.leder == FRI);
	v = vent;
	auto likt = Morgen(v, 8, false, folk, {bygd[3], bygd[5]});
	SJEKK(likt.ja == 1 && likt.nei == 1 && v.leder == FRI);
	v = vent;
	SJEKK(Morgen(v, 8, false, folk, {bygd[5], bygd[5]}) == Svar{} && v == vent);
	SJEKK(Morgen(v, 8, false, {folk[3], folk[3]}, bygd) == Svar{} && v == vent);
	SJEKK(Morgen(v, 8, false, folk, {}).valgt == FRI && v.leder == FRI);
	v = {1, 2, 2};
	SJEKK(Morgen(v, 3, true, {}, {}).gikkAv == 1 && v.leder == FRI && v.foreslaatt == FRI);
	v = {1, 2, 2};
	SJEKK(Morgen(v, 3, true, {folk[4], {9,true,true,false,true}}, {}).anbefalt == 5);

	for (unsigned fro = 0; fro < 64; ++fro)
	{
		auto velgere = bygd; auto valg = folk;
		for (int i = 0; i < 3; ++i)
		{
			velgere[i + 3].stolerPaaLeder = (fro >> i) & 1;
			velgere[i + 3].motFordeler = (fro >> (i + 3)) & 1;
		}
		v = vent;
		SJEKK(Last(v, kopi));
		auto svar = Morgen(v, 8, false, valg, velgere);
		std::reverse(velgere.begin(), velgere.end()); std::reverse(valg.begin(), valg.end());
		SJEKK(Morgen(kopi, 8, false, valg, velgere) == svar && kopi == v);
		SJEKK(svar.ja + svar.nei == 3 && svar.protester <= svar.nei && (v.leder == 4) == (svar.ja >= 2));
		SJEKK(Last(v, kopi) && Morgen(kopi, 8, false, folk, bygd) == Svar{} && kopi == v);
	}
	for (auto feil : {"2 1 0 0 -1 -1", "1 1 1 2 -1 -1", "1 1 7 3 -1 -1", "1 -1 7 1 -1 -1",
		"1 1 7 0 2 3", "1 -1 7 0 1 1", "1 -1 7 0 -1 2", "1 -1 7 0 1", "1 -2 0 0 -1 -1"})
	{
		std::istringstream s(feil); auto foer = v;
		SJEKK(!Les(s, v) && v == foer);
	}
	std::cout << "Arvefølge OK, 64 fordelinger av tillit og motstand\n";
}
