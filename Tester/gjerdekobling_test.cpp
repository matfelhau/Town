// Uten argumenter to døgn. Med antall frø og valgfritt første nummer to år per frø.
#include "../Source/Gardsspill/Kjerne/Gjerdekobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::gjerdekobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil, m); Maaling kopi; KREV(Les(fil, kopi) && kopi == m); return kopi;
}

static void Grense()
{
	Bygd g; g.Start(60,40); g.NyTing(Slag::Baal,15,18);
	const auto hus = [&](int x) {
		const int id = g.NyTing(Slag::Hus,x,5,4,3); g.hus[id] = husbygg::Nytt(0);
		const int a = g.NyFolk("A"+std::to_string(x),x,9), b = g.NyFolk("B"+std::to_string(x),x+1,9);
		g.Finn(a)->partner = b; g.Finn(b)->partner = a;
		return id;
	};
	const int a = hus(3), b = hus(15), c = hus(28);
	Maaling m; Morgen(m,g);
	KREV(m.par.size() == 1 && m.par.at({a,b}).avstand == 8 && m.bebodd == 1);
	KREV(g.ByggUt(a,husbygg::Del::RomHoyre));
	g.tikk += DOGN; Morgen(m,g);
	KREV(m.grense == 1 && m.krangler == 1 && m.par.at({a,b}).avstand == 6 && m.laan == 1);
	Maaling kopi = Last(m); Morgen(kopi,g); KREV(kopi == m);
	for (int dag = 1; dag <= gjerde::FRIST; ++dag)
	{
		g.tikk += DOGN; Morgen(m,g); Morgen(kopi,g);
		KREV(m == kopi && m.sent == (dag == gjerde::FRIST) && m.krangler == 1);
	}
	KREV(g.StansUt(a) && g.ByggUt(c,husbygg::Del::RomVenstre));
	g.tikk += DOGN; Morgen(m,g);
	KREV(m.par.size() == 2 && m.par.at({b,c}).avstand == 7 && m.laan == 2);
	KREV(gjerde::Hos(m.par.at({a,b}).naboer,1) == 1 && gjerde::Hos(m.par.at({b,c}).naboer,0) == 1);
	kopi = Last(m);
	for (const char* feil : {"2 0 0 0 0 0 0 0 0", "1 1 1 1 0 1 0 1 0", "1 1 1 0 0 0 0 0 1 1 1 2", "1 1 1 1 0 0 0 0 1 1 2 9 1 0 0 0 0 0 0"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,kopi) && kopi == m);
	}
}

static void Vis(const Bygd& g, const Maaling& m)
{
	std::cout << fro << " dag " << m.dag << " hus " << g.Alle(Slag::Hus).size() << " pardager " << m.pardager << " bebodd " << m.bebodd
		<< " lån " << m.laan << " sent " << m.sent << " grense " << m.grense << " krangler " << m.krangler << std::endl;
	for (const auto& [p,n] : m.par)
	{
		for (int hus : {p.first,p.second})
		{
			std::cout << hus << "[";
			for (const auto& f : g.folk) if (g.Hjem(f) == hus) std::cout << f.navn << ' ';
			std::cout << "] ";
		}
		std::cout << n.avstand << " ruter, styrke " << n.naboer.krangel << '\n';
	}
}

static void Spill(int dager)
{
	Bygd g, uten, last; g.NyVerden(fro); uten.NyVerden(fro);
	Maaling m, kopi; Provespiller a, b, c;
	for (int d = 0; d < dager; ++d)
	{
		Morgen(m,g);
		if (d >= dager/2) { Morgen(kopi,last); KREV(m == kopi); }
		if (d+1 == dager/2 || d+1 == dager) Vis(g,m);
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (d >= dager/2) { c.Tikk(last,100); last.Tikk(); }
		}
		if (d+1 == dager/2 || d+1 == dager)
		{
			const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
			if (d+1 == dager/2) { KREV(last.Last(fil) && last.Lagre() == fil); c = a; kopi = Last(m); }
			else KREV(last.Lagre() == fil && Last(m) == kopi);
		}
	}
}
int main(int argc, char** argv)
{
	Grense();
	const int n = argc > 1 ? std::stoi(argv[1]) : 1, start = argc > 2 ? std::stoi(argv[2]) : 1;
	KREV(n > 0 && n <= 10000 && start > 0 && start <= 10000);
	for (int i = 0; i < n; ++i) { fro = (start+i) * 7919; Spill(argc > 1 ? 8*AARSDAGER : 2); }
}
