#include "../Source/Gardsspill/Kjerne/Mening.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
using namespace gard::mening;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static std::string Lagre(const Tilstand& t) { std::ostringstream ut; Skriv(ut, t); return ut.str(); }
static std::string Spill(unsigned fro, bool last)
{
	std::mt19937 r(fro); Tilstand t;
	for (int d = 1; d <= 100; ++d)
	{
		Forhold f{int(r()%8), bool(r()%2), bool(r()%2), int(r()%8), int(r()%5), bool(r()%2), int(r()%70), bool(r()%2), t.mening};
		const auto b = Regnskap(f); const int n = Mening(f);
		KREV(n >= -100 && n <= 100 && n == std::accumulate(b.begin(), b.end(), 0));
		auto sortert = b; for (int& p : sortert) p = std::abs(p);
		std::sort(sortert.rbegin(), sortert.rend());
		int i = 0; for (auto g : Grunner(f)) { KREV(std::abs(g.poeng) == sortert[i++]); KREV(*g.tekst && b[int(g.sak)] == g.poeng); }
		for (int j = 0; j < 9; ++j)
		{
			Forhold a = f;
			switch (j)
			{
			case 0: ++a.matdager; break; case 1: a.seng = true; break; case 2: a.varme = true; break;
			case 3: ++a.venner; break; case 4: --a.naboerDode; break; case 5: a.bosted = true; break;
			case 6: --a.arbeidsvei; break; case 7: a.rettferdig = true; break; case 8: ++a.igar; break;
			}
			KREV(Mening(a) >= n);
		}
		Morgen(t, f); KREV(t.mening == n && t.bidrag == b);
		if (last && d == 50) { std::istringstream inn(Lagre(t)); Tilstand ny; KREV(Les(inn, ny) && Lagre(t) == Lagre(ny) && t.mening == ny.mening); t = ny; }
	}
	return Lagre(t);
}
int main()
{
	const Forhold god{4,true,true,4,0,true,0,true}, vond{0,false,false,0,2,false,40,false};
	Tilstand t, u; Morgen(t, vond); Morgen(u, god);
	KREV(t.mening == -50 && u.mening == 45 && !VilDra(t));
	KREV(Byen({}).antall == 0 && Byen({}).snitt == 0);
	const auto o = Byen({t,t,u}); KREV(o.misfornoyde == 2 && o.snitt == -55.0/3 && o.antall == 2 && o.vanligst.sak == Sak::Mat && o.vanligst.poeng < 0);
	for (int i = 2; i <= 4; ++i) { Morgen(t, vond); KREV(!VilDra(t)); }
	Morgen(t, god); KREV(t.daarlige == 0);
	for (int i = 1; i <= 8; ++i) { Morgen(t, vond); KREV(VilDra(t) == (i >= 5)); }
	for (const char* feil : {"2 1 0 0 0 0 0 0 0 0 0", "1 4 0", "1 4 1000 0 0 0 0 0 0 0 0"})
	{
		std::istringstream inn(feil); const auto forrige = Lagre(t); KREV(!Les(inn, t) && Lagre(t) == forrige);
	}
	for (unsigned i = 1; i <= 100; ++i) KREV(Spill(i, false) == Spill(i, true));
	std::cout << "Mening OK\n";
}
