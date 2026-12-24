// Bygg med Kjerne/*.cpp og C++20. voks200 [antall frø] [år] [første frønummer] [vanlig]
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>

using namespace gard;

// Som i Fodsel. Hvert par som ikke nylig fikk barn holder av en seng.
static int Avsatt(const Bygd& g)
{
	int antall = 0;
	for (const auto& f : g.folk) if (f.partner > f.id)
	{
		bool nylig = false;
		for (const auto& k : g.folk) if (k.alder < familie::BARN_MELLOMROM &&
			(k.mor == f.id || k.far == f.id || k.mor == f.partner || k.far == f.partner)) nylig = true;
		antall += !nylig;
	}
	return antall;
}

static void Utvid(Bygd& g, Provespiller& p)
{
	if (int(g.folk.size()) + g.Ute() + Avsatt(g) + 1 < g.Sengene()) return;
	for (auto s : {Slag::Tomt,Slag::Hus,Slag::Lager})
		for (int id : g.Alle(s)) if (g.Bygges(g.ting.at(id))) return;
	for (int id : std::vector<int>(g.Alle(Slag::Hus)))
		for (auto d : {husbygg::Del::RomHoyre,husbygg::Del::RomVenstre,husbygg::Del::Etasje})
			if (g.ByggUt(id,d)) return;
	p.Sett(g,Slag::Hus);
}

static void Spill(unsigned fro, int aar, bool vanlig)
{
	Bygd g; g.NyVerden(fro); Provespiller p;
	int topp = 0, dag = 0;
	for (int a = 1; a <= aar; ++a)
	{
		int kom = 0, fodt = 0, dod = 0, dro = 0, vinter = 0, seng = 0, par = 0, mat = 0, begge = 0, annet = 0;
		for (int d = 0; d < 4*AARSDAGER; ++d)
		{
			if (!vanlig && p.mal >= 9) Utvid(g,p);
			bool vekst = false;
			for (int i = 0; i < DOGN; ++i)
			{
				if (g.folk.empty() && !g.Ute()) break;
				if (!g.folk.empty()) p.Tikk(g,100);
				g.Tikk();
				for (auto& h : g.hendelser)
				{
					kom += h.slag == Hendelse::Kom; fodt += h.slag == Hendelse::Fodt;
					dod += h.slag == Hendelse::Dod; dro += h.slag == Hendelse::Dro;
					vekst |= h.slag == Hendelse::Kom || h.slag == Hendelse::Fodt;
				}
				g.hendelser.clear();
				const int n = int(g.folk.size()) + g.Ute();
				if (n > topp) { topp = n; dag = g.Dag(); }
			}
			if (g.folk.empty() && !g.Ute()) break;
			if (vekst) continue;
			// Øyeblikksbilde rett etter morgenoppgjøret. Skill samtidige mangler fra enkeltårsaker.
			if (g.Tid() == Aarstid::Vinter) { ++vinter; continue; }
			const int ledig = g.Sengene()-int(g.folk.size())-g.Ute();
			const bool s = ledig <= Avsatt(g), m = g.Mat() < tall::NY_MAT*int(g.folk.size());
			if (s && m) ++begge;
			else if (s && ledig > 0) ++par;
			else if (s) ++seng;
			else if (m) ++mat;
			else ++annet;
		}
		std::cout << fro << ' ' << a << ' ' << g.folk.size()+g.Ute() << ' ' << topp << ' ' << dag << ' '
			<< kom << ' ' << fodt << ' ' << dod << ' ' << dro << ' ' << vinter << ' ' << seng << ' ' << par
			<< ' ' << mat << ' ' << begge << ' ' << annet << ' ' << g.Sengene() << ' ' << g.Mat() << std::endl;
		if (g.folk.empty() && !g.Ute()) break;
	}
}

int main(int argc, char** argv)
{
	const int antall = argc > 1 ? std::atoi(argv[1]) : 1, aar = argc > 2 ? std::atoi(argv[2]) : 1;
	const int fra = argc > 3 ? std::atoi(argv[3]) : 1;
	if (antall < 1 || antall > 10 || aar < 1 || aar > 10 || fra < 1 || fra > 10) return 2;
	std::cout << "fro aar folk topp dag kom fodt dod dro vinter seng avsatt mat begge annet senger lager\n";
	for (int i = fra; i < fra+antall; ++i) Spill(i*7919u,aar,argc > 4);
}
