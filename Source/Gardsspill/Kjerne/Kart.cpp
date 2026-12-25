#include "Kart.h"

#include <algorithm>
#include <array>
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

using Punkt = Kart::Punkt; using Sted = Kart::Sted; using Elv = Kart::Elv;
constexpr int BUNKE = 8; // avstandene til biomstedene regnes i åttedels ruter

// Det som bare avhenger av frøet, startstedet og plassen til en rute. Derfor passer alt sammen over kantene mellom feltene
struct Grunnlag
{
	Kart k;

	static int Rot(int n) { return int(std::sqrt(double(n))); }
	int FraStart(int x, int y) const { const int a = x - k.sx, b = y - k.sy; return int(std::min<int64_t>(int64_t(a) * a + 2 * int64_t(b) * b, 1 << 30)); }

	// ------------------------------------------------ jevn støy, 0 til 1023
	uint32_t Hakk(int x, int y, uint32_t lag) const
	{
		uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + (k.fro + lag * 101u) * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u; h = (h ^ (h >> 16)) * 2654435761u; return h ^ (h >> 15);
	}
	uint32_t Kryss(int x, int y, uint32_t lag) const { return Hakk(x, y, lag) & 1023u; }
	int EnStoy(int x, int y, int s, uint32_t lag) const
	{
		const auto del = [&](int& t) { int q = t / s; t %= s; if (t < 0) { t += s; --q; } return q + 4096; }; const int a = del(x), b = del(y); // rundes ned også under null, så støyen er jevn så langt ute som man vil
		auto mykt = [&](int d) { const int t = d * 256 / s; return t * t * (768 - 2 * t) / 65536; };
		const int u = mykt(x), v = mykt(y);
		const int o = int(Kryss(a, b, lag)) * (256 - u) + int(Kryss(a + 1, b, lag)) * u, n = int(Kryss(a, b + 1, lag)) * (256 - u) + int(Kryss(a + 1, b + 1, lag)) * u;
		return (o / 256 * (256 - v) + n / 256 * v) / 256;
	}
	int Strand(int x, int y, Biom b) const { return b == Biom::Skog ? 0 : b == Biom::Orken ? 330 /* grønt rundt alt vann, se Bakke.cpp */ : b == Biom::Kilder ? std::clamp((Stoy(x, y, 9, 291) - 330) / 2 + 60, 60, 260) /* og oransje rundt de varme kildene */ : b == Biom::Salt ? 90 /* og en rosa kant rundt saltsjøen */ : std::clamp((Stoy(x, y, 26, 290) - (b == Biom::Kyst ? 500 : 610)) * 5, 0, b == Biom::Kyst ? 480 : 360); } // skogen går helt ned til vannet
	int Stoy(int x, int y, int s, uint32_t lag) const { return (EnStoy(x, y, s, lag) * 2 + EnStoy(x, y, std::max(2, s / 2), lag + 50)) / 3; }

	// ------------------------------------------------ biomer
	Punkt Boyd(int x, int y) const // bøy grensene, så de ikke blir rette streker, men la skogen like ved start være i fred
	{
		const int boy = std::clamp(Rot(FraStart(x, y)) - 8, 0, 16); return {x + (Stoy(x, y, 18, 1) - 512) * boy / 512, y + (Stoy(x, y, 18, 2) - 512) * boy / 512};
	}
	void Avstand(const std::vector<Sted>& sted, const Punkt& p, int d[ALLE_BIOMER], bool start, int tillegg = 0) const
	{
		// den nærmeste av hvert biom finnes før roten tas, for det er roten som tar tid
		constexpr int64_t INGEN = int64_t(1) << 60; int64_t naer[ALLE_BIOMER]; std::fill(naer, naer + ALLE_BIOMER, INGEN); const auto lengde = [&](int64_t n) { return int(std::sqrt(double(n) * 64.0)) + tillegg; };
		for (size_t i = 0; i < sted.size(); ++i)
		{
			const int64_t u = p.x - sted[i].x, v = p.y - sted[i].y, n = u * u + v * v; const int b = sted[i].biom;
			if (start && !i) d[b] = std::min(d[b], std::max(0, lengde(n) - 12 * 8)); // startskogen er romsligere enn resten
			else naer[b] = std::min(naer[b], n);
		}
		for (int b = 0; b < ALLE_BIOMER; ++b) if (naer[b] < INGEN) d[b] = std::min(d[b], lengde(naer[b]));
	}
	static int Best(const int d[ALLE_BIOMER]) { int best = 0; for (int i = 1; i < ALLE_BIOMER; ++i) if (d[i] < d[best]) best = i; return best; }
	static void Vekter(const int d[ALLE_BIOMER], int best, int ut[ALLE_BIOMER]) // hvor mye av hvert biom en rute har, 0 til 100
	{
		int sum = 0; for (int i = 0; i < ALLE_BIOMER; ++i) { ut[i] = std::max(0, 72 - (d[i] - d[best])); sum += ut[i]; }
		for (int i = 0; i < ALLE_BIOMER; ++i) ut[i] = ut[i] * 100 / sum;
	}
	// Små flekker som ble klippet av når grensene ble bøyd, går inn i biomet rundt. fast: ruter som ikke kan endres
	static bool Flekker(std::vector<uint8_t>& biom, int b, int h, const std::vector<uint8_t>* fast)
	{
		bool endret = false; std::vector<uint8_t> sett(size_t(b) * h, 0);
		for (int r = 0; r < b * h; ++r)
		{
			if (sett[r]) continue;
			const uint8_t m = biom[r]; int nabo = -1; std::vector<int> flekk{r}; sett[r] = 1; bool laast = false;
			for (size_t i = 0; i < flekk.size(); ++i)
			{
				if (fast) laast |= (*fast)[flekk[i]] != 0;
				for (int j = 0; j < 4; ++j)
				{
					const int x = flekk[i] % b + KDX[j], y = flekk[i] / b + KDY[j]; if (x < 0 || y < 0 || x >= b || y >= h) continue;
					const int n = y * b + x; if (biom[n] != m) nabo = biom[n]; else if (!sett[n]) { sett[n] = 1; flekk.push_back(n); }
				}
			}
			if (flekk.size() < 80 && nabo >= 0 && !laast) { endret = true; for (int n : flekk) biom[n] = uint8_t(nabo); }
		}
		return endret;
	}

	// ------------------------------------------------ vadesteder: et belte på 2700 tusendels ruter, rett over elven. Da kan man alltid gå over, også når den renner på skrå
	static constexpr int VADBREDDE = 1350;
	struct Vadested { int x = 0, y = 0, dx = 0, dy = 0; bool Med(int u, int v) const { u -= x; v -= y; return std::abs(u * dx + v * dy) <= VADBREDDE && u * u + v * v < 100; } }; // dx og dy er elvens retning i tusendeler
	static Vadested Lagvad(int x, int y, int dx, int dy) { const int n = std::max(1, Rot((dx * dx + dy * dy) * 100)); return {x, y, dx * 10000 / n, dy * 10000 / n}; }
	static bool Paavad(const Elv& e, int hvor, int mellom, int x, int y) // hvor er punktet på elven som ligger nærmest ruten
	{
		const int nr = ((hvor - e.forste) % mellom + mellom) % mellom, i = hvor - nr + (nr > mellom / 2 ? mellom : 0) + 1, sist = int(e.punkter.size()) - 1; if (std::abs(hvor - i) > 6 || i < 0 || i > sist) return false;
		const Punkt p = e.punkter[size_t(i)], a = e.punkter[size_t(std::max(0, i - 5))], b = e.punkter[size_t(std::min(sist, i + 5))]; return Lagvad(p.x, p.y, b.x - a.x, b.y - a.y).Med(x, y);
	}

