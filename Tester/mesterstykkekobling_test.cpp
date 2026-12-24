// mesterstykkekobling_test [antall frø] [første frø] [år]
#include "../Source/Gardsspill/Kjerne/Mesterstykkekobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::mesterstykkekobling;
#define PROV(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

static void Fordel(Bygd& g)
{
	if (g.Dag() == 1)
		for (int y = 12; y <= 22 && g.Alle(Slag::Tomt).empty(); ++y)
			for (int x = 17; x <= 25; ++x) if (g.Bygg(Slag::Hus, x, y) >= 0) break;
	bool bygger = !g.Alle(Slag::Tomt).empty();
	const Jobb jobb[] = {Jobb::Fiske, Jobb::Hogg, bygger ? Jobb::Bygg : Jobb::Fiske,
		bygger && g.Antall(STEIN) < tall::HUS_STEIN ? Jobb::Gruve : Jobb::Sank};
	int nr = 0;
	for (const auto& f : g.folk) if (!f.barn)
	{
		Jobb j = jobb[nr++ % 4];
		if (f.jobb != j) g.GiJobb(f.id, j);
	}
}

static void Spill(int fro, int aar, long long& arbeid, long long& forsok, long long& verk)
{
	Bygd g, uten; g.NyDal(fro); uten.NyDal(fro);
	Bok bok, lest;
	Spor spor;
	const int dager = 4 * AARSDAGER * aar;
	std::set<int> mestere;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Fordel(g); Fordel(uten);
		for (int t = 0; t < DOGN; ++t)
		{
			Foer(g, spor);
			g.Tikk(); uten.Tikk();
			Etter(g, spor, bok, fro);
			if (dag > dager / 2) Etter(g, spor, lest, fro);
		}
		for (const auto& f : g.folk) for (int n : f.person.ferdighet) if (n >= person::MESTER) mestere.insert(f.id);
		const Bok kopi = bok;
		Etter(g, spor, bok, fro);
		PROV(kopi == bok && bok.sist == g.tikk);
		if (dag > dager / 2) PROV(lest == bok);
		PROV(g.Lagre() == uten.Lagre());
		g.hendelser.clear(); uten.hendelser.clear();
		if (dag == dager / 2)
		{
			std::stringstream fil;
			Skriv(fil, bok);
			PROV(Les(fil, lest) && lest == bok);
			PROV(g.Last(g.Lagre()));
		}
	}
	for (int nr = 1; nr <= int(bok.samling.verk.size()); ++nr)
	{
		const int id = mesterstykke::Eier(bok.samling, nr);
		PROV(id == mesterstykke::LAGER || g.Finn(id));
	}
	PROV(bok.ferdig > 0 && bok.forsoek <= bok.ferdig);
	std::cout << "Frø " << fro << " mestere " << mestere.size() << " arbeid " << bok.ferdig
		<< " forsøk " << bok.forsoek << " verk " << bok.samling.verk.size() << std::endl;
	arbeid += bok.ferdig; forsok += bok.forsoek; verk += static_cast<long long>(bok.samling.verk.size());
}

int main(int argc, char** argv)
{
	try
	{
		int n = argc > 1 ? std::stoi(argv[1]) : 10, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		int aar = argc > 3 ? std::stoi(argv[3]) : 2;
		if (n <= 0 || n > 1000 || fra < 1 || fra > 1000000 || aar < 1 || aar > 10) return 2;
		Bok b; std::istringstream feil("99 0 0 0"), kortFil("1 1 0");
		PROV(!Les(feil, b) && !Les(kortFil, b));
		long long arbeid = 0, forsok = 0, verk = 0;
		for (int i = 0; i < n; ++i) Spill(i + fra, aar, arbeid, forsok, verk);
		if (aar == 10 && n == 10 && fra == 1) PROV(forsok > 0);
		std::cout << "Arbeid " << arbeid << ", forsøk " << forsok << ", verk " << verk << '\n';
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
