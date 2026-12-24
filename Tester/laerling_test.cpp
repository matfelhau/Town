#include "../Source/Gardsspill/Kjerne/Laerling.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::laerling;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::cerr << "Laerling, fro 105: " << hva << '\n'; std::exit(1); }
}

static void Valg()
{
	const Person elev{1, Fag::Bygg, 100}, m{2, Fag::Bygg, 9100}, n{3, Fag::Bygg, 9200};
	Laeretid l;
	Krev(l.Velg(elev, false, {{m}}) == -1, "bare unge voksne");
	Krev(l.Velg(elev, true, {{{1, Fag::Bygg, 9500}}, {{4, Fag::Bygg, 8999}}, {{5, Fag::Smi, 10000}, true, true}}) == -1, "seg selv, for lavt eller feil fag");
	Krev(Laeretid().Velg(elev, true, {{m}, {n}}) == 3, "flinkest");
	Krev(Laeretid().Velg(elev, true, {{m, true}, {n}}) == 2, "slekt");
	Krev(l.Velg(elev, true, {{m, false, true}, {n}}) == 2, "venn");
	Krev(l.Velg(elev, true, {{n}}) == 2, "behold avtale");
	Krev(l.Velg({4, Fag::Bygg}, true, {{m}}) == 2, "andre plass");
	Krev(l.Velg({5, Fag::Bygg}, true, {{m}}) == -1, "tredje plass");
	Krev(l.Velg({5, Fag::Bygg}, true, {{m, true, true}, {n}}) == 3, "neste ledige mester");
	Krev(l.Ov(elev, m, true, 10) > l.Ov(elev, m, false, 10) && l.Ov(elev, m, false, 10) == 10, "laerer fortere sammen");
	Krev(l.Ov(elev, n, true, 10) == 0 && l.Ov({1, Fag::Smi}, m, true, 10) == 0, "feil mester eller fag");
	Krev(l.Ov({1, Fag::Bygg, 9099}, m, true, INT_MAX) == 1 && l.Ov({1, Fag::Bygg, 9100}, m, false, 3) == 0, "aldri forbi");
	l.Borte(4);
	Krev(!l.Hos(4) && l.Velg({6, Fag::Bygg}, true, {{m}}) == 2, "elev drar");
	l.Borte(2);
	Krev(!l.Hos(1) && !l.Hos(6) && l.Hos(5) && !l.Ov(elev, m, true, 10), "mester dor");
	for (const char* s : {"2 0", "1 -1", "1 1 1 1 2", "1 1 1 2 0", "1 1 1 2 99", "1 1 1", "1 2 1 2 3 1 4 3", "1 3 1 2 3 4 2 3 5 2 3"})
	{
		std::istringstream i(s); auto kopi = l;
		Krev(!Les(i, kopi) && kopi == l, "ugyldig lagring");
	}
}

static std::string Spill(unsigned fro, bool last, bool snu)
{
	Laeretid l;
	const Person m{8, Fag::Smi, 9300}, n{9, Fag::Smi, 9300};
	std::vector<Kandidat> folk = {{m}, {n}};
	if (snu) std::reverse(folk.begin(), folk.end());
	Person e{7, Fag::Smi, 8900};
	Krev(l.Velg(e, true, folk) == 8, "lik poengsum");
	std::ostringstream s;
	for (int dag = 1; dag <= 40; ++dag)
	{
		fro = fro * 1664525u + 1013904223u;
		e.ferdighet += l.Ov(e, m, fro % 2 == 0, 10);
		s << e.ferdighet << ' ';
		Krev(e.ferdighet <= m.ferdighet, "tak etter ovelse");
		if (last && dag == 20)
		{
			std::stringstream lagret; Skriv(lagret, l); l = {};
			Krev(Les(lagret, l) && l.Hos(7) && l.Hos(7)->mester == 8, "les avtale");
		}
	}
	Krev(e.ferdighet == m.ferdighet, "naadde mesteren");
	Skriv(s, l); return s.str();
}

int main()
{
	Valg();
	const auto svar = Spill(105, false, false);
	Krev(Spill(105, true, false) == svar && Spill(105, false, true) == svar, "samme fortsettelse og uavhengig av rekkefolge");
	std::cout << "Laerling OK, fro 105\n";
}
