#include "Bergform.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace gard::bergform
{
namespace
{
constexpr int R = RUTE, BLOKK = 17, TRINN = 17; // mellom midten av to blokker, og hvor høyt et trinn er
constexpr double FLAT = 0.86;                   // blokkene ligger tettere sett ovenfra
using Rampe = std::array<uint32_t, 7>;
constexpr uint32_t KANT = 0xff0a0a1e, HVIT = 0xffffffff;

constexpr uint32_t Bland(uint32_t a, uint32_t b, double t) { uint32_t ut = 0xff000000; for (int s = 0; s < 24; s += 8) { const double p = (a >> s) & 255, q = (b >> s) & 255; ut |= uint32_t(p + (q - p) * t + 0.5) << s; } return ut; }
template <size_t N> constexpr Rampe Lag(const uint32_t (&f)[N]) { Rampe ut{}; for (int i = 0; i < 7; ++i) { const double q = i / 6.0 * (N - 1); const int n = std::min(int(N) - 2, int(q)); ut[size_t(i)] = Bland(f[n], f[n + 1], q - n); } return ut; }
constexpr Rampe STEIN[] = {Lag({0x141731, 0x39425f, 0x7a879f, 0xdce5dc}), Lag({0x3a1424, 0x7c2c2c, 0xc0563a, 0xec9a5a, 0xffd49a}), Lag({0x08070f, 0x211c2c, 0x3f394b, 0x706878}), Lag({0x1c3f78, 0x4a8fc4, 0xa4dcf0, 0xeefcff})};
constexpr Rampe GRESS = Lag({0x0c1f35, 0x12474f, 0x2a8450, 0x8ccc48, 0xf0f58c}), SNO = Lag({0x5870b4, 0x93abdc, 0xcfdef5, 0xffffff});
struct Aare { Rampe farge; double bredde, glimt; };
constexpr Aare AARER[] = {{}, {Lag({0x3a1420, 0x8a3a24, 0xd8742c, 0xffc878}), 0.085, 0.97}, {Lag({0x05050c, 0x0c0d18, 0x1a1d30, 0x5a688c}), 0.13, 0.99}, {Lag({0x0e3a5c, 0x1f86a8, 0x5ad8dc, 0xe8fffa}), 0.12, 0.97}, {Lag({0x4a2418, 0x96571f, 0xdc9d2e, 0xfff0a4}), 0.05, 0.96},
	{Lag({0x1c2036, 0x4c5a74, 0x93a6bc, 0xeef6f8}), 0.085, 0.97}, {Lag({0x10163a, 0x2a3a78, 0x5c7cc0, 0xc4dcfc}), 0.13, 0.99}}; // jern i rød stein og kull i svart stein ville ellers ikke synes
static_assert(std::size(AARER) == size_t(Malm::Antall) + 2);

double Tall(int x, int y, int fro) { uint32_t n = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(fro) * 2246822519u; n = (n ^ (n >> 13)) * 1274126177u; n = (n ^ (n >> 16)) * 2654435761u; return ((n ^ (n >> 15)) >> 8) / 16777216.0; }
double Stoy(double x, double y, int fro)
{
	const double a = std::floor(x), b = std::floor(y), u = x - a, v = y - b, i = u * u * (3 - 2 * u), j = v * v * (3 - 2 * v); const int A = int(a), B = int(b);
	return (Tall(A, B, fro) * (1 - i) + Tall(A + 1, B, fro) * i) * (1 - j) + (Tall(A, B + 1, fro) * (1 - i) + Tall(A + 1, B + 1, fro) * i) * j;
}
int Gulv(double v, int d) { return int(std::floor(v / d)); }
uint32_t Tone(const Rampe& r, double lys, int x, int y) { static constexpr int BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; return r[size_t(std::clamp(int(std::floor(lys * 6 + (BAY[(y & 3) * 4 + (x & 3)] / 16.0 - 0.47) * 0.4 + 0.5)), 0, 6))]; }

struct Tegner
{
	const Ruter& r; const Rampe& stein; const bool vinter, bart; // bart: her vokser det ikke gress på berget
	const int OX, OY, B, H; // hjørnet i piksler på kartet, og størrelsen på bakken under
	struct Blokk { double x = 0, y = 0, plass = 0; int hoyde = 0, id = 0; }; std::vector<Blokk> blokker; int bi, bj, bb, bh;
	std::vector<float> hoyde; std::vector<int> id;
	struct Punkt { const Rampe* farge = nullptr; float lys = 0; int dyp = 0, rad = 0; }; std::vector<Punkt> bilde;

	Tegner(const Ruter& ruter, Farge f, bool v) : r(ruter), stein(STEIN[int(f)]), vinter(v), bart(f != Farge::Graa), OX((ruter.x - 1) * R), OY((ruter.y - 1) * R), B((ruter.b + 2) * R), H((ruter.h + 2) * R)
	{
		bi = Gulv(OX, BLOKK) - 3; bj = Gulv(OY / FLAT, BLOKK) - 3; bb = B / BLOKK + 8; bh = int(H / FLAT) / BLOKK + 8; blokker.resize(size_t(bb) * bh);
	}
	bool Er(int x, int y) const { return r.Rest(x, y) > 0; }
	bool ErPunkt(double x, double y) const { return Er(Gulv(x, R), Gulv(y, R)); }
	int Naboer(int x, int y) const { int n = 0; for (int j = -1; j < 2; ++j) for (int i = -1; i < 2; ++i) n += Er(x + i, y + j); return n; }
	Blokk& Paa(int i, int j) { return blokker[size_t(j - bj) * bb + size_t(i - bi)]; }

	// Blokkene ligger alltid på samme sted på kartet. Høyden går i trinn innover i berget, og en rute som er hogd i, synker
	void LagBlokker()
	{
		for (int j = bj; j < bj + bh; ++j) for (int i = bi; i < bi + bb; ++i)
		{
			Blokk& b = Paa(i, j); b.x = (i + 0.5 + (Tall(i, j, 31) - 0.5) * 0.62 + (j & 1) * 0.3) * BLOKK; b.y = (j + 0.5 + (Tall(i, j, 32) - 0.5) * 0.58) * BLOKK * FLAT; b.id = (j - bj) * bb + (i - bi) + 1;
			if (!ErPunkt(b.x, b.y)) continue;
			int n = 0; for (int k = 0; k < 16; ++k) for (const double a : {9.0, 17.0}) n += ErPunkt(b.x + std::cos(k * 0.3927) * a, b.y + std::sin(k * 0.3927) * a); b.plass = n / 32.0;
		}
		for (int j = bj + 1; j < bj + bh - 1; ++j) for (int i = bi + 1; i < bi + bb - 1; ++i)
		{
			Blokk& b = Paa(i, j); if (b.plass <= 0.2) continue;
			const int rx = Gulv(b.x, R), ry = Gulv(b.y, R), rundt = Naboer(rx, ry); int n = 0; for (int q = -1; q < 2; ++q) for (int p = -1; p < 2; ++p) if (p || q) n += Paa(i + p, j + q).plass > 0.38;
			if (b.plass > 0.38 ? n < 3 && rundt > 2 : n < 5) continue; // tynne tagger tas bort, og hakk fylles
			double inn = 99; for (int q = -3; q <= 3; ++q) for (int p = -3; p <= 3; ++p) if (!Er(rx + p, ry + q)) { const double X = std::max({(rx + p) * double(R) - b.x, 0.0, b.x - (rx + p + 1) * R}), Y = std::max({(ry + q) * double(R) - b.y, 0.0, b.y - (ry + q + 1) * R}); inn = std::min(inn, std::hypot(X, Y)); }
			const double rest = r.Rest(rx, ry) / double(FULL); double h = 21 + std::min(inn, 80.0) * 0.8 * (0.35 + Stoy(b.x / 64, b.y / 50, 41) * 1.1) + (Tall(i, j, 33) - 0.5) * 8;
			h *= std::min(1.08, 0.4 + b.plass * 0.85) * (0.4 + 0.6 * rest); if (rundt < 3) h = std::min(h, 25.0); // en enslig stein blir lav
			b.hoyde = std::clamp(std::max(rest > 0.3 ? 1 : 0, int(std::lround(h / TRINN))) * TRINN + 7 + int(std::lround((Tall(i, j, 37) - 0.5) * 5 - (1 - rest) * 17)), 4, HOYDE - 8); // også den laveste steinen skal synke litt for hvert hogg
		}
	}
	void LagHoyder()
	{
		hoyde.assign(size_t(B) * H, 0); id.assign(size_t(B) * H, 0);
		for (int ty = 0; ty < H / R; ++ty) for (int tx = 0; tx < B / R; ++tx)
		{
			if (!Naboer(OX / R + tx, OY / R + ty)) continue;
			for (int y = ty * R; y < ty * R + R; ++y) for (int x = tx * R; x < tx * R + R; ++x)
			{
				const int X = x + OX, Y = y + OY; const double p = X + (Stoy(X / 5.0, Y / 5.0, 3) - 0.5) * 3, q = Y + (Stoy(X / 5.0, Y / 5.0, 4) - 0.5) * 3; const int i0 = Gulv(p, BLOKK), j0 = Gulv(q / FLAT, BLOKK);
				double m = 1e9; const Blokk* b = nullptr; for (int j = j0 - 1; j <= j0 + 1; ++j) for (int i = i0 - 1; i <= i0 + 1; ++i) { const Blokk& k = Paa(i, j); const double dx = k.x - p, dy = (k.y - q) * 1.16, d = dx * dx + dy * dy; if (d < m) { m = d; b = &k; } }
				if (!b->hoyde) continue;
				const int n = y * B + x; id[size_t(n)] = b->id; hoyde[size_t(n)] = float(std::clamp(double(b->hoyde) + std::round((p - b->x) * (Tall(b->id, OX, 35) - 0.5) * 0.22 + (q - b->y) * (Tall(b->id, OY, 36) - 0.65) * 0.3), 3.0, double(HOYDE - 2))); // hver flate heller litt
			}
		}
	}
	double Hoyden(int x, int y) const { return x < 0 || y < 0 || x >= B || y >= H ? 0.0 : hoyde[size_t(y) * B + x]; }
	void Sett(int x, int s, int Y, double lys, const Rampe* f)
	{
		if (s < 0 || s >= H + HOYDE) return;
		const int rx = Gulv(x + OX, R), ry = Gulv(Y, R); const int rad = Er(rx, ry) ? ry : Er(rx, ry - 1) || Er(rx - 1, ry - 1) || Er(rx + 1, ry - 1) ? (Er(rx - 1, ry) || Er(rx + 1, ry)) && !Er(rx, ry - 1) ? ry : ry - 1 : Er(rx - 1, ry) || Er(rx + 1, ry) ? ry : ry + 1; // det som stikker ut av ruten sin, tegnes sammen med den
		bilde[size_t(s) * B + x] = {f, float(lys), Y, rad};
	}
	// sprekker og lag i steinen går tvers over blokkene
	static double Lagene(int X, double s) { const double t = s + Stoy(X / 19.0, s / 30, 7) * 13 + X * 0.16; const int n = int(std::floor(t / 11)); const double d = t - n * 11; const bool sprekk = d < 2.4 && Stoy(X / 12.0, n, 8) > 0.38; return (sprekk ? d < 1.2 ? -0.24 : 0.1 : 0.0) + (Tall(n, 3, 9) - 0.5) * 0.1; }
	static double Tuene(double X, double Y) { return Stoy(X / 3.4, Y / 2.6, 23) + Stoy(X / 1.6, Y / 1.4, 27) * 0.35; }
	const Rampe* Aarefarge(int malm) const { const int nr = malm == int(Malm::Jern) && &stein == &STEIN[int(Farge::Rod)] ? int(Malm::Antall) : malm == int(Malm::Kull) && &stein == &STEIN[int(Farge::Svart)] ? int(Malm::Antall) + 1 : malm; return &AARER[nr].farge; }
	// åren der den går gjennom dette punktet: hvor nær midten, fra 0 til 1, eller -1. Den smalner av ut mot vanlig stein
	double Aaren(int X, double Y, int& malm) const
	{
		const int ry = Gulv(Y, R); malm = r.Malmen(Gulv(X, R), ry); if (!malm) return -1;
		double n = 0; for (const auto& [a, b] : {std::pair{-8, 0}, {8, 0}, {0, -8}, {0, 8}}) n += r.Malmen(Gulv(X + a, R), Gulv(Y + b, R)) == malm ? 0.25 : 0.0;
		const double v = std::abs(Stoy((X * 0.55 + Y) / 15 + 7, (X - Y * 0.55) / 46, 12) * 0.76 + Stoy(X / 9.0, Y / 8, 13) * 0.24 - 0.5), br = AARER[malm].bredde * n * n; return v < br ? v / br : -1;
	}
	void Mal()
	{
		bilde.assign(size_t(B) * (H + HOYDE), {}); const Rampe* const dekke = vinter ? &SNO : &GRESS; int malm = 0;
		for (int x = 0; x < B; ++x) for (int y = 0; y < H; ++y)
		{
			const double h = Hoyden(x, y); if (h <= 0) continue;
			const int X = x + OX, Y = y + OY, i = id[size_t(y) * B + x], s0 = int(std::lround(y - h)) + HOYDE; const double n = Hoyden(x, y + 1), v = Tall(i, OX + OY, 34); bool gress = false;
			// oversiden: lys mot venstre, mørk inntil det som er høyere, og en lys kant der den ender
			const double bak = std::max(Hoyden(x, y - 1), Hoyden(x, y - 3) - 2) - h, vest = Hoyden(x - 2, y) - h, ost = Hoyden(x + 2, y) - h; const bool kant = h - n > 4;
			double l = 0.7 + (v - 0.5) * 0.16 + (Stoy(X / 6.0, Y / 4.0, 5) - 0.5) * 0.2 + (bak > 4 ? -0.26 : 0.0) + (vest > 4 ? -0.2 : vest < -4 ? 0.12 : 0.0) + (ost < -4 ? -0.08 : 0.0) + (kant ? 0.16 : 0.0); const Rampe* f = &stein;
			const double g = Stoy(X / 24.0, Y / 17.0, 21) * 0.72 + Stoy(X / 6.0, Y / 5.0, 22) * 0.28 + std::min(h, 60.0) / 330 - (kant ? 0.05 : 0.0) + (vinter ? 0.24 : 0.0);
			if ((vinter || !bart) && g > 0.655) { gress = true; f = dekke; l = (vinter ? 0.82 : 0.5) + (Tuene(X, Y) - Tuene(X + 1.6, Y + 1.6)) * (vinter ? 0.3 : 0.62) + (Tall(X, Y, 26) > 0.95 ? 0.18 : 0.0) + (g < 0.68 ? -0.14 : 0.0) + (bak > 4 ? -0.22 : 0.0) + (kant ? 0.12 : 0.0) + (vest < -4 ? 0.1 : 0.0); }
			else if (const double a = Aaren(X, Y - h, malm); a >= 0) { f = Aarefarge(malm); l = 0.85 - a * 0.35; }
			Sett(x, s0, Y, l, f); if (const double b = Hoyden(x, y - 1); b < h) for (int s = s0 + 1; s < int(std::lround(y - 1 - b)) + HOYDE; ++s) Sett(x, s, Y, l, f);
			if (n >= h) continue;
			// siden: hvor den vender, avgjør lyset
			const auto fall = [&](int a) { for (int k = -7; k <= 7; ++k) if (Hoyden(x + a, y + k) >= h - 3 && Hoyden(x + a, y + k + 1) < h - 3) return k; return (a < 0) == (Hoyden(x + a, y) > h - 3) ? 7 : -7; };
			const double lengde = h - n, vend = lengde > 3 ? std::clamp((fall(4) - fall(-4)) / 8.0 * 1.5, -1.0, 1.0) : 0.0, heng = gress ? 2 + Tall(X, 5, 24) * 4 : 0; const int vestre = x ? id[size_t(y) * B + x - 1] : 0; const double sprekk = vestre && vestre != i ? Tall(vestre + i, 2, 28) > 0.45 ? 0.2 : 0.04 : 0.0;
			for (int k = 1; k <= int(std::ceil(lengde)); ++k)
			{
				const double z = Y - h + k; double t = 0.5 + vend * 0.25 + (v - 0.5) * 0.1 + Lagene(X, z) + (k < 2 ? 0.16 : 0.0) - std::min(0.24, k / 105.0) + (Stoy(X / 4.0, z / 9, 6) - 0.5) * 0.16 - sprekk - (n < 1 && lengde - k < 4 ? 0.1 : 0.0); const Rampe* c = &stein;
				if (k <= heng && lengde > 5) { c = dekke; t = (vinter ? 0.8 : 0.5) - k * 0.07 + (Tall(X, k, 25) - 0.5) * 0.2; } else if (gress && k == int(std::ceil(heng)) + 1) t -= 0.2;
				if (c == &stein) if (const double a = Aaren(X, z, malm); a >= 0) { c = Aarefarge(malm); t = 0.72 + vend * 0.14 - a * 0.32; }
				Sett(x, s0 + k, Y, t, c);
			}
		}
	}
	// løse steiner i rutene ved siden av og foran berget, aldri så langt fram at de dekker føttene til den som står der
	template <class F> void Ras(F sett) const
	{
		for (int ty = r.y - 1; ty <= r.y + r.h; ++ty) for (int tx = r.x - 1; tx <= r.x + r.b; ++tx)
		{
			if (Er(tx, ty)) continue;
			const bool over = Er(tx, ty - 1), hoyre = Er(tx - 1, ty), venstre = Er(tx + 1, ty); if (!over && !hoyre && !venstre) continue;
			const int antall = int(Tall(tx, ty, 51) * (over ? 4.4 : 2.7));
			for (int k = 0; k < antall; ++k)
			{
				const double v = Tall(tx * 7 + k, ty, 52), a = 1.6 + std::pow(Tall(tx + k, ty, 54), 3.0) * 6.5, mx = tx * R + (over ? v * R : hoyre ? 3 + v * 11 : 18 + v * 11), my = ty * R + 4 + Tall(tx, ty * 5 + k, 53) * 10, bx = a * 1.25, by = a * 0.85, vri = v * 6;
				for (int y = int(std::floor(my - by)) - 1; y <= int(my + by) + 2; ++y) for (int x = int(std::floor(mx - bx)) - 1; x <= int(mx + bx) + 2; ++x)
				{
					const auto Avstand = [&](double X, double Y) { const double p = (X - mx) / bx, q = (Y - my) / by; return std::hypot(p, q) * (1 + 0.13 * std::sin(std::atan2(q, p) * 3 + vri)); }; const double d = Avstand(x, y);
					if (d <= 1) sett(tx, ty, x, y, Tone(stein, 0.62 - (x - mx) / bx * 0.2 - (y - my) / by * 0.34 + (Tall(x, y, 56) - 0.5) * 0.08, x, y)); else if (std::min({Avstand(x - 1, y), Avstand(x + 1, y), Avstand(x, y - 1), Avstand(x, y + 1)}) <= 1) sett(tx, ty, x, y, KANT);
				}
			}
		}
	}
	Bilde Ferdig()
	{
		Bilde ut; ut.x = OX; ut.b = B; ut.striper.resize(size_t(r.h) + 2);
		for (int j = 0; j < r.h + 2; ++j) { Stripe& s = ut.striper[size_t(j)]; s.rad = r.y - 1 + j; for (int i = 0; i < r.b; ++i) s.berg |= Er(r.x + i, s.rad); s.piksler.assign(size_t(B) * STRIPE, 0); }
		const auto Legg = [&](int rad, int x, int Y, uint32_t f, bool under) { const int j = rad - r.y + 1, y = Y - (rad * R - HOYDE); if (j < 0 || j >= r.h + 2 || y < 0 || y >= STRIPE || x < 0 || x >= B) return; uint32_t& p = ut.striper[size_t(j)].piksler[size_t(y) * B + x]; if (!under || !p) p = f; };
		const int HB = H + HOYDE; const auto P = [&](int x, int y) -> const Punkt* { return x < 0 || y < 0 || x >= B || y >= HB || !bilde[size_t(y) * B + x].farge ? nullptr : &bilde[size_t(y) * B + x]; };
		for (int y = 0; y < HB; ++y) for (int x = 0; x < B; ++x)
		{
			const int X = x + OX, Y = y + OY - HOYDE;
			if (const Punkt* p = P(x, y))
			{
				uint32_t f = Tone(*p->farge, std::clamp(double(p->lys), 0.04, 0.98), X, Y); for (const Aare& a : AARER) if (p->farge == &a.farge && Tall(X, Y, 44) > a.glimt) f = HVIT;
				if (const Punkt* o = P(x, y - 1); o && p->dyp - o->dyp > 13) f = stein[0]; // mørk strek der det er langt ned til det som ligger bak
				Legg(p->rad, x, Y, f, false);
			}
			else for (const auto& [a, b] : {std::pair{0, 1}, {1, 0}, {-1, 0}, {0, -1}}) if (const Punkt* o = P(x + a, y + b)) { Legg(o->rad, x, Y, KANT, false); break; }
		}
		Ras([&](int tx, int ty, int x, int y, uint32_t f) { (void)tx; Legg(ty, x - OX, y, f, false); });
		return ut;
	}
};
}

Bilde Tegn(const Ruter& r, Farge farge, bool vinter) { Tegner t(r, farge, vinter); t.LagBlokker(); t.LagHoyder(); t.Mal(); return t.Ferdig(); }
}
