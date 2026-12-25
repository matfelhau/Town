#include "../Source/Gardsspill/Kjerne/Forbilde.h"
#include <iostream>
#include <sstream>
#include <utility>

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
	// Laveste id vinner lik tillit i begge rekkefølger. Et etablert forbilde beholdes.
	for (bool snu : {false, true})
	{
		Voksen like[] = {{7, Fag::Smi, 30, -1}, {0, Fag::Smi, 30, 1}};
		if (snu) std::swap(like[0], like[1]);
		Ungdom a;
		PROV(Morgen(a, like, {}, 0) == Dag{0, 1, Fag::Smi, Fag::Ingen});
		PROV(a.forbilde == 0 && a.laert == Fag::Smi);
		like[snu ? 1 : 0].tillit = 90;
		PROV(Morgen(a, like, {}, 1).hos == 0 && a.forbilde == 0);
		Dode(a, 0);
		PROV(a.savnet && Morgen(a, like, {}, 2).hos == 7);
	}
	const Voksen uten[] = {{-1, Fag::Bygg, 99, 1}, {3, Fag::Smi, 0, 1}};
	Ungdom fri;
	PROV(Morgen(fri, uten, {}, 0).hos == 3 && fri.forbilde == -1);
	Dode(fri, -1);
	PROV(!fri.savnet);
	const Voksen jevne[] = {{2, Fag::Smi, 0, 0}, {1, Fag::Fiske, 0, 0}};
	Ungdom lik;
	const unsigned start = unsigned(Fag::Smi) - 1;
	PROV(Morgen(lik, jevne, {}, start).prover == Fag::Smi);
	lik.dager = DAGER - 1;
	lik.sist = Fag::Ingen;
	lik.provd[int(Fag::Fiske)] = 1;
	PROV(Morgen(lik, {}, {}, start * (gard::person::FAG - 1)).valgt == Fag::Smi);

	// Hele rekker, slik at en ugyldig verdi ikke skjules av manglende felt.
	auto les = [&](int dager, int id, int fag, int sist, int yrke, int savnet, int smi, int fiske, int ingen = 0) {
		std::stringstream s;
		s << VERSJON << ' ' << dager << ' ' << id << ' ' << fag << ' ' << sist << ' ' << yrke << ' ' << savnet;
		Fagliste antall{};
		antall[int(Fag::Smi)] = smi; antall[int(Fag::Fiske)] = fiske; antall[0] = ingen;
		for (int p : antall) s << ' ' << p;
		Ungdom lestInn = n;
		return Les(s, lestInn) ? 1 : lestInn == n ? 0 : -1;
	};
	const int smi = int(Fag::Smi), slutt = int(Fag::Antall);
	PROV(les(0, -1, 0, 0, 0, 0, 0, 0) == 1);
	PROV(les(DAGER, 0, smi, smi, smi, 1, DAGER, 0) == 1);
	PROV(les(DAGER + 1, -1, 0, 0, 0, 0, 0, 0) == 0);
	PROV(les(0, -2, 0, 0, 0, 0, 0, 0) == 0);
	PROV(les(0, -1, smi, 0, 0, 0, 0, 0) == 0);
	PROV(les(0, -1, 0, 0, 0, 1, 0, 0) == 0);
	for (int feil : {-1, 2}) PROV(les(0, 0, smi, 0, 0, feil, 0, 0) == 0);
	for (int feil : {0, slutt})
	{
		PROV(les(0, 0, feil, 0, 0, 0, 0, 0) == 0);
		PROV(les(DAGER, -1, 0, 0, feil, 0, 0, 0) == 0);
	}
	PROV(les(1, -1, 0, smi, 0, 0, 0, 1) == 0);
	PROV(les(1, -1, 0, 0, smi, 0, 1, 0) == 0);
	PROV(les(1, -1, 0, 0, 0, 0, -1, 0) == 0);
	PROV(les(1, -1, 0, 0, 0, 0, 1, 1) == 0);
	PROV(les(1, -1, 0, 0, 0, 0, 0, 0, 1) == 0);
	std::cout << "OK: 100 frø, 0–3 yrker, eget valg, dødsfall og lagring etter hver dag.\n";
}
