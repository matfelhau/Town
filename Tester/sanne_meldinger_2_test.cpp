// Les verden i samme tikk som meldingen. En taus kontroll skal heller ikke få en melding.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace gard;
static int sjekker = 0;
static void Krev(bool ok, const std::string& hva)
{
	++sjekker; if (!ok) throw std::runtime_error(hva);
}

static int Antall(const Bygd& g, const std::string& del)
{
	return int(std::count_if(g.hendelser.begin(), g.hendelser.end(), [&](const Hendelse& h) { return h.tekst.find(del) != std::string::npos; }));
}

static Bygd Grend()
{
	Bygd g; g.Start(60, 40); g.NyTing(Slag::Baal, 30, 20);
	const int l = g.NyTing(Slag::Lager, 24, 16, 3, 2); g.GiVarer(l, KAAL, 120); g.GiVarer(l, VED, 24);
	for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 28 + i, 23);
	g.fare = 0; return g;
}

static void Morgen(Bygd& g)
{
	g.hendelser.clear(); g.tikk = g.Dag() * DOGN - 1; g.Tikk();
}

static void Marked(bool bytte)
{
	Bygd g = Grend();
	const int a = g.NyTing(Slag::Hus, 18, 16, 4, 3), b = g.NyTing(Slag::Hus, 34, 16, 4, 3);
	for (int i = 0; i < 4; ++i) g.folk[i].partner = g.folk[i ^ 1].id;
	// To hus med overskudd av hver sin ting. To bytter teller fremdeles bare to husstander.
	g.marked.skap[a][0] = g.marked.laget[0] = 4;
	if (bytte) g.marked.skap[b][1] = g.marked.laget[1] = 4;
	Morgen(g);
	Krev(g.Markedsdag() && g.marked.dag == g.Dag() && marked::Gyldig(g.marked), "markedsdag og regnskap");
	Krev(g.marked.sist.size() == (bytte ? 2u : 0u), "antall bytter i bygda");
	Krev(Antall(g, "Market day") == int(bytte), "marked meldes én gang og bare ved bytte");
	if (bytte)
	{
		Krev(g.marked.skap.at(a)[1] >= 2 && g.marked.skap.at(b)[0] >= 2, "begge hus fikk varene");
		Krev(Antall(g, "Market day: 2 households traded 4 things") == 1, "husstander og ting");
	}
}

int main()
{
	try
	{
		Marked(false); Marked(true);
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
	std::cout << sjekker << " sjekker, 0 feil\n";
}
