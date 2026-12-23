#include "Kart.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <queue>
#include <utility>

namespace gard
{
namespace
{
constexpr int KDX[4] = {1, -1, 0, 0}, KDY[4] = {0, 0, 1, -1}, LANGT = 1 << 29;
// tolv retninger rundt start, ganger 1000
constexpr int RETX[12] = {1000, 866, 500, 0, -500, -866, -1000, -866, -500, 0, 500, 866};
constexpr int RETY[12] = {0, 500, 866, 1000, 866, 500, 0, -500, -866, -1000, -866, -500};

using Punkt = Kart::Punkt;
struct Sted { int x, y, biom; };

struct Kartlager
{
	Kart k; int B, H; uint32_t rng;
	std::vector<Sted> sted;               // sted 0 er skogen rundt start
	std::vector<uint8_t> vekt[BIOMER];    // hvor mye av hvert biom en rute har, 0 til 100. Gir myke grenser
	std::vector<uint8_t> tre, stein;

	Kartlager(uint32_t fro, int b, int h) : B(b), H(h), rng(fro * 7919u + 17u)
	{
		k.B = b; k.H = h; k.fro = fro; const size_t n = size_t(b) * h;
		for (auto* v : {&k.biom, &k.vann, &k.vad, &k.sti, &tre, &stein}) v->assign(n, 0);
		for (auto& v : vekt) v.assign(n, 0);
	}

	// Aldri to kall i samme uttrykk: rekkefølgen er ikke lik i alle kompilatorer
	int Slump(int n) { rng = rng * 1664525u + 1013904223u; return int((rng >> 8) % uint32_t(n)); }
	bool Inne(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H; }
	static int Rot(int n) { return int(std::sqrt(double(n))); }
	int FraStart(int x, int y) const { const int a = x - k.sx, b = y - k.sy; return a * a + 2 * b * b; }

	// ------------------------------------------------ jevn støy, 0 til 1023
	uint32_t Kryss(int x, int y, uint32_t lag) const
	{
		uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + (k.fro + lag * 101u) * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u; h = (h ^ (h >> 16)) * 2654435761u; return (h ^ (h >> 15)) & 1023u;
	}
	int EnStoy(int x, int y, int s, uint32_t lag) const
	{
		x += 4096 * s; y += 4096 * s; const int a = x / s, b = y / s; // holder tallene positive utenfor kartet også
		auto mykt = [&](int d) { const int t = d * 256 / s; return t * t * (768 - 2 * t) / 65536; };
		const int u = mykt(x % s), v = mykt(y % s);
		const int o = int(Kryss(a, b, lag)) * (256 - u) + int(Kryss(a + 1, b, lag)) * u, n = int(Kryss(a, b + 1, lag)) * (256 - u) + int(Kryss(a + 1, b + 1, lag)) * u;
		return (o / 256 * (256 - v) + n / 256 * v) / 256;
	}
	int Stoy(int x, int y, int s, uint32_t lag) const { return (EnStoy(x, y, s, lag) * 2 + EnStoy(x, y, std::max(2, s / 2), lag + 50)) / 3; }

