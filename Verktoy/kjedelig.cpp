// g++ -std=c++20 -O2 -pthread Verktoy/kjedelig.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/kjedelig
// /tmp/kjedelig [antall frø] [første frø] [år] > kjedelig.csv
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace gard;

namespace kjedelig
{
constexpr int MAAL = 100; // valg hver tiende sekund. Hendelser hvert tikk.

// Én fast åpningsplan, deretter bestemmer folk selv. Ikke legg inn kunstige daglige valg.
static void Start(Bygd& g)
{
	const Ting& baal = g.ting.at(g.Alle(Slag::Baal).at(0));
	for (Slag slag : {Slag::Hus, Slag::Hus, Slag::Aaker, Slag::Aaker, Slag::Aaker, Slag::Aaker})
	{
		bool ferdig = false;
		for (int y = baal.y - 5; y <= baal.y + 5 && !ferdig; ++y)
			for (int x = baal.x - 4; x <= baal.x + 4; ++x)
				if (g.Bygg(slag, x, y) >= 0) { ferdig = true; break; }
	}
	const Jobb jobb[] = {Jobb::Bygg, Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske};
	int nr = 0;
	for (const Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, jobb[nr++ % 4]);
}

static std::set<std::string> Valg(const Bygd& g)
{
	std::set<std::string> svar;
	const auto mat = g.Matbod();
	if (mat.mat > 0 && rasjon::Raadet(g.porsjon, mat) == rasjon::Raad::Spar
		&& rasjon::KanVelge(g.porsjon, rasjon::Porsjon::Halv, g.Dag())) svar.insert("rasjon");
	for (const auto& f : g.folk)
		if (!f.barn && sykdom::Arbeider(f.syk, sykdom::Valg::Arbeid) != sykdom::Arbeider(f.syk, sykdom::Valg::Hjemme)) svar.insert("sykdom");
	if (g.utland.krav.by >= 0 || g.utland.tilbud.by >= 0)
	{
		auto kopi = g.utland;
		if (nabo::Betal(kopi, g.Vi())) svar.insert("krav" + std::to_string(g.utland.krav.by));
		if (nabo::TaImot(kopi, g.Vi())) svar.insert("handel" + std::to_string(g.utland.tilbud.by));
	}
	for (const auto& s : g.Tegnsaker())
		for (auto t : {aand::Tegn::Fugl, aand::Tegn::Drom, aand::Tegn::Baal})
			if (aand::Hindring(g, t, Bygd::Saken(s.slag)) == aand::Nei::Ingen)
			{
				svar.insert("tegn" + std::to_string(int(s.slag)) + "-" + std::to_string(s.gjelder.by));
				break;
			}
	return svar;
}

static const char* Se(const Hendelse& h)
{
	using H = Hendelse;
	switch (h.slag)
	{
	case H::Par: case H::Fodt: case H::Voksen: case H::Kom: case H::Dro: case H::Dod: return "familie";
	case H::Venner: case H::Uvenner: case H::Forsonet: case H::Krangel: case H::Delte: return "forhold";
	case H::Land: case H::Sted: case H::Undersokt: case H::Kart: case H::Bok: return "funn";
	case H::Talent: case H::Mester: case H::Vendte: case H::Utbygd: return "framgang";
	case H::Ulver: case H::Varsel: return "fare";
	default: return h.alvor >= 1 && !h.tekst.empty() ? "varsel" : nullptr;
	}
}

struct Serie
{
	const char* slag; int sist = 0; std::string fra = "start";
	void Neste(int fro, int naa, const std::string& til)
	{
		if (naa > sist) std::cout << fro << ',' << slag << ',' << sist << ',' << naa << ',' << naa - sist << ',' << fra << ',' << til << '\n';
		sist = naa; fra = til;
	}
};

static void Spill(int fro, int aar)
{
	Bygd g; g.NyVerden(fro, 41);
	Start(g);
	Serie valg{"valg"}, se{"se"}, begge{"begge"};
	std::set<std::string> forrige;
	while (g.Aar() <= aar)
	{
		if (g.tikk % MAAL == 0)
		{
			auto naa = Valg(g);
			for (const auto& v : naa) if (!forrige.contains(v))
			{
				valg.Neste(fro, g.tikk, v);
				begge.Neste(fro, g.tikk, v);
			}
			forrige = std::move(naa);
		}
		for (const auto& h : g.hendelser) if (auto hva = Se(h))
		{
			se.Neste(fro, g.tikk, hva);
			begge.Neste(fro, g.tikk, hva);
		}
		g.hendelser.clear();
		g.Tikk();
		if (g.tikk % (4 * AARSDAGER * DOGN) == 0)
			std::cerr << "Frø " << fro << " år " << g.Aar() - 1 << " ferdig, " << g.folk.size() << " folk\n";
	}
	for (auto* s : {&valg, &se, &begge}) s->Neste(fro, g.tikk, "slutt");
	std::cout.flush();
}
}

int main(int argc, char** argv)
{
	try
	{
		int antall = argc > 1 ? std::stoi(argv[1]) : 20, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		int aar = argc > 3 ? std::stoi(argv[3]) : 3;
		if (antall < 1 || antall > 20 || fra < 1 || fra > 1000000 || aar < 1 || aar > 3) return 2;
		std::cout << "fro,serie,start,slutt,tikk,fra,til\n";
		for (int n = 0; n < antall; ++n) kjedelig::Spill(fra + n, aar);
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