	// ------------------------------------------------ vann, tegnet i et utsnitt på b x h ruter med hjørnet i x0, y0
	void Grav(const Elv& e, int x0, int y0, int b, int h, std::vector<uint8_t>& vann, std::vector<uint8_t>& vad) const // bred er radius i kvadrat ganger 4
	{
		constexpr int MELLOM = 26; std::vector<int> naer, hvor;
		for (size_t i = 0; i < e.punkter.size(); ++i)
		{
			const Punkt p = e.punkter[i]; if (p.x < x0 - 4 || p.y < y0 - 4 || p.x >= x0 + b + 4 || p.y >= y0 + h + 4) continue;
			if (naer.empty()) { naer.assign(size_t(b) * h, LANGT); hvor.assign(size_t(b) * h, 0); }
			const int r2 = e.bred + Stoy(p.x, p.y, 12, 7) / 90;
			for (int y = std::max(y0, p.y - 4); y <= std::min(y0 + h - 1, p.y + 4); ++y) for (int x = std::max(x0, p.x - 4); x <= std::min(x0 + b - 1, p.x + 4); ++x)
			{
				const int u = x - p.x, v = y - p.y, d = (u * u + v * v) * 4; if (d > r2 || FraStart(x, y) < 160) continue;
				const int r = (y - y0) * b + x - x0; if (d < naer[r]) { naer[r] = d; hvor[r] = int(i); }
			}
		}
		for (size_t r = 0; r < naer.size(); ++r) if (naer[r] < LANGT)
		{
			const bool grunt = Paavad(e, hvor[r], MELLOM, int(r) % b + x0, int(r) / b + y0);
			if (grunt && !vann[r]) vad[r] = 1; else if (!grunt) { vann[r] = 1; vad[r] = 0; }
		}
	}
	void Fyll(const Kart::Sjo& s, int x0, int y0, int b, int h, std::vector<uint8_t>& vann, std::vector<uint8_t>& vad) const
	{
		for (int y = std::max(y0, s.y - s.ry * 2); y < std::min(y0 + h, s.y + s.ry * 2 + 1); ++y) for (int x = std::max(x0, s.x - s.rx * 2); x < std::min(x0 + b, s.x + s.rx * 2 + 1); ++x)
		{
			const int u = (x - s.x) * 100 / s.rx, v = (y - s.y) * 100 / s.ry, kant = 60 + Stoy(x, y, 8, s.lag) * 80 / 1023; const size_t r = size_t(y - y0) * b + x - x0;
			if (u * u + v * v < kant * kant && FraStart(x, y) > 330) { vann[r] = 1; vad[r] = 0; }
		}
	}
	// Rydder stranden for trær og stein. x0 og y0 er hjørnet av utsnittet, vaat(x, y) sier om det er vann i en rute i det, og et vann må være stort for å ha strand
	template <class V> void Ryddstrand(int x0, int y0, int b, int h, const std::vector<uint8_t>& biom, const V& vaat, std::vector<uint8_t>& stein, std::vector<uint8_t>& tre) const
	{
		for (int r = 0; r < b * h; ++r)
		{
			if (!stein[r] && !tre[r]) continue; const int x = r % b, y = r / b, u = x + x0, v = y + y0, bredt = Strand(u, v, Biom(biom[r])); if (!bredt || Enkeltberg(Biom(biom[r]))) continue;
			bool stort = biom[r] == uint8_t(Biom::Kyst); for (const Kart::Sjo& s : k.sjoer) stort |= s.rx >= 6 && std::abs(u - s.x) < s.rx * 3 / 2 + 3 && std::abs(v - s.y) < s.ry * 3 / 2 + 3; if (!stort) continue;
			const int n = std::min(3, (bredt + 99) / 100); bool ved = false; for (int j = -n; j <= n && !ved; ++j) for (int i = -n; i <= n; ++i) ved |= i * i + j * j <= n * n && vaat(x + i, y + j);
			if (ved) stein[r] = tre[r] = 0;
		}
	}
	bool Pytt(int x, int y, int myr) const { return myr > 75 && Stoy(x, y, 7, 33) > 690; } // små pytter spredt i myra

	// Der en elv møter et tjern eller en annen elv, kan det ligge et vadested midt ute i vannet som ikke fører noe sted. Det blir vann igjen
	static void Loesevad(int b, int h, std::vector<uint8_t>& vann, std::vector<uint8_t>& vad, const std::vector<uint8_t>& sti, std::vector<uint8_t>& stein, std::vector<uint8_t>& tre)
	{
		std::vector<uint8_t> tatt(size_t(b) * h, 0);
		for (int r = 0; r < b * h; ++r)
		{
			if (!vad[r] || tatt[r]) continue;
			std::vector<int> flekk{r}, land; tatt[r] = 1; bool kant = false;
			for (size_t i = 0; i < flekk.size(); ++i) for (int j = 0; j < 9; ++j)
			{
				const int x = flekk[i] % b + j % 3 - 1, y = flekk[i] / b + j / 3 - 1; if (x < 0 || y < 0 || x >= b || y >= h) { kant = true; continue; }
				const int n = y * b + x; if (vad[n]) { if (!tatt[n]) { tatt[n] = 1; flekk.push_back(n); } } else if (!vann[n] && std::find(land.begin(), land.end(), n) == land.end()) land.push_back(n);
			}
			for (int n : flekk) kant |= sti[n] != 0;
			if (kant) continue; // fortsetter kanskje i landet utenfor, eller har en sti som skal et sted
			size_t naadd = land.empty() ? 0 : 1; for (size_t i = 0; i < naadd; ++i) for (size_t j = naadd; j < land.size(); ++j) if (std::abs(land[i] % b - land[j] % b) + std::abs(land[i] / b - land[j] / b) == 1) std::swap(land[naadd++], land[j]);
			if (naadd == land.size()) for (int n : flekk) { vad[n] = 0; vann[n] = 1; stein[n] = tre[n] = 0; } // alt land rundt henger sammen, så ingen mister veien
		}
	}

	// ------------------------------------------------ sjansen for berg og tre på en rute, i titusendeler
	void Vekst(int x, int y, const int vekt[ALLE_BIOMER], int loft, int& berg, int& tre) const
	{
		const int tett = Stoy(x, y, 9, 40), rygg = Stoy(x, y, 11, 41) + loft;
		// prosent trær: skogen har glenner, enga har små holt, fjellet nesten ingenting, myra spredte kratt. Løvskogen er lysere enn skogen, og blomsterlunden er åpen med små lunder.
		// Kløften har spredte kaktuser mellom høye vegger, askelandet døde trær i klynger, og kjempeskogen er tett med noen store glenner
		const int t[ALLE_BIOMER] = {tett < 330 ? 8 : 72, tett > 700 ? 40 : 2, tett > 640 ? 16 : 2, tett > 600 ? 38 : 7, tett < 380 ? 5 : 52, tett > 680 ? 22 : 3, tett > 690 ? 24 : 2, tett > 660 ? 34 : 5, tett > 690 ? 16 : 4, tett > 620 ? 30 : 4, tett < 370 ? 6 : 48, tett > 600 ? 7 : 1, tett < 300 ? 8 : 58, tett > 640 ? 9 : 2, 0};
		const int b[ALLE_BIOMER] = {0, 0, std::clamp((rygg - 420) / 3, 6, 80), 0, 0, rygg > 640 ? 14 : 1, rygg > 620 ? 26 : 3, 0, rygg > 540 ? 78 : 1, std::clamp((rygg - 450) / 3, 3, 72), 0, rygg > 660 ? 9 : 0, rygg > 640 ? 22 : 0, 5, rygg > 600 ? 7 : 2}; // bergrygger med daler imellom
		berg = tre = 0; for (int i = 0; i < ALLE_BIOMER; ++i) { tre += t[i] * vekt[i]; berg += b[i] * vekt[i]; }
	}

	// ------------------------------------------------ knauser
	// Stein ligger i knauser med åpent land mellom, aldri strødd utover. Høyst én knaus i hver celle på KNB x KNH ruter, og annenhver rad er forskjøvet.
	// Hvor mye stein det skal være, spørres bare midt i knausen, så den ikke flises opp i kantene. stein(x, y) gir prosenten der, eller 0 der det ikke skal være noen
	static constexpr int KNB = 13, KNH = 10;
	static int Ned(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
	template <class S> void Knauser(int x0, int y0, int b, int h, std::vector<uint8_t>& ut, const S& stein) const
	{
		const auto kast = [&](int x, int y, uint32_t lag, int n) { return int((Hakk(x, y, lag) >> 4) % uint32_t(n)); };
		for (int cy = Ned(y0 - 5, KNH); cy <= Ned(y0 + h + 5, KNH); ++cy) for (int cx = Ned(x0 - 14, KNB); cx <= Ned(x0 + b + 7, KNB); ++cx)
		{
			const int mx = cx * KNB + (cy & 1) * 6 + 4 + kast(cx, cy, 260, 5), my = cy * KNH + 3 + kast(cx, cy, 261, 4), pb = stein(mx, my); if (pb <= 0 || kast(cx, cy, 262, 100) >= (pb > 100 ? 100 : std::min(94, pb * 3 / 2 + (pb >= 6 ? 40 : 0)))) continue;
			const bool enkel = kast(cx, cy, 263, 100) < 18; // av og til bare en stein eller to
			const int rx = enkel ? 11 : 17 + std::min(pb, 60) / 4 + kast(cx, cy, 264, 13), ry = enkel ? 7 : rx * 6 / 10 + kast(cx, cy, 265, 6); // i tideler av en rute
			for (int dy = -4; dy <= 4; ++dy) for (int dx = -6; dx <= 6; ++dx)
			{
				const int x = mx + dx - x0, y = my + dy - y0; if (x < 0 || y < 0 || x >= b || y >= h) continue;
				if (dx * dx * 10000 / (rx * rx) + dy * dy * 10000 / (ry * ry) < 70 + kast(mx + dx, my + dy, 266, 50)) ut[size_t(y) * b + x] = 1; // ujevn kant
			}
		}
	}
};

struct Kartlager : Grunnlag
{
	int B, H; uint32_t rng;
	std::vector<Sted>& sted = k.steder;   // sted 0 er skogen rundt start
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
			int d[ALLE_BIOMER], w[ALLE_BIOMER]; std::fill(d, d + ALLE_BIOMER, LANGT); Avstand(sted, Boyd(x, y), d, true);
			const int best = Best(d); Vekter(d, best, w); for (int i = 0; i < BIOMER; ++i) vekt[i][size_t(y) * B + x] = uint8_t(w[i]);
			k.biom[size_t(y) * B + x] = uint8_t(best);
		}
		while (Flekker(k.biom, B, H, nullptr)) {}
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

