#pragma once
// En ferdig bygd i en stor, utforsket verden, til ytelsesprøvene: ytelse_test.cpp prøver reglene, og Ytelse.cpp prøver selve spillet.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <cstdlib>

namespace storbygd
{
using namespace gard;
// Åpent land på b x h ruter midt i en ramme på B x H. Utenfor er alt stengt, slik uutforsket land skal være
inline Bygd Verden(int b, int h, int B, int H, int folk, uint32_t fro = 7, int aapent = 3) // aapent er så mange ruter det er fra bålet til det nærmeste huset
{
	Kart k = LagKart(fro, b, h); Bygd g; g.Start(B, H); const int ox = (B - k.B) / 2, oy = (H - k.H) / 2, cx = k.sx + ox, cy = k.sy + oy;
	if (B > k.B || H > k.H) std::fill(g.vann.begin(), g.vann.end(), uint8_t(1));
	for (int y = 0; y < k.H; ++y) for (int x = 0; x < k.B; ++x) { const size_t r = size_t(y + oy) * B + x + ox, q = size_t(y) * k.B + x; g.vann[r] = k.vann[q]; g.vad[r] = k.vad[q]; g.biom[r] = k.biom[q]; }
	int id = 1000000; const auto legg = [&](Slag s, const std::vector<Kart::Punkt>& p, int m) { for (auto [x, y] : p) { Ting t; t.id = id++; t.slag = s; t.x = x + ox; t.y = y + oy; t.mengde = m; g.ting.emplace_hint(g.ting.end(), t.id, t); } };
	legg(Slag::Berg, k.berg, 40); legg(Slag::Tre, k.traer, 0);
	g.NyTing(Slag::Baal, cx, cy); { const int l = g.NyTing(Slag::Lager, cx - 2 - aapent, cy - 2, 3, 2); g.GiVarer(l, VED, 100); g.GiVarer(l, KAAL, 140); }
	// et hus til fire, et lager til tolv og en åker til hver, så nær bålet som det er plass med en åpen rute rundt
	const auto bygg = [&](Slag s, int n) { int B1, H1; Bygd::Storrelse(s, B1, H1); for (int d = aapent; n > 0 && d < 60; ++d) for (int y = cy - d; y <= cy + d && n > 0; ++y) for (int x = cx - d; x <= cx + d && n > 0; ++x) { if (std::max(std::abs(x - cx), std::abs(y - cy)) != d) continue; bool ok = true; const int m = s == Slag::Aaker ? 0 : 1; for (int j = y - m; j < y + H1 + m && ok; ++j) for (int i = x - m; i < x + B1 + m && ok; ++i) { const Ting* t = g.Paa(i, j); ok = (!t || t->slag == Slag::Tre) && i >= 0 && j >= 0 && i < B && j < H && !g.vann[size_t(j) * B + i] && !g.vad[size_t(j) * B + i]; }
		if (!ok) continue; for (int j = y - m; j < y + H1 + m; ++j) for (int i = x - m; i < x + B1 + m; ++i) if (const Ting* t = g.Paa(i, j)) g.ting.erase(t->id); const int ny = g.NyTing(s, x, y, B1, H1); if (s == Slag::Lager) { g.GiVarer(ny, VED, 60); g.GiVarer(ny, KAAL, 100); } --n; } };
	bygg(Slag::Lager, folk / 12); bygg(Slag::Hus, (folk + 3) / 4); bygg(Slag::Aaker, folk);
	const char* N[] = {"Ida", "Bo", "Ned", "Ada", "Rosa", "Tor", "Finn", "Liv"}; const Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Hogg, Jobb::Fiske, Jobb::Baer, Jobb::Dyrk};
	int n = 0; for (int d = 1; n < folk && d < 60; ++d) for (int y = cy - d; y <= cy + d && n < folk; ++y) for (int x = cx - d; x <= cx + d && n < folk; ++x) if (std::max(std::abs(x - cx), std::abs(y - cy)) == d && g.Fri(x, y) && !g.Paa(x, y)) { const int f = g.NyFolk(N[n % 8], x, y); g.GiJobb(f, J[n % 8]); ++n; }
	return g;
}
}
