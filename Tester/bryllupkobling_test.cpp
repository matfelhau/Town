// Uten argumenter to døgn. Med antall frø og valgfritt første nummer to år per frø.
#include "../Source/Gardsspill/Kjerne/Bryllupkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::bryllupkobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil,m); Maaling kopi; KREV(Les(fil,kopi) && kopi == m); return kopi;
}

static void Grense()
{
	Bygd g; g.Start(60,40); g.NyTing(Slag::Baal,15,18);
	const int lager = g.NyTing(Slag::Lager,3,5,3,2);
	const auto par = [&](int x) {
		const int a = g.NyFolk("Ada",x,9), b = g.NyFolk("Bo",x+1,9);
		g.Finn(a)->partner = b; g.Finn(b)->partner = a; return std::pair{a,b};
	};
	const auto en = par(3), to = par(7);
	Maaling m; Se(m,g); KREV(m.par.size() == 2);
	g.tikk = bryllup::VENTEDAGER*DOGN;
	Se(m,g); KREV(!m.par.at(en).gift && !m.par.at(to).gift);
	Maaling kopi = Last(m);
	const int mat = bryllup::RESERVE*4 + bryllup::Mat({});
	g.GiVarer(lager,KAAL,mat);
	g.tikk += DOGN; Se(m,g); Se(kopi,g);
	KREV(m == kopi && m.par.at(en).gift == g.Dag() && !m.par.at(to).gift && g.Mat() == mat);
	g.tikk += DOGN; Se(m,g); KREV(!m.par.at(to).gift);
	g.GiVarer(lager,FISK,bryllup::Mat({}));
	g.tikk += DOGN; Se(m,g); KREV(m.par.at(to).gift == g.Dag() && m.par.at(to).mat == bryllup::Mat({}));
	kopi = Last(m);
	for (const char* feil : {"2 0 0","1 2 -1","1 2 1 1 1 1 2 2 2","1 2 1 0 1 1 3 2 2","1 2 1 0 1 1 2 0 2","1 2 1 0 1 1 2 2 1","1 2 1 0 1 1 2 2"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,kopi) && kopi == m);
	}
}

static void Vis(const Maaling& m)
{
	std::cout << fro << " dag " << m.dag << " par " << m.par.size();
	for (const auto& [id,p] : m.par) std::cout << " | " << id.first << ' ' << id.second << ' ' << p.sammen << ' ' << p.avtalt << ' ' << p.gift << ' ' << p.mat;
	std::cout << std::endl;
}

static void Spill(int dager)
{
	Bygd g, uten, last; g.NyVerden(fro); uten.NyVerden(fro);
	Maaling m, kopi; Provespiller a, b, c;
	for (int d = 0; d < dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			Se(m,g);
			if (d >= dager/2) { Se(kopi,last); KREV(kopi == m); c.Tikk(last,100); last.Tikk(); }
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
		}
		if (d+1 == dager/2 || d+1 == dager)
		{
			Vis(m); const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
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