	void Grav(std::vector<Punkt> elv, int bred, int forste) { k.elver.push_back({std::move(elv), bred, forste}); Grunnlag::Grav(k.elver.back(), 0, 0, B, H, k.vann, k.vad); }
	void Sjo(int cx, int cy, int rx, int ry, uint32_t lag) { k.sjoer.push_back({cx, cy, rx, ry, lag}); Fyll(k.sjoer.back(), 0, 0, B, H, k.vann, k.vad); }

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
		for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x) { const size_t r = size_t(y) * B + x; if (!k.vad[r] && Pytt(x, y, vekt[int(Biom::Myr)][r])) k.vann[r] = 1; }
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
				// en liten lomme i vannet blir vann. Ligger den inne i berget, åpnes den som en stor
				int vaatt = 0; for (int n : lomme) for (int j = 0; j < 4; ++j) { const int x = n % B + KDX[j], y = n / B + KDY[j]; if (Inne(x, y)) vaatt += k.vann[y * B + x] ? 1 : stein[y * B + x] ? -1 : 0; }
				if (vaatt > 0) { for (int n : lomme) { tre[n] = 0; k.vann[n] = 1; k.vad[n] = 0; her[n] = 0; } continue; }
			}
			// får en overgang der det er kortest: vadested gjennom vann, åpning gjennom berg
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
		k.loft = std::max(0, 510 - int(sum / antall));
		// ingen midt i kanten av området, for landet utenfor lages for seg. Blir det lite stein i fjellet, vokser knausene til det holder
		std::vector<uint8_t> knaus(size_t(B) * H, 0); int fjell = 0; for (const uint8_t b : k.biom) fjell += b == uint8_t(Biom::Fjell);
		for (int mer = 0, samlet = 0; mer <= 160 && samlet * 100 <= fjell * 5; mer += 16)
		{
			Knauser(0, 0, B, H, knaus, [&](int x, int y) { if (x < 6 || y < 4 || x >= B - 6 || y >= H - 4) return 0; int w[ALLE_BIOMER] = {}, pb, pt; for (int i = 0; i < BIOMER; ++i) w[i] = vekt[i][size_t(y) * B + x]; Vekst(x, y, w, k.loft, pb, pt); return pb / 100 + mer * w[int(Biom::Fjell)] / 100; });
			samlet = 0; for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x) if (const size_t r = size_t(y) * B + x; k.biom[r] == uint8_t(Biom::Fjell)) samlet += knaus[r] && !k.vann[r] && !k.vad[r] && !Vaat(x, y);
		}
		for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x)
		{
			const size_t r = size_t(y) * B + x; const int lykke = Slump(10000), kast = Slump(26); if (k.vann[r] || k.vad[r] || FraStart(x, y) < 118 + kast) continue;
			int w[ALLE_BIOMER] = {}, pb, pt; for (int i = 0; i < BIOMER; ++i) w[i] = vekt[i][r];
			Vekst(x, y, w, k.loft, pb, pt);
			if (knaus[r] && !(Vaat(x, y))) stein[r] = 1; else if (lykke >= pb && lykke < pb + pt) tre[r] = 1;
		}
		// stein ved start: de tre bergene ved lysningen, og en større knaus like utenfor
		for (const Punkt& p : {Punkt{6, -3}, Punkt{8, -3}, Punkt{7, -5}}) Berg(k.sx + p.x, k.sy + p.y);
		int bx = 0, by = 0, best = -1;
		for (int i = 0; i < 12; ++i) // der det er mest tørt land
		{
			const int x = k.sx + RETX[i] * 16 / 1000, y = k.sy + RETY[i] * 12 / 1000; int n = Slump(12);
			for (int b = -3; b <= 3; ++b) for (int a = -3; a <= 3; ++a) { const int r = (y + b) * B + x + a; if (!k.vann[r] && !k.vad[r]) n += 10; }
			if (n > best) { best = n; bx = x; by = y; }
		}
		for (int b = -2; b <= 2; ++b) for (int a = -3; a <= 3; ++a) if (Slump(100) < 120 - 12 * (a * a + 2 * b * b)) Berg(bx + a, by + b);
		Luft();
	}
	void Luft() // rydder trærne rundt bergene
	{
		for (int r = 0; r < B * H; ++r) if (stein[r]) for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) if (Inne(r % B + a, r / B + b) && ForNaer(a, b)) tre[r + b * B + a] = 0;
	}
	bool Vaat(int x, int y) const { return VedVann(Biom::Skog, [&](int a, int b) { return Inne(x + a, y + b) && (k.vann[size_t(y + b) * B + x + a] || k.vad[size_t(y + b) * B + x + a]); }); } // vann inntil, også på skrå
	void Berg(int x, int y) { const size_t r = size_t(y) * B + x; if (k.Lysning(x, y) ? k.vann[r] || k.vad[r] : Vaat(x, y)) return; stein[r] = 1; tre[r] = 0; }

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
		std::vector<int> til(maal, maal + BIOMER + 1);
		for (int side = 0; side < 4; ++side) // og en sti ut over hver kant, for landet fortsetter der
		{
			int best = -1; const int n = side < 2 ? H : B;
			for (int i = 6; i < n - 6; ++i) { const int r = side == 0 ? i * B : side == 1 ? i * B + B - 1 : side == 2 ? i : (H - 1) * B + i; if (!k.vad[r] && avst[r] < LANGT && (best < 0 || avst[r] < avst[best])) best = r; }
			til.push_back(best);
		}
		for (int m : til) for (int r = m; r >= 0; r = fra[r])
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
		Biomer(); Vann(); Forbind(); Vekster(); Loesevad(B, H, k.vann, k.vad, k.sti, stein, tre); Stier();
		Ryddstrand(0, 0, B, H, k.biom, [&](int x, int y) { return Inne(x, y) && k.vann[size_t(y) * B + x]; }, stein, tre);
		for (int r = 0; r < B * H; ++r) if (stein[r] && !k.Lysning(r % B, r / B) && Vaat(r % B, r / B)) stein[r] = 0; // alt som blir borte, blir det før Forbind, så rutene som blir ledige, også kan nås
		Forbind();
		for (int r = 0; r < B * H; ++r) { if (stein[r]) k.berg.push_back({r % B, r / B}); else if (tre[r] && !VedVann(k.Paa(r % B, r / B), [&](int a, int b) { const int n = r + b * B + a; return Inne(r % B + a, r / B + b) && (k.vann[n] || k.vad[n]); }) && !VedVad([&](int a, int b) { return Inne(r % B + a, r / B + b) && k.vad[r + b * B + a]; })) k.traer.push_back({r % B, r / B}); }
		return std::move(k);
	}
};

// ------------------------------------------------ landet utenfor startområdet, ett felt om gangen
// Biomer, vann og vekster regnes rute for rute av Grunnlag, så naboer er enige uten å vite om hverandre.
// Det eneste to felt avtaler, er porten: et sted på kanten mellom dem der man alltid kommer gjennom.
struct Feltlager : Grunnlag
{
	static constexpr int CB = 72, CH = 51;  // utenfor start er det ett biomsted i hver celle på 72 x 51 ruter
	static constexpr int LUFT = 24;         // så mye rundt feltet ser man på når små flekker ryddes
	static constexpr int RM = 6, UB = FELTB + 2 * RM, UH = FELTH + 2 * RM; // feltet og noen ruter til på hver side, så naboer er enige om hvilke berg som får stå
	const Kart& start; Felt f; int x0, y0;
	std::vector<Sted> ute;                  // biomstedene i nærheten
	std::vector<Sted> oyer;                 // øyene i nærheten. biom er hvor store de er
	Punkt lund{LANGT, LANGT};               // cellen der den første blomsterlunden ligger
	std::vector<uint8_t> vann, vad, bergher, treher; // UB x UH ruter
	std::vector<uint8_t> tre, stein; std::vector<int> port; // rutene i feltet der portene er, to for hver
	std::vector<bool> aapen;                // om det går sti gjennom porten

	Feltlager(const Kart& s, int fx, int fy) : start(s), x0((fx + 1) * FELTB), y0((fy + 1) * FELTH)
	{
		k.fro = s.fro; k.sx = s.sx; k.sy = s.sy; f.fx = fx; f.fy = fy;
		for (auto* v : {&f.biom, &f.vann, &f.vad, &f.sti, &tre, &stein}) v->assign(size_t(FELTB) * FELTH, 0);
		vann.assign(size_t(UB) * UH, 0); vad = bergher = treher = vann;
	}

