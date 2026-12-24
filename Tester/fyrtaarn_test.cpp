#include "../Source/Gardsspill/Kjerne/Fyrtaarn.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::fyrtaarn;

static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Fyr Last(const Fyr& f)
{
	std::stringstream fil; Skriv(fil, f); Fyr kopi;
	KREV(Les(fil, kopi) && kopi == f); return kopi;
}

static void Vaktskifte()
{
	Fyr f = Last({});
	KREV(!Vakt(f, 1, -1, 10) && !Lyser(f, 1, true));
	KREV(!Vakt(f, 1, 0, 0) && !Lyser(f, 1, true));
	KREV(Vakt(f, 1, 0, 1) == 1 && Lyser(f, 1, true) && !Lyser(f, 1, false));
	KREV(!Vakt(f, 1, 0, 10) && !Vakt(f, 1, -1, 0) && !Lyser(f, 1, true));
	f = Last(f); KREV(!Vakt(f, 1, 2, 0) && Lyser(f, 1, true) && f.vokter == 2);
	KREV(!Lyser(f, 2, true) && !Vakt(f, 2, 2, 0) && !Lyser(f, 2, true));
	KREV(Vakt(f, 2, 2, 1) == 1 && !Vakt(f, 1, -1, 1) && Lyser(f, 2, true));
	KREV(Vakt(f, INT_MAX, 3, INT_MAX) == 1 && Last(f) == f);
	for (const char* feil : {"2 1 1 1", "1 -1 1 1", "1 0 0 0", "1 0 -1 1", "1 1 -2 0", "1 1 1 2", "1 1 1"})
	{
		const auto foer = f; std::istringstream inn(feil); KREV(!Les(inn, f) && f == foer);
	}
}

static void Kyst()
{
	Fyr f; KREV(Vakt(f, 1, 0, 1) == 1);
	for (bool taake : {false, true})
	{
		const int grense = taake ? 60 : 120;
		int uten = 0, med = 0, hjem = 0;
		for (unsigned kast = 0; kast < 100; ++kast)
		{
			const auto morkt = Innseiling({}, 1, true, taake, grense, kast);
			const auto lyst = Innseiling(f, 1, true, taake, grense, kast);
			KREV(lyst <= morkt);
			KREV(Innseiling(f, 1, true, taake, 0, kast) == lyst);
			KREV(Innseiling(f, 1, true, taake, grense + 1, kast) == morkt);
			KREV(Innseiling(f, 2, true, taake, grense, kast) == morkt);
			KREV(Innseiling(f, 1, false, taake, 0, kast) == Innseiling({}, 1, false, taake, 0, kast));
			uten += morkt == Utfall::Grunn; med += lyst == Utfall::Grunn; hjem += lyst == Utfall::Hjemme;
		}
		KREV(uten == (taake ? 20 : 8) && med == (taake ? 5 : 2) && hjem == (taake ? 86 : 93));
		std::cout << (taake ? "Natt med tåke" : "Klar natt") << ", på grunn per 100 uten/med lys: " << uten << "/" << med << "\n";
	}
}

static std::string Spill(bool last)
{
	unsigned x = fro;
	const auto kast = [&]() { x = x * 1664525u + 1013904223u; return x >> 8; };
	Fyr f; std::ostringstream svar;
	for (int dag = 1; dag <= 100; ++dag)
	{
		int ved = int(kast() % 3), brukt = 0;
		for (int vakt = 0; vakt < 3; ++vakt)
		{
			const int id = int(kast() % 5) - 1;
			const int n = Vakt(f, dag, id, ved);
			KREV(n >= 0 && n <= ved); brukt += n; ved -= n;
			if (last && dag == 50 && !vakt) f = Last(f);
			KREV(brukt <= 1 && Lyser(f, dag, true) == (brukt && id >= 0));
			const bool taake = kast() % 2; const int vei = int(kast() % 150); const auto k = kast();
			const auto tur = Innseiling(f, dag, true, taake, vei, k);
			KREV(tur <= Innseiling({}, dag, true, taake, vei, k));
			Skriv(svar, f); svar << int(tur) << ' ' << ved << ' ';
		}
	}
	return svar.str();
}

int main()
{
	Vaktskifte(); Kyst();
	for (fro = 1; fro <= 100; ++fro) { const auto a = Spill(false); KREV(a == Spill(true) && a == Spill(false)); }
	std::cout << "Fyrtårn: 100 frø i 100 netter OK\n";
}
