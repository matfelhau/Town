// C83. Kjør med «krav» for å gjøre kjente feil røde. En rettet feil passerer i begge moduser.
// clang++ -std=c++20 -O2 -pthread Tester/feiljakt_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/feiljakt
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace gard;

static int kjente = 0;
static void Krev(bool ok, const char* hva) { if (!ok) { std::fprintf(stderr, "Uventet feil: %s\n", hva); std::exit(1); } }
static void Kjent(bool ok, const char* hva) { if (!ok) ++kjente; std::printf("%s: %s\n", ok ? "OK" : "KJENT FEIL", hva); }
static void Lagre(const Bygd& g)
{
	Bygd h; const auto s = g.Lagre(); Krev(h.Last(s) && h.Lagre() == s, "lagring og lasting");
	for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(h, Vare(v)) == 0, "vareregnskap etter lasting");
}
static int Skole(Bygd& g)
{
	for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) if (int id = Juks::Sett(g, Slag::Skole, x, y); id >= 0) return id;
	Krev(false, "plass til skole"); return -1;
}
static int Elev(Bygd& g, int forelder)
{
	const int id = Juks::NyttBarn(g, forelder, 20, 17); Krev(id >= 0, "barn"); Juks::Eldre(g, id, skole::SKOLE_FRA);
	Krev(g.VelgDag(id, skole::Vil::Skole), "skolevalg"); return id;
}
static void ToKlasser()
{
	Bygd g; g.NyDal(1); const int a = Skole(g), b = Skole(g), x = g.folk[0].id, y = g.folk[1].id;
	Krev(g.VelgLaerer(a, x) && g.VelgLaerer(b, y), "to lærere");
	for (int i = 0; i <= skole::PLASSER; ++i) Elev(g, x);
	Krev(int(g.Elever(a).size()) == skole::PLASSER && g.Elever(b).size() == 1, "fordeling før byttet");
	g.VelgLaerer(a, y);
	const int n = int(g.Elever(a).size()), m = int(g.Elever(b).size());
	std::printf("Elever etter bytte: %d og %d\n", n, m);
	Kjent(n <= skole::PLASSER && m <= skole::PLASSER, "maks åtte i hver klasse");
	Lagre(g);
}
static void NyLaerer()
{
	Bygd g; g.NyDal(1); const int a = Skole(g), x = g.folk[0].id, y = g.folk[1].id;
	Krev(g.VelgLaerer(a, x), "første lærer"); const int barn = Elev(g, y);
	Krev(g.Elever(a).size() == 1 && Juks::Do(g, x, person::Dodsfall::Sykdom), "læreren dør");
	Krev(g.VelgLaerer(a, y) && g.VelgDag(barn, skole::Vil::Skole), "ny lærer og nytt valg");
	Kjent(g.Finn(barn)->skoledag.hos == y && g.Elever(a).size() == 1, "barnet kommer til ny lærer samme dag");
	Lagre(g);
}
static int EtterDodsfall(int dag)
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, 1, 0);
	for (int i = 0; i < dag * DOGN - 1; ++i) g.Tikk();
	const int foer = g.aand.konto.poeng;
	Krev(Juks::Do(g, g.folk.front().id, person::Dodsfall::Angrep), "dødsfall før soloppgang");
	Lagre(g); g.Tikk(); return g.aand.konto.poeng - foer;
}
int main(int argc, char** argv)
{
	ToKlasser(); NyLaerer();
	const int en = EtterDodsfall(1), to = EtterDodsfall(2);
	std::printf("Innflytelse etter dødsfall dag 1 og 2: %d og %d\n", en, to);
	Krev(to == 0, "kontroll på dag to"); Kjent(en == 0, "ingen poeng etter dødsfall første døgn");
	return argc > 1 && std::string(argv[1]) == "krav" && kjente ? 1 : 0;
}
