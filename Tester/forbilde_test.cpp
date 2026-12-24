#include "../Source/Gardsspill/Kjerne/Forbilde.h"
#include <iostream>
#include <sstream>

using namespace gard::forbilde;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)

int main()
{
	const Voksen alle[] = {{9, Fag::Smi, 80, -1}, {5, Fag::Fiske, 30, 1}, {8, Fag::Bygg, 20, 0}};
	Fagliste lyst{};
	lyst[int(Fag::Fiske)] = 1;
	Ungdom u;
	PROV(Morgen(u, alle, {}, 0) == Dag{9, -1, Fag::Smi, Fag::Ingen});
	PROV(u.forbilde == 9 && u.laert == Fag::Smi);
	Dode(u, 5);
	PROV(!u.savnet);
	Dode(u, 9);
	PROV(u.savnet && u.forbilde == 9 && u.laert == Fag::Smi);
	std::stringstream fil;
	Skriv(fil, u);
	Ungdom lest;
	PROV(Les(fil, lest) && lest == u);
	for (int dag = 1; dag < DAGER; ++dag)
	{
		auto d = Morgen(u, alle, lyst, dag);
		PROV(d.hos != 9 && d.hermer == 0 && d == Morgen(lest, alle, lyst, dag));
		PROV(u == lest && u.savnet && u.forbilde == 9);
	}
	PROV(u.yrke == Fag::Fiske && u.provd[int(Fag::Smi)] == 1);
	PROV(Morgen(u, alle, {}, 0) == Dag{} && u == lest);

	for (unsigned fro = 0; fro < 100; ++fro)
		for (int antall = 0; antall <= 3; ++antall)
		{
			Ungdom a, b;
			auto steder = std::span(alle).first(antall);
			for (int dag = 0; dag < DAGER; ++dag)
			{
				const auto d = Morgen(a, steder, lyst, fro + dag);
				PROV(d == Morgen(b, steder, lyst, fro + dag) && a == b);
				PROV((d.valgt != Fag::Ingen) == (dag + 1 == DAGER));
				PROV((d.hos >= 0) == (antall > 0));
				std::stringstream s;
				Skriv(s, a); b = {};
				PROV(Les(s, b) && a == b);
			}
			PROV(a.yrke == (antall == 1 ? Fag::Smi : Fag::Fiske));
			if (antall == 3) for (const auto& v : alle) PROV(a.provd[int(v.fag)] == PER_FAG);
		}

	Ungdom n;
	for (int dag = 0; dag < DAGER; ++dag) Morgen(n, alle, {}, dag);
	PROV(n.yrke == Fag::Smi);
	Dode(n, 9);
	PROV(n.savnet && n.yrke == Fag::Smi);
	for (auto tekst : {"999 0 -1 0 0 0 0", "1 0 -1 0 0 0 0", "1 0 -1 0 0 0 1", "1 1 9 10 999 0 0", "1 1 9 10 0 0 0 -1"})
	{
		auto foer = n;
		std::istringstream s(tekst);
		PROV(!Les(s, n) && n == foer);
	}
	std::cout << "OK: 100 frø, 0–3 yrker, eget valg, dødsfall og lagring etter hver dag.\n";
}
