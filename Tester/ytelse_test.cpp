// Fast ytelsesprøve av reglene: en bygd i en stor, utforsket verden. Samme frø gir samme bygd, så tallene kan sammenlignes over tid.
// Skriver tid per tikk, lagring, lasting og minne. Med «krav» som argument feiler den når målene i Dokumenter/Ytelse.md ikke holdes.
// g++ -std=c++20 -O2 Tester/ytelse_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/ytelse && /tmp/ytelse
// Kjør den alene på maskinen, og gjerne to ganger. «avtrykk» er et tall for hele bygda etterpå: er det likt før og etter en endring, spiller folk nøyaktig likt.
#include "storbygd.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
using namespace gard; using storbygd::Verden;

// teller minnet som er i bruk, uten å spørre systemet
static size_t bruk = 0, topp = 0;
void* operator new(size_t n) { size_t* p = static_cast<size_t*>(std::malloc(n + 16)); if (!p) throw std::bad_alloc(); *p = n; bruk += n; topp = std::max(topp, bruk); return reinterpret_cast<char*>(p) + 16; }
void operator delete(void* p) noexcept { if (!p) return; size_t* q = reinterpret_cast<size_t*>(static_cast<char*>(p) - 16); bruk -= *q; std::free(q); }
void operator delete(void* p, size_t) noexcept { operator delete(p); }

static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static uint32_t Avtrykk(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }

struct Maaling { double snitt, p99, verst, lagre, last, kopi; };
static Maaling Prov(const char* navn, int b, int h, int B, int H, int folk, int tikk)
{
	const size_t for1 = bruk; Bygd g = Verden(b, h, B, H, folk); std::vector<double> t; t.reserve(size_t(tikk)); double sum = 0;
	for (int i = 0; i < tikk; ++i) { const double a = Naa(); g.Tikk(); t.push_back(Naa() - a); sum += t.back(); g.hendelser.clear(); }
	std::sort(t.begin(), t.end()); Maaling m{sum / tikk, t[size_t(tikk) * 99 / 100], t.back(), 0, 0, 0}; const size_t mb = bruk - for1;
	{ const double k = Naa(); const Bygd kopi = g; m.kopi = Naa() - k; }
	double a = Naa(); const std::string s = g.Lagre(); m.lagre = Naa() - a; a = Naa(); Bygd n; const bool ok = n.Last(s); m.last = ok ? Naa() - a : -1;
	printf("%-26s %4d folk %7zu ting | tikk: snitt %6.3f  99%% %6.2f  verst %6.2f ms | lagre %5.0f ms  %5.2f MB  laste %5.0f ms  kopi %5.1f ms | minne %5.1f MB | avtrykk %08x\n", navn, folk, g.ting.size(), m.snitt, m.p99, m.verst, m.lagre, double(s.size()) / 1e6, m.last, m.kopi, double(mb) / 1e6, Avtrykk(s)); fflush(stdout); return m;
}

// Bygda bygger hele tiden: hvert hus må spørre om noen blir stengt inne, og musen spør i hvert bilde mens spilleren leter etter et sted
static double Byggeprov(const char* navn, int b, int h, int B, int H, int folk, int tikk)
{
	Bygd g = Verden(b, h, B, H, folk); int cx = 0, cy = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Baal) { cx = t.x; cy = t.y; }
	for (size_t i = 0; i < g.folk.size(); i += 3) g.GiJobb(g.folk[i].id, Jobb::Bygg);
	double sum = 0, verst = 0, tv = 0; int spurt = 0, satt = 0; uint32_t svar = 0;
	for (int i = 0; i < tikk; ++i)
	{
		const double a = Naa(); g.Tikk(); tv = std::max(tv, Naa() - a); g.hendelser.clear(); if (i % 100) continue;
		for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { for (Vare vare : {VED, STEIN}) if (t.varer[vare] < 30) g.GiVarer(id, vare, 20); }
		bool nytt = false; for (int y = cy - 14; y <= cy + 14; y += 2) for (int x = cx - 16; x <= cx + 16; x += 2) { const double k = Naa(); const bool ok = g.KanBygge(Slag::Hus, x, y); const double brukt = Naa() - k; sum += brukt; verst = std::max(verst, brukt); ++spurt; svar = svar * 31 + ok; if (ok && !nytt && (x + y + i / 100) % 3 == 0) { nytt = true; g.Bygg(Slag::Hus, x, y); ++satt; } }
	}
	printf("%-26s %4d folk, bygger %3d hus | spørre om et sted: snitt %6.3f  verst %6.2f ms | verste tikk %6.2f ms | avtrykk %08x %08x\n", navn, folk, satt, sum / spurt, verst, tv, svar, Avtrykk(g.Lagre())); fflush(stdout); return verst;
}

int main(int n, char** v)
{
	const bool krav = n > 1 && !std::strcmp(v[1], "krav"), kort = n > 1 && !std::strcmp(v[1], "kort"); const int dag = kort ? 600 : DOGN;
	for (int i = 0; i < 3; ++i) { const double a = Naa(); const Kart k = LagKart(uint32_t(i + 1)); printf("hele startkartet: %.0f ms\n", Naa() - a); }
	Prov("lite kart, 120 x 85", 120, 85, 120, 85, 4, dag);
	Prov("start, 9 felt", 144, 102, 144, 102, 12, dag); Prov("start, 9 felt", 144, 102, 144, 102, 30, dag);
	Prov("utforsket, 81 felt", 432, 306, 432, 306, 12, dag); const Maaling m = Prov("utforsket, 81 felt", 432, 306, 432, 306, 30, dag); Prov("utforsket, 81 felt", 432, 306, 432, 306, 100, dag);
	Prov("81 felt i ramme 41 x 41", 432, 306, 1968, 1394, 30, dag);
	Byggeprov("start, 9 felt", 144, 102, 144, 102, 30, dag * 2); Byggeprov("utforsket, 81 felt", 432, 306, 432, 306, 30, dag * 2);
	if (!kort && !krav) Prov("svært langt, 441 felt", 1008, 714, 1008, 714, 30, 300);
	if (krav && (m.snitt > 1.0 || m.verst > 4.0)) { printf("FEIL: kravet er 1 ms i snitt og 4 ms på det verste for 81 felt og 30 folk\n"); return 1; }
	return 0;
}
