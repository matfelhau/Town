// Letingen i den store verdenen, satt opp som i Ytelse.cpp. Skal ikke flettes
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace gard;
int main(int, char** v)
{
	const int rundt = atoi(v[1]), folk = atoi(v[2]), fro = atoi(v[3]), dogn = atoi(v[4]);
	Bygd n; n.NyVerden(fro, Bygd::STOR); const Ting b = n.ting.at(n.Alle(Slag::Baal)[0]);
	for (int y = -rundt; y <= rundt; ++y) for (int x = -rundt; x <= rundt; ++x) Juks::Avdekk(n, b.x + x * FELTB, b.y + y * FELTH, 30);
	for (int i = 0; int(n.folk.size()) < folk && i < folk * 3; ++i) Juks::NyVoksen(n, i % 2 == 0, false, b.x, b.y + 2);
	constexpr Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Utforsk, Jobb::Baer}; for (size_t i = 0; i < n.folk.size(); ++i) n.GiJobb(n.folk[i].id, J[i % 6]);
	n.tikk = 500; for (int i = 0; i < 360; ++i) n.Tikk(); // utsiktene kjører 60 tikk hver før letingen
	Bygd k; if (!k.Last(n.Lagre())) return 1; std::vector<int> alle; for (const Folk& f : k.folk) if (!f.barn) alle.push_back(f.id); for (size_t i = 0; i < alle.size(); i += 6) k.GiJobb(alle[i], Jobb::Utforsk);
	int ute = 0; for (const Folk& f : k.folk) ute += f.jobb == Jobb::Utforsk;
	std::vector<double> t; double sum = 0; const long long sett = k.Sett(); size_t avtrykk = 0;
	for (int i = 0; i < DOGN * dogn; ++i) { const auto a = std::chrono::steady_clock::now(); k.Tikk(); const double m = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); t.push_back(m); sum += m; if (m > 2.5) { const double e = std::chrono::duration<double>(a.time_since_epoch()).count(); fprintf(stderr, "%.6f,%.6f\n", e, e + m / 1000); } k.hendelser.clear(); if (i % 60 == 0) for (const Folk& f : k.folk) avtrykk = avtrykk * 31 + size_t(f.x * 7919 + f.y); }
	std::sort(t.begin(), t.end()); int over = 0; for (double m : t) over += m > 4;
	printf("utforskere %d snitt %.3f 99%% %.2f verst %.1f over 4 ms %d nye ruter %lld steder %zu\n", ute, sum / t.size(), t[t.size() * 99 / 100], t.back(), over, k.Sett() - sett, avtrykk % 100000);
}