	// ------------------------------------------------ biomer
	void Biomer()
	{
		k.sx = B / 2 - 6 + Slump(13); k.sy = H / 2 - 4 + Slump(9);
		sted.push_back({k.sx, k.sy, int(Biom::Skog)});
		// Rundt start ligger tolv steder i en ring. Hvert biom får minst to naboer på rad, resten deles ut tilfeldig
		int rekke[BIOMER] = {0, 1, 2, 3}, antall[BIOMER] = {2, 2, 2, 2}; for (int i = 3; i > 0; --i) std::swap(rekke[i], rekke[Slump(i + 1)]);
		std::vector<int> ring; for (int i = 0; i < 2; ++i) ++antall[Slump(BIOMER)];
		for (int b : rekke) for (int i = 0; i < antall[b]; ++i) ring.push_back(b);
		for (int i = 0; i < 2; ++i) { const int p = Slump(int(ring.size()) + 1), b = Slump(BIOMER); ring.insert(ring.begin() + p, b); }
		const int vri = Slump(12);
		for (int i = 0; i < 12; ++i)
		{
			const int r = (i + vri) % 12, langt = 330 + Slump(110);
			sted.push_back({k.sx + RETX[r] * B / 1000 * langt / 1000, k.sy + RETY[r] * H / 1000 * langt / 1000, ring[i]});
		}
		for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x)
		{
			// bøy grensene, så de ikke blir rette streker, men la skogen like ved start være i fred
			const int boy = std::clamp(Rot(FraStart(x, y)) - 8, 0, 16), a = x + (Stoy(x, y, 18, 1) - 512) * boy / 512, b = y + (Stoy(x, y, 18, 2) - 512) * boy / 512;
			int d[BIOMER] = {LANGT, LANGT, LANGT, LANGT}, best = 0;
			for (size_t i = 0; i < sted.size(); ++i)
			{
				const int u = a - sted[i].x, v = b - sted[i].y; int n = Rot((u * u + v * v) * 64);
				if (!i) n = std::max(0, n - 12 * 8); // startskogen er romsligere enn resten
				d[sted[i].biom] = std::min(d[sted[i].biom], n);
			}
			for (int i = 1; i < BIOMER; ++i) if (d[i] < d[best]) best = i;
			int sum = 0, w[BIOMER]; for (int i = 0; i < BIOMER; ++i) { w[i] = std::max(0, 72 - (d[i] - d[best])); sum += w[i]; }
			for (int i = 0; i < BIOMER; ++i) vekt[i][size_t(y) * B + x] = uint8_t(w[i] * 100 / sum);
			k.biom[size_t(y) * B + x] = uint8_t(best);
		}
		// små flekker som ble klippet av når grensene ble bøyd, går inn i biomet rundt
		while (Flekker()) {}
	}
	bool Flekker()
	{
		bool endret = false; std::vector<uint8_t> sett(size_t(B) * H, 0);
		for (int r = 0; r < B * H; ++r)
		{
			if (sett[r]) continue;
			const uint8_t b = k.biom[r]; int nabo = -1; std::vector<int> flekk{r}; sett[r] = 1;
			for (size_t i = 0; i < flekk.size(); ++i) for (int j = 0; j < 4; ++j)
			{
				const int x = flekk[i] % B + KDX[j], y = flekk[i] / B + KDY[j]; if (!Inne(x, y)) continue;
				const int n = y * B + x; if (k.biom[n] != b) nabo = k.biom[n]; else if (!sett[n]) { sett[n] = 1; flekk.push_back(n); }
			}
			if (flekk.size() < 80 && nabo >= 0) { endret = true; for (int n : flekk) k.biom[n] = uint8_t(nabo); }
		}
		return endret;
	}

	// ------------------------------------------------ vann
	// stedet av biomet b som ligger nærmest start, så elven og stiene ikke går for langt
	Sted Naermest(Biom b) const
	{
		Sted s = sted[1]; int d = LANGT;
		for (size_t i = 1; i < sted.size(); ++i) if (sted[i].biom == int(b) && FraStart(sted[i].x, sted[i].y) < d) { d = FraStart(sted[i].x, sted[i].y); s = sted[i]; }
		return s;
	}
	Punkt Utenfor(const Sted& s) const // rett ut fra start, gjennom stedet og litt forbi kanten
	{
		for (int i = 100;; i += 5) { const Punkt p{k.sx + (s.x - k.sx) * i / 100, k.sy + (s.y - k.sy) * i / 100}; if (p.x < -8 || p.y < -8 || p.x > B + 8 || p.y > H + 8) return p; }
	}

	// En myk kurve gjennom punktene, der naboruter henger sammen. Svinger mer jo lenger den er fra start
	std::vector<Punkt> Kurve(const std::vector<Punkt>& p, uint32_t lag) const
	{
		std::vector<Punkt> ut;
		for (size_t i = 0; i + 1 < p.size(); ++i)
		{
			const Punkt a = p[i ? i - 1 : 0], b = p[i], c = p[i + 1], d = p[std::min(i + 2, p.size() - 1)];
			for (int t = 0; t < 512; ++t)
			{
				auto midt = [&](long long q, long long r, long long s, long long u) { const long long T = t; return int((2 * r * 134217728 + (s - q) * T * 262144 + (2 * q - 5 * r + 4 * s - u) * T * T * 512 + (3 * r - q - 3 * s + u) * T * T * T) / 268435456); };
				int x = midt(a.x, b.x, c.x, d.x), y = midt(a.y, b.y, c.y, d.y); const int sving = std::clamp(Rot(FraStart(x, y)) - 16, 0, 14), nx = Stoy(x, y, 16, lag), ny = Stoy(x, y, 16, lag + 1);
				x += (nx - 512) * sving / 512; y += (ny - 512) * sving / 512;
				if (ut.empty() || ut.back().x != x || ut.back().y != y) ut.push_back({x, y});
			}
		}
		return ut;
	}

