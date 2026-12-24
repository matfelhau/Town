#include "../Source/Gardsspill/Kjerne/Sti.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <vector>
using namespace gard::sti;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static std::string Lagre(const Kart& k) { std::ostringstream ut; Skriv(ut, k); return ut.str(); }
static void Last(Kart& k)
{
	std::istringstream inn(Lagre(k)); Kart ny; KREV(Les(inn, ny) && Lagre(ny) == Lagre(k)); k = std::move(ny);
}
static std::string Ferd(unsigned fro, bool baklengs)
{
	Kart k; std::mt19937 r(fro);
	for (int dag = 1; dag <= 120; ++dag)
	{
		std::vector<Rute> tur;
		for (int i = 0; i < 200; ++i)
		{
			const int x = int(r()%200), y = int(r()%200);
			for (int j = 0; j < 40; ++j) tur.emplace_back(x+j, y);
		}
		if (baklengs) std::reverse(tur.begin(), tur.end());
		for (auto [x,y] : tur) k.Gikk(x,y);
		KREV(k.Antall() <= 20000);
		if (baklengs && dag == 60) Last(k);
		k.Morgen();
	}
	return Lagre(k);
}
int main()
{
	Kart k; const auto tom = Lagre(k);
	for (int i = 0; i <= 150; ++i)
	{
		const auto n = i < 4 ? Nivaa::Ingen : i < 16 ? Nivaa::Trakk : i < 48 ? Nivaa::Sti : Nivaa::Vei;
		KREV(k.Trinn(-5,7) == n && Fart(n) == (i < 4 ? 100 : i < 16 ? 105 : i < 48 ? 110 : 120));
		k.Gikk(-5,7);
	}
	k.Morgen();
	for (int i = 0; i < 119; ++i) k.Morgen();
	KREV(k.Antall() == 1); k.Morgen(); KREV(Lagre(k) == tom);
	Kart a,b;
	for (Kart* p : {&a,&b}) { p->Gikk(99999,1); p->Morgen(); }
	for (int i = 0; i < 21000; ++i)
	{
		a.Gikk(i,0); b.Gikk(20999-i,0);
		if (i == 20001) Last(b);
	}
	KREV(a.Antall() == 20000 && Lagre(a) == Lagre(b));
	a.Morgen(); KREV(a.Antall() == 19999);
	const auto forrige = Lagre(a);
	for (const char* feil : {"2 0","1 20001","1 1 5","1 1 1 1 4 0 1","1 2 1 2 3 0 0 1 2 3 0 0"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,a) && Lagre(a) == forrige);
	}
	KREV(Ferd(71,false) == Ferd(71,true));
	std::cout << "Stier OK\n";
}
