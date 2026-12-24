#include "../Source/Gardsspill/Kjerne/Gjeld.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::gjeld;
static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Bok Last(const Bok& b)
{
	std::stringstream fil; Skriv(fil, b); Bok kopi; KREV(Les(fil, kopi) && kopi == b); return kopi;
}

static void Grenser()
{
	// Både tom bok og hus uten krav skal kunne leses.
	KREV(Last(Bok{}) == Bok{});
	Bok b; const Krav k{1,0,0};
	b.hus[0].varer[0] = INT_MAX - 2;
	b.hus[1].varer[0] = 2;
	b = Last(b);
	// Låneren kan ha nummer null. Lånet tømmer giveren og fyller låneren helt.
	const int siste = INT_MAX - LAANEDAGER;
	KREV(Laan(b, k, 2, siste) == 2 && b.krav.at(k).frist == INT_MAX);
	KREV(b.hus[0].varer[0] == INT_MAX && b.hus[1].varer[0] == 0);
	KREV(Betal(b, k, 2) == 2 && b.krav.empty());

	// Gyldig lagring med frist dag én, men ingen forfall på dag null.
	b.krav[k] = {2, 1}; b = Last(b);
	KREV(Dodsbo(b, 0));
	const auto foer = b;
	KREV(Forfall(b, k, 0, true) == Oppgjor{} && b == foer);
	KREV((Forfall(b, k, 1, true) == Oppgjor{2, 0, false, false}));

	// Utsatt frist akkurat på siste mulige dag, og avslag når den ikke får plass.
	Bok tom; tom.hus[0] = {}; tom.hus[1] = {}; tom.krav[k] = {1, 1};
	auto seint = tom;
	KREV(Forfall(tom, k, INT_MAX - UTSETTELSE, true).utsatt && tom.krav.at(k).frist == INT_MAX);
	KREV(Forfall(seint, k, INT_MAX - UTSETTELSE + 1, true).mistetTillit);

	// Ugyldig varenummer skal avvises før noen slår opp i varelisten.
	Bok feil = tom; feil.krav.clear();
	feil.krav[{1,0,VARER}] = {1, 1};
	std::stringstream fil; Skriv(fil, feil);
	const auto lagret = tom;
	KREV(!Les(fil, tom) && tom == lagret);
}

static void Frist()
{
	Bok b; const Krav k{0,1,KAAL}; b.hus[0].varer[KAAL] = 10; b.hus[1] = {};
	KREV(!Laan(b, {0,0,KAAL}, 1, 1) && !Laan(b, {0,1,VARER}, 1, 1) && !Laan(b, {0,2,KAAL}, 1, 1));
	KREV(!Laan(b, k, 11, 1) && !Laan(b, k, 0, 1) && !Laan(b, k, 10, INT_MAX - LAANEDAGER + 1));
	b.hus[1].varer[KAAL] = INT_MAX; KREV(!Laan(b, k, 1, 1)); b.hus[1].varer[KAAL] = 0;
	KREV(Laan(b, k, 8, 1) == 8 && !Laan(b, k, 2, 1) && b.hus[0].varer[KAAL] == 2 && b.hus[1].varer[KAAL] == 8);
	b.hus[1].varer[KAAL] -= 5; b.hus[2].varer[KAAL] += 5;
	const int dag = 1 + LAANEDAGER;
	KREV(Forfall(b, k, dag-1, true) == Oppgjor{});
	KREV((Forfall(b, k, dag, true) == Oppgjor{3, 0, true, false}));
	KREV(b.krav.at(k).rest == 5 && b.krav.at(k).frist == dag + UTSETTELSE);
	b = Last(b); KREV(Arbeid(b, k, 2) == 2 && b.krav.at(k).rest == 3);
	KREV(Forfall(b, k, dag+UTSETTELSE-1, false) == Oppgjor{});
	KREV((Forfall(b, k, dag+UTSETTELSE, true) == Oppgjor{0, 0, false, true}));
	b = Last(b); KREV(Forfall(b, k, dag+UTSETTELSE+1, true) == Oppgjor{});
	const auto varer = b.hus;
	KREV(Arbeid(b, k, INT_MAX) == 3 && b.krav.empty() && b.hus == varer);
}

