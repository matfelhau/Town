#include "Innflytter.h"
#include "Person.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::innflytter
{
constexpr int UTGAVE = 1, HVILE = person::AAR; // dager mellom hver fra samme by
constexpr int MINST = 6, SUR = -20;            // så mange voksne må byen ha, og er tilliten så lav, blir folk der de er
constexpr size_t FLEST = 1 << 16;
static constexpr struct { int vekt; const char* foer; const char* etter; const char* kort; Bagasje med; } GRUNNENE[] = { // teksten før og etter navnet på byen, setningen på personkortet, og det de har med (0 mat, 1 ved, 2 stein)
	{50, " moved here from ", " to be near a friend", "Came to be near a friend.", {0, 4}},
	{30, " moved here from ", ", trusting our alliance", "Came because the towns are allies.", {0, 6}},
	{25, " moved here from ", ", where every bed was taken", "Left because every bed was taken.", {0, 2}},
	{15, " moved here from ", " to find work in a bigger town", "Came to find work in a bigger town.", {1, 4}},
	{ 8, " moved here from ", " to see something new", "Came to see something new.", {0, 3}}
};
static_assert(sizeof(GRUNNENE) / sizeof(GRUNNENE[0]) == size_t(Hvorfor::Antall));

bool Kan(const Tilstand& t, const By& b, int dag)
{
	const auto i = t.sist.find(b.nr); return b.kjenner && !b.uvenn && b.hat == 0 && b.tillit > SUR && b.voksne >= MINST && (i == t.sist.end() || dag - i->second >= HVILE);
}

std::vector<Hvorfor> Grunner(const By& b, int vaare)
{
	std::vector<Hvorfor> g; if (b.venn) g.push_back(Hvorfor::Venn); if (b.alliert) g.push_back(Hvorfor::Alliert); if (b.folk > b.senger) g.push_back(Hvorfor::Trangt); if (vaare > b.folk) g.push_back(Hvorfor::Arbeid);
	g.push_back(Hvorfor::Eventyr); return g;
}

Valg Velg(const Tilstand& t, const std::vector<By>& byer, int vaare, int dag, uint32_t slump)
{
	std::vector<std::pair<Valg, int>> alle; int sum = 0;
	for (const By& b : byer) if (Kan(t, b, dag)) for (const Hvorfor g : Grunner(b, vaare)) { const int v = std::max(1, 10 * GRUNNENE[int(g)].vekt / std::max(1, b.reise)); alle.push_back({{b.nr, g}, v}); sum += v; } // de som bor nær, kommer oftest
	if (alle.empty()) return {};
	int k = int(slump % uint32_t(sum)); for (const auto& [valg, v] : alle) if ((k -= v) < 0) return valg;
	return alle.back().first;
}

std::string Tekst(const std::string& navn, const std::string& by, Hvorfor g) { return navn + GRUNNENE[int(g)].foer + by + GRUNNENE[int(g)].etter; }

std::string Setning(Hvorfor g) { return GRUNNENE[int(g)].kort; }
Bagasje Med(Hvorfor g) { return GRUNNENE[int(g)].med; }

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << UTGAVE << ' ' << t.sist.size() << ' '; for (const auto& [by, dag] : t.sist) o << by << ' ' << dag << ' ';
	o << t.kom.size() << ' '; for (const auto& [id, k] : t.kom) o << id << ' ' << k.by << ' ' << k.dag << ' ' << int(k.grunn) << ' ' << k.fra.size() << ' ' << k.fra << ' ';
}

bool Les(std::istream& i, Tilstand& t)
{
	int utgave = 0; size_t n = 0; Tilstand ny; if (!(i >> utgave >> n) || utgave != UTGAVE || n > FLEST) return false;
	while (n--) { int by = -1, dag = -1; if (!(i >> by >> dag) || by < 0 || dag < 0 || !ny.sist.emplace(by, dag).second) return false; }
	if (!(i >> n) || n > FLEST) return false;
	while (n--)
	{
		int id = -1, g = -1; size_t l = 0; Kom k; if (!(i >> id >> k.by >> k.dag >> g >> l) || id < 0 || k.by < 0 || k.dag < 0 || g < 0 || g >= int(Hvorfor::Antall) || l > 100 || i.get() != ' ') return false;
		if (const auto s = ny.sist.find(k.by); s == ny.sist.end() || s->second < k.dag) return false; // den siste derfra kom samme dag eller senere
		k.grunn = Hvorfor(g); k.fra.resize(l); if ((l && !i.read(k.fra.data(), std::streamsize(l))) || !ny.kom.emplace(id, k).second) return false;
	}
	t = std::move(ny); return true;
}
}
