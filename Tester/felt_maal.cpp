// Lager mange felt og skriver tid og avtrykk. Skal ikke flettes
#include "../Source/Gardsspill/Kjerne/Kart.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>
using namespace gard;
int main()
{
	std::vector<double> t; double sum = 0;
	for (unsigned fro = 1; fro <= 12; ++fro)
	{
		const Kart k = LagKart(fro); unsigned long long h = 1469598103934665603ull; const auto med = [&](long long v) { h = (h ^ (unsigned long long)(v)) * 1099511628211ull; };
		for (int y = -21; y <= 21; y += 2) for (int x = -21; x <= 21; x += 2) for (int i = 0; i < 2; ++i)
		{
			const auto a = std::chrono::steady_clock::now(); const Felt f = LagFelt(k, x + i, y + i); const double m = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); t.push_back(m); sum += m;
			for (const auto* v : {&f.biom, &f.vann, &f.vad, &f.sti}) for (auto q : *v) med(q);
			for (const auto* v : {&f.traer, &f.berg}) { med(-1); for (const auto& p : *v) { med(p.x); med(p.y); } }
		}
		for (const auto* v : {&k.biom, &k.vann, &k.vad, &k.sti}) for (auto q : *v) med(q);
		for (const Oy& o : LagOyer(k, int(fro) - 9, 7)) { med(o.x); med(o.y); }
		printf("AVTRYKK %u %016llx\n", fro, h);
	}
	std::sort(t.begin(), t.end()); printf("TID %zu felt, snitt %.2f ms, 99%% %.2f, verst %.2f\n", t.size(), sum / t.size(), t[t.size() * 99 / 100], t.back());
}
