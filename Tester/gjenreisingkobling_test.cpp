#include "../Source/Gardsspill/Kjerne/Gjenreisingkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
namespace gr = gard::gjenreising;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Last(gr::Kobling& k)
{
	const auto foer = k;
	std::stringstream s; gr::Skriv(s, k); k = {};
	Krev(gr::Les(s, k) && k == foer, "lasting av gjenreising");
}

static void Kort()
{
	Bygd g; g.NyVerden(1, 5);
	gr::Kobling k;
	const auto r = gr::Morgen(k, g);
	Krev(!gr::StoreTap(r.naa) && r.tapt == 2 && r.etter.voksne == 2 && gr::StoreTap(r.etter), "tap fra fire voksne");
	// Sjekk mat og senger mot bygdas egen beregning i en egen prøvebygd.
	g.folk.resize(2); g.tikk += DOGN;
	Last(k);
	const auto n = gr::Morgen(k, g);
	Krev(n.naa.foerTapet == 4 && n.naa.manglerMat == r.etter.manglerMat && n.naa.utenTak == r.etter.utenTak &&
		gr::Haster(n.naa) == gr::Haster(r.etter), "ulikt etter tap og lasting");
	g.ferder.emplace_back().folk.push_back(g.folk.back()); g.folk.pop_back();
	Krev(gr::Morgen(k, g).naa.voksne == 2, "reise regnet som tap");
	const auto foer = k;
	for (const char* feil : {"2 1 1", "1 -1 1", "1 1 -1", "1 0 4", "1 1"})
	{
		std::istringstream s(feil); Krev(!gr::Les(s, k) && k == foer, "ugyldig lagring");
	}
}

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; gr::Kobling k, fasit;
	std::array<int, int(gr::Behov::Hender) + 1> faktiske{}, tenkte{}, vinter{};
	int maalt = 0, endret = 0, samtidig = 0, stoerst = 0;
	bool tap = false;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		const auto r = gr::Morgen(k, g), f = gr::Morgen(fasit, g);
		Krev(k == fasit && gr::Haster(r.naa) == gr::Haster(f.naa) && gr::Haster(r.etter) == gr::Haster(f.etter), "ulik fortsettelse");
		Krev(r.naa.manglerMat == std::max(0, g.MatPerDag() - g.Mat()) && r.naa.utenTak == std::max(0, int(g.folk.size()) - g.Sengene()), "dagens behov");
		if (k.flest) stoerst = std::max(stoerst, (k.flest - r.naa.voksne) * 100 / k.flest);
		if (!tap && gr::StoreTap(r.naa)) ++faktiske[int(gr::Haster(r.naa))];
		tap = gr::StoreTap(r.naa);
		if (r.tapt)
		{
			const auto& b = r.etter;
			Krev(gr::StoreTap(b) && b.utenTak <= r.naa.utenTak && b.manglerMat <= r.naa.manglerMat, "behov økte ved tap");
			const auto svar = gr::Haster(b);
			Krev(svar != gr::Behov::Ingen, "ingen råd ved stort tap");
			++maalt; ++tenkte[int(svar)];
			if (g.Tid() == Aarstid::Vinter) ++vinter[int(svar)];
			samtidig += (b.utenTak > 0) + (b.manglerMat > 0) + (b.manglerVed > 0) > 1;
			auto gammel = r.naa; gammel.voksne = b.voksne; gammel.foerTapet = b.foerTapet;
			endret += gr::Haster(gammel) != svar;
		}
		for (int t = 0; t < DOGN; ++t)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100); g.Tikk(); uten.Tikk();
			g.hendelser.clear(); uten.hendelser.clear();
		}
		const auto s = g.Lagre();
		Krev(s == uten.Lagre(), "ulik bygd med og uten kobling");
		if (dag == dager / 2) { Krev(g.Last(s), "lasting av bygda"); Last(k); }
	}
	std::cout << fro << ',' << dager << ',' << stoerst << ',' << maalt << ',' << endret << ',' << samtidig;
	for (const auto& rad : {faktiske, tenkte, vinter})
		for (const auto behov : {gr::Behov::Mat, gr::Behov::Tak, gr::Behov::Ved, gr::Behov::Hender}) std::cout << ',' << rad[int(behov)];
	std::cout << '\n';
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
		std::cout << "fro,dager,tapProsent,maalt,endret,samtidig,mat,tak,ved,hender,tenktMat,tenktTak,tenktVed,tenktHender,vinterMat,vinterTak,vinterVed,vinterHender\n";
		Spill(fro, argc > 1 ? 8 * AARSDAGER : 3, start + std::chrono::seconds(argc > 1 ? 90 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
