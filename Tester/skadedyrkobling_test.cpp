// skadedyrkobling_test [antall frø] [første frø]
#include "../Source/Gardsspill/Kjerne/Skadedyrkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::skadedyrkobling;
#define PROV(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

static void Start(Bygd& g, int fro, Vanskelighet v)
{
	g.NyDal(fro); g.vanskelighet = v;
	const Jobb jobb[] = {Jobb::Fiske, Jobb::Hogg, Jobb::Sank, Jobb::Fiske};
	int nr = 0;
	for (const auto& f : g.folk) if (!f.barn) g.GiJobb(f.id, jobb[nr++ % 4]);
}

static void LiteMat()
{
	// Kontroll utenfor målingen. Én ekstra tapt porsjon ved akkurat et døgns reserve.
	Bygd g; Start(g, 1, Vanskelighet::Vanlig);
	Bok b; b.flokk.rotter = 3; b.borte = g.Mat() - g.MatPerDag();
	auto d = Morgen(g, b, 1);
	PROV(d.tatt == 1 && d.underDogn && d.igjen == g.MatPerDag() - 1);
	b = {}; b.borte = g.Mat() + 4;
	d = Morgen(g, b, 1);
	PROV(d.udekket == 4 && !d.tatt && !d.igjen && b.borte == g.Mat());
}

static void Spill(int fro, Vanskelighet v)
{
	Bygd g, uten; Start(g, fro, v); Start(uten, fro, v);
	Bok bok, lest;
	constexpr int AAR = 4 * AARSDAGER;
	int tapt = 0, manglet = 0;
	std::cout << int(v) << " " << fro;
	for (int aar = 0; aar < 2; ++aar)
	{
		int tap = 0, mangel = 0, under = 0, hoy = 0, topp = 0;
		for (int dag = 0; dag < AAR; ++dag)
		{
			const auto d = Morgen(g, bok, fro);
			PROV(Morgen(g, bok, fro) == Dag{} && bok.dag == g.Dag());
			if (aar) PROV(d == Morgen(g, lest, fro) && bok == lest);
			PROV(d.lager == g.Mat() && d.igjen >= 0 && d.tatt >= 0);
			tapt += d.tatt; manglet += d.udekket;
			PROV(d.igjen + tapt == d.lager + manglet);
			tap += d.tatt; mangel += d.udekket; under += d.underDogn;
			hoy += d.igjen + d.tatt >= skadedyr::MINSTE_LAGER;
			topp = std::max(topp, d.lager);
			for (int t = 0; t < DOGN; ++t) { g.Tikk(); uten.Tikk(); }
			g.hendelser.clear(); uten.hendelser.clear();
		}
		std::cout << " | " << tap << " " << mangel << " " << under << " " << hoy << " " << topp;
		PROV(g.Lagre() == uten.Lagre());
		if (!aar)
		{
			std::stringstream fil;
			Skriv(fil, bok);
			PROV(Les(fil, lest) && lest == bok && g.Last(g.Lagre()));
		}
	}
	std::cout << std::endl;
}

int main(int argc, char** argv)
{
	try
	{
		int n = argc > 1 ? std::stoi(argv[1]) : 10, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		if (n <= 0 || n > 1000 || fra < 1 || fra > 1000000) return 2;
		LiteMat();
		Bok b;
		for (auto tekst : {"2 0 0 1 0", "1 1 -1 1 0", "1 2 3 1"})
		{
			std::istringstream fil(tekst);
			PROV(!Les(fil, b) && b == Bok{});
		}
		std::cout << "Grad frø | tatt udekket underDøgn dagerMed60 topp | samme år 2\n";
		for (int v = 0; v < int(Vanskelighet::Antall); ++v)
			for (int i = 0; i < n; ++i) Spill(fra + i, Vanskelighet(v));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
