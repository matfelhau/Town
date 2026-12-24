// Prøver bildet av bergknausene: samme ruter gir samme bilde, hver rute med berg synes, tomme ruter står åpne, berget krymper når det hugges, og malmen kan ses i all slags stein.
#include "../Source/Gardsspill/Kjerne/Bergform.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace gard::bergform;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static uint32_t Tall(uint32_t a, uint32_t b) { uint32_t x = a * 2654435761u + b * 40503u; x ^= x >> 15; x *= 0x85EBCA6Bu; return x ^ (x >> 13); }

static Ruter Knaus(int fro) // en sammenhengende klump med 1 til 14 ruter
{
	Ruter r; r.x = int(Tall(fro, 1) % 200) - 100; r.y = int(Tall(fro, 2) % 200) - 100; r.b = 7; r.h = 5; r.rest.assign(35, 0); r.malm.assign(35, 0);
	int x = 3, y = 2; const int n = 1 + int(Tall(fro, 3) % 14); r.rest[size_t(y * 7 + x)] = FULL;
	for (int i = 0, k = 1; k < n && i < 400; ++i) { const uint32_t v = Tall(fro, 10 + i) % 4; const int u = x + (v == 0) - (v == 1), w = y + (v == 2) - (v == 3); if (u < 0 || w < 0 || u > 6 || w > 4) continue; x = u; y = w; uint8_t& q = r.rest[size_t(y * 7 + x)]; k += !q; q = FULL; }
	return r;
}
static size_t Antall(const Bilde& b) { size_t n = 0; for (const Stripe& s : b.striper) n += size_t(std::count_if(s.piksler.begin(), s.piksler.end(), [](uint32_t p) { return p >> 24 == 255; })); return n; }
static int Dekket(const Bilde& b, int x, int y) // så mange av pikslene i ruten som er helt dekket av berg i ruten eller foran den
{
	int n = 0; for (int j = 0; j < RUTE; ++j) for (int i = 0; i < RUTE; ++i) { bool ja = false; for (const Stripe& s : b.striper) { const int px = x * RUTE + i - b.x, py = y * RUTE + j - (s.rad * RUTE - HOYDE); ja |= s.berg && px >= 0 && px < b.b && py >= 0 && py < STRIPE && s.piksler[size_t(py) * b.b + px] >> 24 == 255; } n += ja; } return n;
}

int main()
{
	for (int fro = 0; fro < 60; ++fro)
	{
		const std::string hvor = "knaus " + std::to_string(fro); const Ruter r = Knaus(fro); const Farge farge = Farge(fro % 4); const Bilde a = Tegn(r, farge, fro % 3 == 0), b = Tegn(r, farge, fro % 3 == 0);
		bool likt = a.x == b.x && a.b == b.b && a.striper.size() == b.striper.size(); for (size_t i = 0; likt && i < a.striper.size(); ++i) likt = a.striper[i].rad == b.striper[i].rad && a.striper[i].piksler == b.striper[i].piksler;
		KREV(likt, hvor + ": to tegninger er ulike"); for (const Stripe& s : a.striper) KREV(s.piksler.size() == size_t(a.b) * STRIPE, hvor + ": feil størrelse på en stripe");
		for (int y = r.y; y < r.y + r.h; ++y) for (int x = r.x; x < r.x + r.b; ++x)
		{
			if (r.Rest(x, y)) KREV(Dekket(a, x, y) > RUTE * RUTE * 4 / 10, hvor + ": en rute med berg synes nesten ikke");
			else { bool foran = false; for (int d = 1; d <= HOYDE / RUTE + 1; ++d) foran |= r.Rest(x, y + d) != 0; if (!foran) KREV(Dekket(a, x, y) < RUTE * RUTE * 6 / 10, hvor + ": berget dekker en tom rute"); }
		}
		size_t forrige = Antall(Tegn(r, farge, false)); for (int rest = FULL - 1; rest > 0; --rest) { Ruter hogd = r; for (uint8_t& q : hogd.rest) q = q ? uint8_t(rest) : 0; const size_t n = Antall(Tegn(hogd, farge, false)); KREV(n < forrige && n > 0, hvor + ": berget krymper ikke fra " + std::to_string(rest + 1) + " til " + std::to_string(rest)); forrige = n; }
	}
	// malmen: mange nok piksler som er tydelig annerledes enn den samme steinen uten malm
	Ruter r; r.b = 4; r.h = 3; r.rest.assign(12, FULL); r.malm.assign(12, 0);
	for (int f = 0; f < 4; ++f)
	{
		const Bilde uten = Tegn(r, Farge(f), false);
		for (int m = 1; m < int(Malm::Antall); ++m)
		{
			Ruter q = r; std::fill(q.malm.begin(), q.malm.end(), uint8_t(m)); const Bilde med = Tegn(q, Farge(f), false); size_t n = 0;
			for (size_t i = 0; i < med.striper.size() && i < uten.striper.size(); ++i) for (size_t p = 0; p < med.striper[i].piksler.size(); ++p) { const uint32_t a = med.striper[i].piksler[p], b = uten.striper[i].piksler[p]; int d = 0; for (int k = 0; k < 24; k += 8) d += std::abs(int((a >> k) & 255) - int((b >> k) & 255)); n += d > 90; }
			KREV(n > 400, "malm " + std::to_string(m) + " synes ikke i stein " + std::to_string(f) + ": " + std::to_string(n));
		}
	}
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
