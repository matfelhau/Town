// skikkerkobling_test [antall frø] [første frø] [år]
#include "../Source/Gardsspill/Kjerne/Skikkerkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::skikkerkobling;
#define PROV(...) do { if (!(__VA_ARGS__)) throw std::runtime_error(#__VA_ARGS__); } while (false)

static Bok Last(const Bok& b)
{
	std::stringstream fil; Skriv(fil, b);
	Bok lest;
	PROV(Les(fil, lest) && lest == b);
	return lest;
}

static void Kontroll()
{
	Bygd g; g.NyDal(7);
	Bok b;
	g.tikk = DOGN - 1;
	g.krigsfolk.krig[2] = 1; g.krigsfolk.krig[3] = 1;
	g.savnede.emplace_back();
	PROV(Kveld(g, b) == Nytt{} && b.skikker.liste.empty());
	g.tikk += DOGN;
	g.graver.emplace_back(); g.graver.emplace_back();
	g.krigsfolk.krig.erase(2);
	PROV(Kveld(g, b) == Nytt{2, 1, false});
	PROV(Kveld(g, b) == Nytt{} && b.skikker.liste.size() == 2);
	for (int dag = 3; dag <= skikker::AAR; ++dag)
	{
		g.tikk = dag * DOGN - 1;
		g.folk[0].doegn.sulten = dag == skikker::AAR - 1 ? 1 : 0;
		PROV(Kveld(g, b).sultevinter == (dag == skikker::AAR));
		b = Last(b);
	}
	++g.tikk;
	PROV(Morgen(g, b).size() == 1 && Morgen(g, b).front().grunn == skikker::Hendelse::Sultevinter);
	g.tikk += DOGN;
	PROV(Morgen(g, b).size() == 1 && Morgen(g, b).front().grunn == skikker::Hendelse::Fred);
	Bok ny; g.tikk += DOGN - 1;
	PROV(!Kveld(g, ny).dode && ny.graver == 2);
	for (auto tekst : {"99 0 0 0", "1 -1 0 0", "1 1 0 2 3 3 1 0 0", "1 1 0 1"})
	{
		std::istringstream feil(tekst);
		const Bok kopi = b;
		PROV(!Les(feil, b) && b == kopi);
	}
}

static void Start(Bygd& g, int fro)
{
	g.NyVerden(fro, 41);
	const auto& baal = g.ting.at(g.Alle(Slag::Baal).at(0));
	for (int y = baal.y - 4; y <= baal.y + 4 && g.Alle(Slag::Tomt).empty(); ++y)
		for (int x = baal.x - 4; x <= baal.x + 4; ++x) if (g.Bygg(Slag::Hus, x, y) >= 0) break;
	const Jobb jobb[] = {Jobb::Fiske, Jobb::Hogg, Jobb::Bygg, Jobb::Gruve};
	int nr = 0;
	for (const auto& f : g.folk) if (!f.barn) g.GiJobb(f.id, jobb[nr++ % 4]);
}

static void Spill(int fro, int aar)
{
	Bygd g, uten; Start(g, fro); Start(uten, fro);
	Bok bok, lest;
	const int dager = skikker::AAR * aar;
	int sult = 0, dode = 0, fred = 0;
	for (int dag = 1; dag <= dager; ++dag)
	{
		if (dag > dager / 2) PROV(Morgen(g, bok) == Morgen(g, lest));
		for (int t = 1; t < DOGN; ++t) { g.Tikk(); uten.Tikk(); }
		const auto nytt = Kveld(g, bok);
		sult += nytt.sultevinter; dode += nytt.dode; fred += nytt.fred;
		if (dag > dager / 2) PROV(Kveld(g, lest) == nytt && bok == lest);
		PROV(bok.skikker.dag == dag && dode == int(g.graver.size()));
		if (dag % skikker::AAR == 0 || dag == dager / 2) PROV(g.Lagre() == uten.Lagre());
		if (dag == dager / 2) { lest = Last(bok); PROV(g.Last(g.Lagre())); }
		g.hendelser.clear(); uten.hendelser.clear();
		g.Tikk(); uten.Tikk();
	}
	PROV(g.Lagre() == uten.Lagre());
	std::cout << "Frø " << fro << " sultevintre " << sult << " dødsfall " << dode << " fred " << fred
		<< " skikker " << bok.skikker.liste.size();
	for (const auto& k : bok.skikker.liste)
		std::cout << " | " << skikker::REGLER[int(k.grunn)].navn << " dag " << (k.start - 1 + skikker::REGLER[int(k.grunn)].etter) % skikker::AAR + 1;
	std::cout << std::endl;
}

int main(int argc, char** argv)
{
	try
	{
		int n = argc > 1 ? std::stoi(argv[1]) : 10, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		int aar = argc > 3 ? std::stoi(argv[3]) : 2;
		if (n <= 0 || n > 1000 || fra < 1 || fra > 1000000 || aar < 1 || aar > 10) return 2;
		Kontroll();
		for (int i = 0; i < n; ++i) Spill(i + fra, aar);
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
