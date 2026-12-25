#pragma once
// Leten rett mot et mål langt borte. Brukes av Vei.cpp og Land.cpp
#include "Bygd.h"

namespace gard
{
// Fra vandretFra og ut, med rutene som ser ut til å ligge på veien, først. igjen(r) sier hvor langt det minst er igjen, og endrer seg aldri mer enn skrittet koster.
// ferdige(r, d) får hver rute når avstanden er endelig, og kan sette stopp. Ruter lenger unna enn maks blir ikke med
template <class M, class F> void Bygd::Langs(int maks, int& stopp, M igjen, F ferdige) const
{
	constexpr int ALDRI = 1 << 29; if (langs.size() != avst.size()) { langs.assign(avst.size(), ALDRI); langsRort.clear(); }
	for (const int r : langsRort) langs[r] = ALDRI;
	langsRort.clear(); for (auto& k : langsKoe) k.clear();
	const int s = vandretFra; int d = igjen(s), antall = 1; langs[s] = 0; langsRort.push_back(s); langsKoe[d & 15].push_back(s);
	for (; antall && d <= stopp; ++d)
	{
		auto& na = langsKoe[d & 15];
		for (size_t i = 0; i < na.size(); ++i) // det kan komme flere til mens den går
		{
			const int r = na[i], g = langs[r]; --antall; if (g + igjen(r) != d) continue; // kom hit kortere en annen vei
			ferdige(r, g); const int x = r % B, y = r / B; const bool v = x > 0, h = x + 1 < B, o = y > 0, n = y + 1 < H;
			const bool vei = harVei && dekke[size_t(r)]; const auto til = [&](int k, int pris) { if (vei && dekke[size_t(k)]) pris -= veinett::SPARER; const int ny = g + pris, foer = langs[k]; if (ny < foer && ny <= maks) { if (foer == ALDRI) langsRort.push_back(k); langs[k] = ny; langsKoe[(ny + igjen(k)) & 15].push_back(k); ++antall; } };
			const bool fv = v && !sperret[r - 1], fh = h && !sperret[r + 1], fo = o && !sperret[r - B], fn = n && !sperret[r + B];
			if (fh) til(r + 1, 5);
			if (fv) til(r - 1, 5);
			if (fn) til(r + B, 5);
			if (fo) til(r - B, 5);
			if (fh && fn && !sperret[r + B + 1]) til(r + B + 1, 7);
			if (fh && fo && !sperret[r - B + 1]) til(r - B + 1, 7);
			if (fv && fn && !sperret[r + B - 1]) til(r + B - 1, 7);
			if (fv && fo && !sperret[r - B - 1]) til(r - B - 1, 7);
		}
		na.clear();
	}
}
}