	// Graver elven. bred er radius i kvadrat ganger 4. forste: hvor på elven det første vadestedet ligger
	void Grav(const std::vector<Punkt>& elv, int bred, int forste)
	{
		constexpr int MELLOM = 26; std::vector<int> naer(size_t(B) * H, LANGT), hvor(size_t(B) * H, 0);
		for (size_t i = 0; i < elv.size(); ++i)
		{
			const int r2 = bred + Stoy(elv[i].x, elv[i].y, 12, 7) / 90;
			for (int y = elv[i].y - 4; y <= elv[i].y + 4; ++y) for (int x = elv[i].x - 4; x <= elv[i].x + 4; ++x)
			{
				const int a = x - elv[i].x, b = y - elv[i].y, d = (a * a + b * b) * 4; if (!Inne(x, y) || d > r2 || FraStart(x, y) < 160) continue;
				const int r = y * B + x; if (d < naer[r]) { naer[r] = d; hvor[r] = int(i); }
			}
		}
		for (int r = 0; r < B * H; ++r) if (naer[r] < LANGT)
		{
			const bool grunt = ((hvor[r] - forste) % MELLOM + MELLOM) % MELLOM < 4;
			if (grunt && !k.vann[r]) k.vad[r] = 1; else if (!grunt) { k.vann[r] = 1; k.vad[r] = 0; }
		}
	}

	void Sjo(int cx, int cy, int rx, int ry, uint32_t lag)
	{
		for (int y = std::max(0, cy - ry * 2); y < std::min(H, cy + ry * 2 + 1); ++y) for (int x = std::max(0, cx - rx * 2); x < std::min(B, cx + rx * 2 + 1); ++x)
		{
			const int a = (x - cx) * 100 / rx, b = (y - cy) * 100 / ry, kant = 60 + Stoy(x, y, 8, lag) * 80 / 1023;
			if (a * a + b * b < kant * kant && FraStart(x, y) > 330) { k.vann[size_t(y) * B + x] = 1; k.vad[size_t(y) * B + x] = 0; }
		}
	}

	void Vann()
	{
		// Hovedelven kommer fra fjellet, går like forbi start og ender i innsjøen i myra
		const Sted fjell = Naermest(Biom::Fjell), myr = Naermest(Biom::Myr);
		int mx = (fjell.x - k.sx) * 100 / B + (myr.x - k.sx) * 100 / B, my = (fjell.y - k.sy) * 100 / H + (myr.y - k.sy) * 100 / H;
		if (mx * mx + my * my < 150) { mx = -(myr.y - k.sy); my = myr.x - k.sx; } // rett overfor hverandre: gå rundt på den ene siden
		const int l = std::max(1, Rot(mx * mx + 2 * my * my)); const Punkt forbi{k.sx + mx * 18 / l, k.sy + my * 18 / l};
		const auto elv = Kurve({Utenfor(fjell), {fjell.x, fjell.y}, forbi, {myr.x, myr.y}, Utenfor(myr)}, 10);
		int naer = 0; for (size_t i = 0; i < elv.size(); ++i) if (FraStart(elv[i].x, elv[i].y) < FraStart(elv[size_t(naer)].x, elv[size_t(naer)].y)) naer = int(i);
		const int side = Slump(2) ? 6 : -9; Grav(elv, 14, naer + side); // vadested nær start, men ikke midt i fiskeplassen

		// En smalere bekk gjennom enga, ut i hovedelven, hvis den ikke må gjennom lysningen
		const Sted eng = Naermest(Biom::Eng); Punkt ut = elv[0]; int d = LANGT;
		for (const Punkt& p : elv) if (Inne(p.x, p.y)) { const int a = p.x - eng.x, b = p.y - eng.y; if (a * a + b * b < d) { d = a * a + b * b; ut = p; } }
		const auto bekk = Kurve({Utenfor(eng), {eng.x, eng.y}, ut}, 20);
		bool rom = true; for (const Punkt& p : bekk) rom &= FraStart(p.x, p.y) > 220;
		if (rom) Grav(bekk, 4, 8 + Slump(16));

		{ const int rx = 9 + Slump(5), ry = 7 + Slump(4); Sjo(myr.x, myr.y, rx, ry, 30); }
		for (size_t i = 1; i < sted.size(); ++i)
		{
			const Sted s = sted[i]; const int dx = Slump(9) - 4, dy = Slump(7) - 3;
			if (s.biom == int(Biom::Myr) && (s.x != myr.x || s.y != myr.y)) Sjo(s.x + dx, s.y + dy, 6, 4, 31); // flere tjern i myra
			if (s.biom == int(Biom::Fjell) && (s.x != fjell.x || s.y != fjell.y) && dx > 0) Sjo(s.x + dx, s.y + dy, 4, 3, 32); // og av og til et fjellvann
		}
		// små pytter spredt i myra
		for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x) { const size_t r = size_t(y) * B + x; if (vekt[int(Biom::Myr)][r] > 75 && !k.vad[r] && Stoy(x, y, 7, 33) > 690) k.vann[r] = 1; }
	}