	bool Istart(int x, int y) const { return x >= 0 && y >= 0 && x < start.B && y < start.H; }
	int Terning(int x, int y, uint32_t lag, int n) const { return int((Hakk(x, y, lag) >> 4) % uint32_t(n)); }
	int Ut(int x, int y) const // hvor mange ruter utenfor startområdet
	{
		const int u = std::max({0, -x, x - start.B + 1}), v = std::max({0, -y, y - start.H + 1}); return Rot(u * u + v * v);
	}

	// ------------------------------------------------ biomer
	void Lunden() // én celle like utenfor startområdet er alltid blomsterlund, så det første funnet er trygt og aldri langt unna
	{
		std::vector<Punkt> ring; for (int cy = -1; cy <= start.H / CH; ++cy) for (int cx = -1; cx <= start.B / CB; ++cx) { Sted s; if (Celle(cx, cy, s) && Ut(s.x, s.y) >= 26) ring.push_back({cx, cy}); }
		if (!ring.empty()) lund = ring[size_t(Terning(0, 0, 207, int(ring.size())))];
	}
	// De som er mest forskjellige fra start, har hvert sitt sikre strøk, hvert i sin himmelretning: snøen 5 til 7 felt i nord, ørkenen 8 til 11 felt på skrå mot sør, regnskogen like langt på skrå den andre veien, kildelandet og saltsletta på skrå mot nord, og de andre 11 til 15 felt ute
	template <class A> bool Hjemsted(int cx, int cy, Sted& s, bool fjernt, const A& apent) const
	{
		constexpr struct { Biom b; int dx, dy, fra, spenn; } HJEM[] = {{Biom::Tundra, 0, -1, 5, 3}, {Biom::Kjempe, 1, 0, 11, 5}, {Biom::Kloft, 0, 1, 11, 5}, {Biom::Aske, -1, 0, 11, 5}, {Biom::Orken, -1, 1, 8, 4}, {Biom::Regnskog, 1, 1, 8, 4}, {Biom::Kilder, 1, -1, 8, 4}, {Biom::Salt, -1, -1, 9, 4}}; const int vend = Terning(1, 1, 215, 2) ? 1 : -1;
		for (int i = 0; i < int(std::size(HJEM)); ++i)
		{
			if (i >= 4 && !apent(HJEM[i].b)) continue;
			const int ut = HJEM[i].fra + Terning(i, 2, 216, HJEM[i].spenn), skjevt = Terning(i, 3, 217, 9) - 4, dx = HJEM[i].dx * vend, dy = HJEM[i].dy; // ut og skjevt er felt
			const int a = (cx * CB - (dx * ut + (dx ? 0 : skjevt) + 1) * FELTB) / CB, b = (cy * CH - (dy * ut + (dy ? 0 : skjevt) + 1) * FELTH) / CH;
			if (a * a + b * b <= 3 + Terning(cx, cy, 218, 3)) { if (i && i < 4 && !fjernt) return false; s.biom = int(HJEM[i].b); return true; }
		}
		return false;
	}
	// Klimaet er jevn støy i store strøk, 0 til 1023. s er størrelsen på strøkene i celler, og en celle er 72 x 51 ruter
	int Klima(int cx, int cy, int s, uint32_t lag) const { return std::clamp((EnStoy(cx * 16, cy * 16, s * 16, lag) * 3 + EnStoy(cx * 16, cy * 16, s * 5, lag + 50) * 2) / 5, 0, 1023); }
	bool Celle(int cx, int cy, Sted& s) const
	{
		s.x = cx * CB + CB / 6 + Terning(cx, cy, 200, CB * 2 / 3); s.y = cy * CH + CH / 6 + Terning(cx, cy, 201, CH * 2 / 3); if (Ut(s.x, s.y) < 20) return false;
		// hvor mange felt utenfor start stedet er, ganger 100. Nye biomer kommer etter hvert som man går utover
		const int langt = std::max(std::max({0, -s.x, s.x - start.B}) * 100 / FELTB, std::max({0, -s.y, s.y - start.H}) * 100 / FELTH);
		const auto apent = [&](Biom b) { return langt >= std::max(600, start.landfra[size_t(b)] * 100); }; // biomene som er kommet til siden
		if (cx == lund.x && cy == lund.y) { s.biom = int(Biom::Blomst); return true; }
		if (langt >= 400 && langt < 2200 && Hjemsted(cx, cy, s, langt >= 1000, apent)) return true;
		// Kaldere nordover og varmere sørover, i belter på 80 celler, så det aldri blir det samme for alltid
		const int belte = ((cy + 40) % 160 + 160) % 160, varme = Klima(cx, cy, 13, 240) + (belte < 80 ? belte - 40 : 120 - belte) * 5, vaatt = Klima(cx, cy, 10, 242), hoyt = Klima(cx, cy, 7, 244), n = Terning(cx, cy, 202, 100);
		const auto sett = [&](Biom b, int fra) { if (langt < fra) return false; s.biom = int(b); return true; };
		if (Klima(cx, cy, 5, 246) > 690 && sett(Biom::Kyst, 280)) return true;
		if (hoyt > 500 && Klima(cx, cy, 5, 248) > 725 && sett(Biom::Aske, 1000)) return true; // vulkanene står i høylandet, og er sjeldne
		if (apent(Biom::Kilder) && hoyt > 540 && Klima(cx, cy, 6, 254) > 690 && n < 90) { s.biom = int(Biom::Kilder); return true; } // varme kilder ligger i høyden, som vulkanene
		if (hoyt > 665 && n < 72) { s.biom = int(varme < 400 && n < 25 && langt >= 400 ? Biom::Tundra : Biom::Fjell); return true; }
		if (varme < 385 && n < 82 && sett(Biom::Tundra, 400)) return true;
		if (apent(Biom::Salt) && hoyt < 470 && varme > 420 && vaatt < 430 && Klima(cx, cy, 5, 256) > 660 && n < 90) { s.biom = int(Biom::Salt); return true; } // lavt og tørt land der en sjø har tørket inn
		if (apent(Biom::Orken) && varme > 540 && vaatt < 470 && n < 90 && Klima(cx, cy, 6, 252) > 500) { s.biom = int(Biom::Orken); return true; } // varmt og tørt land er enten sand eller rød stein
		if (varme > 560 && vaatt < 455 && n < 82 && sett(Biom::Kloft, 600)) return true;
		if (apent(Biom::Regnskog) && varme > 590 && vaatt > 590 && n < 86) { s.biom = int(Biom::Regnskog); return true; } // varmt og vått
		if (varme > 440 && vaatt > 630 && n < 75 && sett(Biom::Kjempe, 800)) return true;
		const int m = Terning(cx, cy, 219, 100); // resten er temperert, og fuktigheten avgjør hva det er mest av
		if (langt < 180) s.biom = int(m < 27 ? Biom::Skog : m < 51 ? Biom::Eng : m < 73 ? Biom::Fjell : m < 90 ? Biom::Myr : Biom::Blomst);
		else if (vaatt > 560) s.biom = int(m < 34 ? Biom::Myr : m < 68 ? Biom::Skog : m < 90 ? Biom::Lauvskog : Biom::Eng);
		else if (vaatt < 460) s.biom = int(m < 45 ? Biom::Eng : m < 60 ? Biom::Blomst : m < 80 ? Biom::Lauvskog : m < 90 ? Biom::Skog : Biom::Fjell);
		else s.biom = int(m < 30 ? Biom::Skog : m < 55 ? Biom::Lauvskog : m < 75 ? Biom::Eng : m < 85 ? Biom::Myr : m < 93 ? Biom::Blomst : Biom::Fjell);
		return true;
	}
	// Samme biom er ikke likt overalt: noen strøk er tette og andre glisne, og noen er fulle av stein. Like ved start er det som før
	void Egenart(int x, int y, int& pb, int& pt) const
	{
		const int m = std::clamp(Ut(x, y) - 40, 0, 160); if (!m) return;
		pt += pt * (EnStoy(x, y, 230, 250) - 512) / 512 * m / 260; pb += pb * std::min(60, EnStoy(x, y, 170, 251) - 512) / 512 * m / 200; // blir det mer stein i fjellet enn dette, stenger den folk inne
	}
	// Vannet, bergene og biomene spør om de samme rutene, så svarene for feltet og rutene rundt huskes mens det lages
	mutable std::vector<std::array<int, ALLE_BIOMER>> husket;
	void Avstander(int x, int y, int d[ALLE_BIOMER]) const
	{
		const int a = x - x0 + RM, b = y - y0 + RM; if (husket.empty() || a < 0 || b < 0 || a >= UB || b >= UH) { Regn(x, y, d); return; }
		auto& h = husket[size_t(b) * UB + a]; if (h[0] < 0) Regn(x, y, h.data()); // -1 er ikke regnet ut ennå
		std::copy(h.begin(), h.end(), d);
	}
	void Regn(int x, int y, int d[ALLE_BIOMER]) const
	{
		std::fill(d, d + ALLE_BIOMER, LANGT); Punkt p = Boyd(x, y); const int boy = std::clamp(Ut(x, y) - 10, 0, 66) / 3; // store buer i tillegg, ellers synes rutenettet cellene ligger i
		p.x += (EnStoy(x, y, 44, 212) - 512) * boy / 512; p.y += (EnStoy(x, y, 44, 213) - 512) * boy / 512; Avstand(start.steder, p, d, true);
		Avstand(ute, p, d, false, std::max(0, 100 - Ut(x, y) * 2) * BUNKE); // ved kanten av startområdet er det bare biomene derfra som teller
	}
	int Biomet(int x, int y) const { if (Istart(x, y)) return start.biom[size_t(y) * start.B + x]; int d[ALLE_BIOMER]; Avstander(x, y, d); return Best(d); }

