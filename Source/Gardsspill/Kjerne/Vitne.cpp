#include "Vitne.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>
#include <set>
#include <utility>

namespace gard::vitne
{
constexpr int UTGAVE = 1, FLEST = 65536, MAKS = 100;

static int Tillit(const std::vector<Baand>& baand, int fra, int til)
{
	int n = 0; for (const auto& b : baand) if (b.fra == fra && b.til == til) n = std::max(n, b.tillit);
	return std::min(n, MAKS);
}

static bool Naer(const Minne& a, const Minne& b, int r)
{
	return std::abs(1LL * a.x - b.x) <= r && std::abs(1LL * a.y - b.y) <= r;
}

Sak Hendelse(int dag, int skyldig, const std::vector<En>& folk, const std::vector<Baand>& baand)
{
	Sak s; if (dag < 0 || folk.size() > FLEST) return {};
	s.dag = s.sist = dag; s.skyldig = skyldig;
	for (const En& f : folk)
	{
		if (f.id < 0 || !s.minner.emplace(f.id, Minne{f.x, f.y, f.vaaken, false, 0}).second) return {};
	}
	if (!s.minner.count(skyldig)) return {};
	for (const En& f : folk)
	{
		Minne& m = s.minner.at(f.id);
		if (f.id == skyldig || !f.vaaken || !f.ser || !Naer(m, s.minner.at(skyldig), SYNSVIDDE)) continue;
		m.saa = true; m.taus = std::max(std::clamp(f.frykt, 0, MAKS), Tillit(baand, f.id, skyldig));
		if (m.taus < TIER) m.fortalt = dag;
	}
	return s;
}

bool Sammen(const Sak& s, int a, int b)
{
	const auto i = s.minner.find(a), j = s.minner.find(b);
	return a != b && i != s.minner.end() && j != s.minner.end() && i->second.vaaken && j->second.vaaken && Naer(i->second, j->second, SAMMEN);
}

static bool Klar(const Sak& s, const Minne& m, int dag)
{
	return m.taus - 1LL * (dag - s.dag) * RO_PER_DAG < TIER;
}

std::vector<int> Morgen(Sak& s, int dag, const std::vector<int>& her, const std::vector<Baand>& baand)
{
	if (s.skyldig < 0 || dag <= s.sist) return {};
	s.sist = dag; const std::set<int> tilStede(her.begin(), her.end()); std::vector<int> ut;
	for (auto& [id, m] : s.minner)
	{
		if (!m.saa || m.fortalt >= 0 || !tilStede.count(id) || !Klar(s, m, dag)) continue;
		int venn = -1, best = VENN;
		for (const auto& b : baand) if (b.fra == id && b.til >= 0 && b.til != id && b.til != s.skyldig && tilStede.count(b.til))
		{
			const int n = std::min(MAKS, b.tillit);
			if (n > best || (n == best && (venn < 0 || b.til < venn))) { venn = b.til; best = n; }
		}
		if (venn >= 0) { m.til = venn; m.fortalt = dag; ut.push_back(id); }
	}
	return ut;
}

// Et alibi sier at de to var sammen et annet sted. Bare en nær venn som ennå ikke har sagt fra, dekker over handlingen.
static bool AnnetSted(const Sak& s, int id)
{
	return !Naer(s.minner.at(id), s.minner.at(s.skyldig), SYNSVIDDE);
}

bool GiAlibi(Sak& s, int hvem, int forHvem, const std::vector<int>& her, const std::vector<Baand>& baand)
{
	const auto herNaa = [&](int id) { return s.minner.count(id) && std::find(her.begin(), her.end(), id) != her.end(); };
	if (hvem == forHvem || hvem == s.skyldig || !herNaa(hvem) || !herNaa(forHvem) || !s.minner.at(hvem).vaaken) return false;
	const bool logn = forHvem == s.skyldig;
	if (logn)
	{
		if (s.minner.at(hvem).fortalt >= 0 || Tillit(baand, hvem, forHvem) < LOJAL) return false;
	}
	else if (!Sammen(s, hvem, forHvem) || !AnnetSted(s, hvem) || !AnnetSted(s, forHvem)) return false;
	return s.alibi.emplace(hvem, Alibi{forHvem, s.sist, logn}).second;
}

bool Avslort(const Sak& s, int hvem)
{
	const auto i = s.alibi.find(hvem);
	return i != s.alibi.end() && i->second.logn && std::any_of(s.minner.begin(), s.minner.end(), [](const auto& p) { return p.second.fortalt >= 0; });
}

void Skriv(std::ostream& o, const Sak& s)
{
	o << UTGAVE << ' ' << s.dag << ' ' << s.skyldig << ' ' << s.sist << ' ' << s.minner.size() << ' ';
	for (const auto& [id, m] : s.minner) o << id << ' ' << m.x << ' ' << m.y << ' ' << int(m.vaaken) << ' ' << int(m.saa) << ' ' << m.taus << ' ' << m.fortalt << ' ' << m.til << ' ';
	o << s.alibi.size() << ' '; for (const auto& [id, a] : s.alibi) o << id << ' ' << a.forHvem << ' ' << a.dag << ' ' << int(a.logn) << ' ';
}

bool Les(std::istream& i, Sak& s)
{
	Sak t; int versjon = 0, n = 0;
	if (!(i >> versjon >> t.dag >> t.skyldig >> t.sist >> n) || versjon != UTGAVE || t.dag < 0 || t.sist < t.dag || n < 0 || n > FLEST) return false;
	while (n--)
	{
		int id; Minne m{};
		if (!(i >> id >> m.x >> m.y >> m.vaaken >> m.saa >> m.taus >> m.fortalt >> m.til) || id < 0 || m.taus < 0 || m.taus > MAKS || !t.minner.emplace(id, m).second) return false;
	}
	if (t.minner.empty() ? t != Sak{} : !t.minner.count(t.skyldig)) return false;
	for (const auto& [id, m] : t.minner)
	{
		if (!m.saa) { if (m.taus || m.fortalt != -1 || m.til != -1) return false; continue; }
		if (!m.vaaken || id == t.skyldig || !Naer(m, t.minner.at(t.skyldig), SYNSVIDDE)) return false;
		if (m.taus < TIER) { if (m.fortalt != t.dag || m.til != -1) return false; }
		else if (m.fortalt == -1) { if (m.til != -1) return false; }
		else if (m.fortalt <= t.dag || m.fortalt > t.sist || !Klar(t, m, m.fortalt) || m.til < 0 || m.til == id || m.til == t.skyldig) return false;
	}
	if (!(i >> n) || n < 0 || size_t(n) > t.minner.size()) return false;
	while (n--)
	{
		int id; Alibi a{};
		if (!(i >> id >> a.forHvem >> a.dag >> a.logn) || a.dag < t.dag || a.dag > t.sist || id == a.forHvem || id == t.skyldig || !t.minner.count(id) || !t.minner.count(a.forHvem)) return false;
		const Minne& m = t.minner.at(id);
		if (!m.vaaken || a.logn != (a.forHvem == t.skyldig) || !t.alibi.emplace(id, a).second) return false;
		if (a.logn ? m.fortalt >= 0 && m.fortalt <= a.dag : !Sammen(t, id, a.forHvem) || !AnnetSted(t, id) || !AnnetSted(t, a.forHvem)) return false;
	}
	s = std::move(t); return true;
}
}
