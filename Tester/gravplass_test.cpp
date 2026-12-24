// Prøver gravplassen, se Gravplass.cpp: 60 graver og mange åkrer, i ulike land. Ingen grav havner i en åker, under et tre eller oppå en annen, gamle graver flyttes ikke, og gamle lagringer åpnes.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
using namespace gard;
static int feil = 0, nye = 0, bak = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Åkrer og hus tett rundt bålet, der gravene før lå
static int Bygget(Bygd& g, int aakrer)
{
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); int n = 0, nr = 0; for (int r = 4; r < 26 && n < aakrer; ++r) for (int x = -r; x <= r && n < aakrer; ++x) for (int y : {-r, r}) if (n < aakrer && Juks::Sett(g, ++nr % 40 ? Slag::Aaker : Slag::Hus, b.x + x, b.y + y) >= 0) ++n;
	return n;
}
static void Sjekk(const Bygd& g, size_t fra, const std::string& hvor)
{
	std::set<std::pair<int, int>> sett; for (const auto& q : g.graver) KREV(sett.insert({q.x, q.y}).second, hvor + ": to graver på samme rute");
	for (size_t i = fra; i < g.graver.size(); ++i)
	{
		const auto& q = g.graver[i]; KREV(g.Gravmark(q.x, q.y) && g.Kjent(q.x, q.y) && !g.Vann(q.x, q.y) && g.Fri(q.x, q.y) && (!g.Paa(q.x, q.y) || g.Paa(q.x, q.y)->slag == Slag::Spire), hvor + ": en grav synes ikke"); const Ting* foran = g.Paa(q.x, q.y + 1); KREV(!foran || foran->slag != Slag::Tre, hvor + ": et tre står rett foran en grav");
		bool synlig = true; for (int b = 1; b <= 3; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* t = g.Paa(q.x + a, q.y + b); t && t->slag == Slag::Tre) synlig = false; ++nye; bak += !synlig;
		for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* t = g.Paa(q.x + a, q.y + b)) KREV(t->slag != Slag::Aaker && t->slag != Slag::Hus && t->slag != Slag::Lager, hvor + ": en grav ligger inntil noe som er bygget");
	}
}

int main()
{
	int smaa = 0, plasser = 0; double verst = 0; for (uint32_t fro = 1; fro <= 12; ++fro)
	{
		const std::string hvor = "land " + std::to_string(fro); Bygd g; if (fro % 3) g.NyVerden(fro, 41); else g.NyDal(fro); const int n = Bygget(g, 150); while (g.folk.size() < 70) if (Juks::NyVoksen(g, g.folk.size() % 2, false, 0, 0) < 0) break;
		// tre graver fra før gravplassen, en av dem midt i det som nå er bygd
		for (int i = 0; i < 3; ++i) { livslop::Grav q; q.hvem.id = 9000 + i; q.hvem.navn = "Old"; const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); q.x = b.x + i; q.y = b.y + 7; g.graver.push_back(q); } const auto gamle = g.graver;
		KREV(g.Lagre().find("DEL GRAVPLASS") == std::string::npos, hvor + ": en bygd uten nye graver lagres som før"); { Bygd k; KREV(k.Last(g.Lagre()) && k.graver.size() == 3, hvor + ": en gammel lagring skal åpnes"); g = k; }
		const auto dor = [&](int hvor_mange) { for (int i = 0; i < hvor_mange && g.folk.size() > 4; ++i) { const double t = Naa(); Juks::Do(g, g.folk.back().id, person::Dodsfall::Alder); verst = std::max(verst, Naa() - t); } };
		dor(30); Sjekk(g, 3, hvor); { Bygd k; const std::string l = g.Lagre(); KREV(k.Last(l) && k.Lagre() == l, hvor + ": lagringen"); Juks::Do(g, g.folk.back().id, person::Dodsfall::Alder); Juks::Do(k, k.folk.back().id, person::Dodsfall::Alder); KREV(g.graver.back().x == k.graver.back().x && g.graver.back().y == k.graver.back().y, hvor + ": neste grav er en annen etter lasting"); }
		// spilleren bygger over det som er igjen av plassen. De neste legges et annet sted
		const auto p = g.gravplasser.back(); const size_t foer = g.graver.size(); std::vector<std::pair<int, int>> steder; for (const auto& q : g.graver) steder.push_back({q.x, q.y}); for (int y = p.y; y < p.y + p.h; ++y) for (int x = p.x; x < p.x + p.b; ++x) Juks::Sett(g, Slag::Aaker, x, y);
		dor(30); Sjekk(g, foer, hvor + " etter ny åker"); for (size_t i = 0; i < foer; ++i) KREV(g.graver[i].x == steder[i].first && g.graver[i].y == steder[i].second, hvor + ": en grav ble flyttet"); for (size_t i = 0; i < 3; ++i) KREV(g.graver[i].x == gamle[i].x && g.graver[i].y == gamle[i].y, hvor + ": en gammel grav ble flyttet");
		KREV(g.graver.size() >= 60, hvor + ": for få graver, " + std::to_string(g.graver.size())); KREV(n >= 100, hvor + ": for få åkrer, " + std::to_string(n)); plasser += int(g.gravplasser.size()); { int s = 0; for (const auto& q : g.gravplasser) s += q.b == 1; smaa += s; KREV(fro % 3 == 0 || s == 0, hvor + ": gravene ligger en og en i en vanlig verden"); printf("  %s: %d bygg, %zu graver, %zu plasser, %d bare én rute\n", hvor.c_str(), n, g.graver.size(), g.gravplasser.size(), s); }
	}
	for (uint32_t fro = 1; fro <= 10; ++fro) // en ny bygd i en vanlig verden, før noe er bygd: man skal kunne se de første gravene
	{
		Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 10; ++i) Juks::NyVoksen(g, i % 2, false, 0, 0); for (int i = 0; i < 10; ++i) Juks::Do(g, g.folk.back().id, person::Dodsfall::Alder); KREV(g.graver.size() == 10, "det skulle være ti graver");
		for (const auto& q : g.graver) for (int b = 1; b <= 3; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* t = g.Paa(q.x + a, q.y + b)) KREV(t->slag != Slag::Tre, "verden " + std::to_string(fro) + ": en av de ti første gravene ligger bak et tre");
	}
	{ Bygd g; g.NyVerden(3, 41); Juks::NyVoksen(g, false, false, 0, 0); Juks::Do(g, g.folk.back().id, person::Dodsfall::Alder); const auto p = g.gravplasser.at(0); int fritt = 0; for (int y = p.y; y < p.y + p.h; ++y) for (int x = p.x; x < p.x + p.b; ++x) KREV(!g.KanPlante(y * g.B + x), "skogvokteren planter på gravplassen"); auto uten = g; uten.gravplasser.clear(); for (int y = p.y; y < p.y + p.h; ++y) for (int x = p.x; x < p.x + p.b; ++x) fritt += uten.KanPlante(y * g.B + x); KREV(fritt > 0, "prøven sier ingenting, for ingen tar til å plante der uansett"); }
	printf("  12 land med 60 graver: %d gravplasser, %d av dem bare én rute. %d av %d graver er delvis bak et tre. Verste begravelse %.1f ms\n", plasser, smaa, bak, nye, verst);
	{ Bygd g; g.Start(12, 12); g.NyTing(Slag::Baal, 6, 6); for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 3 + i, 3); KREV(Juks::Do(g, g.folk[0].id, person::Dodsfall::Alder) && g.graver[0].x > 0, "trangt: skal få en grav når det ikke er plass til noen gravplass"); }
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
