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
	// så mange skritt om dagen, dag etter dag, gir det trinnet de skal. Det blir aldri mer av å vente
	const auto gaa = [](Kart& q, int skritt, int dager, bool vinter = false) { for (int d = 0; d < dager; ++d) { for (int i = 0; i < skritt; ++i) q.Gikk(-5,7); q.Morgen(vinter); } };
	for (const auto& [skritt, trinn] : {std::pair{1,Nivaa::Ingen}, {3,Nivaa::Ingen}, {4,Nivaa::Trakk}, {9,Nivaa::Trakk}, {10,Nivaa::Sti}, {23,Nivaa::Sti}, {24,Nivaa::Vei}, {500,Nivaa::Vei}})
	{
		Kart q; gaa(q,skritt,60); KREV(q.Trinn(-5,7) == trinn && q.Slitt(-5,7) == std::min(skritt,MEST) * SKRITT); gaa(q,skritt,60); KREV(q.Slitt(-5,7) == std::min(skritt,MEST) * SKRITT); Last(q);
	}
	KREV(Fart(Nivaa::Ingen) == 100 && Fart(Nivaa::Trakk) == 105 && Fart(Nivaa::Sti) == 110 && Fart(Nivaa::Vei) == 120);
	gaa(k,40,1); KREV(k.Trinn(-5,7) == Nivaa::Trakk); gaa(k,40,1); KREV(k.Trinn(-5,7) == Nivaa::Sti); gaa(k,40,30); KREV(k.Trinn(-5,7) == Nivaa::Vei);
	const int full = k.Slitt(-5,7); gaa(k,0,3,true); KREV(k.Slitt(-5,7) == full); // ingenting gror om vinteren
	int borte = 0; while (k.Trinn(-5,7) != Nivaa::Ingen) { gaa(k,0,1); ++borte; } KREV(borte >= 8 && borte <= 12); // et år har ni dager uten vinter
	gaa(k,0,40); KREV(Lagre(k) == tom);
	gaa(k,40,5); k.Gikk(1,1); k.Glem(-5,7); k.Glem(1,1); k.Glem(2,2); KREV(Lagre(k) == tom); gaa(k,40,5); k.Rydd([](int x, int) { return x < 0; }); KREV(Lagre(k) == tom);
	{ std::istringstream v1("1 3 1 1 120 1 0 2 1 48 0 0 3 1 1 1 1"); Kart g; KREV(Les(v1,g) && g.Antall() == 3 && g.Trinn(1,1) == Nivaa::Vei && g.Trinn(2,1) == Nivaa::Trakk && g.Trinn(3,1) == Nivaa::Ingen); Last(g); }
	Kart a,b;
	for (Kart* p : {&a,&b}) { p->Gikk(99999,1); p->Morgen(); }
	for (int i = 0; i < 21000; ++i)
	{
		a.Gikk(i,0); b.Gikk(20999-i,0);
		if (i == 20001) Last(b);
	}
	KREV(a.Antall() == 20000 && Lagre(a) == Lagre(b));
	a.Morgen(); KREV(a.Antall() == 20000); a.Morgen();
	const auto forrige = Lagre(a);
	for (const char* feil : {"3 0","0 0","2 1 5","2 1 1 1 0 0","2 1 1 1 3201 0","2 1 1 1 5 10000","2 2 1 2 3 0 1 2 3 0","1 20001","1 1 5","1 1 1 1 4 0 1","1 2 1 2 3 0 0 1 2 3 0 0"})
	{
		std::istringstream inn(feil); KREV(!Les(inn,a) && Lagre(a) == forrige);
	}
	KREV(Ferd(71,false) == Ferd(71,true));
	{ // der alt er slitt, synes bare den mest brukte raden, og den er hel fra ende til ende
		Kart bred; for (int d = 0; d < 20; ++d) { for (int x = 0; x < 20; ++x) for (int y = -2; y <= 2; ++y) for (int i = 0; i < 30 - 7 * std::abs(y); ++i) bred.Gikk(x,y); bred.Morgen(); }
		const auto s = Smale(bred); std::set<int> kolonner; for (const auto& t : s) kolonner.insert(t.rute.first); KREV(bred.Trinn(5,2) >= Nivaa::Sti && s.size() < 24 && kolonner.size() >= 16);
		for (const auto& t : s) if (t.rute.first > 2 && t.rute.first < 17) KREV(t.rute.second == 0);
		for (const auto& t : s) KREV(t.slitasje == bred.Slitt(t.rute.first,t.rute.second));
		Kart to; for (int d = 0; d < 20; ++d) { for (int i = 0; i < 6; ++i) for (int x = 0; x < 12; ++x) to.Gikk(x,x / 3); to.Morgen(); } KREV(Smale(to).size() == 12); // en smal sti er som før
		KREV(Smale(to,{{0,0}}).size() == 11 && Smale(Kart{}).empty());
	}
	std::cout << "Stier OK\n";
}
