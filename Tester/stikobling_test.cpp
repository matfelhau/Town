// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Stikobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace gard;
using namespace gard::stikobling;

static int fro;
#define KREV(x) do { if (!(x)) throw std::runtime_error("Frø " + std::to_string(fro) + ": " #x); } while (false)

// Sammenlikn andre veigrenser med samme fotspor, uten å endre hvor fort folk gikk.
// Bare prøven kjenner lagringsformatet i Sti.cpp.
static int Veier(const Bygd& g, int grense)
{
	std::stringstream s; sti::Skriv(s,g.stier); int v,n,veier = 0;
	KREV(s >> v >> n && v == 2 && n == g.stier.Antall());
	for (int i = 0; i < n; ++i)
	{
		int x,y,slitasje,idag;
		KREV(s >> x >> y >> slitasje >> idag);
		x += g.HjorneX(); y += g.HjorneY();
		if (g.Fri(x,y) && g.Kjent(x,y) && slitasje >= grense * sti::SKRITT) ++veier;
	}
	return veier;
}

static void Spill(bool full)
{
	const int halvveis = (full ? 4 : 2) * AARSDAGER;
	Bygd g, uten, last; g.NyDal(fro); uten.NyDal(fro);
	Provespiller a,b,c;
	for (int d = 1; d <= 2 * halvveis; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (d > halvveis) { c.Tikk(last,100); last.Tikk(); }
		}
		const auto f = Tell(g);
		KREV(f.Spor() <= f.aapne && f.Spor() <= g.stier.Antall());
		KREV(f.vei == Veier(g,sti::grenser[int(sti::Nivaa::Vei)].fra));
		const auto l = g.Lagre(); KREV(l == uten.Lagre());
		if (d == halvveis) { KREV(last.Last(l)); c = a; }
		if (d >= halvveis) KREV(Tell(last) == f && last.Lagre() == l);
		if (d % halvveis == 0) std::cout << fro << ' ' << d << ' ' << f.aapne << ' ' << f.svake << ' ' << f.trakk << ' ' << f.sti << ' ' << f.vei << ' ' << Veier(g,28) << ' ' << Veier(g,sti::MEST) << '\n';
	}
}
int main(int argc, char**)
{
	const bool full = argc > 1;
	Bygd g; g.Start(40,24);
	for (int d = 0; d < 60; ++d) { for (int x : {1,4,10,24}) for (int i = 0; i < x; ++i) g.stier.Gikk(x%40-g.HjorneX(),2-g.HjorneY()); g.stier.Morgen(); }
	KREV((Tell(g) == Fordeling{960,1,1,1,1}));
	g.NyTing(Slag::Hus,24,2,4,3); KREV(Tell(g).vei == 0);
	std::cout << "Frø døgn åpne svake tråkk sti vei ved28 ved32\n";
	for (int i = 1; i <= (full ? 10 : 1); ++i) { fro = i * 7919; Spill(full); }
}
