// Uten argumenter en kort prøve. Med antall frø og valgfritt første frønummer spilles to år per bygd.
#include "../Source/Gardsspill/Kjerne/Holdbarhetkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <sstream>
using namespace gard;
using namespace gard::holdbarhetkobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Tilstand Lastet(const Tilstand& s)
{
	std::stringstream del; Skriv(del, s);
	Tilstand kopi; KREV(Les(del, kopi) && kopi == s);
	return kopi;
}

static void Grense()
{
	Bygd g; g.Start(40, 40);
	const int a = g.NyTing(Slag::Lager, 3, 3, 3, 2), b = g.NyTing(Slag::Lager, 9, 3, 3, 2);
	Tilstand s;
	g.GiVarer(a, FISK, 14); LesAv(s, g); s = Lastet(s);
	KREV(s.inn[FISK] == 14 && s.tork.lager.stativ.partier.at(0).antall == 12);
	// Samme nettotall i bygda, men både inn og ut på samme tikk.
	--g.ting.at(a).varer[FISK]; ++g.ting.at(b).varer[FISK]; LesAv(s, g);
	KREV(s.inn[FISK] == 15 && s.ut[FISK] == 1);
	for (int dag = 1; dag <= 3; ++dag) { g.tikk += DOGN; LesAv(s, g); }
	KREV(s.vanlig.svinn[FISK] == 14 && s.tork.svinn[FISK] == 2);
	g.tikk = (4 * AARSDAGER - g.Vinterdager()) * DOGN; LesAv(s, g);
	g.ting.at(a).varer[FISK] -= 12; g.brukt[FISK] += 12; LesAv(s, g);
	KREV(s.vanlig.vintermangel[FISK] == 12 && !s.tork.vintermangel[FISK]);
	Tilstand kopi = Lastet(s); LesAv(kopi, g); KREV(kopi == s);
	// Tre vinterdøgn pluss ett vårdøgn bruker bare to og et halvt døgn. Ikke tell den nye våren som vinter.
	g.GiVarer(b, FISK, 3); LesAv(s, g);
	for (int dag = 0; dag < 4; ++dag) { g.tikk += DOGN; LesAv(s, g); }
	KREV(s.vanlig.svinn[FISK] == 14);
	g.tikk += DOGN; LesAv(s, g); KREV(s.vanlig.svinn[FISK] == 17);
	kopi = Lastet(s);
	std::istringstream feil("1 2 -1"); KREV(!Les(feil, kopi) && kopi == s);
}

static long long Sum(const Teller& t) { return std::accumulate(t.begin(), t.end(), 0LL); }
static void Spill(int dager)
{
	Bygd g, uten, last; g.NyVerden(fro); uten.NyVerden(fro);
	Provespiller a, b, c; Tilstand s, kopi;
	LesAv(s, g);
	long long forrige = 0, torket = 0;
	for (int d = 1; d <= dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g, 100); LesAv(s, g); g.Tikk(); LesAv(s, g);
			b.Tikk(uten, 100); uten.Tikk();
			if (d > dager / 2) { c.Tikk(last, 100); LesAv(kopi, last); last.Tikk(); LesAv(kopi, last); }
		}
		for (Vare v : {FISK, KAAL, BAER}) KREV(s.inn[v] - s.ut[v] == g.Antall(v));
		KREV(s.vanlig.lager.dag == g.Dag() && s.tork.lager.dag == g.Dag());
		if (d == dager / 2 || d == dager)
		{
			const auto fil = g.Lagre(); KREV(fil == uten.Lagre());
			if (d == dager / 2) { KREV(last.Last(fil) && last.Lagre() == fil); kopi = Lastet(s); c = a; }
			else KREV(last.Lagre() == fil && Lastet(s) == kopi);
		}
		if (d > dager / 2) KREV(s == kopi);
		if (d % (4 * AARSDAGER) == 0 || d == dager)
		{
			const auto vanlig = Sum(s.vanlig.vintermangel), med = Sum(s.tork.vintermangel);
			std::cout << fro << ' ' << d << " | " << Sum(s.inn) << ' ' << Sum(s.ut) << " | " << Sum(s.vanlig.svinn) << ' ' << Sum(s.tork.svinn)
				<< " | " << vanlig - forrige << ' ' << med - torket << std::endl;
			forrige = vanlig; torket = med;
		}
	}
}

int main(int argc, char** argv)
{
	Grense();
	const int antall = argc > 1 ? std::stoi(argv[1]) : 1, start = argc > 2 ? std::stoi(argv[2]) : 1;
	KREV(antall > 0 && start > 0 && antall <= 10000 && start <= 10000);
	std::cout << "Frø døgn | inn ut inkl. start | svinn uten/med tørking hittil | manglende uttak siste vinter uten/med\n";
	for (int i = 0; i < antall; ++i) { fro = (start + i) * 7919; Spill(argc > 1 ? 8 * AARSDAGER : 2); }
}
