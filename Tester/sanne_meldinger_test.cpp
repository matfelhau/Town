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

static void Ved()
{
	for (bool nok : {false, true})
	{
		auto g = Grend();
		const int trengs = g.Vinterdager() * g.VedPerNatt() * 4;
		if (nok) for (int n = 0; n * tall::GIR_VED < trengs; ++n) g.NyTing(Slag::Tre, 12 + n % 35, 4 + n / 35);
		VedTikk(g, AARSDAGER * DOGN + 2 * (DOGN / rasjon::TRYGT));
		int ved = 0;
		for (const auto& [id, t] : g.ting) if (t.slag == Slag::Tre) ved += tall::GIR_VED;
		Krev((ved >= trengs) == nok && g.Alle(Slag::Skogvokterhytte).empty(), "oppsett for skog");
		Krev(Antall(g, Hendelse::Nytt, "The forest is running out. Build a forester's hut") == int(ved < trengs), "ved til fire vintre");
	}
	auto g = Grend();
	const int id = g.folk.front().id;
	g.folk.front().doegn.kald = g.folk.front().frost = tall::KALD_NATT;
	VedTikk(g, 10 * DOGN);
	const Folk& f = *g.Finn(id);
	Krev(f.kulde == 1 && f.liv.kulde == livslop::VARSLET, "første kalde natt");
	Krev(Antall(g, Hendelse::Varsel, f.navn + " is weak from the cold. Firewood will help") == 1, "råd om ved");
}

static void Feber()
{
	using T = sykdom::Trinn;
	auto g = Grend();
	const int id = g.folk[1].id;
	const auto prov = [&](T trinn, const char* tekst)
	{
		g.hendelser.clear();
		Krev(Juks::Feber(g, id, trinn), "kunne ikke endre feber");
		const auto& f = *g.Finn(id);
		Krev(sykdom::Trinnet(f.syk) == trinn && g.hendelser.size() == 1, "feil febertrinn eller antall meldinger");
		const auto& h = g.hendelser.front();
		Krev(h.folk == f.id && h.navn == f.navn && h.slag == Hendelse::Nytt && h.tekst == f.navn + tekst, "feil sykdomsmelding om " + f.navn);
	};
	prov(T::Feber, " has a fever");
	prov(T::Verre, " is very ill");
	prov(T::Kritisk, " is dying of fever. A healer, warmth and food can still help");
	prov(T::Verre, " is getting better");
	prov(T::Frisk, " is well again");

	// Også den ordinære morgenmeldingen, etter en natt med hvile.
	auto& s = g.Finn(id)->syk;
	s.tyngde = 1; s.dager = 1;
	Krev(sykdom::Trinnet(s) == T::Feber, "feberen skulle fortsatt være der før daggry");
	VedTikk(g, DOGN);
	const auto& frisk = *g.Finn(id);
	Krev(frisk.syk.tyngde == 0 && frisk.syk.immun >= g.Dag(), "sykdommen skulle ha gått over");
	Krev(Antall(g, Hendelse::Nytt, frisk.navn + " is well again") == 1, "mangler melding om bedring");
}

static void Farer()
{
	auto g = Grend();
	const int dag = 7 * AARSDAGER + 1; // første vinterdag i år to
	const int morgen = (dag - 1) * DOGN;
	g.farer.f[int(Fare::Storm)] = {dag + 1, dag + 1};
	g.farer.f[int(Fare::Rotter)] = {dag + 1, dag + 1};
	g.farer.f[int(Fare::Brann)] = {dag, dag};
	VedTikk(g, morgen);
	Krev(!g.Storm() && g.farer.f[int(Fare::Storm)].fra == g.Dag() + 1, "stormen skal komme i morgen");
	Krev(Antall(g, Hendelse::Varsel, "A snowstorm comes tomorrow. No outdoor work that day") == 1, "stormvarsel");
	Krev(g.farer.f[int(Fare::Rotter)].fra == g.Dag() + 1 && !g.Alle(Slag::Lager).empty(), "rotter ved lageret");
	Krev(Antall(g, Hendelse::Varsel, "Rats are near the storage. Couriers can keep them away") == 1, "rottevarsel");
	VedTikk(g, morgen + vinterfare::ROYK);
	Krev(g.Brannlager() >= 0 && g.farer.f[int(Fare::Brann)].fra == g.Dag(), "brann i dag");
	Krev(Antall(g, Hendelse::Varsel, "Someone smells smoke by the storage. Guards and couriers can put it out") == 1, "røykvarsel");
	for (bool brann : {true, false})
	{
		if (!brann) { VedTikk(g, morgen + DOGN); Krev(g.Storm(), "den varslede stormen uteble"); }
		const int mat = g.Mat(), ved = g.Antall(VED);
		VedTikk(g, morgen + (brann ? 0 : DOGN) + vinterfare::SKJER);
		const int tapt = mat - g.Mat(), brent = ved - g.Antall(VED);
		Krev(tapt > 0 && (brann ? brent > 0 : brent == 0), "manglende tap i prøven");
		const auto antall = std::to_string(tapt);
		const auto tekst = brann ? "A fire in the storage took " + antall + " food and " + std::to_string(brent) + " wood"
			: "Rats ate " + antall + " food last night";
		Krev(Antall(g, Hendelse::Nytt, tekst) == 1, "lageret viser " + tekst);
		for (const auto& h : g.hendelser) if (h.tekst == tekst) Krev(h.tall == tapt, "annet mattap i hendelsen");
	}
	VedTikk(g, morgen + 2 * DOGN);
	Krev(!g.Storm() && Antall(g, Hendelse::Nytt, "The snowstorm is over") == 1, "stormen er over");
}

static void Naboer()
{
	Bygd g; g.NyVerden(1, 41);
	const int by = Juks::NaermesteBy(g);
	Krev(by >= 0 && !g.utland.vet.at(by).sett, "trenger ukjent by");
	g.bynytt.clear();
	const auto navn = g.utland.byer.at(by).navn;
	Krev(Juks::FinnBy(g) >= 0 && g.utland.vet.at(by).sett, "byen er ikke kjent");
	const auto nyhet = [&](nabo::Nyhet::Slag slag, const std::string& tekst)
	{
		const auto gjelder = [slag](const byskjerm::Linje& n) { return n.slag == slag; };
		Krev(std::count_if(g.bynytt.begin(), g.bynytt.end(), gjelder) == 1, "ventet én bymelding: " + tekst);
		const auto& n = *std::find_if(g.bynytt.begin(), g.bynytt.end(), gjelder);
		Krev(n.by == by && n.dag == g.Dag() && n.slag == slag && n.ord == tekst, "feil bymelding: " + n.ord);
	};
	nyhet(nabo::Nyhet::Funnet, "We found " + navn);
	g.bynytt.clear(); Juks::FinnBy(g);
	Krev(g.bynytt.empty(), "fant samme by to ganger");
	Juks::Ta(g, KAAL, 100);
	const int mat = g.Mat();
	Krev(Juks::Besok(g, nabo::Aerend::Hjelp, 1) == by && g.Mat() > mat, "ingen mat fra naboen");
	nyhet(nabo::Nyhet::Hjelper, navn + " heard we were hungry and sent " + std::to_string(g.Mat() - mat) + " food");
}

int main()
{
	try
	{
		Mat(); Ved(); Feber(); Farer(); Naboer();
		std::cout << sjekker << " sjekker, 0 feil\n";
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