	void Biomsteder()
	{
		Lunden();
		for (int cy = Ned(y0 - 170, CH); cy <= Ned(y0 + FELTH + 170, CH); ++cy) for (int cx = Ned(x0 - 170, CB); cx <= Ned(x0 + FELTB + 170, CB); ++cx) { Sted s; if (Celle(cx, cy, s)) ute.push_back(s); }
	}
	void Biomer()
	{
		Biomsteder(); std::array<int, ALLE_BIOMER> tom; tom.fill(-1); husket.assign(size_t(UB) * UH, tom);
		const int b = FELTB + 2 * LUFT, h = FELTH + 2 * LUFT; std::vector<uint8_t> stort(size_t(b) * h), fast(size_t(b) * h, 0);
		for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x)
		{
			const int u = x0 - LUFT + x, v = y0 - LUFT + y; stort[size_t(y) * b + x] = uint8_t(Biomet(u, v));
			fast[size_t(y) * b + x] = !x || !y || x == b - 1 || y == h - 1; // går flekken ut av det vi ser, er den stor nok
		}
		while (Flekker(stort, b, h, &fast)) {}
		for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) f.biom[size_t(y) * FELTB + x] = stort[size_t(y + LUFT) * b + x + LUFT];
	}

	// ------------------------------------------------ vann
	// Elvene følger en høydelinje i støyen: de har ingen ender, og går over feltkantene av seg selv. Smalner av inn mot startområdet
	int Linje(int x, int y, int s = 120, uint32_t lag = 220) const { return EnStoy(x + (Stoy(x, y, 26, 221) - 512) / 36, y + (Stoy(x, y, 26, 222) - 512) / 36, s, lag) - 512; }
	bool Elven(int x, int y) const
	{
		const int ut = Ut(x, y); if (ut < 14) return false;
		const int n = std::abs(Linje(x, y)); if (n > 90) return false;
		const int gx = Linje(x + 5, y) - Linje(x - 5, y), gy = Linje(x, y + 5) - Linje(x, y - 5), bratt = std::max(20, Rot(gx * gx + gy * gy)); // endring over ti ruter
		return n * 100 < bratt * std::min(22, (ut - 14) * 2) + bratt * Stoy(x, y, 12, 7) / 180;
	}
	// Ett sted i hver rute på VADRUTE x VADRUTE flyttes til midten av nærmeste elv, og blir et vadested når det ikke er for langt og ingen andre ligger like ved
	static constexpr int VADRUTE = 24;
	std::vector<Vadested> vadesteder;
	void Vadestedene()
	{
		struct Forslag { Vadested v; int kast; }; std::vector<Forslag> alle;
		for (int cy = Ned(y0 - RM - 40, VADRUTE); cy <= Ned(y0 + FELTH + RM + 40, VADRUTE); ++cy) for (int cx = Ned(x0 - RM - 40, VADRUTE); cx <= Ned(x0 + FELTB + RM + 40, VADRUTE); ++cx)
		{
			const int u = cx * VADRUTE + Terning(cx, cy, 280, VADRUTE), v = cy * VADRUTE + Terning(cx, cy, 281, VADRUTE); int x = u, y = v, gx = 0, gy = 0;
			for (int i = 0; i < 6 && std::abs(x - u) < 20 && std::abs(y - v) < 20; ++i) { gx = Linje(x + 5, y) - Linje(x - 5, y); gy = Linje(x, y + 5) - Linje(x, y - 5); const int l = Linje(x, y) * 10, g = std::max(100, gx * gx + gy * gy), dx = std::clamp(l * gx / g, -8, 8), dy = std::clamp(l * gy / g, -8, 8); if (!dx && !dy) break; x -= dx; y -= dy; }
			if (std::abs(x - u) < 16 && std::abs(y - v) < 16 && Elven(x, y)) alle.push_back({Lagvad(x, y, -gy, gx), Terning(cx, cy, 282, 1 << 20)});
		}
		for (const Forslag& p : alle) { bool best = true; for (const Forslag& q : alle) { const int a = p.v.x - q.v.x, b = p.v.y - q.v.y; best &= &p == &q || a * a + b * b > 14 * 14 || p.kast > q.kast || (p.kast == q.kast && (a ? a : b) > 0); } if (best) vadesteder.push_back(p.v); }
	}
	bool Grunt(int x, int y) const { for (const Vadested& v : vadesteder) if (v.Med(x, y)) return true; return false; }
	bool Eid(int x, int y) const // en tange av sand der enda en linje krysser havet, så det ikke deler verden i to
	{
		const int n = std::abs(Linje(x, y, 100, 225)); if (n > 90) return false;
		const int gx = Linje(x + 5, y, 100, 225) - Linje(x - 5, y, 100, 225), gy = Linje(x, y + 5, 100, 225) - Linje(x, y - 5, 100, 225); return n * 100 < std::max(20, Rot(gx * gx + gy * gy)) * (30 + Stoy(x, y, 9, 226) / 24);
	}
	bool Havet(const int d[ALLE_BIOMER], int x, int y) const
	{
		const int m = int(Biom::Kyst); int neste = LANGT; for (int i = 0; i < ALLE_BIOMER; ++i) if (i != m) neste = std::min(neste, d[i]);
		return neste - d[m] > std::max(50, Stoy(x, y, 26, 224) / 2 - 70) && !Eid(x, y); // stranden er kanten av biomet, havet er resten
	}
	// Øyer: høyst én i hver rute på OYRUTE, og bare der midten ligger langt fra land. Man kommer ikke dit til fots
	static constexpr int OYRUTE = 46;
	void Oyer()
	{
		for (int cy = Ned(y0 - RM - 16, OYRUTE); cy <= Ned(y0 + FELTH + RM + 16, OYRUTE); ++cy) for (int cx = Ned(x0 - RM - 16, OYRUTE); cx <= Ned(x0 + FELTB + RM + 16, OYRUTE); ++cx)
		{
			if (Terning(cx, cy, 270, 100) >= 90) continue;
			const int x = cx * OYRUTE + 16 + Terning(cx, cy, 271, OYRUTE - 32), y = cy * OYRUTE + 16 + Terning(cx, cy, 272, OYRUTE - 32), r = 4 + Terning(cx, cy, 273, 6); bool hav = true;
			for (int i = 0; i < 12 && hav; ++i) { const int u = x + RETX[i] * (r + 5) / 1000, v = y + RETY[i] * (r + 5) / 1000; if (Istart(u, v)) { hav = false; break; } int d[ALLE_BIOMER]; Avstander(u, v, d); hav = Best(d) == int(Biom::Kyst) && Havet(d, u, v); }
			if (hav) oyer.push_back({x, y, r});
		}
	}
	bool Oya(int x, int y) const { for (const Sted& o : oyer) { const int dx = x - o.x, dy = (y - o.y) * 5 / 4, r = o.biom * 100 + (Stoy(x, y, 7, 274) - 512) * 200 / 512; if (std::abs(dx) < 16 && std::abs(dy) < 16 && (dx * dx + dy * dy) * 10000 < r * std::max(r, 0)) return true; } return false; }

	// Elvene som renner ut av startområdet, fortsetter til de møter en annen elv, havet eller et eget tjern
	void Fortsett(const Elv& e, bool bak)
	{
		const size_t n = e.punkter.size(), hopp = std::min<size_t>(n - 1, 12); const Punkt p = bak ? e.punkter[0] : e.punkter[n - 1], q = bak ? e.punkter[hopp] : e.punkter[n - 1 - hopp];
		if (Istart(p.x, p.y)) return; // bekken ender i hovedelven
		int dx = (p.x - q.x) * 2 + (p.x - k.sx) / 6, dy = (p.y - q.y) * 2 + (p.y - k.sy) / 6; const int l = std::max(1, Rot(dx * dx + dy * dy)); dx = dx * 1000 / l; dy = dy * 1000 / l;
		const int ax = Stoy(p.x, p.y, 20, 230), ay = Stoy(p.x, p.y, 20, 231); Elv ny; ny.bred = e.bred; ny.forste = 14; bool moett = false;
		for (int i = 0; i < 3 * 170 && !moett; ++i)
		{
			const int u = p.x + dx * i / 3000, v = p.y + dy * i / 3000, sving = std::min(16, i / 9), x = u + (Stoy(u, v, 20, 230) - ax) * sving / 512, y = v + (Stoy(u, v, 20, 231) - ay) * sving / 512;
			if (!ny.punkter.empty() && ny.punkter.back().x == x && ny.punkter.back().y == y) continue;
			ny.punkter.push_back({x, y}); moett = Ut(x, y) > 30 && Elven(x, y);
		}
		if (!moett) k.sjoer.push_back({ny.punkter.back().x, ny.punkter.back().y, 8, 6, 34});
		k.elver.push_back(std::move(ny));
	}

	void Vann()
	{
		k.elver = start.elver; k.sjoer = start.sjoer; for (const Elv& e : start.elver) { Fortsett(e, true); Fortsett(e, false); }
		for (const Elv& e : k.elver) Grav(e, x0 - RM, y0 - RM, UB, UH, vann, vad);
		for (const Sted& s : ute)
		{
			const int kast = Terning(s.x, s.y, 203, 100), lag = 35;
			if (s.biom == int(Biom::Myr)) k.sjoer.push_back({s.x, s.y, 6 + kast % 7, 5 + kast % 4, uint32_t(lag)});
			else if (s.biom == int(Biom::Salt)) k.sjoer.push_back({s.x, s.y, 9 + kast % 5, 6 + kast % 3, uint32_t(287)}); // det som er igjen av sjøen, rosa av alger
			else if (s.biom == int(Biom::Kilder)) for (int i = 0; i < 5; ++i) k.sjoer.push_back({s.x + (i ? RETX[(i * 3 + kast) % 12] * (17 + Terning(s.x + i, s.y, 280, 12)) / 1000 : 0), s.y + (i ? RETY[(i * 3 + kast) % 12] * (13 + Terning(s.x, s.y + i, 281, 9)) / 1000 : 0), i ? 3 + (kast + i) % 2 : 5, i ? 2 + (kast + i) % 2 : 4, uint32_t(282 + i)}); // én stor kilde og fire små rundt
			else if (((s.biom == int(Biom::Orken) || s.biom == int(Biom::Regnskog)) && kast < 40) || (s.biom == int(Biom::Fjell) && kast < 45) || (s.biom == int(Biom::Tundra) && kast < 60) || (s.biom == int(Biom::Lauvskog) && kast < 30) || (s.biom == int(Biom::Blomst) && kast < 40) || (s.biom == int(Biom::Aske) && kast < 50) || (s.biom == int(Biom::Kjempe) && kast < 35)) k.sjoer.push_back({s.x, s.y, 4 + kast % 3, 3 + kast % 2, uint32_t(lag)});
		}
		for (const Kart::Sjo& s : k.sjoer) Fyll(s, x0 - RM, y0 - RM, UB, UH, vann, vad);
		Oyer(); Vadestedene();
		// startområdet vet ikke hva som ligger utenfor, så det blir ikke vann inntil et tre på kanten av det
		std::vector<uint8_t> fritt(size_t(UB) * UH, 0); for (const Punkt& p : start.traer) if (!p.x || !p.y || p.x == start.B - 1 || p.y == start.H - 1) for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (const int x = p.x + a - x0 + RM, y = p.y + b - y0 + RM; x >= 0 && y >= 0 && x < UB && y < UH) fritt[size_t(y) * UB + x] = 1;
		std::vector<uint8_t> sand(size_t(UB) * UH, 0), luft = sand, oase = sand; // sand er 1 der det er noe ørken, kildeland eller saltslette, og 2 i en oase. luft er Treluft, men de tre har sin egen regel
		Knauser(x0 - RM, y0 - RM, UB, UH, bergher, [&](int u, int v) { if (Ut(u, v) < 8) return 0; int d[ALLE_BIOMER], w[ALLE_BIOMER], pb, pt; Avstander(u, v, d); Vekter(d, Best(d), w); if (w[int(Biom::Orken)] || w[int(Biom::Kilder)] || w[int(Biom::Salt)]) return 0; Vekst(u, v, w, std::max(0, start.loft - Ut(u, v) / 2), pb, pt); Egenart(u, v, pb, pt); return pb / 100; });
		for (int y = 0; y < UH; ++y) for (int x = 0; x < UB; ++x)
		{
			const int u = x0 - RM + x, v = y0 - RM + y; const size_t r = size_t(y) * UB + x;
			if (Istart(u, v)) { vann[r] = start.vann[size_t(v) * start.B + u]; vad[r] = start.vad[size_t(v) * start.B + u]; continue; }
			int d[ALLE_BIOMER], w[ALLE_BIOMER]; Avstander(u, v, d); const int best = Best(d); Vekter(d, best, w);
			if (best == int(Biom::Kyst) && Havet(d, u, v)) { vann[r] = !Oya(u, v); vad[r] = 0; }
			else if (!vann[r] && !vad[r]) { if (Elven(u, v)) (Grunt(u, v) ? vad : vann)[r] = 1; else vann[r] = Pytt(u, v, w[int(Biom::Myr)]); }
			if (fritt[r]) vann[r] = vad[r] = 0;
			{ // og hva som vokser her
				int pb, pt; Vekst(u, v, w, std::max(0, start.loft - Ut(u, v) / 2), pb, pt); Egenart(u, v, pb, pt); const int lykke = Terning(u, v, 204, 10000);
				if (vann[r] || vad[r]) continue; sand[r] = w[int(Biom::Orken)] || w[int(Biom::Kilder)] || w[int(Biom::Salt)]; oase[r] = w[int(Biom::Orken)] > 0; luft[r] = Enkeltberg(Biom(best)) ? 0 : uint8_t(Treluft(Biom(best)));
				if (sand[r]) bergher[r] = lykke < pb; if (lykke >= pb && lykke < pb + pt) treher[r] = 1; // sandstein ligger enkeltvis
			}
		}
		// I ørkenen, kildelandet og på saltsletta vinner den største av alt stort som står for tett, og det er tett med palmer bare ved vannet. Rutene ytterst har ikke nok rundt seg, men de er heller ikke med i feltet
		if (std::any_of(sand.begin(), sand.end(), [](uint8_t s) { return s; }))
		{
			const auto rundt = [&](int x, int y, int n, const auto& treff) { for (int j = std::max(0, y - n); j <= std::min(UH - 1, y + n); ++j) for (int i = std::max(0, x - n); i <= std::min(UB - 1, x + n); ++i) if ((i != x || j != y) && treff(size_t(j) * UB + i, i, j)) return true; return false; };
			for (int y = 0; y < UH; ++y) for (int x = 0; x < UB; ++x) if (const size_t r = size_t(y) * UB + x; sand[r] && oase[r] && rundt(x, y, OASE, [&](size_t q, int, int) { return vann[q] || vad[q]; })) { sand[r] = 2; bergher[r] = 0; treher[r] = !rundt(x, y, 1, [&](size_t q, int, int) { return vann[q] || vad[q]; }) && Terning(x0 - RM + x, y0 - RM + y, 262, 100) < 60; }
			const auto vekt = [&](int x, int y, size_t r) { return Terning(x0 - RM + x, y0 - RM + y, 261, 1 << 20) * 2 + (bergher[r] ? 1 << 20 : 0) + treher[r]; };
			std::vector<size_t> bort; for (int y = 0; y < UH; ++y) for (int x = 0; x < UB; ++x)
			{
				const size_t r = size_t(y) * UB + x; if (!sand[r] || (!bergher[r] && !treher[r])) continue; const int her = vekt(x, y, r);
				if (rundt(x, y, ORKENLUFT, [&](size_t q, int i, int j) { if ((!bergher[q] && !treher[q]) || (sand[r] == 2 && sand[q] == 2 && std::max(std::abs(i - x), std::abs(j - y)) > PALMELUFT)) return false; return !sand[q] || vekt(i, j, q) > her || (vekt(i, j, q) == her && q < r); })) bort.push_back(r);
			}
			for (const size_t r : bort) bergher[r] = treher[r] = 0;
		}
		// kaktusene i kløften, de døde trærne i askelandet og trærne i regnskogen står aldri for tett. Av to som er for nær hverandre, vinner den med høyest kast
		{
			std::vector<size_t> bort; const auto kast = [&](int x, int y) { return Terning(x0 - RM + x, y0 - RM + y, 267, 1 << 28); };
			constexpr int N = JUNGELLUFT; for (int y = N; y < UH - N; ++y) for (int x = N; x < UB - N; ++x) if (const size_t r = size_t(y) * UB + x; treher[r])
			{
				const int her = kast(x, y); bool vinner = true; for (int j = -N; j <= N && vinner; ++j) for (int i = -N; i <= N && vinner; ++i) if (const size_t q = size_t(y + j) * UB + x + i; q != r && treher[q] && std::max(std::abs(i), std::abs(j)) <= std::max(luft[r], luft[q]) && kast(x + i, y + j) > her) vinner = false;
				if (!vinner) bort.push_back(r);
			}
			for (const size_t r : bort) treher[r] = 0;
		}
		std::vector<uint8_t> igjen(size_t(UB) * UH, 0); // ingen berg inntil vann. Bergene i startområdet ligger fast
		for (int y = 1; y < UH - 1; ++y) for (int x = 1; x < UB - 1; ++x) if (const size_t r = size_t(y) * UB + x; bergher[r] && !Istart(x0 - RM + x, y0 - RM + y)) igjen[r] = !VedVann(Biom::Skog, [&](int a, int b) { const size_t n = r + size_t(b * UB + a); return vann[n] || vad[n]; });
		for (const Punkt& p : start.berg) if (const int x = p.x - x0 + RM, y = p.y - y0 + RM; x >= 0 && y >= 0 && x < UB && y < UH) igjen[size_t(y) * UB + x] = 1;
		for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x)
		{
			const size_t r = size_t(y + RM) * UB + x + RM, n = size_t(y) * FELTB + x; stein[n] = igjen[r]; if (!treher[r]) continue;
			tre[n] = 1; for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) if (ForNaer(a, b) && igjen[r - size_t(b * UB + a)]) tre[n] = 0;
		}
	}

	// ------------------------------------------------ porter og stier
	// Bare noen porter har åpen sti, ellers blir stiene et rutenett. Hvert felt har alltid sti mot ett felt nærmere start,
	// så stiene greiner seg utover fra startområdet. Gjennom de andre portene kommer man fram hvis man hogger
	Punkt Hjemover(int fx, int fy) const
	{
		const bool vannrett = !fy || (fx && Terning(fx, fy, 208, 2)); return vannrett ? Punkt{fx > 0 ? fx - 1 : fx + 1, fy} : Punkt{fx, fy > 0 ? fy - 1 : fy + 1};
	}
	bool MedSti(int side) const
	{
		const int a = f.fx + (side == 1) - (side == 0), b = f.fy + (side == 3) - (side == 2); if (std::max(std::abs(a), std::abs(b)) <= 1) return true;
		const Punkt p = Hjemover(f.fx, f.fy), q = Hjemover(a, b); if ((p.x == a && p.y == b) || (q.x == f.fx && q.y == f.fy)) return true;
		return Terning(f.fx + a, f.fy + b, side < 2 ? 209 : 210, 100) < 15; // og av og til en ekstra, så det går an å gå rundt
	}
	void Port(int side) // 0 vest, 1 øst, 2 nord, 3 sør
	{
		const bool staa = side < 2; const int n = staa ? FELTH : FELTB, dx = side == 0 ? -1 : side == 1, dy = side == 2 ? -1 : side == 3;
		// hjørnet av kanten er det samme sett fra begge sider
		const int kx = side == 1 ? x0 + FELTB : x0, ky = side == 3 ? y0 + FELTH : y0; const auto inn = [&](int i) { return staa ? Punkt{side == 0 ? 0 : FELTB - 1, i} : Punkt{i, side == 2 ? 0 : FELTH - 1}; };
		int best = -1, poeng = 0; const int kast = Terning(kx, ky, staa ? 205 : 206, n - 7);
		for (int j = 0; j < n - 6; ++j)
		{
			const int i = 3 + (kast + j) % (n - 7); int p = 0;
			for (int a : {i, i + 1})
			{
				const Punkt q = inn(a); const int u = x0 + q.x + dx, v = y0 + q.y + dy; const size_t her = size_t(q.y + RM) * UB + q.x + RM, der = size_t(q.y + dy + RM) * UB + q.x + dx + RM;
				if (Istart(u, v)) { const size_t t = size_t(v) * start.B + u; p += start.sti[t] ? 40 : start.vann[t] || std::any_of(start.berg.begin(), start.berg.end(), [&](const Punkt& b) { return b.x == u && b.y == v; }) ? -20 : 0; }
				p += (vann[her] ? 0 : vad[her] ? 3 : 4) + (vann[der] ? 0 : vad[der] ? 3 : 4);
			}
			if (p > poeng) { poeng = p; best = i; }
		}
		if (poeng < 12) return; // bare vann
		for (int a : {best, best + 1}) { const Punkt q = inn(a); port.push_back(q.y * FELTB + q.x); Aapne(port.back(), false); }
		aapen.push_back(MedSti(side));
	}

	template <class G> std::vector<int> Flom(int fra, std::vector<uint8_t>& sett, const G& gaar) const
	{
		std::vector<int> ut{fra}; sett[fra] = 1;
		for (size_t i = 0; i < ut.size(); ++i) for (int j = 0; j < 4; ++j)
		{
			const int x = ut[i] % FELTB + KDX[j], y = ut[i] / FELTB + KDY[j]; if (x < 0 || y < 0 || x >= FELTB || y >= FELTH) continue;
			const int n = y * FELTB + x; if (!sett[n] && gaar(n)) { sett[n] = 1; ut.push_back(n); }
		}
		return ut;
	}

	// Billigste vei fra en rute til alle andre. Vann og berg kan krysses, men det koster
	void Veier(int fra0, std::vector<int>& avst, std::vector<int>& fra) const
	{
		using P = std::pair<int, int>; const int N = FELTB * FELTH; avst.assign(N, LANGT); fra.assign(N, -1); std::priority_queue<P, std::vector<P>, std::greater<P>> q; avst[fra0] = 0; q.push({0, fra0});
		std::vector<int> sving(N); for (int r = 0; r < N; ++r) sving[r] = std::max(0, Stoy(x0 + r % FELTB, y0 + r / FELTB, 9, 61) - 250) / 4; // så stien bukter seg
		while (!q.empty())
		{
			const auto [d, r] = q.top(); q.pop(); if (d > avst[r]) continue;
			for (int j = 0; j < 8; ++j)
			{
				const int gx = r % FELTB, gy = r / FELTB, dx = j < 4 ? KDX[j] : j % 2 * 2 - 1, dy = j < 4 ? KDY[j] : j / 6 * 2 - 1, x = gx + dx, y = gy + dy; if (x < 0 || y < 0 || x >= FELTB || y >= FELTH) continue;
				const int n = y * FELTB + x; if (j > 3 && (f.vann[n] || f.vann[gy * FELTB + x] || f.vann[y * FELTB + gx])) continue; // over vann går det rett fram, så vadestedet henger sammen
				const int kant = std::min({x, y, FELTB - 1 - x, FELTH - 1 - y}); // hold litt avstand til kanten av feltet, ellers ser man hvor den er
				const int pris = d + (10 + sving[n] + std::max(0, 5 - kant) * (f.vann[n] ? 250 : 8) + (f.vann[n] ? 400 : stein[n] ? 60 : f.vad[n] ? 10 : 0)) * (j > 3 ? 7 : 5);
				if (pris < avst[n]) { avst[n] = pris; fra[n] = r; q.push({pris, n}); }
			}
		}
	}
	void Aapne(int r, bool sti) { if (f.vann[r]) { f.vann[r] = 0; f.vad[r] = 1; } stein[r] = 0; if (sti) { tre[r] = 0; f.sti[r] = 1; } }
	void Bryt(int til, const std::vector<int>& fra, bool sti)
	{
		for (int r = til; r >= 0; r = fra[r]) { Aapne(r, sti); if (fra[r] >= 0 && r % FELTB != fra[r] % FELTB && r / FELTB != fra[r] / FELTB) { Aapne(r / FELTB * FELTB + fra[r] % FELTB, sti); Aapne(fra[r] / FELTB * FELTB + r % FELTB, sti); } }
	}

	void Forbind()
	{
		if (port.empty()) return; // bare hav
		size_t rot = 0; while (rot < aapen.size() && !aapen[rot]) ++rot;
		if (rot == aapen.size()) rot = 0;
		std::vector<int> avst, fra; Veier(port[rot * 2], avst, fra);
		for (size_t i = 0; i < port.size(); i += 2) // gjennom alle portene, med sti til de åpne, men ingen lang, rett sandrevle over havet
		{
			int vaatt = 0; for (int r = port[i]; r >= 0; r = fra[r]) vaatt += f.vann[r];
			if (vaatt <= (aapen[i / 2] ? 26 : 8)) Bryt(port[i], fra, aapen[i / 2]);
			if (aapen[i / 2]) for (int r : {port[i], port[i + 1]}) Aapne(r, true);
		}
		const auto gaar = [&](int r) { return !f.vann[r] && !stein[r]; }; std::vector<uint8_t> naadd(size_t(FELTB) * FELTH, 0); Flom(port[rot * 2], naadd, gaar);
		for (int r = 0; r < FELTB * FELTH; ++r)
		{
			if (naadd[r] || !gaar(r)) continue;
			const auto lomme = Flom(r, naadd, gaar); bool kant = false, smalt = false; int vaatt = 0, kyst = 0, naermest = r;
			for (int n : lomme)
			{
				const int x = n % FELTB, y = n / FELTB; kant |= !x || !y || x == FELTB - 1 || y == FELTH - 1; smalt |= x == 1 || x == FELTB - 2; kyst += f.biom[n] == uint8_t(Biom::Kyst); if (avst[n] < avst[naermest]) naermest = n;
				for (int j = 0; j < 4; ++j) { const int u = x + KDX[j], v = y + KDY[j]; if (u >= 0 && v >= 0 && u < FELTB && v < FELTH) vaatt += f.vann[v * FELTB + u] ? 1 : stein[v * FELTB + u] ? -1 : 0; }
			}
			if (kyst * 2 > int(lomme.size()) && lomme.size() >= 14) continue; // en øy i havet får være en øy
			if (lomme.size() >= 14) { Bryt(naermest, fra, false); continue; }
			if (kant) continue; // henger trolig sammen med land i nabofeltet
			if (vaatt > 0 && !smalt) for (int n : lomme) { tre[n] = 0; f.vann[n] = 1; f.vad[n] = 0; } else Bryt(naermest, fra, false); // inne i berget hugges den fri, og helt inntil nabofeltet også: kjempetrærne der vet ikke om nytt vann her
		}
	}

	Felt Lag()
	{
		Biomer(); Vann();
		for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) { const size_t r = size_t(y) * FELTB + x, u = size_t(y + RM) * UB + x + RM; f.vann[r] = vann[u]; f.vad[r] = vad[u]; }
		for (int side = 0; side < 4; ++side) Port(side);
		Forbind();
		Loesevad(FELTB, FELTH, f.vann, f.vad, f.sti, stein, tre);
		const auto paavad = [&](int x, int y) { return x >= 0 && y >= 0 && x < FELTB && y < FELTH ? f.vad[size_t(y) * FELTB + x] : this->vad[size_t(y + RM) * UB + x + RM]; };
		const auto vaat = [&](int x, int y) { if (x >= 0 && y >= 0 && x < FELTB && y < FELTH) return f.vann[size_t(y) * FELTB + x] || f.vad[size_t(y) * FELTB + x]; const size_t u = size_t(y + RM) * UB + x + RM; return vann[u] || vad[u]; };
		Ryddstrand(x0, y0, FELTB, FELTH, f.biom, vaat, stein, tre);
		for (int r = 0; r < FELTB * FELTH; ++r) { if (stein[r]) { if (!VedVann(Biom::Skog, [&](int a, int b) { return vaat(r % FELTB + a, r / FELTB + b); })) f.berg.push_back({r % FELTB, r / FELTB}); } else if (tre[r] && !VedVann(f.Paa(r % FELTB, r / FELTB), [&](int a, int b) { return vaat(r % FELTB + a, r / FELTB + b); }) && !VedVad([&](int a, int b) { return paavad(r % FELTB + a, r / FELTB + b); })) f.traer.push_back({r % FELTB, r / FELTB}); }
		return std::move(f);
	}
};
}

