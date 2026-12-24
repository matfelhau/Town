#include "Marked.h"
#include "Verdi.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::marked
{
constexpr int UTGAVE = 1, LAV = 40, HOY = 200; // prosent, som i Verdi.cpp
constexpr size_t FLEST = 1 << 16;              // så mange hus og bytter kan en lagring ha
static constexpr struct { const char* en; const char* flere; int verdi, hus, folk, barn; } TINGENE[] = { // det en husstand trenger: et fast antall, og flere for hver person og hvert barn
	{"jar", "jars", 100, 2, 0, 0},
	{"scarf", "scarves", 100, 0, 1, 0},
	{"jar of honey", "jars of honey", 100, 1, 0, 0},
	{"basket", "baskets", 100, 1, 0, 0},
	{"candle", "candles", 100, 2, 0, 0},
	{"toy", "toys", 100, 0, 0, 1}
};
static_assert(sizeof(TINGENE) / sizeof(TINGENE[0]) == size_t(TING));

const char* Navn(Kram t, bool flere) { const auto& r = TINGENE[int(t)]; return flere ? r.flere : r.en; }
Kram Fag(int person) { return Kram((uint32_t(person) * 2654435761u >> 16) % uint32_t(TING)); }
int Trenger(Kram t, const Bod& b) { const auto& r = TINGENE[int(t)]; return r.hus + r.folk * std::max(0, b.folk) + r.barn * std::max(0, b.barn); }
int Verdi(Kram t, int har, int trenger) { return trenger <= 0 || har < 0 ? 0 : TINGENE[int(t)].verdi * std::max(LAV, int(HOY - 100LL * har / trenger)) / 100; }

void Lag(Tilstand& m, const Bod& b, int person)
{
	const Kram t = Fag(person); const auto i = m.skap.find(b.hus); if (i != m.skap.end() && i->second[size_t(t)] >= Trenger(t, b) + MER) return;
	++m.skap[b.hus][size_t(t)]; ++m.laget[size_t(t)];
}

void Slit(Tilstand& m) { for (auto& [hus, s] : m.skap) for (size_t t = 0; t < size_t(TING); ++t) if (s[t] > 0) { --s[t]; ++m.borte[t]; } }

void Mist(Tilstand& m, int hus)
{
	const auto i = m.skap.find(hus); if (i == m.skap.end()) return;
	for (size_t t = 0; t < size_t(TING); ++t) m.borte[t] += i->second[t];
	m.skap.erase(i);
}

// Hver bod går rundt etter tur og tar det beste byttet den finner. Hvert bytte fyller to mangler og lager ingen nye, så markedet blir alltid ferdig
int Marked(Tilstand& m, std::vector<Bod> boder, int dag)
{
	m.sist.clear(); m.dag = dag; std::sort(boder.begin(), boder.end(), [](const Bod& a, const Bod& b) { return a.hus < b.hus; });
	if (boder.empty()) return 0;
	std::rotate(boder.begin(), boder.begin() + std::max(0, dag) % int(boder.size()), boder.end()); // ikke den samme først hver gang
	const auto har = [&](const Bod& b, size_t t) { const auto i = m.skap.find(b.hus); return i == m.skap.end() ? 0 : i->second[t]; };
	const auto over = [&](const Bod& b, size_t t) { return har(b, t) - Trenger(Kram(t), b); };
	const auto tjener = [&](const Bod& b, size_t gir, size_t faar) { return verdi::Rettferdig(Verdi(Kram(gir), har(b, gir) - 1, Trenger(Kram(gir), b)), Verdi(Kram(faar), har(b, faar), Trenger(Kram(faar), b))); };
	for (bool byttet = true; byttet;)
	{
		byttet = false;
		for (const Bod& a : boder)
		{
			const Bod* best = nullptr; size_t gir = 0, faar = 0; int mest = 0;
			for (size_t g = 0; g < size_t(TING); ++g) if (over(a, g) > 0) for (size_t f = 0; f < size_t(TING); ++f) if (over(a, f) < 0) for (const Bod& b : boder)
			{
				if (b.hus == a.hus || over(b, f) <= 0 || over(b, g) >= 0) continue;
				const int min = tjener(a, g, f), din = tjener(b, f, g); if (min > 0 && din > 0 && min + din > mest) { mest = min + din; best = &b; gir = g; faar = f; }
			}
			if (!best) continue;
			Skap &s = m.skap.at(a.hus), &d = m.skap.at(best->hus); --s[gir]; ++d[gir]; --d[faar]; ++s[faar]; byttet = true;
			m.sist.push_back({a.hus, a.hvem, best->hus, best->hvem, Kram(gir), Kram(faar)});
		}
	}
	return int(m.sist.size());
}

long long Avvik(const Tilstand& m, Kram t) { long long n = 0; for (const auto& h : m.skap) n += h.second[size_t(t)]; return n - (m.laget[size_t(t)] - m.borte[size_t(t)]); }

void Skriv(std::ostream& o, const Tilstand& m)
{
	o << UTGAVE << ' ' << TING << ' ' << m.dag << ' ' << m.skap.size() << ' '; for (const auto& [hus, s] : m.skap) { o << hus << ' '; for (const int n : s) o << n << ' '; }
	for (size_t t = 0; t < size_t(TING); ++t) o << m.laget[t] << ' ' << m.borte[t] << ' ';
	o << m.sist.size() << ' '; for (const Bytte& b : m.sist) o << b.hus << ' ' << b.hvem << ' ' << b.tilHus << ' ' << b.tilHvem << ' ' << int(b.gir) << ' ' << int(b.faar) << ' ';
}

bool Les(std::istream& i, Tilstand& m)
{
	int utgave = 0, ting = 0; size_t n = 0; Tilstand ny; if (!(i >> utgave >> ting >> ny.dag >> n) || utgave != UTGAVE || ting < 1 || ting > TING || ny.dag < 0 || n > FLEST) return false; // en eldre lagring kan ha færre slags ting
	while (n--) { int hus = 0; Skap s = {}; if (!(i >> hus)) return false; for (int t = 0; t < ting; ++t) if (!(i >> s[size_t(t)]) || s[size_t(t)] < 0) return false; if (!ny.skap.emplace(hus, s).second) return false; }
	for (int t = 0; t < ting; ++t) if (!(i >> ny.laget[size_t(t)] >> ny.borte[size_t(t)]) || ny.laget[size_t(t)] < 0 || ny.borte[size_t(t)] < 0 || Avvik(ny, Kram(t))) return false;
	if (!(i >> n) || n > FLEST) return false;
	while (n--) { Bytte b; int g = 0, f = 0; if (!(i >> b.hus >> b.hvem >> b.tilHus >> b.tilHvem >> g >> f) || g < 0 || f < 0 || g >= ting || f >= ting || g == f || b.hus == b.tilHus) return false; b.gir = Kram(g); b.faar = Kram(f); ny.sist.push_back(b); }
	m = std::move(ny); return true;
}
}
