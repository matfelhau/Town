// Meldinger prøves før neste tikk, mot lager, personer og det bygda vet om andre byer.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace gard;
using Fare = vinterfare::Slag;
static int sjekker = 0;
static void Krev(bool ok, const std::string& hva)
{
	++sjekker; if (!ok) throw std::runtime_error(hva);
}

static Bygd Grend(int folk = 4)
{
	Bygd g; g.Start(60, 40); g.NyTing(Slag::Baal, 30, 20);
	int l = g.NyTing(Slag::Lager, 24, 16, 3, 2);
	g.GiVarer(l, KAAL, 28); g.GiVarer(l, VED, 24);
	for (int n = 0; n < folk; ++n) g.NyFolk("F" + std::to_string(n), 28 + n, 23);
	g.fare = 0; return g;
}

// Isoler tidspunktet uten å la en hel dag gå mellom oppsett og melding.
static void VedTikk(Bygd& g, int tikk)
{
	g.hendelser.clear(); g.bynytt.clear(); g.tikk = tikk - 1; g.Tikk();
}

static int Antall(const Bygd& g, Hendelse::Slag slag, const std::string& tekst)
{
	return int(std::count_if(g.hendelser.begin(), g.hendelser.end(), [&](const Hendelse& h) {
		return h.slag == slag && h.tekst == tekst;
	}));
}

static void Mat()
{
	for (int n : {0, 1, 2})
	{
		auto g = Grend(6);
		for (int i = 0; i < n; ++i) g.GiJobb(g.folk[i].id, Jobb::Fiske);
		VedTikk(g, 5 * (DOGN / rasjon::TRYGT));
		const auto fiskere = std::count_if(g.folk.begin(), g.folk.end(), [](const Folk& f) { return f.jobb == Jobb::Fiske; });
		Krev(fiskere == n && g.Mat() < 6 * g.MatPerDag(), "oppsett for matvarsel");
		Krev(Antall(g, Hendelse::Nytt, "Nobody is making food") == int(fiskere == 0), "ingen skaffer mat");
		Krev(Antall(g, Hendelse::Nytt, "Only one person is making food") == int(fiskere == 1), "én skaffer mat");
	}
}

int main()
{
	try
	{
		Mat();
		std::cout << sjekker << " sjekker, 0 feil\n";
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
