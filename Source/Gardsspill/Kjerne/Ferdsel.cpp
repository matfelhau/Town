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
constexpr int STYKKE = 48, SMAALUFT = 22; // hvor lange stykker veien deles i, og hvor langt til siden de går for å komme utenom trær
constexpr int VILL = 4, GJENNOM = 70;   // det ekstra for å gå utenfor en sti, og gjennom et tre eller en stein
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
static std::vector<P> Rundt(P a, P b, const Boks& k, const Slags& slags, bool& uti, bool stier = false)
{
	const int bredde = k.x1 - k.x0 + 1, hoyde = k.y1 - k.y0 + 1; std::vector<int> kost(size_t(bredde) * hoyde, 1 << 30), fra(size_t(bredde) * hoyde, -1); std::vector<uint8_t> vann(size_t(bredde) * hoyde); std::vector<int> ekstra(vann.size());
	for (int y = 0; y < hoyde; ++y) for (int x = 0; x < bredde; ++x) { const Grunn g = slags(k.x0 + x, k.y0 + y); vann[size_t(y) * bredde + x] = g == Grunn::Vann; ekstra[size_t(y) * bredde + x] = g == Grunn::Stengt ? GJENNOM : g == Grunn::Sti || !stier ? 0 : VILL; }
	std::vector<uint8_t> kant(vann.size()); for (int y = 0; y < hoyde; ++y) for (int x = 0; x < bredde; ++x) if (vann[size_t(y) * bredde + x]) for (int j = std::max(0, y - 1); j <= std::min(hoyde - 1, y + 1); ++j) for (int i = std::max(0, x - 1); i <= std::min(bredde - 1, x + 1); ++i) kant[size_t(j) * bredde + i] = 1;
	for (size_t r = 0; r < kant.size(); ++r) if (kant[r]) ekstra[r] += KANT;
	const auto nr = [&](P p) { return (p.second - k.y0) * bredde + p.first - k.x0; }; const auto igjen = [&](int r) { const int dx = std::abs(r % bredde + k.x0 - b.first), dy = std::abs(r / bredde + k.y0 - b.second); return RETT * std::max(dx, dy) + (SKRAA - RETT) * std::min(dx, dy); };
	std::priority_queue<P, std::vector<P>, std::greater<P>> neste; const int start = nr(a), slutt = nr(b); kost[size_t(start)] = 0; neste.push({igjen(start), start});
	while (!neste.empty())
	{
		const auto [d, r] = neste.top(); neste.pop(); if (d > kost[size_t(r)] + igjen(r)) continue; if (r == slutt) break;
		const int x = r % bredde, y = r / bredde; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i)
		{
			if ((!i && !j) || x + i < 0 || y + j < 0 || x + i >= bredde || y + j >= hoyde) continue; const int q = r + j * bredde + i;
			const bool vaatt = vann[size_t(q)] || vann[size_t(r + i)] || vann[size_t(r + j * bredde)]; const int c = kost[size_t(r)] + (i && j ? SKRAA : RETT) + (vaatt ? UTI : 0) + ekstra[size_t(q)] + (i && j ? (ekstra[size_t(r + i)] >= GJENNOM) * SKRAA + (ekstra[size_t(r + j * bredde)] >= GJENNOM) * SKRAA : 0);
			if (c < kost[size_t(q)]) { kost[size_t(q)] = c; fra[size_t(q)] = r; neste.push({c + igjen(q), q}); }
		}
	}
	std::vector<P> ut; for (int r = slutt; r >= 0; r = fra[size_t(r)]) ut.push_back({r % bredde + k.x0, r / bredde + k.y0}); std::reverse(ut.begin(), ut.end());
	uti = false; for (size_t i = 1; i < ut.size(); ++i) uti = uti || !Strek(ut[i - 1].first, ut[i - 1].second, ut[i].first, ut[i].second, [&](int x, int y) { return !vann[size_t(nr({x, y}))]; });
	if (uti) return ut;
	// rettes ut der streken er tørr og verken går nærmere vannet eller gjennom mer enn veien gjorde. Den som går på en sti, blir på den
	const auto tungt = [&](size_t r) { return ekstra[r] > VILL ? ekstra[r] - ekstra[r] % KANT : 0; }; std::vector<int> langs{0}, sti{0}; for (size_t i = 1; i < ut.size(); ++i) { const size_t r = size_t(nr(ut[i])); langs.push_back(langs.back() + tungt(r)); sti.push_back(sti.back() + (stier && !ekstra[r])); }
	const auto snarvei = [&](size_t i, size_t j) { if (sti[j] > sti[i]) return false; int rom = langs[j] - langs[i] + tungt(size_t(nr(ut[i]))); return Strek(ut[i].first, ut[i].second, ut[j].first, ut[j].second, [&](int x, int y) { const size_t r = size_t(nr({x, y})); rom -= tungt(r); return !vann[r] && rom >= 0; }); };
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
		for (const int luft : LUFT) { const Boks k{std::min(s.first, t.first) - luft, std::min(s.second, t.second) - luft, std::max(s.first, t.first) + luft, std::max(s.second, t.second) + luft}; v.lest.push_back(k); ny = Rundt(s, t, k, [&](int x, int y) { return vaat(x, y) ? Grunn::Vann : Grunn::Aapent; }, uti); if (!uti) break; }
		std::vector<std::pair<P, bool>> inn; for (const P& q : ny) if (q != a && q != b) inn.push_back({q, false}); if (!inn.empty() && t != b) inn.back().second = true;
		p[i].second = s != a; p.insert(p.begin() + long(i) + 1, inn.begin(), inn.end()); if (s == a) ++i; // stykket fram til omveien ses på en gang til, for det er ikke helt den samme streken
	}
	for (const auto& q : p) { v.langt.push_back(v.punkter.empty() ? 0.0 : v.langt.back() + std::hypot(q.first.first - v.punkter.back().first, q.first.second - v.punkter.back().second)); v.punkter.push_back(q.first); }
	return v;
}

