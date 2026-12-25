// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Kunnenkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::kunnenkobling;
static void Krev(bool ok, const std::string& hva) { if (!ok) { std::cerr << hva << '\n'; std::exit(1); } }
static std::string Lagre(const Tilstand& t) { std::ostringstream o; Skriv(o, t); return o.str(); }

static void Grenser()
{
	Bygd g; g.folk.resize(2); g.folk[0].id = 1; g.folk[1].id = 2;
	const int j = int(person::Fag::Bygg); int& n = g.folk[0].person.ferdighet[j];
	Tilstand t; n = kunnen::GRENSER[0] - 1; Krev(Tikk(t, g).empty(), "for tidlig");
	++n; const auto valg = Tikk(t, g); Krev(valg.size() == 1 && valg[0].grense == n && valg[0].id == 1, "ved grensen");
	const auto slag = valg[0].slag; n = 0; Krev(Tikk(t, g).empty() && kunnen::Bonus(t.folk.at(1), slag) > 0, "glemte bonus");
	g.folk[1].person.ferdighet[j] = n = person::TAK;
	Krev(Tikk(t, g).size() == 2 * kunnen::VALG - 1 && Tikk(t, g).empty(), "flere grenser i ett hopp");
	std::reverse(g.folk.begin(), g.folk.end()); Tilstand omvendt; Tikk(omvendt, g);
	Krev(t.folk == omvendt.folk, "rekkefølge eller antall hopp endret valgene");
	g.ferder.emplace_back().folk.push_back(g.folk.back()); g.folk.pop_back(); Tikk(t, g);
	Krev(t.folk == omvendt.folk, "mistet bonus på reise");
	g.ferder.clear(); Tikk(t, g); Krev(!t.folk.count(1) && t.folk.count(2), "rydding");
	const std::string s = Lagre(t); std::istringstream kortfil(s.substr(0, s.size() / 2)), dobbel("2 " + s.substr(2) + s.substr(2));
	Krev(!Les(kortfil, t) && !Les(dobbel, t) && Lagre(t) == s, "feil ved lesing");
}

struct Tall
{
	int vedAnkomst = 0;
	std::vector<int> laert;
	void Tell(int tid) { if (!tid) ++vedAnkomst; else laert.push_back(tid); }
	void Vis(const char* navn)
	{
		std::cout << navn << "  " << vedAnkomst << "  " << laert.size();
		if (!laert.empty())
		{
			std::sort(laert.begin(), laert.end());
			std::cout << "  " << double(laert.front()) / DOGN << "  " << double(laert[(laert.size() - 1) / 2]) / DOGN << "  " << double(laert.back()) / DOGN;
		}
		std::cout << '\n';
	}
};
static void Spill(Bygd& g, Provespiller& p) { p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); }
static void Verden(int fro, bool full, std::map<kunnen::Slag, Tall>& bonus, std::map<int, Tall>& trinn)
{
	Bygd g, uten, last; g.NyVerden(fro * 7919u); uten.NyVerden(fro * 7919u);
	Provespiller p, q, r; Tilstand t, kopi; std::map<int, int> kom;
	const int halvveis = (full ? 4 : 2) * AARSDAGER * DOGN;
	for (int tid = 0; tid <= 2 * halvveis; ++tid)
	{
		if (tid > 0) { Spill(g, p); Spill(uten, q); }
		for (const Folk& f : g.folk) kom.try_emplace(f.id, tid);
		const auto nye = Tikk(t, g);
		for (const Valg& v : nye)
		{
			const int ventet = tid - kom.at(v.id);
			bonus[v.slag].Tell(ventet); trinn[v.grense].Tell(ventet);
			Krev(g.Finn(v.id)->person.ferdighet[int(v.fag)] >= v.grense, "for tidlig i bygd");
		}
		if (tid > halvveis)
		{
			Spill(last, r); if (Tikk(kopi, last) != nye) Krev(false, "ulike valg etter lasting ved tikk " + std::to_string(tid));
		}
		if (tid % DOGN) continue;
		const std::string her = std::to_string(fro) + " tikk " + std::to_string(tid);
		const std::string s = g.Lagre(); Krev(s == uten.Lagre(), "endret bygd " + her);
		if (tid == halvveis)
		{
			Krev(last.Last(s), "lasting " + her); r = p;
			std::istringstream i(Lagre(t)); Krev(Les(i, kopi), "lastet ikke valg " + her);
		}
		if (tid >= halvveis) Krev(t.folk == kopi.folk && s == last.Lagre(), "ulik fortsettelse " + her);
	}
}
int main(int argc, char**)
{
	const bool full = argc > 1;
	Grenser(); std::map<kunnen::Slag, Tall> bonus; std::map<int, Tall> trinn;
	for (int fro = 1; fro <= (full ? 10 : 1); ++fro) Verden(fro, full, bonus, trinn);
	std::cout << "Grense eller bonus  ved ankomst  lært  døgn siden ankomst (min, nedre median, maks)\n";
	for (int n : kunnen::GRENSER) trinn[n].Vis(std::to_string(n).c_str());
	for (auto& [slag, t] : bonus) t.Vis(kunnen::Navn(slag));
}
