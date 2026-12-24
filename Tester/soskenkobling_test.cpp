#include "../Source/Gardsspill/Kjerne/Soskenkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Last(sosken::Kobling& k)
{
	const auto foer = k;
	std::stringstream s; sosken::Skriv(s, k); k = {};
	Krev(sosken::Les(s, k) && k == foer, "lasting av søsken");
}

static void Kort()
{
	Bygd g; g.tikk = DOGN; g.folk.resize(6);
	for (int i = 0; i < 6; ++i) g.folk[i].id = i + 1;
	g.folk[0].mor = g.folk[1].mor = g.folk[2].mor = 10;
	g.folk[0].far = g.folk[1].far = 11; g.folk[2].far = 12;
	g.folk[3].far = 12; // en kjent forelder. Person 5 og 6 har ingen kjente
	g.ferder.emplace_back().folk.push_back(g.folk[1]); g.folk.erase(g.folk.begin() + 1);
	Hendelse h{}; h.slag = Hendelse::Krangel; h.folk = 1; h.med = 3; g.hendelser.push_back(h);
	h.med = 5; g.hendelser.push_back(h);
	sosken::Kobling k; sosken::Tikk(k, g); sosken::Tikk(k, g);
	Krev(k.sist == sosken::Opptelling{6, 4, 4, 2, 1} && k.pardogn == 4, "hele, halve, ukjente eller reisende");
	Krev(k.krangler == 2 && k.mellomSosken == 1 && k.mellomHalve == 1, "dobbel eller manglende krangel");
	Last(k);
	g.hendelser.clear(); g.tikk += DOGN; g.ferder.clear(); sosken::Tikk(k, g);
	Krev(k.sist.medSosken == 3 && k.medSosken.size() == 4 && k.pardogn == 6, "søsken som har dratt");
	for (const char* feil : {"2 0", "1 3", "1 1 1 2 0 0 0 0 0 0 0 0 0", "1 1 0 0 0 0 0 0 0 0 0 0 2 1 0 1 0"})
	{
		std::istringstream s(feil); const auto foer = k;
		Krev(!sosken::Les(s, k) && k == foer, "ugyldig lagring");
	}
}

static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd g, uten; g.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; sosken::Kobling k, fasit;
	g.hendelser.clear(); uten.hendelser.clear();
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		for (int t = 0; t < DOGN; ++t)
		{
			p.Tikk(g, 100); q.Tikk(uten, 100); g.Tikk(); uten.Tikk();
			sosken::Tikk(k, g); sosken::Tikk(fasit, g);
			g.hendelser.clear(); uten.hendelser.clear();
		}
		const auto s = g.Lagre();
		Krev(s == uten.Lagre() && k == fasit, "ulik bygd eller kobling");
		if (dag == dager / 2) { Krev(g.Last(s), "lasting av bygda"); Last(k); }
	}
	const auto& s = k.sist;
	std::cout << fro << ',' << dager << ',' << s.folk << ',' << s.medSosken << ',' << s.par << ',' << s.halve << ',' << s.uvisse << ','
		<< k.sett.size() << ',' << k.medSosken.size() << ',' << k.pardogn << ',' << k.krangler << ',' << k.mellomSosken << ',' << k.mellomHalve << ',' << k.ukjente << '\n';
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
			Krev(argc == 2 && r.ec == std::errc{} && r.ptr == s.data() + s.size() && fro > 0, "oppgi ett positivt frø for tre år");
		}
		Kort();
		std::cout << "fro,dager,folk,medSosken,par,halve,uvisse,sett,noenGangSosken,pardogn,krangler,mellomSosken,mellomHalve,ukjente\n";
		Spill(fro, argc > 1 ? 12 * AARSDAGER : 3, start + std::chrono::seconds(argc > 1 ? 90 : 17));
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
