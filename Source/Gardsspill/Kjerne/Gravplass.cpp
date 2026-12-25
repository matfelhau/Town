#include "Bygd.h"

#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

// Gravplassen: en firkant åpen mark utenfor husene og åkrene, som bygda velger når den første dør. Når den er full, velges en ny så nær som mulig.
// Marken er bare til tegning og sperrer ingenting, så spilleren kan bygge på det som er ledig. Nye graver legges da ved siden av. Ingen bygger oppå en grav. Skogvokteren planter ikke der.
namespace gard
{
constexpr int LANGT = 40, NAERT = 9, LINJER = 2, TREHOYDE = 3, BYGD = -10000; // så langt fra bålet letes det, så nær det kan ligge, ruter mellom radene, ruter et tre skjuler bak seg, og en rute som aldri kan være med
struct Maal { int b, h, luft, minst; bool synlig; }; // luft er ruter til nærmeste hus, åker og lager, og minst er så mange ruter som må være ledige. synlig krever at ingen trær foran skjuler dem
constexpr Maal STORRELSER[] = {{8, 5, 4, 40, true}, {8, 5, 2, 40, true}, {6, 3, 2, 18, true}, {10, 7, 2, 30, true}, {10, 7, 1, 18, true}, {10, 7, 1, 10, true}, {4, 3, 1, 8, true}, {10, 7, 1, 21, false}, {10, 7, 1, 12, false}, {4, 3, 1, 12, false}, {1, 1, 1, 1, false}}; // den første det er plass til. Der skogen er tett, ligger gravene mellom trærne

bool Bygd::Gravmark(int x, int y) const { return std::any_of(gravplasser.begin(), gravplasser.end(), [&](const Gravplass& g) { return x >= g.x && y >= g.y && x < g.x + g.b && y < g.y + g.h; }); }
bool Bygd::Grav(int x, int y, int b, int h) const { return std::any_of(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return g.x >= x && g.y >= y && g.x < x + b && g.y < y + h; }); }

// Et tre er nær fire ruter høyt og tre bredt, et berg nesten like stort, og de skjuler det som ligger bak. I tett skog godtas det (synlig er false), men aldri et tre rett foran
bool Bygd::Gravrute(int x, int y, bool synlig) const
{
	const Ting* t = Paa(x, y); if ((t && t->slag != Slag::Spire) || !Fri(x, y) || Vad(x, y) || !Kjent(x, y)) return false;
	if (const veinett::Rute r(x - HjorneX(), y - HjorneY()); veier.lagt.count(r) || veier.bestilt.count(r)) return false; // ingen skal gå på en vei over gravene
	for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* q = Paa(x + a, y + b); q && q->slag != Slag::Tre && q->slag != Slag::Spire && q->slag != Slag::Plante && q->slag != Slag::Berg && q->slag != Slag::Haug) return false; // ikke inntil noe som er bygget
	for (int b = 1; b <= (synlig ? TREHOYDE : 1); ++b) for (int a = -int(synlig); a <= int(synlig); ++a) if (const Ting* q = Paa(x + a, y + b); q && (q->slag == Slag::Tre || q->slag == Slag::Berg)) return false;
	return true;
}