	// ------------------------------------------------ alt land skal kunne nås fra start, om man hogger trær
	bool Stengt(int r) const { return k.vann[r] || stein[r]; }
	std::vector<int> Flom(int fra, std::vector<uint8_t>& sett) const
	{
		std::vector<int> ut{fra}; sett[fra] = 1;
		for (size_t i = 0; i < ut.size(); ++i) for (int j = 0; j < 4; ++j)
		{
			const int x = ut[i] % B + KDX[j], y = ut[i] / B + KDY[j]; if (!Inne(x, y)) continue;
			const int n = y * B + x; if (!sett[n] && !Stengt(n)) { sett[n] = 1; ut.push_back(n); }
		}
		return ut;
	}
	void Forbind()
	{
		std::vector<uint8_t> naadd(size_t(B) * H, 0), her(size_t(B) * H, 0); Flom(k.sy * B + k.sx, naadd);
		for (int r = 0; r < B * H; ++r)
		{
			if (naadd[r] || Stengt(r)) continue;
			const auto lomme = Flom(r, her);
			if (lomme.size() < 14)
			{
				// en liten lomme fylles med det som stenger den inne
				int vaatt = 0; for (int n : lomme) for (int j = 0; j < 4; ++j) { const int x = n % B + KDX[j], y = n / B + KDY[j]; if (Inne(x, y)) vaatt += k.vann[y * B + x] ? 1 : stein[y * B + x] ? -1 : 0; }
				for (int n : lomme) { tre[n] = 0; if (vaatt > 0 || k.vad[n]) { k.vann[n] = 1; k.vad[n] = 0; } else stein[n] = 1; her[n] = 0; }
				continue;
			}
			// en stor får en overgang der det er kortest: vadested gjennom vann, åpning gjennom berg
			std::vector<int> fra(size_t(B) * H, -1); std::vector<int> ko = lomme; int slutt = -1;
			for (size_t i = 0; i < ko.size() && slutt < 0; ++i) for (int j = 0; j < 4; ++j)
			{
				const int x = ko[i] % B + KDX[j], y = ko[i] / B + KDY[j]; if (!Inne(x, y)) continue;
				const int n = y * B + x; if (her[n]) continue;
				her[n] = 1; fra[n] = ko[i]; if (naadd[n]) { slutt = n; break; } ko.push_back(n);
			}
			for (int n = slutt; n >= 0; n = fra[n]) { if (k.vann[n]) { k.vann[n] = 0; k.vad[n] = 1; } stein[n] = 0; }
			for (int n : ko) her[n] = 0;
			if (slutt >= 0) her[slutt] = 0;
			Flom(r, naadd);
		}
	}