Felt LagFelt(const Kart& start, int fx, int fy)
{
	if (std::abs(fx) > 1 || std::abs(fy) > 1) return Feltlager(start, fx, fy).Lag();
	Felt f; f.fx = fx; f.fy = fy; const int x0 = (fx + 1) * FELTB, y0 = (fy + 1) * FELTH; // klipp ut av startområdet
	for (auto [fra, til] : {std::pair{&start.biom, &f.biom}, std::pair{&start.vann, &f.vann}, std::pair{&start.vad, &f.vad}, std::pair{&start.sti, &f.sti}})
		for (int y = 0; y < FELTH; ++y) til->insert(til->end(), fra->begin() + (y0 + y) * start.B + x0, fra->begin() + (y0 + y) * start.B + x0 + FELTB);
	for (auto [fra, til] : {std::pair{&start.traer, &f.traer}, std::pair{&start.berg, &f.berg}})
		for (const Punkt& p : *fra) if (p.x >= x0 && p.y >= y0 && p.x < x0 + FELTB && p.y < y0 + FELTH) til->push_back({p.x - x0, p.y - y0});
	return f;
}
std::vector<Oy> LagOyer(const Kart& start, int fx, int fy)
{
	std::vector<Oy> ut; if (std::abs(fx) <= 1 && std::abs(fy) <= 1) return ut;
	Feltlager l(start, fx, fy); l.Biomsteder(); l.Oyer(); for (const auto& o : l.oyer) if (o.x >= l.x0 && o.y >= l.y0 && o.x < l.x0 + FELTB && o.y < l.y0 + FELTH) ut.push_back({o.x, o.y, o.biom});
	return ut;
}
Elvelop::Elvelop(std::shared_ptr<const Kart> s) : start(std::move(s)), elver(start->elver)
{
	const auto ny = std::make_shared<Feltlager>(*start, 0, 0); Feltlager& l = *ny; lag = ny; for (const Elv& e : start->elver) for (bool bak : {true, false}) { l.k.elver.clear(); l.Fortsett(e, bak); for (Elv& n : l.k.elver) { if (bak) std::reverse(n.punkter.begin(), n.punkter.end()); elver.push_back(std::move(n)); } } // den som går bakover fra kilden, renner hit
}
Kart::Punkt Elvelop::Ved(int x, int y) const
{
	// Nær en elv som er gravd langs punkter, følger vannet punktene. Ellers følger det høydelinjen, som alltid har samme side opp og derfor aldri snur
	int best = 9 * 9; const Elv* naer = nullptr; size_t hvor = 0;
	for (const Elv& e : elver) for (size_t i = 0; i < e.punkter.size(); ++i) { const int u = e.punkter[i].x - x, v = e.punkter[i].y - y, d = u * u + v * v; if (d < best) { best = d; naer = &e; hvor = i; } }
	int dx = 0, dy = 0;
	if (naer) { const Punkt a = naer->punkter[hvor > 5 ? hvor - 5 : 0], b = naer->punkter[std::min(naer->punkter.size() - 1, hvor + 5)]; dx = b.x - a.x; dy = b.y - a.y; }
	else { const Feltlager& l = *static_cast<const Feltlager*>(lag.get()); dx = l.Linje(x, y - 5) - l.Linje(x, y + 5); dy = l.Linje(x + 5, y) - l.Linje(x - 5, y); if (std::abs(l.Linje(x, y)) * 100 > std::max(20, Feltlager::Rot(dx * dx + dy * dy)) * 60) return {}; }
	const int n = Feltlager::Rot((dx * dx + dy * dy) * 100); return n ? Punkt{dx * 10000 / n, dy * 10000 / n} : Punkt{0, 1000};
}

