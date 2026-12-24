#include "../Source/Gardsspill/Kjerne/Isolasjonkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
namespace iso = gard::isolasjon;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static std::string Lagre(const iso::Kobling& k)
{
	std::ostringstream s; iso::Skriv(s, k); return s.str();
}

static void Last(iso::Kobling& k)
{
	std::istringstream s(Lagre(k)); k = {};
	Krev(iso::Les(s, k), "lasting av husene");
}

// To sover i samme hus, og den syke har også møtt den tredje.
static void Kort()
{
	Bygd g; g.folk.resize(3); g.ting[8].slag = Slag::Hus;
	for (int i = 0; i < 3; ++i)
	{
		auto& f = g.folk[i]; f.id = i + 1;
		if (i < 2) { f.plan.gjor = Gjor::Sov; f.plan.maal = 8; }
	}
	g.folk[0].syk.tyngde = 25; g.folk[0].naer[3] = NATT;
	iso::Kobling k; const uint32_t fro = 8u * 2654435761u;
	Krev(iso::Velg(k, g, fro).stengte == 1, "ingen stenging");
	const auto natt = iso::Sammenlign(k, g);
	Krev(natt.aapent > natt.valgt && natt.valgt == natt.alle && natt.valgt > 0, "smitte i og utenfor huset");
	Last(k);
	Krev(!iso::Velg(k, g, fro ^ 99u).nye && iso::Sammenlign(k, g) == natt, "glemte valget etter lasting");
	g.folk[0].syk = {}; iso::Velg(k, g, fro); Krev(k.hus.empty(), "frisk familie fortsatt inne");
	g.folk[0].syk.tyngde = 25;
	Krev(iso::Velg(k, g, fro ^ 99u).stengte == 0 && iso::Sammenlign(k, g).valgt == natt.aapent, "åpent hus");
	for (const char* feil : {"2 0", "1 -1", "1 1 3 1 0", "1 2 8 1 1 8 1 2"})
	{
		std::istringstream s(feil); const auto foer = Lagre(k);
		Krev(!iso::Les(s, k) && Lagre(k) == foer, "ugyldig lagring");
	}
}

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; iso::Kobling k, fasit;
	int nye = 0, stengt = 0, ute = 0, syke = 0, lukket = 0, kontakter = 0, aapent = 0, valgt = 0, alle = 0, feber = 0;
	for (int d = 1; d <= dager; ++d)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		const uint32_t tall = uint32_t(fro) * 1664525u + uint32_t(d) * 1013904223u;
		const auto v = iso::Velg(k, g, tall);
		Krev(v == iso::Velg(fasit, g, tall) && Lagre(k) == Lagre(fasit), "ulik fortsettelse");
		nye += v.nye; stengt += v.stengte; ute += v.utenHus;
		for (int t = 0; t < DOGN; ++t)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100);
			if (t == DOGN - 1)
			{
				const auto n = iso::Sammenlign(k, g);
				Krev(n == iso::Sammenlign(fasit, g) && n.alle <= n.valgt && n.valgt <= n.aapent, "sammenligningen");
				syke += n.syke; lukket += n.stengte; kontakter += n.faerreKontakter;
				aapent += n.aapent; valgt += n.valgt; alle += n.alle;
			}
			g.Tikk(); uten.Tikk(); g.hendelser.clear(); uten.hendelser.clear();
		}
		for (const auto& f : g.folk) feber += f.syk.tyngde > 0 && !f.syk.dager;
		const auto s = g.Lagre();
		Krev(s == uten.Lagre(), "ulik bygd med og uten kobling");
		if (d == dager / 2) { Krev(g.Last(s), "lasting av bygda"); Last(k); }
	}
	std::cout << fro << ',' << dager << ',' << feber << ',' << syke << ',' << ute << ',' << nye << ',' << stengt << ','
		<< lukket << ',' << kontakter << ',' << aapent << ',' << valgt << ',' << alle << '\n';
}

int main(int argc, char** argv)
{
	try
	{
		const auto start = Klokke::now();
		int fro = 1;
		if (argc > 1)
		{
			std::string_view s(argv[1]); const auto r = std::from_chars(s.data(), s.data() + s.size(), fro);
			Krev(argc == 2 && r.ec == std::errc{} && r.ptr == s.data() + s.size() && fro > 0, "oppgi ett positivt frø for to år");
		}
		Kort();
		std::cout << "fro,dager,nyFeber,sykedogn,utenHus,valg,stengt,stengteDogn,faerreKontakter,aapent100,valgt100,alle100\n";
		Spill(fro, argc > 1 ? 8 * AARSDAGER : 3, start + std::chrono::seconds(argc > 1 ? 90 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
