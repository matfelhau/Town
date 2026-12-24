#include "../Source/Gardsspill/Kjerne/Skikker.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
using namespace gard::skikker;
using enum Hendelse;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Skikker: %s\n", hva); std::exit(1); }
}

static void Historie()
{
	Skikker a, b;
	Morgen(a, AAR); Morgen(b, AAR);
	Merk(a, Sultevinter); Merk(b, Fred);
	Krev(Idag(a).empty() && Idag(b).empty(), "for tidlig");
	Morgen(a, AAR + 1); Morgen(b, AAR + 1);
	Krev(Idag(a).size() == 1 && Idag(a)[0].grunn == Sultevinter && Idag(b).empty(), "ulik historie skal gi ulike skikker");
	Merk(b, Fred); // ny fred på en annen dag skal ikke flytte fredsdagen
	Morgen(b, 2 * AAR);
	Krev(Idag(b).size() == 1 && Idag(b)[0].grunn == Fred, "fast fredsdag");
	Morgen(b, 2 * AAR + 1); Krev(Idag(b).empty(), "ekstra fredsdag");
	Morgen(a, 2 * AAR + 1); Krev(Idag(a).size() == 1, "stille dag neste vår");
	Morgen(a, AAR + MINNETID - 1); Krev(a.liste.size() == 1, "glemt for tidlig");
	Morgen(a, AAR + MINNETID); Krev(a.liste.empty(), "skikken ble ikke glemt");
	Morgen(b, AAR + MINNETID); Krev(Idag(b).size() == 1, "ny hendelse fornyet ikke minnet");
}

static void Blomster()
{
	Skikker s;
	for (int dag = 1; dag <= 5; ++dag)
	{
		Morgen(s, dag); Merk(s, Dodsfall); Merk(s, Dodsfall);
		Krev(int(s.liste.size()) == dag, "samme minnedag to ganger");
	}
	Morgen(s, AAR + 1); Merk(s, Dodsfall);
	Morgen(s, AAR + 2); Merk(s, Fred);
	Krev(s.liste.size() == 5 && s.liste.front().start == 3, "skal gi plass ved å glemme det eldste minnet");
	Krev(Idag(s).size() == 1 && Idag(s)[0].grunn == Dodsfall, "blomstene skal være der dagen etter");
	Morgen(s, AAR + 3); Krev(Idag(s).empty(), "dagen som ble glemt");
	Morgen(s, 2 * AAR + 2); Krev(Idag(s).size() == 2, "to skikker på samme dag");
}

static void Lagring()
{
	Skikker s; Morgen(s, 2); Merk(s, Fred);
	const Skikker foer = s;
	for (const char* feil : {"2 0 0", "1 -1 0", "1 2 -1", "1 2 6", "1 2 1 3 1 2", "1 2 1 0 0 1", "1 2 1 0 2 1", "1 2 1 0 1 3",
		"1 2 1 1 1 2", "1 2 2 0 1 1 0 2 2", "1 2 2 0 2 2 2 1 1", "1 2147483647 1 2 1 1", "1 2 2 0 1 1 2"})
	{
		std::istringstream i(feil); Krev(!Les(i, s) && s == foer, "ødelagt lagring");
	}
	Morgen(s, INT_MAX - 1); Merk(s, Sultevinter); Morgen(s, INT_MAX);
	Krev(Idag(s).size() == 1, "stort dagnummer");
}

static void Spill(unsigned fro)
{
	Skikker a, b, lest;
	unsigned x = fro, y = fro;
	const auto spill = [](Skikker& s, unsigned& f, int dag) {
		Morgen(s, dag);
		f = f * 1664525u + 1013904223u;
		if (dag % AAR == 0 && f % 3 == 0) Merk(s, Sultevinter);
		if (f % 7 == 0) Merk(s, Fred);
		if (f % 5 == 0) Merk(s, Dodsfall);
	};
	for (int dag = 1; dag <= 100 * AAR; ++dag)
	{
		spill(a, x, dag);
		Skikker& kopi = dag <= 50 * AAR ? b : lest;
		spill(kopi, y, dag);
		Krev(a.liste.size() <= 5 && a == kopi && Idag(a) == Idag(kopi), "for mange skikker eller ulik fortsettelse");
		if (dag == 50 * AAR)
		{
			std::stringstream del; Skriv(del, b);
			Krev(Les(del, lest) && lest == a, "lasting midt i");
		}
	}
}

static void Grenser()
{
	Skikker s; Merk(s, Fred); Krev(s.liste.empty(), "ingen skikk før første morgen");
	std::istringstream tom("1 0 0"); Krev(Les(tom, s) && s == Skikker{}, "tom start");
	Morgen(s, 1); Merk(s, Fred); Merk(s, Dodsfall); Merk(s, Fred);
	Morgen(s, 0); Morgen(s, 1);
	Krev(s == Skikker{1, {{Fred, 1, 1}, {Dodsfall, 1, 1}}}, "samme dag bevarer rekkefølgen");
	Morgen(s, 2); Merk(s, Dodsfall); Morgen(s, 3); Merk(s, Dodsfall); Morgen(s, 4); Merk(s, Dodsfall);
	Skikker kopi; std::stringstream full; Skriv(full, s);
	Krev(s.liste.size() == MAKS && Les(full, kopi) && kopi == s, "full liste med samtidige hendelser");
	for (int alder : {MINNETID - 1, MINNETID})
	{
		std::istringstream inn("1 " + std::to_string(1 + alder) + " 1 2 1 1");
		Krev(Les(inn, kopi) == (alder < MINNETID), "minnetid ved lasting");
	}
}

int main()
{
	Grenser();
	Historie(); Blomster(); Lagring();
	for (unsigned fro = 1; fro <= 100; ++fro) Spill(fro);
	std::puts("Skikker: 100 byer i 100 år, høyst fem skikker og lik fortsettelse etter lasting.");
}
