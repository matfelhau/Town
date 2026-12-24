#include "../Source/Gardsspill/Kjerne/Leteaksjonkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
using namespace gard::leteaksjon;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Last(Sok& s)
{
	const auto foer = s;
	std::stringstream o; Skriv(o, s); s = {};
	Krev(Les(o, s) && s == foer, "lasting av søk");
}

static void Kort()
{
	Bygd g; g.NyVerden(1, 5);
	auto& mor = g.folk.at(0); auto& barn = g.folk.at(1);
	Sok s;
	Krev(!Start(s, g, mor.id, 0), "voksen godtatt som barn");
	barn.barn = true; barn.mor = mor.id;
	mor.plan.gjor = Gjor::Arbeid; mor.plan.jobb = Jobb::Hogg; mor.plan.begynt = true;
	for (auto& f : g.folk) { f.person.deler = false; f.person.kjente.clear(); f.pratet.clear(); }
	Krev(Start(s, g, barn.id, 3) && s.steder.size() >= 4, "start ved barn");
	g.tikk = NATT;
	Krev(Steg(s, g).rapport.pause, "mor alene i mørket");
	Last(s);
	auto& nabo = g.folk.at(2);
	nabo.plan.gjor = Gjor::Ingenting; nabo.pratet.insert(barn.id);
	const auto r = Steg(s, g);
	Krev(r.borte.size() == 2 && r.borte[0].id == mor.id && r.borte[0].forelder && r.borte[0].begynt &&
		r.borte[0].jobb == Jobb::Hogg && r.borte[1].kjenner && r.borte[1].id == nabo.id, "mor og kjent nabo");
	auto kopi = s; Last(s);
	Krev(Steg(s, g, true, true) == Steg(kopi, g, true, true) && s == Sok{} && kopi == s, "søk etter lasting");
	Krev(Start(s, g, barn.id, 0), "nytt søk");
	barn.barn = false;
	Krev(Steg(s, g).avbrutt && s == Sok{}, "barn ikke lenger med");
}

struct Tall
{
	std::set<int> personer;
	int dagerMedBarn = 0, startet = 0, funnet = 0, runder = 0, pause = 0, foreldre = 0, andre = 0, kjent = 0;
	int arbeid = 0, paaVei = 0, frakt = 0, skole = 0, sov = 0, ledig = 0, annet = 0;
	std::array<int, int(Jobb::Antall)> fag{};
	void Tell(const Runde& r, const Bygd& g)
	{
		++runder; pause += r.rapport.pause; funnet += r.rapport.funnet >= 0;
		Krev(!r.avbrutt && r.borte.size() == r.rapport.leter.size(), "ufullstendig runde");
		for (const auto& f : r.borte)
		{
			const auto i = std::find_if(g.folk.begin(), g.folk.end(), [&](const Folk& a) { return a.id == f.id; });
			Krev(i != g.folk.end() && !i->barn && !g.Sengeliggende(*i) && i->plan.gjor == f.gjor && i->plan.jobb == f.jobb, "feil leter");
			personer.insert(f.id);
			if (f.forelder) ++foreldre;
			else { ++andre; kjent += f.kjenner; }
			if ((f.gjor == Gjor::Arbeid && f.begynt) || (f.jobb == Jobb::Utforsk && (f.gjor == Gjor::Gaa || f.gjor == Gjor::Arbeid)))
			{
				++arbeid;
				if (f.jobb < Jobb::Antall) ++fag.at(int(f.jobb));
			}
			else if (f.gjor == Gjor::Arbeid) ++paaVei;
			else if (f.gjor == Gjor::Hent || f.gjor == Gjor::Lever) ++frakt;
			else if (f.gjor == Gjor::Skole) ++skole;
			else if (f.gjor == Gjor::Sov) ++sov;
			else if (f.gjor == Gjor::Ingenting) ++ledig;
			else ++annet;
		}
	}
};

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; Sok s, fasit; Tall tall;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		// Én tenkt leteaksjon per dag med barn. Hver fjerde legges til natten.
		const int start = dag % 4 ? NATT / 2 : NATT;
		for (int t = 0; t < DOGN; ++t)
		{
			if (t == start)
			{
				std::vector<int> barn;
				for (const auto& f : g.folk) if (f.barn) barn.push_back(f.id);
				if (!barn.empty())
				{
					++tall.dagerMedBarn;
					const int id = barn[(dag + size_t(fro)) % barn.size()];
					const uint32_t valg = uint32_t(fro) * 31u + dag * 7u;
					tall.startet += Start(s, g, id, valg);
					Start(fasit, g, id, valg);
					Krev(s == fasit, "ulik start");
				}
			}
			if (s.barn >= 0 && (t - start) % 100 == 0)
			{
				const auto r = Steg(s, g);
				Krev(r == Steg(fasit, g) && s == fasit, "ulik leterunde etter lasting");
				tall.Tell(r, g);
				if (s.runder == 1) Last(s);
			}
			p.Tikk(g, 100); q.Tikk(uten, 100); g.Tikk(); uten.Tikk();
			g.hendelser.clear(); uten.hendelser.clear();
		}
		Krev(s.barn < 0, "søket tok mer enn åtte runder");
		const auto lagret = g.Lagre();
		Krev(lagret == uten.Lagre(), "ulik bygd med og uten kobling");
		if (dag == dager / 2) { Krev(g.Last(lagret), "lasting av bygda"); Last(s); }
	}
	const auto& a = tall;
	Krev(a.funnet == a.startet, "ufullført søk");
	std::cout << fro << ',' << dager << ',' << a.dagerMedBarn << ',' << a.personer.size() << ',' << a.startet << ',' << a.runder << ',' << a.pause << ',' << a.foreldre << ',' << a.andre << ',' << a.kjent
		<< ',' << a.arbeid << ',' << a.paaVei << ',' << a.frakt << ',' << a.skole << ',' << a.sov << ',' << a.ledig << ',' << a.annet;
	for (int n : a.fag) std::cout << ',' << n;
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
		std::cout << "fro,dager,barn,personer,startet,runder,pause,foreldre,andre,kjent,arbeid,paaVei,frakt,skole,sov,ledig,annet,ingen,hogg,gruve,fiske,dyrk,bygg,baer,sank,skog,utforsk,smi,vakt,lege\n";
		Spill(fro, argc > 1 ? 8 * AARSDAGER : 2, start + std::chrono::seconds(argc > 1 ? 90 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
