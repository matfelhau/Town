#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <queue>
#include <random>
#include "provefro.h"
using namespace gard;

constexpr int B = 21, H = 15, N = B * H;
struct Kartprov
{
	bool stengt[N] = {};
	int pris[N];

	int Steg(int a, int b) const
	{
		if (b < 0 || b >= N || stengt[b] || a == b) return -1;
		int x = a % B, y = a / B, u = b % B, v = b / B;
		if (std::abs(x-u) > 1 || std::abs(y-v) > 1 || stengt[y*B+u] || stengt[v*B+x]) return -1;
		return x == u || y == v ? 5 : 7;
	}

	void Fasit(int fra)
	{
		using Par = std::pair<int,int>;
		std::priority_queue<Par, std::vector<Par>, std::greater<Par>> neste;
		std::fill(pris, pris + N, -1);
		neste.emplace(0, fra);
		while (!neste.empty())
		{
			auto [d, r] = neste.top(); neste.pop();
			if (pris[r] >= 0) continue;
			pris[r] = d;
			for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
			{
				int til = r + y*B + x, k = Steg(r, til);
				if (k > 0 && pris[til] < 0) neste.emplace(d+k, til);
			}
		}
	}
};

int main(int argc, char** argv)
{
	Provefro valg{1,200};
	if (!valg.Les(argc, argv)) return 2;
	long long ja = 0, nei = 0;
	for (int nr = 0; nr < valg.antall; ++nr)
	{
		const int fro = valg.forste + nr;
		Bygd g; g.Start(B, H);
		std::mt19937 rng(fro);
		Kartprov kart;
		const int fra = B+1, hull = int(rng() % H);
		for (int r = 0; r < N; ++r)
		{
			const bool elv = r % B == B/2;
			if (r != fra && (elv ? fro % 4 == 0 || r/B != hull : rng() % 100 < 22))
				kart.stengt[r] = g.vann[r] = 1;
		}
		// Ett hus på hver side. NyTing oppdaterer også kartet etter vannet.
		for (int x : {3, 14})
		{
			int y = 2 + int(rng() % (H-5));
			for (int i = y; i < y+3; ++i) for (int j = x; j < x+3; ++j)
			{
				g.vann[i*B+j] = 0; kart.stengt[i*B+j] = true;
			}
			g.NyTing(Slag::Hus, x, y, 3, 3);
		}
		int id = g.NyFolk("Bo", fra%B, fra/B);
		kart.Fasit(fra);
		for (int maal = 0; maal < N; ++maal)
		{
			if (kart.stengt[maal] || maal == fra) continue; // sperret mål flyttes til nærmeste frie
			bool ok = g.GiOrdre(id, behov::Ordre::Gaa, maal);
			int sum = ok ? 0 : -1, r = fra;
			if (ok)
			{
				const auto& bane = g.folk.front().bane;
				for (auto i = bane.rbegin(); i != bane.rend(); ++i)
				{
					int k = kart.Steg(r, *i);
					if (k < 0) { sum = -2; break; }
					sum += k; r = *i;
				}
				if (r != maal) sum = -2;
			}
			if (sum != kart.pris[maal])
			{
				std::cerr << "Frø " << fro << ", fra " << fra << " til " << maal << ", fasit " << kart.pris[maal] << ", fikk " << sum << "\n";
				return 1;
			}
			if (ok) ++ja; else ++nei;
		}
	}
	std::cout << ja << " nådd, " << nei << " uten vei\n";
	return ja && nei ? 0 : 1;
}
