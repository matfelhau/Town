// Uten argumenter to døgn. Med antall frø og valgfritt første nummer to år per frø.
#include "../Source/Gardsspill/Kjerne/Gjengroddkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::gjengroddkobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil, m); Maaling kopi; KREV(Les(fil, kopi) && kopi == m); return kopi;
}

static void Grense()
{
	Bygd g; g.Start(60,40); g.NyTing(Slag::Baal,15,18);
	const int id = g.NyTing(Slag::Hus,3,5,4,3); g.hus[id] = husbygg::Nytt(0);
	const int a = g.NyFolk("Ada",3,9), b = g.NyFolk("Bo",4,9);
	Maaling m;
	const auto dag = [&]() { Morgen(m,g); auto kopi = Last(m); Morgen(kopi,g); KREV(m == kopi); g.tikk += DOGN; };
	dag(); dag();
	const auto& h = m.hus.at(id);
	KREV(h.naa == 2 && h.tomme == 2 && h.foerInnflytting == 2);
	g.Finn(a)->partner = b; g.Finn(b)->partner = a;
	dag(); KREV(!h.naa && h.lengst == 2 && h.tomt.tommeDager == 2);
	g.Finn(a)->partner = g.Finn(b)->partner = -1;
	for (int i = 2; i < gjengrodd::AAR; ++i) dag();
	KREV(h.naa == gjengrodd::AAR-2 && h.lengst == h.naa && h.foerInnflytting == 2 && gjengrodd::Naa(h.tomt).steg == gjengrodd::Steg::Mose);
	for (int i = 0; i < 4*gjengrodd::AAR; ++i) dag();
	KREV(gjengrodd::Naa(h.tomt).steg == gjengrodd::Steg::Skog);
	Maaling kopi = m;
	for (const char* feil : {"2 0 0", "1 -1 0", "1 1 1 0 1 1", "1 1 1 1 1 1 1 2 1 1 1 1 0", "1 1 1 1 1 1 1 1 1 1 1 0 0"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,kopi) && kopi == m);
	}
}

static void Vis(const Bygd& g, const Maaling& m)
{
	std::cout << fro << " dag " << m.dag << " hus " << g.Alle(Slag::Hus).size();
	for (const auto& [id,h] : m.hus)
		std::cout << " | " << id << ' ' << h.sist << ' ' << h.dager << ' ' << h.tomme << ' ' << h.foerInnflytting << ' ' << h.naa << ' ' << h.lengst << ' ' << gjengrodd::Naa(h.tomt).navn;
	std::cout << std::endl;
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
