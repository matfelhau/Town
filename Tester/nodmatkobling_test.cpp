// Uten argumenter to døgn per vanskelighet. Med antall frø og valgfritt første nummer to år per frø.
#include "../Source/Gardsspill/Kjerne/Nodmatkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::nodmatkobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil, m); Maaling kopi; KREV(Les(fil, kopi) && kopi == m); return kopi;
}

static void Grense()
{
	Bygd g; g.Start(30,30); g.NyTing(Slag::Baal,12,12);
	g.NyFolk("Ada",10,11); g.NyFolk("Bo",10,12);
	Maaling m = Last({});
	g.folk[0].sult = tall::SULT_SPISER; g.folk[1].sult = 0;
	KREV(!LesAv(m,g,0) && m.tomt == 1 && m.sultne == 1 && !m.supper);
	g.folk[0].sult--; ++g.tikk;
	KREV(LesAv(m,g,1) == 1 && m.sultne == 3 && m.barkdager == 1);
	m = Last(m); KREV(!LesAv(m,g,1) && m.supper == 1 && m.vakter == 2);
	++g.tikk; KREV(LesAv(m,g,2) == 2 && m.barkdager == 1);
	g.tikk = DOGN; g.folk[1].plan.gjor = Gjor::Spis; g.folk[1].plan.begynt = true;
	KREV(LesAv(m,g,2) == 1 && m.sultne == 6 && m.mangel == 4 && m.barkdager == 2);
	for (Slag s : {Slag::Lager, Slag::Sankerhytte, Slag::Haug})
	{
		const int id = g.NyTing(s,3+m.vakter*2,5);
		g.GiVarer(id,FISK,1); ++g.tikk;
		KREV(!LesAv(m,g,1) && m.tomt == 4 && m.supper == 4);
		--g.ting.at(id).varer[FISK]; ++g.brukt[FISK];
	}
	m = Last(m);
	for (const char* feil : {"2 -1 0 0 0 0 0 0 0 0", "1 0 1 2 1 1 1 1 1 1", "1 0 1 1 1 1 2 1 1 1", "1 0 1"})
	{
		const auto foer = m; std::istringstream inn(feil); KREV(!Les(inn,m) && m == foer);
	}
}

static void Spill(int nr, int dager)
{
	constexpr Vanskelighet valg[] = {Vanskelighet::Vanlig, Vanskelighet::Rolig, Vanskelighet::Hard};
	const char* navn[] = {"vanlig", "rolig", "hard"};
	const int v = (nr - 1) % 3; fro = nr * 7919;
	Bygd g, uten, last; g.NyVerden(fro); uten.NyVerden(fro);
	g.vanskelighet = uten.vanskelighet = valg[v];
	Maaling m, kopi; Provespiller a, b, c;
	for (int d = 0; d < dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			if (i % (DOGN / rasjon::TRYGT) == 0)
			{
				LesAv(m,g,1);
				if (d >= dager/2) { LesAv(kopi,last,1); KREV(m == kopi); }
			}
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (d >= dager/2) { c.Tikk(last,100); last.Tikk(); }
		}
		if (d+1 == dager/2 || d+1 == dager)
		{
			const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
			if (d+1 == dager/2) { KREV(last.Last(fil) && last.Lagre() == fil); c = a; kopi = Last(m); }
			else KREV(last.Lagre() == fil && Last(m) == kopi);
			KREV(m.dager == d+1 && m.vakter == m.dager * rasjon::TRYGT && m.supper == m.mangel);
			std::cout << fro << ' ' << navn[v] << ' ' << m.dager << ' ' << m.vakter << ' ' << m.tomt << ' ' << m.mangel
				<< ' ' << m.sultne << ' ' << m.supper << ' ' << m.barkdager << std::endl;
		}
	}
}

int main(int argc, char** argv)
{
	Grense();
	const int n = argc > 1 ? std::stoi(argv[1]) : 3, start = argc > 2 ? std::stoi(argv[2]) : 1;
	KREV(n > 0 && n <= 10000 && start > 0 && start <= 10000);
	std::cout << "Frø vanskelighet dager vakter tomt mangel sultne_uten_mat supper barkdager (antar én bark per matvakt)\n";
	for (int i = 0; i < n; ++i) Spill(start+i,argc > 1 ? 8*AARSDAGER : 2);
}
