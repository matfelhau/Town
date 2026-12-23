// Prøver lyden uten Unreal, med den samme koden som spillet bruker. Med en mappe som argument skrives også prøver å høre på (WAV).
// På PC-en: Tester\lyd.bat [mappe]. Ellers:
//   g++ -std=c++20 -O2 -o Saved/lyd_test Tester/lyd_test.cpp Source/Gardsspill/Kjerne/Klang.cpp Source/Gardsspill/Kjerne/Bygd.cpp
#define _CRT_SECURE_NO_WARNINGS // fopen i Visual Studio
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
using namespace klang;
static int feil = 0;
static void Krev(bool b, const std::string& s) { if (!b) { ++feil; printf("  FEIL: %s\n", s.c_str()); } }
static const char* NAVN[] = {"klikk", "loft", "slipp", "kort", "feil", "hogg", "hakke", "hamre", "plask", "grav", "knak", "trefall", "plukk", "spis", "fottrinn", "maal", "ferdig", "ny-dag", "kveld", "velkommen"};
static_assert(sizeof(NAVN) / sizeof(*NAVN) == size_t(Effekt::Antall));

static void Skriv(const std::string& fil, const std::vector<float>& d, int kanaler)
{
	FILE* f = fopen(fil.c_str(), "wb"); if (!f) { Krev(false, "kan ikke skrive " + fil); return; }
	const auto u4 = [&](uint32_t v) { fwrite(&v, 4, 1, f); }; const auto u2 = [&](int v) { const uint16_t s = uint16_t(v); fwrite(&s, 2, 1, f); };
	const uint32_t n = uint32_t(d.size() * 2); fwrite("RIFF", 1, 4, f); u4(36 + n); fwrite("WAVEfmt ", 1, 8, f); u4(16); u2(1); u2(kanaler); u4(TAKT); u4(uint32_t(TAKT * kanaler * 2)); u2(kanaler * 2); u2(16); fwrite("data", 1, 4, f); u4(n);
	for (const float v : d) { const int16_t s = int16_t(std::clamp(v, -1.0f, 1.0f) * 32000.0f); fwrite(&s, 2, 1, f); }
	fclose(f);
}
static float Topp(const std::vector<float>& d) { float t = 0; for (float v : d) t = std::isfinite(v) ? std::max(t, std::abs(v)) : 1e9f; return t; }
static double Snitt(const std::vector<float>& d) { double s = 0; for (float v : d) s += double(v) * v; return std::sqrt(s / double(std::max<size_t>(1, d.size()))); }
static std::vector<float> Bakgrunn(const Omgivelser& o, float natur, float musikk, bool natt, double sekunder)
{
	Lydbilde l(7); l.Sett(o, natur, musikk, natt); std::vector<float> d(size_t(sekunder * TAKT) * 2); l.Fyll(d.data(), int(d.size() / 2)); return d;
}