static void Arv()
{
	Bok b; const Krav k{0,1,FISK}; b.hus[0].varer[FISK] = 12; b.hus[1] = {}; b.hus[2].varer[FISK] = 15;
	KREV(Laan(b, k, 10, 1) == 10); b.hus[1].varer[FISK] -= 6; b.hus[3].varer[FISK] = 6;
	KREV(Dodsbo(b, 1) && !Dodsbo(b, 1)); b = Last(b);
	KREV(!Arbeid(b, k, 2) && !Laan(b,{1,2,FISK},1,2) && !Laan(b,{2,1,FISK},1,2));
	KREV((Forfall(b, k, 2, true) == Oppgjor{4,6,false,false}));
	KREV(b.hus[0].varer[FISK] == 6 && !b.hus[1].varer[FISK] && b.hus[2].varer[FISK] == 15 && b.krav.empty());
	KREV(Laan(b, {0,2,FISK}, 3, 3) == 3 && Dodsbo(b, 0));
	KREV(Betal(b, {0,2,FISK}, 8) == 3 && b.hus[0].varer[FISK] == 6 && b.krav.empty());
}

static void Feil()
{
	Bok b; b.hus[0] = {}; b.hus[1] = {};
	std::ostringstream fil; Skriv(fil, b);
	const auto start = fil.str().substr(0, fil.str().size()-2);
	const auto foer = b;
	for (const char* feil : {"1 0 0 0 1 2 0 0", "1 0 1 0 -1 2 0 0", "1 0 1 0 0 2 0 0", "1 0 2 0 1 2 0 0",
		"1 0 1 -1 1 2 0 0", "1 0 1 0 1 0 0 0", "1 0 1 0 1 2 0", "2 0 1 0 1 2 0 0 0 1 0 1 2 0 0"})
	{
		std::istringstream inn(start + feil); KREV(!Les(inn, b) && b == foer);
	}
	for (const char* feil : {"2 0 0", "1 -1", "1 1 0 0 -1", "1 1 1 2", "1 0 -1"})
	{
		std::istringstream inn(feil); KREV(!Les(inn, b) && b == foer);
	}
}

static Bok Spill(bool last)
{
	Bok b; for (int id = 0; id < 6; ++id) b.hus[id].varer.fill(30);
	unsigned x = fro;
	const auto tall = [&](int n) { x = x * 1664525u + 1013904223u; return int((x >> 8) % n); };
	for (int dag = 1; dag <= 200; ++dag)
	{
		const Krav k{tall(6), tall(6), tall(VARER)};
		Laan(b, k, tall(10)+1, dag);
		if (!b.krav.empty())
		{
			const Krav valgt = b.krav.begin()->first;
			if (tall(2)) Betal(b, valgt, tall(10)); else Arbeid(b, valgt, tall(6));
			Forfall(b, valgt, dag, tall(2) != 0);
		}
		if (dag == 100 && last) b = Last(b);
		for (const auto& [krav, a] : b.krav) KREV(krav.giver != krav.laaner && a.rest > 0);
		for (int v = 0; v < VARER; ++v)
		{
			long long sum = 0;
			for (const auto& [id, h] : b.hus) { KREV(h.varer[v] >= 0); sum += h.varer[v]; }
			KREV(sum == 180);
		}
	}
	return b;
}

int main()
{
	Grenser(); Frist(); Arv(); Feil();
	for (fro = 1; fro <= 100; ++fro) { const auto b = Spill(false); KREV(b == Spill(true) && b == Spill(false)); }
	std::cout << "Gjeld: 100 frø i 200 dager, oppgjør, tillit, dødsbo og vareregnskap OK\n";
}
