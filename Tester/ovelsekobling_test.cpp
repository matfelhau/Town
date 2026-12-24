// ovelsekobling_test [antall frø] [første frø]
#include "../Source/Gardsspill/Kjerne/Ovelsekobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::ovelsekobling;
#define PROV(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

static void Start(Bygd& g, int fro)
{
	g.NyDal(fro);
	const Jobb jobb[] = {Jobb::Vakt, Jobb::Vakt, Jobb::Fiske, Jobb::Hogg};
	int nr = 0;
	for (const auto& f : g.folk) if (!f.barn && nr < 4) { g.GiJobb(f.id, jobb[nr]); ++nr; }
	PROV(nr == 4);
}

// Egen kontroll der de to vaktene har ulik tillit til hverandre.
static void Kontroll()
{
	Bygd g; Start(g, 1);
	g.tikk = (UKE - 1) * DOGN + tall::VAKT_SOVER;
	Folk& a = g.folk.at(0); Folk& b = g.folk.at(1);
	a.person.kjente[b.id].tall = 40;
	b.person.kjente[a.id].tall = 10;
	g.folk.at(2).person.kjente[a.id].tall = 90; // en fisker har ingen stemme
	Bok bok;
	const auto d = LesDag(g, bok);
	PROV(d.kaptein == b.id && d.vakter.at(b.id) == 40 && d.vakter.at(a.id) == 10);
	PROV(d.arbeid == 2 * ovelse::ARBEID_PER_PERSON);
	PROV(d.mot == ovelse::GRUNNMOT + ovelse::MED_KAPTEIN + ovelse::PER_OKT);
	g.strid.flokk = 1; bok = {};
	PROV(!LesDag(g, bok).arbeid);
	g.strid.flokk = 0; bok = {};
	b.syk.tyngde = 90;
	const auto faa = LesDag(g, bok);
	PROV(faa.vakter.size() == 1 && !faa.arbeid && !faa.kaptein);
}

static void Spill(int fro)
{
	Bygd g, uten;
	Start(g, fro); Start(uten, fro);
	Bok bok, lest;
	std::map<int, int> valgt;
	std::map<int, std::string> navn{{0, "-"}};
	int arbeid = 0, mulig = 0, okter = 0, like = 0;
	constexpr int AAR = 4 * AARSDAGER;
	for (int dag = 1; dag <= 2 * AAR; ++dag)
	{
		for (int t = 0; t < DOGN; ++t)
		{
			if (t == tall::VAKT_SOVER)
			{
				const Dag d = LesDag(g, bok);
				PROV(bok.dag == dag && LesDag(g, bok) == Dag{});
				if (dag > AAR) PROV(LesDag(g, lest) == d && lest == bok);
				PROV(d.arbeid >= 0 && d.arbeid <= d.mulig);
				if (d.arbeid)
				{
					PROV(dag % UKE == 0 && d.vakter.size() >= 2);
					PROV(d.arbeid == int(d.vakter.size()) * ovelse::ARBEID_PER_PERSON);
					++okter;
				}
				int best = 0, hvem = 0, antall = 0;
				for (auto [id, tillit] : d.vakter)
				{
					if (tillit > best) { best = tillit; hvem = id; antall = 0; }
					if (tillit == best) ++antall;
				}
				PROV(d.kaptein == hvem);
				like += hvem && antall > 1;
				++valgt[hvem];
				if (hvem) { const Folk* f = g.Finn(hvem); PROV(f); navn[hvem] = f->navn; }
				arbeid += d.arbeid; mulig += d.mulig;
			}
			g.Tikk(); uten.Tikk();
		}
		PROV(g.Lagre() == uten.Lagre());
		g.hendelser.clear(); uten.hendelser.clear();
		if (dag == AAR)
		{
			std::stringstream fil;
			Skriv(fil, bok);
			PROV(Les(fil, lest) && lest == bok);
			PROV(g.Last(g.Lagre()));
		}
	}
	PROV(okter > 0 && mulig > 0);
	std::cout << "Frø " << fro << " økter " << okter << " arbeid " << arbeid << "/" << mulig << " likt " << like;
	for (auto [id, dager] : valgt)
	{
		std::cout << " " << id << "(" << navn.at(id) << ")=" << dager;
	}
	std::cout << std::endl;
}

int main(int argc, char** argv)
{
	try
	{
		int n = argc > 1 ? std::stoi(argv[1]) : 10, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		if (n <= 0 || n > 1000 || fra < 1 || fra > 1000000) return 2;
		Kontroll();
		Bok b; std::istringstream feil("99 1"), kortFil("1 1");
		PROV(!Les(feil, b) && !Les(kortFil, b));
		for (int i = 0; i < n; ++i) Spill(i + fra);
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