Punkt Vei::Etter(double d) const
{
	size_t i = 1; while (i + 1 < langt.size() && langt[i] < d) ++i;
	const double l = langt[i] - langt[i - 1], q = l > 0 ? (d - langt[i - 1]) / l : 0; // under 0 før den første har gått like langt som rekken er lang
	return {punkter[i - 1].first + (punkter[i].first - punkter[i - 1].first) * q, punkter[i - 1].second + (punkter[i].second - punkter[i - 1].second) * q};
}

Punkt Utenom(const Vei& hele, double d, std::map<std::tuple<int, int, int>, Vei>& stykker, int a, int b, const Slags& slags)
{
	const double slutt = hele.langt.back(); if (d < 0 || d > slutt || slutt < 1) return hele.Etter(d); // rekken står fortsatt hjemme
	const int antall = std::max(1, int(slutt / STYKKE)), nr = std::min(antall - 1, int(d / slutt * antall)); auto i = stykker.find({a, b, nr});
	if (i == stykker.end())
	{
		const auto ende = [&](int n) // den nærmeste åpne ruten, samme for begge stykkene som møtes der. Byene selv er alltid der de er
		{
			const Punkt p = hele.Etter(slutt * n / antall); const P midt{int(std::floor(p.x + 0.5)), int(std::floor(p.y + 0.5))}; if (n == 0 || n == antall) return midt; P best = midt; int bd = 1 << 30;
			for (int y = -9; y <= 9; ++y) for (int x = -9; x <= 9; ++x) if (const int v = x * x + y * y; v < bd) if (const Grunn g = slags(midt.first + x, midt.second + y); g == Grunn::Aapent || g == Grunn::Sti) { bd = v; best = {midt.first + x, midt.second + y}; }
			return best;
		};
		const P s = ende(nr), t = ende(nr + 1); Boks k{std::min(s.first, t.first), std::min(s.second, t.second), std::max(s.first, t.first), std::max(s.second, t.second)};
		for (double q = slutt * nr / antall; q <= slutt * (nr + 1) / antall; q += 1) { const Punkt p = hele.Etter(q); const int x = int(std::floor(p.x + 0.5)), y = int(std::floor(p.y + 0.5)); k = {std::min(k.x0, x), std::min(k.y0, y), std::max(k.x1, x), std::max(k.y1, y)}; } // den tørre veien er alltid med
		bool uti = false; Vei v; for (const P& p : Rundt(s, t, {k.x0 - SMAALUFT, k.y0 - SMAALUFT, k.x1 + SMAALUFT, k.y1 + SMAALUFT}, slags, uti, true)) { v.langt.push_back(v.punkter.empty() ? 0.0 : v.langt.back() + std::hypot(p.first - v.punkter.back().first, p.second - v.punkter.back().second)); v.punkter.push_back(p); }
		if (v.punkter.size() < 2) { v.punkter.push_back(v.punkter[0]); v.langt.push_back(0); }
		i = stykker.emplace(std::tuple{a, b, nr}, std::move(v)).first;
	}
	return i->second.Etter(i->second.langt.back() * std::clamp(d / slutt * antall - nr, 0.0, 1.0));
}
}

