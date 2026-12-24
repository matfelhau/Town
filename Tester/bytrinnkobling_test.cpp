// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Bytrinnkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace gard;
using namespace gard::bytrinn;

static int fro;
#define KREV(x) do { if (!(x)) throw std::runtime_error("Frø " + std::to_string(fro) + ": " #x); } while (false)

static void Spill(bool full)
{
	const int halvveis = (full ? 4 : 2) * AARSDAGER;
	Bygd g, uten, last; g.NyDal(fro); uten.NyDal(fro);
	Provespiller a, b, c;
	Tilstand s, kopi; int landsby = 0, by = 0;
	for (int d = 0; d <= 2 * halvveis; ++d)
	{
		if (d) for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (d > halvveis) { c.Tikk(last,100); last.Tikk(); }
		}
		if (bytrinnkobling::Morgen(s,g))
		{
			if (s.trinn == bytrinn::Trinn::Landsby) landsby = s.dag;
			if (s.trinn == bytrinn::Trinn::By) by = s.dag;
		}
		KREV(!bytrinnkobling::Morgen(s,g));
		const auto lagret = g.Lagre(); KREV(lagret == uten.Lagre());
		if (d == halvveis)
		{
			std::stringstream del; Skriv(del,s); KREV(Les(del,kopi) && s == kopi);
			KREV(last.Last(lagret) && last.Lagre() == lagret); c = a;
		}
		if (d > halvveis)
		{
			bytrinnkobling::Morgen(kopi,last); KREV(kopi == s && last.Lagre() == lagret);
		}
	}
	const auto tall = bytrinnkobling::Tell(g);
	const auto rest = Neste(s.trinn,tall);
	std::cout << fro << ' ' << landsby << ' ' << by << " | " << tall.folk << ' ' << tall.senger << ' ' << tall.hus << ' ' << tall.matdager
		<< " | " << Navn(s.trinn) << ' ' << Mangler(rest) << " (" << s.dager << "/" << DAGER << ")\n";
}

static void Grense()
{
	Bygd g; g.Start(60,40); g.NyTing(Slag::Baal,20,20);
	KREV(bytrinnkobling::Tell(g) == By{});
	for (int i = 0; i < 10; ++i) g.NyTing(Slag::Hus,2+i*5,3,4,3);
	for (int i = 0; i < 40; ++i) g.NyFolk("Ada",2+i,12);
	const int behov = 4 * 40 * rasjon::Behov(rasjon::Porsjon::Full,false) / 2;
	int igjen = behov - 1;
	for (int i = 0; igjen > 0 && i < 10; ++i)
	{
		const int id = g.NyTing(Slag::Lager,2+i*5,16,3,2);
		g.GiVarer(id,KAAL,std::min(igjen,g.Rommer(g.ting.at(id)))); igjen = behov - 1 - g.Mat();
	}
	KREV(!igjen && g.Bygg(Slag::Hus,4,26) >= 0);
	g.porsjon.valg = rasjon::Porsjon::Halv;
	KREV((bytrinnkobling::Tell(g) == By{40,40,10,3}));
	g.GiVarer(g.Alle(Slag::Lager).front(),FISK,1);
	KREV((bytrinnkobling::Tell(g) == By{40,40,10,4}));
	Tilstand t;
	for (int i = 0; i < 6; ++i) { g.tikk = i * DOGN; KREV(bytrinnkobling::Morgen(t,g) == (i == 2 || i == 5)); }
	KREV(t.trinn == bytrinn::Trinn::By);
}

int main(int argc, char**)
{
	const bool full = argc > 1;
	Grense();
	std::cout << "Frø Village Town (0 = ikke nådd) | folk senger hus matdager | trinn og mangler\n";
	for (int i = 1; i <= (full ? 10 : 1); ++i) { fro = i * 7919; Spill(full); }
}