Bygd::Gravplass Bygd::NyGravplass(bool synlig) const
{
	const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]); const int mx = baal ? baal->x : B / 2, my = baal ? baal->y : H / 2;
	const int x0 = std::max(0, mx - LANGT), y0 = std::max(0, my - LANGT), b = std::min(B, mx + LANGT + 1) - x0, h = std::min(H, my + LANGT + 1) - y0; const auto start = VedBaalet(sperret);
	std::vector<int> ledig(size_t(b) * h); for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x)
	{
		const int i = x0 + x, j = y0 + y; ledig[size_t(y) * b + x] = Gravmark(i, j) || Vann(i, j) ? BYGD : Gravrute(i, j, synlig) && (start.empty() || VedVei(start, j * B + i));
	}
	for (const auto& g : graver) if (g.x >= x0 && g.y >= y0 && g.x < x0 + b && g.y < y0 + h) ledig[size_t(g.y - y0) * b + (g.x - x0)] = 0;
	std::vector<const Ting*> bygg; for (int s = 0; s < int(std::size(etter)); ++s) if (const Slag q = Slag(s); Vegger(q) || q == Slag::Lager || q == Slag::Aaker || q == Slag::Tomt || q == Slag::Port || q == Slag::Sted) for (const int id : Alle(q)) if (const Ting& t = ting.at(id); t.x < x0 + b + 8 && t.y < y0 + h + 8 && t.x + t.b > x0 - 8 && t.y + t.h > y0 - 8) bygg.push_back(&t);
	std::vector<int> sum(size_t(b + 1) * (h + 1)); for (const Maal& m : STORRELSER) if (m.synlig == synlig)
	{
		std::vector<int> her = ledig; for (const Ting* t : bygg) for (int y = std::max(0, t->y - y0 - m.luft); y < std::min(h, t->y - y0 + t->h + m.luft); ++y) for (int x = std::max(0, t->x - x0 - m.luft); x < std::min(b, t->x - x0 + t->b + m.luft); ++x) her[size_t(y) * b + x] = BYGD;
		for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) sum[size_t(y + 1) * (b + 1) + x + 1] = her[size_t(y) * b + x] + sum[size_t(y) * (b + 1) + x + 1] + sum[size_t(y + 1) * (b + 1) + x] - sum[size_t(y) * (b + 1) + x];
		Gravplass best; int bd = 1 << 30; for (int y = 0; y + m.h <= h; ++y) for (int x = 0; x + m.b <= b; ++x)
		{
			if (sum[size_t(y + m.h) * (b + 1) + x + m.b] - sum[size_t(y) * (b + 1) + x + m.b] - sum[size_t(y + m.h) * (b + 1) + x] + sum[size_t(y) * (b + 1) + x] < m.minst) continue;
			const int fra = std::max({x0 + x - mx, mx - (x0 + x + m.b - 1), y0 + y - my, my - (y0 + y + m.h - 1)}); if (fra < NAERT) continue;
			// nær den forrige når det finnes en, ellers nær bålet
			const Gravplass* f = gravplasser.empty() ? nullptr : &gravplasser.back(); const int d = std::abs(2 * (x0 + x) + m.b - (f ? 2 * f->x + f->b : 2 * mx)) + std::abs(2 * (y0 + y) + m.h - (f ? 2 * f->y + f->h : 2 * my)); if (d < bd) { bd = d; best = {x0 + x, y0 + y, m.b, m.h}; }
		}
		if (best.b) return best;
	}
	return {};
}

// Den neste ledige ruten på gravplassen. false når det ikke er mark noe sted
bool Bygd::Gravsted(int& x, int& y)
{
	for (const bool synlig : {true, false})
	{
		const auto ledig = [&](int i, int j) { return Gravrute(i, j, synlig) && std::none_of(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return g.x == i && g.y == j; }); };
		for (int gang = 0; gang < 2; ++gang)
		{
			for (const Gravplass& g : gravplasser) for (int j = g.y; j < g.y + g.h; j += LINJER) for (int i = g.x; i < g.x + g.b; ++i) if (ledig(i, j)) { x = i; y = j; return true; }
			if (const Gravplass ny = NyGravplass(synlig); ny.b) gravplasser.push_back(ny); else break;
		}
	}
	return false;
}

// Delen GRAVPLASS i lagringen. Gravene fra før blir liggende der de er, og bygda velger en plass til den neste
void Bygd::SkrivGravplass(std::ostream& o) const { o << gravplasser.size() << ' '; for (const Gravplass& g : gravplasser) o << g.x << ' ' << g.y << ' ' << g.b << ' ' << g.h << ' '; }
bool Bygd::LesGravplass(std::istream& i)
{
	int n = 0; i >> n; if (!i || n < 0 || n > 100000) return false;
	while (n--) { Gravplass g; i >> g.x >> g.y >> g.b >> g.h; if (!i || g.x < 0 || g.y < 0 || g.b < 1 || g.h < 1 || g.b > 64 || g.h > 64 || g.x + g.b > B || g.y + g.h > H) return false; gravplasser.push_back(g); }
	return true;
}
}
