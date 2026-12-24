#include "Smitte.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>
#include <set>
#include <utility>

namespace gard::smitte
{
constexpr int UTGAVE = 1, FLEST = 65536, HOSTE = 2, STILLE = 1, GJENTAK = 20;
constexpr int SISTE = std::numeric_limits<int>::max() - 1;
constexpr const char* STOV = "It's just dust.";
const char* Forklaring() { return STOV; }

bool Start(Tilstand& t, int dag, int id)
{
	if (t.forsteDag >= 0 || dag < 0 || dag > SISTE || id < 0) return false;
	t.forsteDag = dag; t.sist = dag - 1; t.start[id] = dag; return true;
}

static int Alder(const Tilstand& t, int id, int dag)
{
	const auto i = t.start.find(id); return i == t.start.end() || dag < i->second ? -1 : dag - i->second;
}
bool Hoster(const Tilstand& t, int id, int dag) { const int n = Alder(t, id, dag); return n >= 0 && n < HOSTE; }
bool FriskIgjen(const Tilstand& t, int id, int dag) { return Alder(t, id, dag) >= HOSTE + STILLE; }

Dagen Dag(Tilstand& t, int dag, const std::vector<En>& folk, const std::map<int, isolasjon::Hus>& hus, const std::vector<Mote>& moter)
{
	Dagen d; if (t.forsteDag < 0 || dag < 0 || dag > SISTE || dag != t.sist + 1 || folk.size() > FLEST) return d;
	std::map<int, En> her;
	for (const En& f : folk) if (f.id < 0 || f.hus < -1 || !her.emplace(f.id, f).second) return d;
	t.sist = dag; std::erase_if(t.start, [&](const auto& p) { return !her.count(p.first); });
	for (const auto& p : t.start) if (Hoster(t, p.first, dag)) d.hoster.push_back(p.first);
	if (dag == t.forsteDag && !d.hoster.empty()) d.forst = d.hoster.front();
	// Ingen hostet i går, og nå er det nye som hoster.
	d.nyBolge = dag > t.forsteDag && !t.hostet && !d.hoster.empty(); t.hostet = !d.hoster.empty();

	std::set<int> omvei, hjelp, nye;
	const auto stengt = [&](int h) { const auto i = hus.find(h); return h >= 0 && i != hus.end() && i->second.valg == isolasjon::Valg::Stengt; };
	const auto treff = [&](const En& a, const En& b, Sted sted)
	{
		const int n = Alder(t, a.id, dag); if (n < 0 || n >= HOSTE + STILLE) return;
		if (sted == Sted::Stell && FriskIgjen(t, b.id, dag)) { if (Hoster(t, a.id, dag)) hjelp.insert(b.id); return; }
		if (stengt(a.hus) || stengt(b.hus)) return;
		if (sted != Sted::Stell && b.forsiktig && Hoster(t, a.id, dag)) { omvei.insert(b.id); return; }
		if (!t.start.count(b.id) || (FriskIgjen(t, b.id, dag) && b.slump % GJENTAK == 0)) nye.insert(b.id);
	};
	for (const Mote& m : moter)
	{
		if (m.a == m.b || !her.count(m.a) || !her.count(m.b)) continue;
		const En& a = her.at(m.a); const En& b = her.at(m.b);
		if (m.sted == Sted::Besok) { if (a.hus < 0 || b.hus < 0 || a.hus == b.hus) continue; }
		else if (m.sted != Sted::Torg && m.sted != Sted::Stell) continue;
		treff(a, b, m.sted); treff(b, a, m.sted);
	}
	// Alle møtene avgjøres før noen nye får merket. Rekkefølgen i listen spiller ingen rolle.
	for (int id : nye) t.start[id] = dag + 1;
	d.omvei.assign(omvei.begin(), omvei.end()); d.hjelper.assign(hjelp.begin(), hjelp.end()); d.nye.assign(nye.begin(), nye.end()); return d;
}

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << UTGAVE << ' ' << t.forsteDag << ' ' << t.sist << ' ' << int(t.hostet) << ' ' << t.start.size() << ' ';
	for (const auto& [id, dag] : t.start) o << id << ' ' << dag << ' ';
}
bool Les(std::istream& i, Tilstand& t)
{
	Tilstand u; int v, n;
	if (!(i >> v >> u.forsteDag >> u.sist >> u.hostet >> n) || v != UTGAVE || n < 0 || n > FLEST) return false;
	if (u.forsteDag == -1) { if (n || u.sist != -1 || u.hostet) return false; t = u; return true; }
	if (u.forsteDag < 0 || u.forsteDag > SISTE || u.sist < u.forsteDag - 1 || u.sist > SISTE || (u.sist < u.forsteDag && n != 1)) return false;
	int forste = 0;
	while (n--)
	{
		int id, dag; if (!(i >> id >> dag) || id < 0 || dag < u.forsteDag || dag > u.sist + 1 || !u.start.emplace(id, dag).second) return false;
		if (dag == u.forsteDag && ++forste > 1) return false;
	}
	if (u.hostet != std::any_of(u.start.begin(), u.start.end(), [&](const auto& p) { return Hoster(u, p.first, u.sist); })) return false;
	t = std::move(u); return true;
}
}
