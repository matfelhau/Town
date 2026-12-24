#include "Bottekjede.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <iterator>
#include <ostream>
#include <set>
#include <utility>

namespace gard::bottekjede
{
constexpr int VERSJON = 1, MAKS_HUS = 100000, MAKS_FOLK = 10000;
static void Tenn(Hus& h) { h.verst = h.flamme = START; }

Brann Lyn(const std::vector<Tak>& tak, int vindX, int vindY, uint32_t slump)
{
	Brann b; b.vindX = std::clamp(vindX, -1, 1); b.vindY = std::clamp(vindY, -1, 1);
	for (const auto& t : tak) if (t.id >= 0 && b.hus.size() < MAKS_HUS) b.hus.try_emplace(t.id, Hus{t.x, t.y});
	if (!b.hus.empty())
	{
		auto i = b.hus.begin(); std::advance(i, slump % b.hus.size()); Tenn(i->second);
	}
	return b;
}

bool Brenner(const Brann& b)
{
	for (const auto& [id, h] : b.hus) if (h.flamme) return true;
	return false;
}

// Det nærmeste taket mot vinden skjermer for takene bak seg. Laveste id avgjør ved lik avstand.
// Samme tak kan derfor aldri treffes senere fordi en hjelper slukket en annen brann.
using Plass = std::map<std::pair<long long, long long>, int>;
static int MotVinden(const Brann& b, const Hus& h, const Plass& tak)
{
	int fra = -1, kortest = NAER;
	for (int x = -NAER; x <= NAER; ++x) for (int y = -NAER; y <= NAER; ++y)
	{
		const int d = std::abs(x) + std::abs(y);
		if (d > kortest || x * b.vindX + y * b.vindY <= 0) continue;
		const auto i = tak.find({1LL * h.x - x, 1LL * h.y - y});
		if (i != tak.end() && (d < kortest || fra < 0 || i->second < fra)) { kortest = d; fra = i->second; }
	}
	return fra;
}

std::vector<Ledd> Steg(Brann& b, const std::vector<Kjede>& kjeder, bool regn)
{
	std::vector<Ledd> rekke; std::set<int> opptatt; std::map<int, int> vann;
	for (const auto& k : kjeder)
	{
		auto hus = b.hus.find(k.hus);
		if (k.vei < 1 || hus == b.hus.end() || !hus->second.flamme || vann.contains(k.hus)) continue;
		const auto start = rekke.size();
		for (int id : k.folk) if (id >= 0 && opptatt.insert(id).second)
		{
			rekke.push_back({id, k.hus, 0});
			if (rekke.size() - start == MAKS_FOLK) break;
		}
		const int n = int(rekke.size() - start);
		for (int j = 0; j < n; ++j) rekke[start + j].rute = n == 1 ? k.vei / 2 : int(1LL * j * k.vei / (n - 1));
		vann[k.hus] = VANN * n / k.vei;
	}

	std::set<int> gnist;
	for (auto& [id, h] : b.hus) if (h.flamme)
	{
		h.flamme = std::max(0, h.flamme + VEKST - vann[id] - (regn ? REGN : 0));
		h.verst = std::max(h.verst, h.flamme);
		++h.alder;
		if (h.alder == GNISTER && h.flamme >= START) gnist.insert(id);
		if (h.alder == BRENNETID && h.flamme) { h.nede = true; h.flamme = 0; }
	}
	// Nye flammer får sitt første steg neste gang. Slukte hus blusser ikke opp igjen under samme uvær.
	if (!gnist.empty() && (b.vindX || b.vindY))
	{
		Plass tak;
		for (const auto& [id, h] : b.hus) tak.emplace(std::pair{h.x, h.y}, id);
		for (auto& [id, h] : b.hus) if (!h.verst && gnist.contains(MotVinden(b, h, tak))) Tenn(h);
	}
	return rekke;
}

void Skriv(std::ostream& o, const Brann& b)
{
	o << VERSJON << ' ' << b.vindX << ' ' << b.vindY << ' ' << b.hus.size() << ' ';
	for (const auto& [id, h] : b.hus) o << id << ' ' << h.x << ' ' << h.y << ' ' << h.flamme << ' ' << h.alder << ' ' << h.verst << ' ' << int(h.nede) << ' ';
}

bool Les(std::istream& i, Brann& b)
{
	Brann ny; int v, n;
	if (!(i >> v >> ny.vindX >> ny.vindY >> n) || v != VERSJON || n < 0 || n > MAKS_HUS ||
		ny.vindX < -1 || ny.vindX > 1 || ny.vindY < -1 || ny.vindY > 1) return false;
	while (n--)
	{
		Hus h; int id, nede;
		if (!(i >> id >> h.x >> h.y >> h.flamme >> h.alder >> h.verst >> nede) || id < 0 || h.alder < 0 || h.alder > BRENNETID ||
			h.flamme < 0 || h.flamme > h.verst || h.verst > START + h.alder * VEKST || nede < 0 || nede > 1) return false;
		h.nede = nede != 0;
		if ((h.nede && h.alder != BRENNETID) || (h.alder == BRENNETID && h.flamme) || (!h.alder && h.flamme != h.verst) ||
			((h.alder || h.verst) && h.verst < START) || !ny.hus.emplace(id, h).second) return false;
	}
	b = std::move(ny); return true;
}
}
