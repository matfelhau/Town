#include "Ryktekobling.h"
#include "Bygd.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <limits>
#include <ostream>

namespace gard::ryktekobling
{
constexpr int UTGAVE = 1, VED_BAAL = 2, MAKS_PAR = rykte::MAKS_FOLK*(rykte::MAKS_FOLK-1)/2;
static uint32_t Slump(uint32_t& fro)
{
	// Samme trekk som Bygd, men på historiens egen tallrekke.
	fro = fro * 1664525u + 1013904223u; return fro >> 8;
}

static const Folk* Her(const Bygd& g, int id)
{
	for (const Folk& f : g.folk) if (f.id == id) return &f;
	return nullptr;
}

static rykte::Sted Hvor(const Bygd& g, const Folk& a, const Folk& b)
{
	for (int id : g.Alle(Slag::Baal))
	{
		const auto& t = g.ting.at(id);
		auto naer = [&](const Folk& f) { return std::max(std::abs(f.x-t.x),std::abs(f.y-t.y)) <= VED_BAAL; };
		if (naer(a) && naer(b)) return rykte::Sted::Baal;
	}
	return rykte::Sted::Sti; // bygda har ingen brønn
}

bool Start(const Bygd& g, Bok& b, int vitne, int alvor, uint32_t fro)
{
	if (!Her(g,vitne) || !rykte::Start(b.historie,vitne,alvor)) return false;
	b.fro = fro; b.sist = g.tikk;
	for (const Folk& f : g.folk) for (int id : f.pratet) if (f.id < id) b.samtaler.emplace(f.id,id);
	return true;
}

Nytt EtterTikk(const Bygd& g, Bok& b)
{
	Nytt n;
	if (b.historie.hort.empty() || g.tikk <= b.sist) return n;
	if (b.sist/DOGN != g.tikk/DOGN) b.samtaler.clear();
	b.sist = g.tikk;
	std::vector<rykte::Mote> nye;
	for (const Folk& f : g.folk) for (int id : f.pratet)
	{
		if (id <= f.id || b.samtaler.contains({f.id,id}) || b.samtaler.size() >= MAKS_PAR) continue;
		b.samtaler.emplace(f.id,id);
		const Folk* annen = Her(g,id); if (!annen) continue;
		const auto* a = rykte::Finn(b.historie,f.id); const auto* andre = rykte::Finn(b.historie,id);
		if (bool(a) == bool(andre) || !(a ? a : andre)->trodd) continue;
		// Mål rekkevidde uten overdrivelse eller kjente løgner. Begge vil snakke når de først har møttes.
		nye.push_back({a ? f.id : id, a ? id : f.id, Hvor(g,f,*annen), 0, true, false});
	}
	// Den som nettopp hørte historien, kan tidligst fortelle den videre neste tikk.
	for (const auto& m : nye) if (!rykte::Finn(b.historie,m.lytter))
	{
		++n.forsok; n.vedBaal += m.sted == rykte::Sted::Baal;
		n.horte += rykte::Fortell(b.historie,m,Slump(b.fro));
	}
	return n;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << UTGAVE << ' ' << b.fro << ' ' << b.sist << ' ' << b.samtaler.size() << ' ';
	for (auto [a,c] : b.samtaler) o << a << ' ' << c << ' ';
	rykte::Skriv(o,b.historie);
}

bool Les(std::istream& i, Bok& b)
{
	Bok ny; int v, n; long long fro;
	if (!(i >> v >> fro >> ny.sist >> n) || v != UTGAVE || fro < 0 || fro > std::numeric_limits<uint32_t>::max() ||
		ny.sist < -1 || n < 0 || n > MAKS_PAR) return false;
	ny.fro = uint32_t(fro);
	while (n--)
	{
		int a,c;
		if (!(i >> a >> c) || a < 0 || c <= a || !ny.samtaler.emplace(a,c).second) return false;
	}
	if (!rykte::Les(i,ny.historie) || (ny.historie.hort.empty() ? ny != Bok{} : ny.sist < 0)) return false;
	b = std::move(ny); return true;
}
}