int main(int antall, char** arg)
{
	const std::string mappe = antall > 1 ? std::string(arg[1]) + "/" : "";
	const auto start = std::chrono::steady_clock::now();
	std::vector<std::vector<std::vector<float>>> lyder(static_cast<size_t>(Effekt::Antall));
	for (int e = 0; e < int(Effekt::Antall); ++e) for (int u = 0; u < Utgaver(Effekt(e)); ++u) lyder[size_t(e)].push_back(Lydeffekt(Effekt(e), u));
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
	for (int e = 0; e < int(Effekt::Antall); ++e)
	{
		std::vector<float> alle;
		for (const auto& d : lyder[size_t(e)])
		{
			Krev(d.size() > 1000 && Topp(d) > 0.1f && Topp(d) < 0.95f, std::string(NAVN[e]) + ": stille eller for høy");
			Krev(!d.empty() && std::abs(d.back()) < 0.001f && std::abs(d.front()) < 0.05f, std::string(NAVN[e]) + ": knepper");
			alle.insert(alle.end(), d.begin(), d.end()); alle.insert(alle.end(), size_t(TAKT) * 3 / 10, 0.0f);
		}
		if (!mappe.empty()) Skriv(mappe + NAVN[e] + ".wav", alle, 1);
	}
	for (size_t e = 0; e < lyder.size(); ++e) for (size_t u = 1; u < lyder[e].size(); ++u) Krev(lyder[e][u] != lyder[e][0], std::string(NAVN[e]) + ": to like utgaver");

	Omgivelser dag{0.8f, 0, 0, 0}, elv{0.6f, 1, 0, 0}, baal{0.6f, 0, 1, 1}, natt{0.8f, 0, 0, 1};
	struct { const char* navn; Omgivelser o; float natur, musikk; bool natt; double s; } bak[] = {{"natur-dag", dag, 0.85f, 0, false, 30}, {"natur-elv", elv, 0.85f, 0, false, 20}, {"natur-baal-natt", baal, 0.85f, 0, true, 25}, {"natur-natt", natt, 0.85f, 0, true, 25}, {"musikk-dag", {}, 0, 0.65f, false, 68}, {"musikk-natt", {}, 0, 0.65f, true, 50}};
	for (auto& b : bak) { const auto d = Bakgrunn(b.o, b.natur, b.musikk, b.natt, b.s); printf("  %-16s topp %.2f, snitt %.1f dB\n", b.navn, Topp(d), 20 * std::log10(Snitt(d))); Krev(Topp(d) > 0.02f && Topp(d) < 0.95f, std::string(b.navn) + ": stille eller for høy"); if (!mappe.empty()) Skriv(mappe + b.navn + ".wav", d, 2); }
	Krev(Topp(Bakgrunn(dag, 0, 0, false, 3)) < 0.0001f, "styrke null skal være helt stille");

	// Én hel dag og natt i en ekte bygd, med arbeid. Lytteren skal merke alt, men aldri endre bygda
	gard::Bygd g, uten; g.NyDal(7); uten.NyDal(7); double kx = 20, ky = 17; for (auto& [id, t] : g.ting) if (t.slag == gard::Slag::Baal) { kx = t.x + 0.5; ky = t.y + 0.5; }
	const gard::Jobb jobber[] = {gard::Jobb::Hogg, gard::Jobb::Hogg, gard::Jobb::Hogg, gard::Jobb::Gruve};
	for (auto* b : {&g, &uten}) for (size_t i = 0; i < b->folk.size(); ++i) b->GiJobb(b->folk[i].id, jobber[i % 4]);
	Lytter l; Lydbilde lyd(3); std::vector<Lytter::Hendelse> h; int sett[int(Effekt::Antall)] = {}; const size_t folk = g.folk.size();
	std::vector<float> spor; double lydms = 0; const int bilder = 10 * (gard::DOGN * 2); constexpr int BIT = TAKT / 100;
	for (int n = 0; n < bilder; ++n)
	{
		if (n % 10 == 0) { g.Tikk(); uten.Tikk(); }
		h.clear(); l.Folg(g, kx, ky, 0.01, h); for (auto& e : h) { ++sett[int(e.lyd)]; Krev(e.styrke > 0 && e.styrke <= 1.5f, "rar styrke"); }
		lyd.Sett(l.Rundt(), 0.85f, 0.65f, g.Natt()); std::vector<float> d(size_t(BIT) * 2); const auto t0 = std::chrono::steady_clock::now(); lyd.Fyll(d.data(), BIT); lydms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		spor.insert(spor.end(), d.begin(), d.end());
	}
	const auto S = [&](Effekt e) { return sett[int(e)]; };
	Krev(g.Lagre() == uten.Lagre(), "lytteren endret bygda");
	Krev(S(Effekt::Knak) > 0, "ingen trær falt"); Krev(S(Effekt::Fottrinn) > 20, "ingen gikk"); Krev(S(Effekt::Spis) > 0, "ingen spiste"); Krev(S(Effekt::Kveld) == 2, "kvelden skal høres én gang hver dag");
	Krev(size_t(S(Effekt::Velkommen)) == g.folk.size() - folk, "velkomst for hver nye innbygger, og ingen andre");
	Krev(Topp(spor) < 0.95f, "for høy lyd gjennom døgnet");
	h.clear(); l.Folg(g, kx, ky, 0.01, h); Krev(h.empty(), "pause skal ikke gi hendelser");
	g.NyFolk("Ny", int(kx), int(ky) + 1); g.Tikk(); h.clear(); l.Folg(g, kx, ky, 0.01, h); Krev(std::count_if(h.begin(), h.end(), [](auto& e) { return e.lyd == Effekt::Velkommen; }) == 1, "ny innbygger skal høres");
	gard::Bygd ny; ny.NyDal(8); h.clear(); l.Folg(ny, kx, ky, 0.01, h); Krev(h.empty(), "ny skog skal starte uten hendelser");
	printf("  to døgn: %d trær falt, %d fottrinn, %d biter, bål %.2f, skog %.2f\n", S(Effekt::Knak), S(Effekt::Fottrinn), S(Effekt::Spis), double(l.Rundt().baal), double(l.Rundt().skog));
	printf("  lydene regnes ut på %.0f ms, bakgrunnen tar %.2f ms per 1/60 sekund\n", ms, lydms / (bilder * 0.01) / 60.0);
	printf(feil ? "LYD: %d feil\n" : "LYD: 0 feil\n", feil); return feil ? 1 : 0;
}
