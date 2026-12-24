#include "Veinett.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::veinett
{
static_assert(std::size(priser) == size_t(Slag::Antall));

static constexpr int NED = 8; // legges til slaget i lagringen for ei bru som går nord og sør. Et fast tall, så nye slag vei ikke endrer hva gamle lagringer betyr

bool Nett::Bestill(Rute r, Slag s, bool ned)
{
	if (lagt.count(r) || bestilt.count(r) || int(bestilt.size()) >= MAKS_BESTILT || int(lagt.size() + bestilt.size()) >= MAKS_RUTER) return false;
	bestilt[r] = {s, Koster(s).arbeid, ned}; return true;
}

int Nett::Angre(Rute r)
{
	const auto i = bestilt.find(r); if (i == bestilt.end()) return 0;
	const Post p = i->second; bestilt.erase(i); int n = 1; if (p.slag != Slag::Bru) return n;
	for (const int d : {1, -1}) for (Rute q = r;;) // den samme brua i begge retninger, også forbi det som er lagt av den
	{
		(p.ned ? q.second : q.first) += d; if (const auto l = lagt.find(q); l != lagt.end() && l->second == Slag::Bru) continue;
		const auto j = bestilt.find(q); if (j == bestilt.end() || j->second.slag != p.slag || j->second.ned != p.ned) break; bestilt.erase(j); ++n;
	}
	return n;
}

void Nett::Ferdig(Rute r) { const auto i = bestilt.find(r); if (i == bestilt.end()) return; lagt[r] = i->second.slag; bestilt.erase(i); }

void Skriv(std::ostream& ut, const Nett& n)
{
	ut << VERSJON << ' ' << n.lagt.size() << ' ' << n.bestilt.size() << '\n';
	for (const auto& [r, s] : n.lagt) ut << r.first << ' ' << r.second << ' ' << int(s) << '\n';
	for (const auto& [r, p] : n.bestilt) ut << r.first << ' ' << r.second << ' ' << int(p.slag) + (p.ned ? NED : 0) << ' ' << p.igjen << '\n';
}

bool Les(std::istream& inn, Nett& n)
{
	int v = 0, a = 0, b = 0; if (!(inn >> v >> a >> b) || v != VERSJON || a < 0 || b < 0 || b > MAKS_BESTILT || a > MAKS_RUTER || a + b > MAKS_RUTER) return false;
	Nett ny; const auto slag = [](int s) { return s >= 0 && s < int(Slag::Antall); };
	while (a--) { Rute r; int s = 0; if (!(inn >> r.first >> r.second >> s) || !slag(s) || !ny.lagt.emplace(r, Slag(s)).second) return false; }
	while (b--) { Rute r; int s = 0, igjen = 0; if (!(inn >> r.first >> r.second >> s >> igjen)) return false; const bool ned = s == int(Slag::Bru) + NED; if (ned) s = int(Slag::Bru); if (!slag(s) || igjen < 1 || igjen > Koster(Slag(s)).arbeid || ny.lagt.count(r) || !ny.bestilt.emplace(r, Post{Slag(s), igjen, ned}).second) return false; }
	n = std::move(ny); return true;
}

std::vector<Rute> Forslag(const std::map<Rute, int>& slitt, const std::set<Rute>& vei)
{
	std::map<Rute, Rute> fra; std::map<Rute, int> pris; std::set<std::pair<int, Rute>> ko; // den billigste turen over slitte ruter. Jo mer slitt, desto billigere
	const auto let = [&](const std::vector<Rute>& start)
	{
		fra.clear(); pris.clear(); ko.clear(); for (const Rute& r : start) { pris[r] = 0; ko.insert({0, r}); }
		std::vector<Rute> best; int mest = 0;
		while (!ko.empty())
		{
			const auto [d, r] = *ko.begin(); ko.erase(ko.begin()); const bool paa = vei.count(r) > 0;
			std::vector<Rute> tur; int sum = 0; for (Rute q = r; !vei.count(q);) { tur.push_back(q); sum += slitt.at(q); const auto n = fra.find(q); if (n == fra.end()) break; q = n->second; }
			if (int(tur.size()) >= MIN_FORSLAG && sum > mest) { mest = sum; best = tur; }
			if (int(tur.size()) >= MAKS_FORSLAG) continue;
			for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
			{
				const Rute q(r.first + x, r.second + y); const auto w = slitt.find(q); if (w == slitt.end() || vei.count(q)) continue;
				if (!paa && (vei.count({q.first + 1, q.second}) || vei.count({q.first - 1, q.second}) || vei.count({q.first, q.second + 1}) || vei.count({q.first, q.second - 1}))) continue; // ikke to veier side om side
				const int n = d + (x && y ? SKRAA : RETT) * (MEST_SLITT + 1 - std::min(MEST_SLITT, w->second)); const auto p = pris.find(q); if (p != pris.end() && p->second <= n) continue;
				if (p != pris.end()) ko.erase({p->second, q});
				pris[q] = n; fra[q] = r; ko.insert({n, q});
			}
		}
		std::reverse(best.begin(), best.end()); return best;
	};
	if (auto u = let(std::vector<Rute>(vei.begin(), vei.end())); !u.empty()) return u;
	std::set<Rute> proevd; // det som henger sammen med en topp som ikke ga noe
	for (;;)
	{
		const Rute* topp = nullptr; for (const auto& [r, w] : slitt) if (!vei.count(r) && !proevd.count(r) && (!topp || w > slitt.at(*topp))) topp = &r;
		if (!topp) return {};
		if (auto u = let({*topp}); !u.empty()) return u;
		for (const auto& [r, p] : pris) proevd.insert(r);
	}
}
}