	// ------------------------------------------------ trær og berg
	void Vekster()
	{
		// er det lite rygg i støyen akkurat der fjellet ligger, løftes den, så fjellet alltid har stein
		long long sum = 0; int antall = 1; for (int i = 0; i < B * H; ++i) if (k.biom[i] == uint8_t(Biom::Fjell)) { sum += Stoy(i % B, i / B, 11, 41); ++antall; }
		const int loft = std::max(0, 510 - int(sum / antall));
		for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x)
		{
			const size_t r = size_t(y) * B + x; const int lykke = Slump(10000), kast = Slump(26); if (k.vann[r] || k.vad[r] || FraStart(x, y) < 118 + kast) continue;
			const int tett = Stoy(x, y, 9, 40), rygg = Stoy(x, y, 11, 41) + loft;
			// prosent trær: skogen har glenner, enga har små holt, fjellet nesten ingenting, myra spredte kratt
			const int t[BIOMER] = {tett < 330 ? 8 : 72, tett > 700 ? 40 : 2, tett > 640 ? 16 : 2, tett > 600 ? 38 : 7};
			const int b[BIOMER] = {0, 0, std::clamp((rygg - 420) / 3, 6, 80), 0}; // bergrygger med daler imellom
			int pt = 0, pb = 0; for (int i = 0; i < BIOMER; ++i) { pt += t[i] * vekt[i][r]; pb += b[i] * vekt[i][r]; }
			if (lykke < pb) stein[r] = 1; else if (lykke < pb + pt) tre[r] = 1;
		}
		// stein ved start: de tre bergene ved lysningen, og en større knaus like utenfor
		for (const Punkt& p : {Punkt{6, -3}, Punkt{7, -3}, Punkt{6, -4}}) Berg(k.sx + p.x, k.sy + p.y);
		int bx = 0, by = 0, best = -1;
		for (int i = 0; i < 12; ++i) // der det er mest tørt land
		{
			const int x = k.sx + RETX[i] * 16 / 1000, y = k.sy + RETY[i] * 12 / 1000; int n = Slump(12);
			for (int b = -3; b <= 3; ++b) for (int a = -3; a <= 3; ++a) { const int r = (y + b) * B + x + a; if (!k.vann[r] && !k.vad[r]) n += 10; }
			if (n > best) { best = n; bx = x; by = y; }
		}
		for (int b = -2; b <= 2; ++b) for (int a = -3; a <= 3; ++a) if (Slump(100) < 85 - 9 * (a * a + 2 * b * b)) Berg(bx + a, by + b);
	}
	void Berg(int x, int y) { const size_t r = size_t(y) * B + x; if (k.vann[r] || k.vad[r]) return; stein[r] = 1; tre[r] = 0; }

	// ------------------------------------------------ dyretråkk, så ingen må hogge seg fram til resten av kartet
	void Stier()
	{
		using P = std::pair<int, int>; std::vector<int> avst(size_t(B) * H, LANGT), fra(size_t(B) * H, -1);
		auto fast = [&](int r) { return k.vann[r] || (stein[r] && k.Lysning(r % B, r / B)); }; // vann, og bergene ved bålet som skal bli stående
		std::priority_queue<P, std::vector<P>, std::greater<P>> q; const int start = k.sy * B + k.sx; avst[start] = 0; q.push({0, start});
		while (!q.empty())
		{
			const auto [d, r] = q.top(); q.pop(); if (d > avst[r]) continue;
			for (int j = 0; j < 8; ++j)
			{
				const int gx = r % B, gy = r / B, dx = j < 4 ? KDX[j] : j % 2 * 2 - 1, dy = j < 4 ? KDY[j] : j / 6 * 2 - 1, x = gx + dx, y = gy + dy; if (!Inne(x, y)) continue;
				const int n = y * B + x; if (fast(n) || (j > 3 && (fast(gy * B + x) || fast(y * B + gx)))) continue;
				const int s = Stoy(x, y, 8, 60), pris = d + (10 + std::max(0, s - 300) / 12 + (stein[n] ? 60 : 0) + (k.vad[n] ? 10 : 0)) * (j > 3 ? 7 : 5); // støyen gjør at stien bukter seg
				if (pris < avst[n]) { avst[n] = pris; fra[n] = r; q.push({pris, n}); }
			}
		}
		// åpne plasser i hvert biom, så stien ikke ender i et hull mellom bergene
		std::vector<int> plass(size_t(B) * H, 0); auto apen = [&](int r) { return !k.vann[r] && !stein[r] && !tre[r]; };
		for (int r = 0; r < B * H; ++r)
		{
			if (plass[r] || !apen(r)) continue;
			std::vector<int> her{r}; plass[r] = 1;
			for (size_t i = 0; i < her.size(); ++i) for (int j = 0; j < 4; ++j)
			{
				const int x = her[i] % B + KDX[j], y = her[i] / B + KDY[j]; if (!Inne(x, y)) continue;
				const int n = y * B + x; if (!plass[n] && apen(n) && k.biom[n] == k.biom[r]) { plass[n] = 1; her.push_back(n); }
			}
			for (int n : her) plass[n] = int(her.size());
		}
		int maal[BIOMER + 1], naer[BIOMER + 1]; for (int i = 0; i <= BIOMER; ++i) { maal[i] = -1; naer[i] = LANGT; }
		for (int r = 0; r < B * H; ++r)
		{
			if (avst[r] >= LANGT || k.vad[r]) continue;
			const int b = k.biom[r]; if (vekt[b][r] > 90 && plass[r] >= 60 && avst[r] < naer[b]) { naer[b] = avst[r]; maal[b] = r; } // et godt stykke inn i biomet
			// nærmeste strand i luftlinje, med nok vann til at flere kan fiske der
			const int x = r % B, y = r / B, d = FraStart(x, y); if (d >= naer[BIOMER]) continue;
			int vaatt = 0, strand = 0; for (int j = 0; j < 4; ++j) strand += Inne(x + KDX[j], y + KDY[j]) && k.vann[(y + KDY[j]) * B + x + KDX[j]];
			if (strand) for (int b2 = -3; b2 <= 3; ++b2) for (int a = -3; a <= 3; ++a) vaatt += Inne(x + a, y + b2) && k.vann[(y + b2) * B + x + a];
			if (vaatt >= 12) { naer[BIOMER] = d; maal[BIOMER] = r; }
		}
		// er alt trangt, for eksempel et lite fjell fullt av berg, ryddes en plass der stien slutter
		for (int i = 0; i < BIOMER; ++i) if (maal[i] < 0)
		{
			for (int r = 0; r < B * H; ++r) if (avst[r] < naer[i] && !k.vad[r] && k.biom[r] == i && vekt[i][r] > 90) { naer[i] = avst[r]; maal[i] = r; }
			if (maal[i] >= 0) Rydd(maal[i], 26, true);
		}
		for (int m : maal) for (int r = m; r >= 0; r = fra[r])
		{
			Traakk(r); if (fra[r] >= 0) { Traakk(r / B * B + fra[r] % B); Traakk(fra[r] / B * B + r % B); } // begge hjørnene, for ingen går på skrå mellom to trær
		}
		// en liten glenne ved vannet, så flere kan fiske samtidig
		if (maal[BIOMER] >= 0) Rydd(maal[BIOMER], 18, false);
	}
	void Rydd(int r, int r2, bool ogsaaStein)
	{
		for (int y = std::max(0, r / B - 5); y <= std::min(H - 1, r / B + 5); ++y) for (int x = std::max(0, r % B - 5); x <= std::min(B - 1, r % B + 5); ++x)
		{
			const int a = x - r % B, b = y - r / B; if (a * a + b * b >= r2) continue;
			tre[size_t(y) * B + x] = 0; if (ogsaaStein && !k.Lysning(x, y)) stein[size_t(y) * B + x] = 0;
		}
	}
	void Traakk(int r) { if (!k.Lysning(r % B, r / B)) k.sti[r] = 1; tre[r] = stein[r] = 0; }

	Kart Lag()
	{
		Biomer(); Vann(); Forbind(); Vekster(); Stier(); Forbind();
		for (int r = 0; r < B * H; ++r) { if (stein[r]) k.berg.push_back({r % B, r / B}); else if (tre[r]) k.traer.push_back({r % B, r / B}); }
		return std::move(k);
	}
};
}

Kart LagKart(uint32_t fro, int b, int h) { return Kartlager(fro, std::max(b, 120), std::max(h, 85)).Lag(); }
}
