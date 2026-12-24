// Måler letingen til utforskerne i en stor, ny verden. Skal ikke flettes
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace gard;
int main(int argc, char** v)
{
	const int rundt = atoi(v[1]), folk = atoi(v[2]), hver = atoi(v[3]), gjenta = argc > 4 ? atoi(v[4]) : 1;
	Bygd g; g.NyVerden(getenv("FRO") ? atoi(getenv("FRO")) : 7, Bygd::STOR); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]);
	for (int y = -rundt; y <= rundt; ++y) for (int x = -rundt; x <= rundt; ++x) Juks::Avdekk(g, b.x + x * FELTB, b.y + y * FELTH, 30);
	for (int i = 0; int(g.folk.size()) < folk && i < folk * 3; ++i) Juks::NyVoksen(g, i % 2 == 0, false, b.x, b.y + 2);
	constexpr Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Baer, Jobb::Bygg};
	for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, hver && i % hver == 0 ? Jobb::Utforsk : J[i % 6]);
	g.tikk = 500; const std::string start = g.Lagre();
	for (int n = 0; n < gjenta; ++n)
	{
		Bygd k; if (!k.Last(start)) return 1; const long long sett = k.Sett(); size_t avtrykk = 0; std::vector<double> t; int time[12] = {}; double tsum[12] = {}, sum = 0, tverst[12] = {};
		for (int i = 0; i < DOGN * 2; ++i) { const auto a = std::chrono::steady_clock::now(); k.Tikk(); const double m = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); t.push_back(m); sum += m; if (m > 14 && n) { const double e = std::chrono::duration<double>(a.time_since_epoch()).count(); fprintf(stderr, "TREGT %.6f,%.6f tikk %d ms %.0f\n", e, e + m / 1000, k.tikk, m); } if (m > 9.0 && n) { const double e = std::chrono::duration<double>(a.time_since_epoch()).count(); fprintf(stderr, "TREGT %.6f,%.6f tikk %d ms %.1f\n", e, e + m / 1000, k.tikk % DOGN, m); } const int h = i * 6 / DOGN; tsum[h] += m; ++time[h]; tverst[h] = std::max(tverst[h], m); k.hendelser.clear(); if (i % 300 == 0) avtrykk = avtrykk * 31 + std::hash<std::string>()(k.Lagre()); }
		std::sort(t.begin(), t.end()); int ute = 0; for (const Folk& f : k.folk) ute += f.jobb == Jobb::Utforsk;
		printf("MAAL felt %d folk %d utforskere %d snitt %.3f 99%% %.2f verst %.1f nye ruter %lld avtrykk %zu\n", (2 * rundt + 1) * (2 * rundt + 1), folk, ute, sum / t.size(), t[t.size() * 99 / 100], t.back(), k.Sett() - sett, avtrykk);
		if (!n) { printf("MAAL   snitt og verst hver tolvdel:"); for (int h = 0; h < 12; ++h) printf(" %.2f/%.1f", tsum[h] / time[h], tverst[h]); puts(""); }
	}
}
