#include "../Source/Gardsspill/Kjerne/Holdbarhet.h"
#include <climits>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard;
using namespace gard::holdbarhet;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok && ++feil <= 10) std::cerr << "Frø " << fro << ": " << hva << "\n";
}

static void Frister()
{
	for (int vare : {FISK,BAER,KAAL}) for (int b : {Fersk,Torket,Roykt})
		for (bool vinter : {false,true}) for (bool kjeller : {false,true})
		{
			Lager l; l.kjeller = kjeller;
			const int dager = (b != Fersk ? 36 : vare == FISK ? 3 : vare == BAER ? 4 : 12) * (vinter || kjeller ? 2 : 1);
			Krev(Legg(l,{vare,2,1,b}) == 2, "legge inn");
			for (int d = 1; d <= dager + 1; ++d)
				Krev(Morgen(vinter ? VINTER : 1,l)[vare] == (d == dager ? 2 : 0), "feil utløpsdag eller mengde");
			Krev(l.partier.empty(), "utgått parti ligger igjen");
		}
	Lager l;
	Legg(l,{FISK,5,1});
	Morgen(VINTER,l); Morgen(VINTER,l);
	Krev(!Morgen(0,l)[FISK] && Morgen(0,l)[FISK] == 5, "vår etter to kalde døgn");
}

static void Rekkefolge()
{
	Lager l; l.dag = 3;
	for (int i = 0; i < 1000; ++i) Legg(l,{KAAL,1,3});
	Krev(l.partier.size() == 1 && l.partier.front().antall == 1000, "like partier samles");
	Legg(l,{KAAL,5,1}); Legg(l,{KAAL,2,2,Roykt});
	Krev(Ta(l,KAAL,6) == 6 && l.partier.size() == 2 && l.partier.front() == Parti{KAAL,1,2,Roykt}, "eldste først");
	Krev(Ta(l,KAAL,2000) == 1001 && l.partier.empty(), "tomt lager");
	Krev(!Legg(l,{VED,1,3}) && !Legg(l,{FISK,1,4}) && !Legg(l,{BAER,-1,1}), "ugyldig parti");
	Krev(Legg(l,{FISK,INT_MAX,3}) == INT_MAX && !Legg(l,{FISK,1,3}), "for mange varer");
}

static void Behandle()
{
	Lager l; l.stativ.plass = 6;
	Legg(l,{FISK,10,1});
	Krev(Tork(l,FISK,2) == 2 && Tork(l,FISK,9) == 4 && l.stativ.partier.size() == 1, "stativets kapasitet");
	Krev(Royk(l,FISK,8) == 4 && !Royk(l,FISK,8), "bare fersk mat røykes");
	Morgen(1,l);
	Krev(l.partier.size() == 1 && l.partier.front() == Parti{FISK,4,1,Roykt} && Ta(l,FISK,8) == 4, "tørking tar mer enn ett døgn");
	Morgen(1,l);
	Krev(l.stativ.partier.empty() && l.partier.size() == 1 && l.partier.front() == Parti{FISK,6,3,Torket}, "ferdig tørket etter to døgn");
	Krev(!Tork(l,FISK,2) && !Royk(l,FISK,1), "holdbarheten kan ikke fornyes");
	Legg(l,{FISK,2,2}); Tork(l,FISK,2); Morgen(1,l);
	Krev(Morgen(1,l)[FISK] == 2 && l.stativ.partier.empty(), "må være fersk til tørkingen er ferdig");
}

static std::string Runde(int fro, bool last)
{
	std::mt19937 rng(fro); Lager l; l.stativ.plass = 15;
	std::array<int, VARER> igjen{};
	std::ostringstream spor;
	for (int d = 1; d <= 1000; ++d)
	{
		l.kjeller = rng()%4 == 0;
		for (int v : {FISK,BAER,KAAL})
		{
			const int inn = 1 + int(rng()%9);
			Krev(Legg(l,{v,inn,d}) == inn, "fersk mat avvist", fro);
			igjen[v] += inn;
			if (rng()%2) Tork(l,v,int(rng()%5));
			if (rng()%3 == 0) Royk(l,v,int(rng()%6));
			const int ut = Ta(l,v,int(rng()%8));
			igjen[v] -= ut;
			spor << ut << ' ';
		}
		if (last && d == 500)
		{
			std::stringstream fil; Skriv(fil,l); Lager ny;
			Krev(Les(fil,ny) && ny == l, "lagring med tørking i gang", fro);
			l = ny;
		}
		const auto svinn = Morgen((d / 3) % 4,l);
		std::array<int, VARER> her{};
		for (const auto* liste : {&l.partier, &l.stativ.partier}) for (const auto& p : *liste) her[p.vare] += p.antall;
		for (int v = 0; v < VARER; ++v) { igjen[v] -= svinn[v]; spor << svinn[v] << ' '; }
		Krev(igjen == her, "regnskapet stemmer ikke", fro);
	}
	Skriv(spor,l);
	return spor.str();
}

int main()
{
	Frister(); Rekkefolge(); Behandle();
	for (int fro = 1; fro <= 20; ++fro)
	{
		const auto svar = Runde(fro,false);
		Krev(svar == Runde(fro,false) && svar == Runde(fro,true), "ulik fortsettelse", fro);
	}
	for (const char* s : {"", "2 1 0 0 0 0", "1 0 0 0 0 0", "1 1 0 5 -1", "1 4 0 0 1 2 3 1 0 0 0 0", "1 1 0 1 0 1 2 2 1 0 0 0"})
	{
		std::istringstream fil(s); Lager l; l.dag = 7; const Lager foer = l;
		Krev(!Les(fil,l) && l == foer, "ugyldig lagring endret lageret");
	}
	std::cout << "Holdbarhet, frø 1–20: " << feil << " feil\n";
	return feil ? 1 : 0;
}
