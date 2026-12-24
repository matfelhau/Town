// Prøver de navngitte delene i lagringen, se Deler.h: at et nytt system går fram og tilbake, og at ukjente, nyere, doble og skadede deler avvises.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Deler.h"
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b)) { ++feil; printf("  FEIL: %s\n", s); } } while (0)

static int verdi = 0, ord = 0; static bool har = true;
static std::vector<Del> Prove(int versjon)
{
	return {{"FEBER", versjon, [](const Bygd&) { return har; }, [](const Bygd&, std::ostream& o) { o << verdi; }, [](Bygd&, std::istream& i, int) { return bool(i >> verdi); }},
		{"SKOLE", 2, [](const Bygd&) { return true; }, [](const Bygd&, std::ostream& o) { o << "9 " << ord << ' '; }, [](Bygd&, std::istream& i, int v) { int n = 9; if (v >= 2) i >> n; return n == 9 && i >> ord; }}};
}
static bool Les(const std::string& s, const std::vector<Del>& d, std::string& neste) { Bygd g; std::istringstream i(s); std::string m; i >> m; return m == "DEL" && Deler::Les(g, i, neste, d) && !i.fail(); }

int main()
{
	Bygd g; g.NyVerden(7, 41); std::string m; const auto d = Prove(1);
	verdi = 41; ord = 5; const std::string s = Deler::Skriv(g, d); verdi = ord = 0; KREV(s == "DEL FEBER 1 2 41 DEL SKOLE 2 4 9 5  ", "delene skrives med navn, versjon og lengde"); KREV(Les(s + "SUM", d, m) && verdi == 41 && ord == 5 && m == "SUM", "delene går fram og tilbake, og neste ord følger med");
	har = false; verdi = 3; KREV(Les(Deler::Skriv(g, d) + "SUM", d, m) && verdi == 3, "en del som ikke er med, røres ikke"); har = true;
	KREV(Les("DEL SKOLE 1 1 8 SUM", d, m) && ord == 8, "en eldre versjon leses på den gamle måten"); KREV(Les("DEL SKOLE 1 1 6 DEL FEBER 1 1 2 SUM", d, m) && ord == 6 && verdi == 2, "rekkefølgen i filen er fri");
	for (const char* q : {"DEL ULVER 1 1 4 SUM", "DEL FEBER 2 1 4 SUM", "DEL FEBER 1 1 4 DEL FEBER 1 1 4 SUM", "DEL FEBER 1 3 4 5 SUM", "DEL FEBER 1 0  SUM", "DEL FEBER 1 99 4 SUM", "DEL FEBER 1 -1 4 SUM", "DEL FEBER 0 1 4 SUM", "DEL FEBER 1 1 x SUM", "DEL"}) KREV(!Les(q, d, m), q);
	std::set<std::string> navn; for (const Del& e : Deler::Alle()) { KREV(navn.insert(e.navn).second && e.versjon > 0 && std::string(e.navn).find(' ') == std::string::npos && std::string(e.navn) != "DEL", "navnene i tabellen er ulike og uten mellomrom"); }
	const std::string l = g.Lagre(); Bygd n; KREV(l.find(" DEL KRIG 1 ") != std::string::npos && n.Last(l) && n.Lagre() == l, "en hel bygd går fram og tilbake");
	printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
