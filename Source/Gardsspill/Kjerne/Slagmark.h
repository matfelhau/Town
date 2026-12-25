#pragma once
// Hvor man kan gå i utsnittet et slag skjer i. Brukes både når bygda blir angrepet (Slagene.cpp) og når den angriper en by (Krigstog.cpp).
// Der vann eller tett skog stenger hele veien, finnes det en vei gjennom, og den åpnes først når noen må den veien.
#include "Herjing.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <queue>

namespace gard::herjing
{
struct Slagmark
{
	Slag& s; int start = -1; std::vector<int> kost, fra; std::vector<uint8_t> bygg, tatt;
	explicit Slagmark(Slag& slag) : s(slag), kost(slag.flate.size(), 1 << 29), fra(slag.flate.size(), -1), bygg(slag.flate.size(), 0), tatt(slag.flate.size(), 0)
	{
		const auto merk = [&](const auto& q) { for (int y = q.y; y < q.y + q.h; ++y) for (int x = q.x; x < q.x + q.b; ++x) if (s.Inne(x, y)) bygg[size_t(y) * size_t(s.B) + size_t(x)] = 1; }; for (const Hus& q : s.hus) merk(q); for (const Lager& q : s.lager) merk(q);
	}
	// fra den ledige ruten nærmest x, y. Gir false når det ikke finnes noen
	bool Finn(int x, int y)
	{
		int d0 = 1 << 30; for (int j = 0; j < s.H; ++j) for (int i = 0; i < s.B; ++i) if (const int d = std::abs(i - x) + std::abs(j - y); d < d0 && s.flate[size_t(j) * size_t(s.B) + size_t(i)] == Flate::Fri) { d0 = d; start = j * s.B + i; }
		if (start < 0) return false;
		using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> neste; kost[size_t(start)] = 0; neste.push({0, start});
		while (!neste.empty())
		{
			const auto [d, r] = neste.top(); neste.pop(); if (d > kost[size_t(r)]) continue;
			for (const auto& [i, j] : {P{1, 0}, P{-1, 0}, P{0, 1}, P{0, -1}}) { const int nx = r % s.B + i, ny = r / s.B + j; if (!s.Inne(nx, ny)) continue; const size_t q = size_t(ny) * size_t(s.B) + size_t(nx); if (bygg[q]) continue; const int c = d + (s.flate[q] != Flate::Stengt ? 0 : 1); if (c < kost[q]) { kost[q] = c; fra[q] = r; neste.push({c, int(q)}); } }
		}
		return true;
	}
	// nærmeste ledige rute man kan gå fra
	int Plass(int x, int y)
	{
		int best = -1, bd = 1 << 30; for (int r = 0; r < s.B * s.H; ++r) if (!kost[size_t(r)] && !tatt[size_t(r)] && s.flate[size_t(r)] == Flate::Fri) if (const int d = (r % s.B - x) * (r % s.B - x) + (r / s.B - y) * (r / s.B - y); d < bd) { bd = d; best = r; }
		if (best >= 0) tatt[size_t(best)] = 1; return best;
	}
	// ruten ved kanten de kommer inn fra, når retningen fra midten er vx, vy. Åpner veien inn. -1 når det ikke går
	int Innfall(double vx, double vy)
	{
		const int b = s.B, h = s.H; const double l = std::max(1.0, std::max(std::abs(vx) / b, std::abs(vy) / h)), kx = b / 2.0 + vx / l / 2, ky = h / 2.0 + vy / l / 2; int port = -1; double pd = 1e18;
		for (int r = 0; r < b * h; ++r) if ((r % b == 0 || r / b == 0 || r % b == b - 1 || r / b == h - 1) && kost[size_t(r)] < 1 << 29) if (const double d = kost[size_t(r)] * 1e6 + (r % b - kx) * (r % b - kx) + (r / b - ky) * (r / b - ky); d < pd) { pd = d; port = r; }
		for (int r = port; r >= 0 && r != start; r = fra[size_t(r)]) { if (s.flate[size_t(r)] == Flate::Stengt) s.flate[size_t(r)] = Flate::Fri; kost[size_t(r)] = 0; }
		return port;
	}
};
}
