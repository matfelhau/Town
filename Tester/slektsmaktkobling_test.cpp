#include "../Source/Gardsspill/Kjerne/Slektsmaktkobling.h"
#include "../Source/Gardsspill/Kjerne/Slektsbok.h"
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
namespace sm = gard::slektsmakt;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Last(sm::Kobling& k)
{
	const auto foer = k;
	std::stringstream s; sm::Skriv(s, k); k = {};
	Krev(sm::Les(s, k) && k == foer, "lasting av jobber");
}

static void Kort()
{
	Bygd g; g.NyVerden(1, 5);
	for (auto& f : g.folk) { f.mor = f.far = f.partner = -1; f.barn = false; }
	auto& a = g.folk.at(0); auto& b = g.folk.at(1);
	a.partner = b.id; b.partner = a.id;
	const int hus = g.NyTing(Slag::Hus, 1, 1);
	slekt::Bok bok; bok.Start(g);
	sm::Kobling k;
	a.plan.gjor = Gjor::Arbeid; a.plan.begynt = true; a.plan.jobb = Jobb::Sank;
	const auto foer = sm::Foer(g); sm::Etter(k, g, foer);
	a.plan = {}; a.kurv = 1; sm::Etter(k, g, foer);
	Krev(k.jobber.empty(), "uferdig arbeid");
	a.kurv = 0; sm::Etter(k, g, foer); Last(k);
	const auto s = sm::Tell(k, g, bok);
	const auto& familie = s.at(std::min(a.id, b.id));
	Krev(g.Hjem(a) == hus && g.Hjem(b) == hus && familie.folk == 2 && familie.hus == 1 && familie.arbeid == 1, "par i samme hus");
	g.ferder.emplace_back().folk.push_back(g.folk.back()); g.folk.pop_back();
	Krev(sm::Tell(k, g, bok) == s, "reisen endret slekten");
	for (const char* feil : {"2 0", "1 -1", "1 1 -1 8", "1 1 1 0", "1 1 1 1000001", "1 2 1 1 1 2", "1 1 8"})
	{
		const auto kopi = k; std::istringstream inn(feil);
		Krev(!sm::Les(inn, k) && k == kopi, "ugyldig lagring");
	}
}

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; sm::Kobling k, fasit; slekt::Bok bok, ubrutt; bok.Start(g); ubrutt.Start(g);
	std::map<int, int> grunnlegger;
	for (size_t i = 0; i < g.folk.size(); ++i) grunnlegger[g.folk[i].id] = int(i) + 1;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		for (int t = 0; t < DOGN; ++t)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100); const auto foer = sm::Foer(g);
			g.Tikk(); uten.Tikk();
			sm::Etter(k, g, foer); sm::Etter(fasit, g, foer); bok.Folg(g); ubrutt.Folg(g);
			g.hendelser.clear(); uten.hendelser.clear();
		}
		const auto s = sm::Tell(k, g, bok);
		Krev(fasit == k && s == sm::Tell(fasit, g, ubrutt), "ulik fortsettelse");
		const auto fil = g.Lagre(); Krev(fil == uten.Lagre(), "ulik bygd med og uten kobling");
		if (dag == dager / 2)
		{
			const auto bokfil = bok.Lagre(); bok = {};
			Krev(g.Last(fil) && bok.Last(bokfil, g), "lasting av bygd og bok"); Last(k);
		}
		int folk = 0, hus = 0, arbeid = 0, jobb = 0, sum = 0; std::set<int> hjem;
		for (const auto& [id, a] : s) { folk += a.folk; hus += a.hus; arbeid += a.arbeid; }
		const auto alle = slekt::Bosatte(g);
		for (const auto* f : alle)
		{
			if (const int h = g.Hjem(*f); h >= 0) hjem.insert(h);
			if (auto i = k.jobber.find(f->id); i != k.jobber.end()) jobb += i->second;
		}
		Krev(folk == int(alle.size()) && hus == int(hjem.size()) && arbeid == jobb, "tapt eller telt dobbelt");
		const auto r = sm::Regn(s);
		for (const auto& a : r) sum += a.andel;
		Krev(!r.empty() && sum == sm::SUM, "ulik sum");
		auto utenJobb = s; for (auto& [id, slekt] : utenJobb) slekt.arbeid = 0;
		const auto passiv = sm::Regn(utenJobb);
		const auto& v = r.front(); const auto& a = s.at(v.id);
		std::cout << fro << ',' << dag << ',' << s.size() << ',' << folk << ',' << hus << ',' << arbeid << ',' << v.id << ','
			<< v.andel << ',' << (r.size() > 1 && v.andel == r[1].andel) << ',' << a.folk << ',' << a.hus << ',' << a.arbeid << ','
			<< (grunnlegger.count(v.id) ? grunnlegger.at(v.id) : 0) << ',' << passiv.front().id << ',' << (passiv.size() > 1 && passiv[0].andel == passiv[1].andel) << '\n';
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
			Krev(argc == 2 && r.ec == std::errc{} && r.ptr == s.data() + s.size() && fro > 0, "oppgi ett positivt frø for to år");
		}
		Kort();
		std::cout << "fro,dag,slekter,folk,hus,arbeid,stamfar,andel,delt,lederFolk,lederHus,lederJobber,startplass,utenJobb,deltUtenJobb\n";
		Spill(fro, argc > 1 ? 8 * AARSDAGER : 3, start + std::chrono::seconds(argc > 1 ? 90 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
