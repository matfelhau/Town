#include "../Source/Gardsspill/Kjerne/Laerlingkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <fstream>
#include "../Source/Gardsspill/Kjerne/Katalog.h"
#include <set>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::laerling;
static void Krev(bool ok) { if (!ok) throw std::runtime_error("feil i laerlingkobling"); }

static void Verksted()
{
	Bygd g;
	g.folk.resize(4);
	for (int i = 0; i < 4; ++i)
	{
		auto& f = g.folk[i]; f.id = i; f.alder = familie::VOKSEN_ALDER;
		f.yrke = Fag::Bygg; f.plan.gjor = Gjor::Arbeid; f.plan.begynt = true; f.plan.jobb = Jobb::Bygg;
	}
	auto& m = g.folk.back(); m.alder = familie::ALDER_VOKSEN;
	m.person.ferdighet[int(Fag::Bygg)] = person::MESTER;
	Laeretid t; Morgen(t, g);
	Krev(t.Hos(0) && t.Hos(1) && !t.Hos(2) && !t.Hos(3));
	Krev(Framgang(t, g, g.folk[0], Fag::Bygg, 10) == 15);
	g.folk[0].plan.begynt = false;
	Krev(Framgang(t, g, g.folk[0], Fag::Bygg, 10) == 10);
	g.folk[0].plan.begynt = true;
	m.x = 6; Krev(Framgang(t, g, g.folk[0], Fag::Bygg, 10) == 10);
	m.x = 0; m.plan.begynt = false;
	Krev(Framgang(t, g, g.folk[0], Fag::Bygg, 10) == 10);
	std::stringstream fil; Skriv(fil, t); Laeretid lest;
	Krev(Les(fil, lest) && lest == t);
	for (int dag = 1; dag < 6; ++dag) { Morgen(lest, g); Krev(lest == t); }
	g.folk.pop_back(); Morgen(lest, g); Krev(!lest.Hos(0) && !lest.Hos(1));
}

static void Spill(int fro, int dager)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; Laeretid t, fasit;
	std::set<int> sokere, elever, forrige;
	int mesterdager = 0, elevdager = 0, vanlig = 0, med = 0;
	for (int dag = 1; dag <= dager; ++dag)
	{
		std::set<int> her;
		for (const auto& f : g.folk) her.insert(f.id);
		for (int id : forrige) if (!her.count(id)) { t.Borte(id); fasit.Borte(id); }
		forrige = her;
		Morgen(t, g); Morgen(fasit, g); Krev(t == fasit);
		for (const auto& f : g.folk)
		{
			if (Soker(f)) sokere.insert(f.id);
			if (!f.barn && *std::max_element(f.person.ferdighet, f.person.ferdighet + person::FAG) >= person::MESTER) ++mesterdager;
			if (t.Hos(f.id)) { elever.insert(f.id); ++elevdager; }
		}
		struct Oving { int id; Fag fag; int forrige; laerling::Person mester; bool sammen; };
		std::vector<Oving> ov;
		for (int i = 0; i < DOGN; ++i)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100);
			ov.clear();
			for (const auto& f : g.folk)
			{
				const auto* a = t.Hos(f.id);
				if (!a || f.plan.gjor != Gjor::Arbeid || !f.plan.begynt || Bygd::Faget(f.plan.jobb) != a->fag) continue;
				const auto* m = g.Finn(a->mester);
				if (!m) continue;
				int n = f.person.ferdighet[int(a->fag)];
				ov.push_back({f.id, a->fag, n, {m->id, a->fag, m->person.ferdighet[int(a->fag)]}, Framgang(t, g, f, a->fag, 1) > 1});
			}
			g.Tikk(); uten.Tikk(); g.hendelser.clear(); uten.hendelser.clear();
			for (const auto& o : ov) if (const auto* f = g.Finn(o.id))
			{
				int n = f->person.ferdighet[int(o.fag)] - o.forrige;
				if (n <= 0) continue;
				vanlig += n;
				med += std::max(n, t.Ov({o.id, o.fag, o.forrige}, o.mester, o.sammen, n));
			}
		}
		auto s = g.Lagre(); Krev(s == uten.Lagre());
		if (dag == dager / 2)
		{
			std::stringstream fil; Skriv(fil, t); t = {};
			Krev(g.Last(s) && Les(fil, t) && t == fasit);
		}
	}
	std::cout << fro << ' ' << sokere.size() << ' ' << elever.size() << ' ' << elevdager << ' ' << vanlig << ' ' << med << ' ' << mesterdager << std::endl;
}
int main(int argc, char**)
{
	Verksted();
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf();
	auto k = std::make_shared<katalog::Katalog>(); Krev(k->Les(s.str())); Bygd::Deler = k;
	for (int fro = 1; fro <= (argc > 1 ? 10 : 1); ++fro) Spill(fro, argc > 1 ? 8 * AARSDAGER : 2);
}
