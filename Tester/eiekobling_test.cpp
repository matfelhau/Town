// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Juks.h"
// To år med og uten kobling, og med lasting av både bygda og eierboka etter ett år.
#include "../Source/Gardsspill/Kjerne/Eiekobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace gard;
using namespace gard::eiekobling;

static int fro;
#define KREV(x) do { if (!(x)) throw std::runtime_error("Frø " + std::to_string(fro) + ": " #x); } while (false)

static void Spill(bool full)
{
	const int halvveis = (full ? 4 : 2) * AARSDAGER;
	Bygd g, uten, last; g.NyDal(fro); uten.NyDal(fro);
	Provespiller a, b, c;
	Bok s, kopi; int nye = 0, ble = 0, felles = 0, dager = 0;
	for (int d = 0; d <= 2 * halvveis; ++d)
	{
		if (d) for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (d > halvveis) { c.Tikk(last,100); last.Tikk(); }
		}
		const auto e = Folg(s,g);
		nye += e.nye; ble += e.bleFelles; felles += e.felles; dager += int(s.hus.size());
		KREV(s.hus.size() == g.Alle(Slag::Hus).size());
		for (const auto& [id,h] : s.hus) for (int n : h.eiere) KREV(g.Finn(n) || g.Borte(n));
		const auto lagret = g.Lagre(); KREV(lagret == uten.Lagre());
		if (d == halvveis)
		{
			std::stringstream del; Skriv(del,s); KREV(Les(del,kopi) && s == kopi);
			KREV(last.Last(lagret) && last.Lagre() == lagret); c = a;
		}
		if (d > halvveis)
		{
			Folg(kopi,last); KREV(kopi == s && last.Lagre() == lagret);
		}
	}
	std::cout << fro << ' ' << nye << ' ' << ble << ' ' << felles << '/' << dager << '\n';
}
static void Arv()
{
	Bygd g; g.Start(40,24); g.NyTing(Slag::Baal,18,14);
	const int hus = g.NyTing(Slag::Hus,12,6,4,3);
	const int a = g.NyFolk("Ida",17,12), b = g.NyFolk("Bo",18,12);
	g.NyFolk("Ned",24,12); g.NyFolk("Ada",25,12);
	Bok bok;
	KREV(Folg(bok,g).felles == 1 && bok.hus.size() == 1);
	KREV(Juks::FinnPartner(g,a) == b);
	KREV(Folg(bok,g).felles == 0 && bok.hus.at(hus).eiere == std::vector<int>({a,b}));
	const int barn = Juks::Fodsel(g,a); KREV(barn > 0); Folg(bok,g);
	KREV(Juks::Do(g,a,person::Dodsfall::Alder));
	KREV(Folg(bok,g).dode == 1 && bok.hus.at(hus).eiere == std::vector<int>{b});
	std::stringstream ut; Skriv(ut,bok); Bok last; KREV(Les(ut,last) && bok == last);
	KREV(Juks::Do(g,b,person::Dodsfall::Sykdom));
	KREV(Folg(bok,g).dode == 1 && bok.hus.at(hus).eiere == std::vector<int>{barn});
	Folg(last,g); KREV(last == bok);
	KREV(Juks::Reis(g,barn)); const auto e = Folg(bok,g);
	KREV(e.dro == 1 && e.bleFelles == 1 && e.felles == 1);
	KREV(Folg(bok,g).bleFelles == 0);
	KREV(Juks::Brenn(g,hus)); Folg(bok,g); KREV(bok.hus.empty());
	for (const char* feil : {"2 0 0","1 0 1 1 1 2 1 123","1 1 1 1 -1 -1 0","1 -1 0"})
	{
		std::istringstream inn(feil); const Bok gammel = bok; KREV(!Les(inn,bok) && bok == gammel);
	}
}
int main(int argc, char**)
{
	const bool full = argc > 1;
	Arv(); std::cout << "Frø nye ble-felles felles/husmorgener\n";
	for (int i = 1; i <= (full ? 10 : 1); ++i) { fro = i * 7919; Spill(full); }
}
