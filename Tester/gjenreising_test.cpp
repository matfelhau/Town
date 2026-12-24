#include "../Source/Gardsspill/Kjerne/Gjenreising.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gard::gjenreising;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Gjenreising: %s\n", hva); std::exit(1); }
}

static Tvil Last(const Tvil& t)
{
	std::stringstream s; Skriv(s, t); Tvil ny;
	Krev(Les(s, ny) && ny == t, "ulik etter lasting");
	return ny;
}

static void Arbeid()
{
	for (int foer : {0, 2, 3, INT_MAX})
		for (int tak : {0, 2}) for (int mat : {0, 5}) for (int ved : {0, 12})
		{
			Bygda b{2, foer, tak, mat, ved}; Tvil t;
			Krev(Haster(b) != Behov::Ingen, "to voksne uten arbeid");
			Krev(Haster(b) == (mat ? Behov::Mat : tak ? Behov::Tak : ved ? Behov::Ved : Behov::Hender), "feil prioritet");
			Krev(Morgen(t, 1, b, 0) == Valg::Blir, "en av de to siste vil dra");
		}
	Krev(Haster({}) == Behov::Ingen && Haster({9, 10}) == Behov::Ingen && Haster({4, 10}) == Behov::Hender, "behov for hjelp");
	Krev(!StoreTap({68, 100}) && StoreTap({67, 100}) && StoreTap({3, INT_MAX}), "grense for store tap");
}

static void Naboer()
{
	const Bygda b{3, 6, 2, 4, 0}; int vil = 0;
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		Tvil t, lik;
		const Valg valg = Morgen(t, 7, b, fro);
		Krev(Morgen(lik, 7, b, fro) == valg && lik == t, "samme frø ga ulikt valg");
		if (valg == Valg::Blir)
		{
			Krev(!Kveld(t, 7, 3), "dro uten å ville det");
			continue;
		}
		++vil; lik = Last(lik);
		Krev(!Overtal(t, 6, 1, 2) && !Overtal(t, 7, 1, 1) && !Overtal(t, 7, 1, 0), "ugyldig samtale");
		Krev(Overtal(t, 7, 1, 2) && Overtal(lik, 7, 1, 2), "naboen fikk ikke overtalt");
		Krev(!Kveld(t, 7, 3), "dro samme dag som overtalt");
		lik = Last(lik);
		Krev(Morgen(lik, 7, b, 0) == Valg::Overtalt && !Kveld(lik, 7, 3) && lik == t, "glemte samtalen etter lasting");
		Krev(Morgen(t, 8, b, fro) == Valg::VilDra && Morgen(lik, 8, b, fro) == t.valg, "ny dag");
		Krev(!Kveld(t, 7, 3) && Kveld(t, 8, 3) && Kveld(lik, 8, 3) && t == lik, "avreise etter lasting");
		lik = Last(t); Krev(!Kveld(lik, 8, 3) && Morgen(lik, 9, b, fro) == Valg::Dratt, "dobbel avreise");
	}
	Krev(vil == VIL_DRA_PROSENT, "feil andel som vil dra");
	Tvil a, c; Morgen(a, 1, b, 0); Morgen(c, 1, b, 0);
	Krev(Kveld(a, 1, 3) && !Kveld(c, 1, 2), "for få igjen etter to avreiser");
	Tvil frisk; Krev(Morgen(frisk, 1, {3, 3}, 0) == Valg::Blir, "vil dra uten tap");
}

int main()
{
	Arbeid(); Naboer();
	const Tvil foer{7, Valg::Overtalt}; Tvil t = foer;
	for (const char* s : {"2 7 1", "1 0 1", "1 3 4", "1 3 -1", "1 -1 1", "1 3"})
	{
		std::istringstream i(s); Krev(!Les(i, t) && t == foer, "ødelagt lagring");
	}
	std::puts("Gjenreising: arbeid, tap, samtale, avreise og lagring OK.");
}
