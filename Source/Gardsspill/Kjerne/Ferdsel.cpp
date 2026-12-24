#include "Ferdsel.h"
#include "Bygd.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace gard::ferdsel
{
constexpr int TILLOP = 30;              // ruter før og etter vannet der de begynner å gå mot vadestedet. To elver som er nærmere hverandre enn to slike, tas i ett
constexpr int LUFT[] = {40, 110, 220};  // ruter til hver side det letes etter en vei rundt. Finnes ingen, letes det lenger ut
constexpr int RETT = 10, SKRAA = 14, KANT = 12, UTI = 5000; // prisen for en rute, det ekstra ved kanten av dypt vann, så de går midt på vadestedet, og for en våt en
constexpr int RETTES = 80;              // så langt fram det ses etter en snarvei når veien rettes ut
constexpr int GANGER = 8;               // så mange omveier én vei kan ha

// Kaller f for hver rute streken fra midten av a til midten av b er innom, til f sier nei. Går den gjennom et hjørne, er begge rutene ved siden av med
template <class F> static bool Strek(int ax, int ay, int bx, int by, F f)
{
	const int dx = std::abs(bx - ax), dy = std::abs(by - ay), sx = bx > ax ? 1 : -1, sy = by > ay ? 1 : -1; int x = ax, y = ay;
	for (long long i = 0, j = 0; ;)
	{
		if (!f(x, y)) return false; if (i == dx && j == dy) return true;
		const long long a = (1 + 2 * i) * dy, b = (1 + 2 * j) * dx; // hvor streken går ut av ruten først
		if (a == b) { if (!f(x + sx, y) || !f(x, y + sy)) return false; x += sx; y += sy; ++i; ++j; }
		else if (a < b) { x += sx; ++i; }
		else { y += sy; ++j; }
	}
}
bool Torr(int ax, int ay, int bx, int by, const Vaat& vaat) { return Strek(ax, ay, bx, by, [&](int x, int y) { return !vaat(x, y); }); }

// Den korteste veien fra a til b innenfor en boks. uti er om den måtte over vann
using P = std::pair<int, int>;
static std::vector<P> Rundt(P a, P b, const Boks& k, const Vaat& vaat, bool& uti)
{
	const int bredde = k.x1 - k.x0 + 1, hoyde = k.y1 - k.y0 + 1; std::vector<int> kost(size_t(bredde) * hoyde, 1 << 30), fra(size_t(bredde) * hoyde, -1); std::vector<uint8_t> vann(size_t(bredde) * hoyde);
	for (int y = 0; y < hoyde; ++y) for (int x = 0; x < bredde; ++x) vann[size_t(y) * bredde + x] = vaat(k.x0 + x, k.y0 + y);
	std::vector<uint8_t> kant(vann.size()); for (int y = 0; y < hoyde; ++y) for (int x = 0; x < bredde; ++x) if (vann[size_t(y) * bredde + x]) for (int j = std::max(0, y - 1); j <= std::min(hoyde - 1, y + 1); ++j) for (int i = std::max(0, x - 1); i <= std::min(bredde - 1, x + 1); ++i) kant[size_t(j) * bredde + i] = 1;
	const auto nr = [&](P p) { return (p.second - k.y0) * bredde + p.first - k.x0; }; const auto igjen = [&](int r) { const int dx = std::abs(r % bredde + k.x0 - b.first), dy = std::abs(r / bredde + k.y0 - b.second); return RETT * std::max(dx, dy) + (SKRAA - RETT) * std::min(dx, dy); };
	std::priority_queue<P, std::vector<P>, std::greater<P>> neste; const int start = nr(a), slutt = nr(b); kost[size_t(start)] = 0; neste.push({igjen(start), start});
	while (!neste.empty())
	{
		const auto [d, r] = neste.top(); neste.pop(); if (d > kost[size_t(r)] + igjen(r)) continue; if (r == slutt) break;
		const int x = r % bredde, y = r / bredde; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i)
		{
			if ((!i && !j) || x + i < 0 || y + j < 0 || x + i >= bredde || y + j >= hoyde) continue; const int q = r + j * bredde + i;
			const bool vaatt = vann[size_t(q)] || vann[size_t(r + i)] || vann[size_t(r + j * bredde)]; const int c = kost[size_t(r)] + (i && j ? SKRAA : RETT) + (vaatt ? UTI : 0) + (kant[size_t(q)] ? KANT : 0);
			if (c < kost[size_t(q)]) { kost[size_t(q)] = c; fra[size_t(q)] = r; neste.push({c + igjen(q), q}); }
		}
	}
	std::vector<P> ut; for (int r = slutt; r >= 0; r = fra[size_t(r)]) ut.push_back({r % bredde + k.x0, r / bredde + k.y0}); std::reverse(ut.begin(), ut.end());
	uti = false; for (size_t i = 1; i < ut.size(); ++i) uti = uti || !Torr(ut[i - 1].first, ut[i - 1].second, ut[i].first, ut[i].second, vaat);
	if (uti) return ut;
	// rettes ut der streken er tørr og ikke går nærmere vannet enn veien gjorde
	std::vector<int> langs{0}; for (size_t i = 1; i < ut.size(); ++i) langs.push_back(langs.back() + kant[size_t(nr(ut[i]))]);
	const auto snarvei = [&](size_t i, size_t j) { int igjenved = langs[j] - langs[i] + kant[size_t(nr(ut[i]))]; return Strek(ut[i].first, ut[i].second, ut[j].first, ut[j].second, [&](int x, int y) { const size_t r = size_t(nr({x, y})); igjenved -= kant[r]; return !vann[r] && igjenved >= 0; }); };
	std::vector<P> rett{ut[0]}; for (size_t i = 0; i + 1 < ut.size();) { size_t j = std::min(ut.size() - 1, i + RETTES); while (j > i + 1 && !snarvei(i, j)) --j; rett.push_back(ut[j]); i = j; }
	return rett;
}