int Strandbredde(uint32_t fro, int x, int y, Biom b) { Grunnlag g; g.k.fro = fro; return g.Strand(x, y, b); }

Felt LagFelt(uint32_t fro, int fx, int fy) { return LagFelt(LagKart(fro), fx, fy); }

bool FinnBiom(const Kart& start, Biom hva, int x, int y, int saaLangt, Kart::Punkt a, Kart::Punkt b, Kart::Punkt& ut)
{
	Feltlager l(start, 0, 0); l.Lunden(); long long best = 1LL << 60; const auto se = [&](const Kart::Sted& s)
	{
		if (s.biom != int(hva) || s.x < a.x || s.y < a.y || s.x > b.x || s.y > b.y) return;
		const long long dx = s.x - x, dy = s.y - y, d = dx * dx + dy * dy; if (d < (long long)(saaLangt) * saaLangt || d >= best) return;
		const Felt f = LagFelt(start, Feltlager::Ned(s.x, FELTB) - 1, Feltlager::Ned(s.y, FELTH) - 1); if (f.Paa(s.x - (f.fx + 1) * FELTB, s.y - (f.fy + 1) * FELTH) != hva) return; // små flekker blir ryddet bort
		best = d; ut = {s.x, s.y};
	};
	for (const Kart::Sted& s : start.steder) se(s);
	const int cx = Feltlager::Ned(x, Feltlager::CB), cy = Feltlager::Ned(y, Feltlager::CH);
	for (int k = 0; k <= 160; ++k)
	{
		if (const long long naer = (long long)(k - 1) * Feltlager::CH; k > 1 && naer * naer > best) break; // alt lenger ute er lenger unna
		for (int j = cy - k; j <= cy + k; ++j) for (int i = cx - k; i <= cx + k; i += j == cy - k || j == cy + k ? 1 : 2 * std::max(k, 1)) if (Kart::Sted s; l.Celle(i, j, s)) se(s);
	}
	return best < 1LL << 60;
}

Kart LagKart(uint32_t fro, int b, int h) { return Kartlager(fro, std::max(b, 120), std::max(h, 85)).Lag(); }
}