// ------------------------------------------------ koblingen til bygda
namespace gard
{
using P2 = std::pair<int, int>;
// Veien mellom byene flokken går mellom. Nytt land teller bare for de veiene som går der
const ferdsel::Vei& Bygd::Flokkvei(const nabo::Flokk& f, const nabo::Bygda& vi) const
{
	using namespace ferdsel; const int hx = HjorneX(), hy = HjorneY();
	if (flokkveier.felt > felt_.size() || flokkveier.land != startkart) { flokkveier = {}; flokkveier.land = startkart; }
	for (; flokkveier.felt < felt_.size(); ++flokkveier.felt)
	{
		const int x = felt_[flokkveier.felt] % ramme * FELTB - hx, y = felt_[flokkveier.felt] / ramme * FELTH - hy; const Boks b{x, y, x + FELTB - 1, y + FELTH - 1};
		for (auto i = flokkveier.vei.begin(); i != flokkveier.vei.end();) if (std::any_of(i->second.lest.begin(), i->second.lest.end(), [&](const Boks& q) { return q.Rorer(b); })) i = flokkveier.vei.erase(i); else ++i;
	}
	const int a = std::min(f.fra, f.til), b = std::max(f.fra, f.til);
	auto i = flokkveier.vei.find({a, b}); if (i == flokkveier.vei.end())
	{
		const auto sted = [&](int by) { return by == nabo::VI ? P2{vi.x, vi.y} : P2{utland.byer[size_t(by)].x, utland.byer[size_t(by)].y}; }; const P2 fra = sted(a), til = sted(b);
		i = flokkveier.vei.emplace(std::pair{a, b}, ferdsel::Finn(fra.first, fra.second, til.first, til.second, [&](int x, int y) { return Vann(x + hx, y + hy); })).first;
	}
	return i->second;
}
static bool Mot(const nabo::Flokk& f) { return (f.fra > f.til) != f.hjem; } // om de går fra byen med det høyeste nummeret
// Der flokken er, bak ruter bak den første, i ruter regnet fra HjorneX og HjorneY
ferdsel::Punkt Bygd::Underveis(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn, double bak) const { const double del = nabo::Gaatt(f, vi, dogn); return Flokkvei(f, vi).Ved(Mot(f) ? 1 - del : del, Mot(f) ? -bak : bak); }
// Det samme for skjermen, utenom trær og stein og langs stier
ferdsel::Grunn Bygd::Grunnen(int x, int y) const
{
	using ferdsel::Grunn; if (x < 0 || y < 0 || x >= B || y >= H) return Grunn::Aapent; if (Vann(x, y)) return Grunn::Vann;
	if (const Ting* t = Paa(x, y); (t && Hindrer(t->slag)) || (kjent[size_t(y) * B + x] && sperret[size_t(y) * B + x])) return Grunn::Stengt; return Veien(x, y) || stier.Trinn(x - HjorneX(), y - HjorneY()) >= sti::Nivaa::Trakk ? Grunn::Sti : Grunn::Aapent;
}
ferdsel::Punkt Bygd::Utenom(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn, double bak) const
{
	if (smaaveier.dag != vi.dag || smaaveier.felt != felt_.size() || smaaveier.land != startkart) { smaaveier.stykker.clear(); smaaveier.dag = vi.dag; smaaveier.felt = felt_.size(); smaaveier.land = startkart; }
	const ferdsel::Vei& hele = Flokkvei(f, vi); const double del = nabo::Gaatt(f, vi, dogn), l = hele.langt.back(); return ferdsel::Utenom(hele, Mot(f) ? l * (1 - del) + bak : l * del - bak, smaaveier.stykker, std::min(f.fra, f.til), std::max(f.fra, f.til), [&](int x, int y) { return Grunnen(x + HjorneX(), y + HjorneY()); });
}
}