Vei Finn(int ax, int ay, int bx, int by, const Vaat& vaat)
{
	Vei v; std::vector<std::pair<P, bool>> p{{{ax, ay}, true}, {{bx, by}, false}}; int ganger = 0; // et punkt, og om stykket videre skal ses på
	for (size_t i = 0; i + 1 < p.size();)
	{
		const P a = p[i].first, b = p[i + 1].first; v.lest.push_back({std::min(a.first, b.first), std::min(a.second, b.second), std::max(a.first, b.first), std::max(a.second, b.second)});
		std::vector<P> strek; int forst = -1, sist = -1;
		if (p[i].second && ganger < GANGER) Strek(a.first, a.second, b.first, b.second, [&](int x, int y) { const int n = int(strek.size()); strek.push_back({x, y}); if (vaat(x, y)) { if (forst < 0) forst = n; sist = n; } return forst < 0 || n - sist <= 2 * TILLOP; });
		if (forst < 0) { ++i; continue; }
		// fra et stykke før vannet til et stykke etter. Ender streken i vann, er det ikke noe tørt sted å gå til
		int fra = std::max(0, forst - TILLOP), til = std::min(int(strek.size()) - 1, sist + TILLOP); while (fra < forst && vaat(strek[size_t(fra)].first, strek[size_t(fra)].second)) ++fra; while (til > sist && vaat(strek[size_t(til)].first, strek[size_t(til)].second)) --til;
		const P s = strek[size_t(fra)], t = strek[size_t(til)]; std::vector<P> ny; bool uti = true; ++ganger;
		for (const int luft : LUFT) { const Boks k{std::min(s.first, t.first) - luft, std::min(s.second, t.second) - luft, std::max(s.first, t.first) + luft, std::max(s.second, t.second) + luft}; v.lest.push_back(k); ny = Rundt(s, t, k, vaat, uti); if (!uti) break; }
		std::vector<std::pair<P, bool>> inn; for (const P& q : ny) if (q != a && q != b) inn.push_back({q, false}); if (!inn.empty() && t != b) inn.back().second = true;
		p[i].second = s != a; p.insert(p.begin() + long(i) + 1, inn.begin(), inn.end()); if (s == a) ++i; // stykket fram til omveien ses på en gang til, for det er ikke helt den samme streken
	}
	for (const auto& q : p) { v.langt.push_back(v.punkter.empty() ? 0.0 : v.langt.back() + std::hypot(q.first.first - v.punkter.back().first, q.first.second - v.punkter.back().second)); v.punkter.push_back(q.first); }
	return v;
}

Punkt Vei::Ved(double del, double bak) const
{
	const double d = langt.back() * std::clamp(del, 0.0, 1.0) - bak; size_t i = 1; while (i + 1 < langt.size() && langt[i] < d) ++i;
	const double l = langt[i] - langt[i - 1], q = l > 0 ? (d - langt[i - 1]) / l : 0; // under 0 før den første har gått like langt som rekken er lang
	return {punkter[i - 1].first + (punkter[i].first - punkter[i - 1].first) * q, punkter[i - 1].second + (punkter[i].second - punkter[i - 1].second) * q};
}
}

// ------------------------------------------------ koblingen til bygda
namespace gard
{
using P2 = std::pair<int, int>;
// Der flokken er, bak ruter bak den første, i ruter regnet fra HjorneX og HjorneY. Nytt land teller bare for de veiene som går der
ferdsel::Punkt Bygd::Underveis(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn, double bak) const
{
	using namespace ferdsel; const int hx = HjorneX(), hy = HjorneY();
	if (veiminne.felt > felt_.size() || veiminne.land != startkart) { veiminne = {}; veiminne.land = startkart; }
	for (; veiminne.felt < felt_.size(); ++veiminne.felt)
	{
		const int x = felt_[veiminne.felt] % ramme * FELTB - hx, y = felt_[veiminne.felt] / ramme * FELTH - hy; const Boks b{x, y, x + FELTB - 1, y + FELTH - 1};
		for (auto i = veiminne.vei.begin(); i != veiminne.vei.end();) if (std::any_of(i->second.lest.begin(), i->second.lest.end(), [&](const Boks& q) { return q.Rorer(b); })) i = veiminne.vei.erase(i); else ++i;
	}
	const int a = std::min(f.fra, f.til), b = std::max(f.fra, f.til); const bool mot = (f.fra > f.til) != f.hjem; // om de går fra b til a
	auto i = veiminne.vei.find({a, b}); if (i == veiminne.vei.end())
	{
		const auto sted = [&](int by) { return by == nabo::VI ? P2{vi.x, vi.y} : P2{utland.byer[size_t(by)].x, utland.byer[size_t(by)].y}; }; const P2 fra = sted(a), til = sted(b);
		i = veiminne.vei.emplace(std::pair{a, b}, ferdsel::Finn(fra.first, fra.second, til.first, til.second, [&](int x, int y) { return Vann(x + hx, y + hy); })).first;
	}
	const double del = nabo::Gaatt(f, vi, dogn); return i->second.Ved(mot ? 1 - del : del, mot ? -bak : bak);
}
}
