#include "../Source/Gardsspill/Kjerne/Bestandkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <set>
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
namespace best = gard::bestand;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Last(best::Kobling& k)
{
	const auto foer = k;
	std::stringstream s; best::Skriv(s, k); k = {};
	Krev(best::Les(s, k) && k == foer, "lasting av bestand");
}

static void Kort()
{
	Bygd g; g.Start(24, 17);
	const int vann = 8 * g.B + 11;
	g.vann[vann] = g.vann[vann + 1] = g.vann[vann - 6] = 1;
	g.NyTing(Slag::Baal, 8, 8);
	auto& f = g.folk.emplace_back(); f.id = 7;
	f.plan.gjor = Gjor::Arbeid; f.plan.jobb = Jobb::Fiske; f.plan.begynt = true;
	f.plan.rute = vann - 1; f.plan.antall = 50;
	const auto foer = best::Se(g); best::Kobling k;
	Krev(best::Trekk(k, g, foer).empty() && k.fisk.empty(), "uferdig kast");
	f.plan = {}; g.laget[FISK] += 50; g.teller.kjopt[FISK] += 50;
	Krev(best::Trekk(k, g, foer).empty() && k.fisk.empty(), "kjøp regnet som fangst");
	g.laget[FISK] += 50;
	const auto r = best::Trekk(k, g, foer);
	Krev(r.size() == 1 && r[0].omraade == vann && r[0].tatt == 48 && !r[0].igjen, "tomt fiskevann");
	k.fisk[vann - 6] = 0; Last(k);
	const auto tomt = best::Avstand(k, g);
	Krev(tomt.strand == 2 && tomt.medFisk > 2, "omvei ved tomt vann");
	best::Daggry(k, g);
	Krev(k.fisk.at(vann) == 1 && k.fisk.at(vann + 1) == 47 && k.fisk.at(vann - 6) == 0, "flytting bare gjennom vann");
	best::Daggry(k, g);
	Krev(k.fisk.at(vann) == 4 && !k.fisk.count(vann + 1), "tilvekst");
	const auto vei = best::Avstand(k, g);
	Krev(vei.strand == 2 && vei.medFisk == 2, "gangvei fra bålet");
	for (const char* feil : {"2 0", "1 -1", "1 1 -1 8", "1 1 1 -1", "1 1 1 48", "1 2 1 1 1 2", "1 1 8"})
	{
		const auto kopi = k; std::istringstream inn(feil);
		Krev(!best::Les(inn, k) && k == kopi, "ugyldig lagring");
	}
}

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; best::Kobling k, fasit;
	int foerste = -1, tom = 0, mangel = 0, fanger = 0, beholdt = 0, lenger = 0, stengt = 0;
	std::set<int> steder;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		for (int t = 0; t < DOGN; ++t)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100); const auto foer = best::Se(g);
			g.Tikk(); uten.Tikk();
			best::Trekk(fasit, g, foer);
			for (const auto& f : best::Trekk(k, g, foer))
			{
				steder.insert(f.omraade);
				if (foerste < 0) foerste = f.omraade;
				if (!tom && !f.igjen && f.omraade == foerste) tom = dag;
				if (!mangel && f.tatt < f.onsket) mangel = dag;
				fanger += f.onsket; beholdt += f.tatt;
			}
			g.hendelser.clear(); uten.hendelser.clear();
		}
		Krev(fanger == g.laget[FISK] - g.teller.kjopt[FISK], "fangst og regnskap stemmer ikke");
		const auto vei = best::Avstand(k, g); lenger += vei.medFisk > vei.strand; stengt += vei.strand >= 0 && vei.medFisk < 0;
		if (dag % (4 * AARSDAGER) == 0 || dag == dager)
			std::cout << fro << ',' << dag << ',' << steder.size() << ',' << tom << ',' << mangel << ',' << fanger << ',' << beholdt
				<< ',' << vei.strand << ',' << vei.medFisk << ',' << lenger << ',' << stengt << '\n';
		best::Daggry(k, g); best::Daggry(fasit, g);
		Krev(k == fasit, "ulik fortsettelse");
		const auto fil = g.Lagre(); Krev(fil == uten.Lagre(), "ulik bygd med og uten kobling");
		if (dag == dager / 2) { Krev(g.Last(fil), "lasting av bygda"); Last(k); }
	}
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
			Krev((argc == 2 || (argc == 3 && std::string_view(argv[2]) == "2")) && r.ec == std::errc{} && r.ptr == s.data() + s.size() && fro > 0, "oppgi frø for fem år, legg til 2 for to år");
		}
		Kort();
		std::cout << "fro,dag,steder,tomDag,mangelDag,fangst,tatt,strand,medFisk,lenger,stengt\n";
		Spill(fro, argc > 1 ? (argc == 3 ? 8 : 20) * AARSDAGER : 3, start + std::chrono::seconds(argc > 1 ? 110 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
