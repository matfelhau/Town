// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Meningkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::meningkobling;
static void Krev(bool ok, const std::string& hva) { if (!ok) { std::cerr << hva << '\n'; std::exit(1); } }
static std::string Lagre(const Tilstand& t) { std::ostringstream o; Skriv(o, t); return o.str(); }
static void Spill(Bygd& g, Provespiller& p)
{
	const int dag = g.Dag(); while (g.Dag() == dag) { p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); }
}
struct Tall
{
	int antall = 0, daarlig = 0, midt = 0, god = 0, dra = 0, uten = 0, urett = 0, sum = 0;
	void Tell(const mening::Tilstand& m)
	{
		++antall; sum += m.mening; dra += mening::VilDra(m);
		if (m.mening <= mening::DAARLIG) ++daarlig; else if (m.mening < 0) ++midt; else ++god;
		uten += m.bidrag[int(mening::Sak::Hjem)] < 0; urett += m.bidrag[int(mening::Sak::Rett)] < 0;
	}
};
static void Spill(int fro, bool full, Tall* aar)
{
	Bygd g, uten, last; g.NyVerden(fro * 7919u); uten.NyVerden(fro * 7919u);
	Provespiller p, q, r; Tilstand t, kopi;
	const int halvveis = (full ? 4 : 2) * AARSDAGER;
	for (int d = 0; d < 2 * halvveis; ++d)
	{
		const std::string her = std::to_string(fro) + " dag " + std::to_string(g.Dag());
		Morgen(t, g); int voksne = 0;
		for (const Folk& f : g.folk) if (!f.barn) { ++voksne; Krev(t.folk.count(f.id), "mangler voksen " + her); aar[int(g.Tid())].Tell(t.folk.at(f.id)); }
		Krev(voksne == int(t.folk.size()), "feil antall " + her);
		if (d == halvveis)
		{
			Krev(last.Last(g.Lagre()), "lasting " + her); r = p;
			std::istringstream i(Lagre(t)); Krev(Les(i, kopi, last.Dag()) && Lagre(kopi) == Lagre(t), "lasting av mening " + her);
		}
		if (d >= halvveis)
		{
			Morgen(kopi, last); Krev(Lagre(kopi) == Lagre(t), "mening etter lasting " + her); Spill(last, r);
		}
		Spill(g, p); Spill(uten, q);
		const std::string s = g.Lagre(); Krev(s == uten.Lagre(), "endret bygd " + her);
		if (d >= halvveis) Krev(s == last.Lagre(), "bygd etter lasting " + her);
	}
}
static void Grenser()
{
	Bygd g; g.folk.resize(3); Folk& f = g.folk[0]; f.id = 1; f.sult = 0; f.frost = 1;
	g.folk[1].id = 2; g.folk[2].id = 3; g.folk[2].barn = true;
	Tilstand t;
	for (int dag = 1; dag <= mening::DAGER; ++dag)
	{
		g.tikk = (dag - 1) * DOGN;
		if (dag == 2) { g.graver.emplace_back(); g.savnede.emplace_back(); }
		Morgen(t, g);
		const auto& m = t.folk.at(1);
		Krev(t.folk.size() == 2 && m.daarlige == dag && mening::VilDra(m) == (dag == mening::DAGER), "fem daarlige dager");
		Krev(m.bidrag[int(mening::Sak::Sorg)] == (dag == 2 ? -5 : 0), "bare nye kjente doedsfall");
		Krev(m.bidrag[int(mening::Sak::Rett)] < 0 && t.folk.at(2).bidrag[int(mening::Sak::Rett)] > 0, "ulik metthet");
		const std::string s = Lagre(t); t = {}; std::istringstream inn(s);
		Krev(Les(inn, t, dag), "les morgen"); Morgen(t, g); Krev(Lagre(t) == s, "dobbel morgen");
	}
	const std::string s = Lagre(t); std::ostringstream oo;
	oo << t.dag << " 1 2 1 "; mening::Skriv(oo, t.folk.at(1)); oo << "1 "; mening::Skriv(oo, t.folk.at(1));
	std::istringstream feil(oo.str()), kortfil(s.substr(0, s.size() / 2)), galt(s);
	Krev(!Les(feil, t, t.dag) && !Les(kortfil, t, t.dag) && !Les(galt, t, t.dag + 1) && Lagre(t) == s, "ugyldig lagring");
	f.barn = true; g.folk[2].barn = false; g.tikk += DOGN; Morgen(t, g);
	Krev(!t.folk.count(1) && t.folk.count(3), "bare dagens voksne");
}
int main(int argc, char**)
{
	const bool full = argc > 1;
	Grenser();
	Tall aar[4]; for (int fro = 1; fro <= (full ? 10 : 1); ++fro) Spill(fro, full, aar);
	std::cout << "Aarstid voksne <=-25 -24..-1 >=0 vil_dra uten_hjem urett snitt\n";
	for (int i = 0; i < 4; ++i)
	{
		const Tall& a = aar[i]; Krev(a.antall > 0, "tom aarstid");
		std::cout << i << ' ' << a.antall << ' ' << a.daarlig << ' ' << a.midt << ' ' << a.god << ' ' << a.dra << ' ' << a.uten << ' ' << a.urett << ' ' << double(a.sum) / a.antall << '\n';
	}
}
