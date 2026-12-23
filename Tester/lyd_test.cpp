// Prøver lyden uten Unreal, med den samme koden som spillet bruker. Med en mappe som argument skrives også prøver å høre på (WAV).
// På PC-en: Tester\lyd.bat [mappe]. Ellers:
//   g++ -std=c++20 -O2 -o Saved/lyd_test Tester/lyd_test.cpp Source/Gardsspill/Kjerne/*.cpp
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

/** Grunntonen, målt på lyden selv: hvor langt lyden må flyttes for å ligne mest på seg selv. Midten av mange korte biter. */
static double Tone(const std::vector<float>& d)
{
	std::vector<double> hz; constexpr int BIT = 2048;
	for (size_t s = 0; s + BIT * 2 < d.size(); s += 3000)
	{
		double egen = 0; for (int n = 0; n < BIT; ++n) egen += double(d[s + size_t(n)]) * d[s + size_t(n)];
		if (egen < 0.5) continue;
		std::vector<double> lik(700, 0.0); double best = 0;
		for (int f = 70; f < 700; ++f) { double a = 0, b = 0; for (int n = 0; n < BIT; n += 2) { const double x = d[s + size_t(n)], y = d[s + size_t(n + f)]; a += x * y; b += y * y; } lik[size_t(f)] = a / std::sqrt(egen * 0.5 * b + 1e-9); best = std::max(best, lik[size_t(f)]); }
		for (int f = 71; f < 699; ++f) if (lik[size_t(f)] > 0.88 * best && lik[size_t(f)] >= lik[size_t(f - 1)] && lik[size_t(f)] >= lik[size_t(f + 1)]) { hz.push_back(double(TAKT) / f); break; }
	}
	if (hz.empty()) return 0; std::sort(hz.begin(), hz.end()); return hz[hz.size() / 2];
}

static void Stemmer(const std::string& mappe)
{
	const auto person = [](int id, bool kvinne, bool barn, int sult = gard::tall::METT) { gard::Folk f; f.id = id; f.kvinne = kvinne; f.barn = barn; f.sult = sult; return f; };
	const auto prat = [](const gard::Folk& f, int antall) { std::vector<float> d; for (int i = 0; i < antall; ++i) { const auto r = Snakk(StemmeTil(f), Sliten(f), uint32_t(i + 1)); d.insert(d.end(), r.begin(), r.end()); d.insert(d.end(), size_t(TAKT) / 4, 0.0f); } return d; };
	double hoyestMann = 0, lavestKvinne = 1e9, hoyestKvinne = 0, lavestBarn = 1e9;
	for (int id = 1; id <= 24; ++id) for (int slag = 0; slag < 3; ++slag)
	{
		const auto f = person(id, slag == 1, slag == 2); const Stemme s = StemmeTil(f); double& h = slag == 0 ? hoyestMann : hoyestKvinne; if (slag < 2) h = std::max(h, double(s.hz)); if (slag) { double& l = slag == 1 ? lavestKvinne : lavestBarn; l = std::min(l, double(s.hz)); }
		const Stemme neste = StemmeTil(person(id + 1, slag == 1, slag == 2)); Krev(std::abs(12 * std::log2(neste.hz / s.hz)) > 1.0 || std::abs(neste.tempo - s.tempo) > 0.5, "to som kommer etter hverandre, har lik stemme");
		for (uint32_t fro = 1; fro <= 12; ++fro) for (float sliten : {0.0f, 1.0f}) { const auto d = Snakk(s, sliten, fro); const double lengde = double(d.size()) / TAKT; Krev(lengde > 0.3 && lengde < REPLIKK_MAKS, "replikken er for kort eller for lang: " + std::to_string(lengde)); Krev(Topp(d) > 0.15f && Topp(d) < 0.5f, "stemmen er stille eller for høy"); Krev(std::abs(d.front()) < 0.001f && std::abs(d.back()) < 0.001f, "stemmen knepper"); }
	}
	Krev(hoyestMann < lavestKvinne && hoyestKvinne < lavestBarn, "barn skal ha de lyseste stemmene");
	// det som høres, ikke bare tallene
	for (int id : {3, 4, 5, 6})
	{
		const double mann = Tone(prat(person(id, false, false), 6)), kvinne = Tone(prat(person(id, true, false), 6)), barn = Tone(prat(person(id, true, true), 6)), sulten = Tone(prat(person(id, true, false, 0), 6));
		printf("  person %d: mann %.0f Hz, kvinne %.0f Hz, sulten %.0f Hz, barn %.0f Hz\n", id, mann, kvinne, sulten, barn); Krev(mann > 60 && mann < kvinne && kvinne < barn, "stemmene høres ikke ulike ut"); Krev(sulten < kvinne * 0.97, "sultne skal høres mørkere ut");
	}
	Krev(Snakk(StemmeTil(person(5, true, false)), 0, 9) == Snakk(StemmeTil(person(5, true, false)), 0, 9), "samme person skal høres lik ut hver gang");
	Krev(Snakk(StemmeTil(person(5, true, false)), 0, 9) != Snakk(StemmeTil(person(5, true, false)), 0, 10), "to replikker er like");
	Krev(Sliten(person(1, false, false)) == 0.0f && Sliten(person(1, false, false, gard::tall::SULT_SVAK)) == 1.0f, "sliten følger ikke sulten");
	const auto t0 = std::chrono::steady_clock::now(); for (uint32_t i = 0; i < 20; ++i) Snakk(StemmeTil(person(int(i), true, false)), 0, i); printf("  en replikk regnes ut på %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20);
	if (mappe.empty()) return;
	struct { const char* navn; gard::Folk f; } hvem[] = {{"stemme-mann", person(3, false, false)}, {"stemme-mann-2", person(4, false, false)}, {"stemme-kvinne", person(5, true, false)}, {"stemme-kvinne-2", person(6, true, false)}, {"stemme-barn", person(7, true, true)}, {"stemme-sulten", person(5, true, false, 0)}};
	for (auto& q : hvem) Skriv(mappe + q.navn + ".wav", prat(q.f, 4), 1);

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

	Stemmer(mappe);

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
		h.clear(); l.Folg(g, kx, ky, 0.01, n * 0.01, h); for (auto& e : h) { ++sett[int(e.lyd)]; Krev(e.styrke > 0 && e.styrke <= 1.5f, "rar styrke"); }
		lyd.Sett(l.Rundt(), 0.85f, 0.65f, g.Natt()); std::vector<float> d(size_t(BIT) * 2); const auto t0 = std::chrono::steady_clock::now(); lyd.Fyll(d.data(), BIT); lydms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		spor.insert(spor.end(), d.begin(), d.end());
	}
	const auto S = [&](Effekt e) { return sett[int(e)]; };
	Krev(g.Lagre() == uten.Lagre(), "lytteren endret bygda");
	Krev(S(Effekt::Knak) > 0, "ingen trær falt"); Krev(S(Effekt::Fottrinn) > 20, "ingen gikk"); Krev(S(Effekt::Spis) > 0, "ingen spiste"); Krev(S(Effekt::Kveld) == 2, "kvelden skal høres én gang hver dag");
	Krev(size_t(S(Effekt::Velkommen)) == g.folk.size() - folk, "velkomst for hver nye innbygger, og ingen andre");
	Krev(Topp(spor) < 0.95f, "for høy lyd gjennom døgnet");
	h.clear(); l.Folg(g, kx, ky, 0.01, 0, h); Krev(h.empty(), "pause skal ikke gi hendelser");
	g.NyFolk("Ny", int(kx), int(ky) + 1); g.Tikk(); h.clear(); l.Folg(g, kx, ky, 0.01, 0, h); Krev(std::count_if(h.begin(), h.end(), [](auto& e) { return e.lyd == Effekt::Velkommen; }) == 1, "ny innbygger skal høres");
	// Folk uten arbeid prater. De bytter på, bare to høres om gangen, og ingen snakker i pause eller langt borte
	gard::Bygd p; p.NyDal(9); double px = 20, py = 17; for (auto& [id, t] : p.ting) if (t.slag == gard::Slag::Baal) { px = t.x + 0.5; py = t.y + 0.5; }
	Lytter pl, borte; int replikker = 0, fjernt = 0; std::map<int, int> hvem; std::map<int, double> sist;
	for (int n = 0; n < 10 * 1300; ++n)
	{
		if (n % 10 == 0) p.Tikk();
		h.clear(); pl.Folg(p, px, py, 0.01, n * 0.01, h); Krev(pl.Replikker().size() <= 2, "for mange stemmer på en gang");
		for (const auto& q : pl.Replikker())
		{
			++replikker; ++hvem[q.folk]; const gard::Folk* f = p.Finn(q.folk); Krev(f && f->fritid == gard::Fritid::Prat, "noen snakker uten å prate med noen"); Krev(q.styrke > 0 && q.styrke <= 1, "rar styrke på stemmen");
			if (f) { const auto m = sist.find(f->med); Krev(m == sist.end() || n * 0.01 - m->second > 1.5, "de snakker i munnen på hverandre"); } sist[q.folk] = n * 0.01;
		}
		h.clear(); borte.Folg(p, px + 40, py, 0.01, n * 0.01, h); fjernt += int(borte.Replikker().size());
	}
	printf("  %d replikker fra %d personer på en dag\n", replikker, int(hvem.size())); Krev(replikker > 5 && hvem.size() > 1, "ingen prater"); Krev(fjernt == 0, "stemmer høres langt borte");
	for (int n = 0; n < 1000; ++n) { h.clear(); pl.Folg(p, px, py, 0.01, 200 + n * 0.01, h); Krev(pl.Replikker().empty(), "noen snakker i pause"); }
	gard::Bygd ny; ny.NyDal(8); h.clear(); l.Folg(ny, kx, ky, 0.01, 0, h); Krev(h.empty(), "ny skog skal starte uten hendelser");
	printf("  to døgn: %d trær falt, %d fottrinn, %d biter, bål %.2f, skog %.2f\n", S(Effekt::Knak), S(Effekt::Fottrinn), S(Effekt::Spis), double(l.Rundt().baal), double(l.Rundt().skog));
	printf("  lydene regnes ut på %.0f ms, bakgrunnen tar %.2f ms per 1/60 sekund\n", ms, lydms / (bilder * 0.01) / 60.0);
	printf(feil ? "LYD: %d feil\n" : "LYD: 0 feil\n", feil); return feil ? 1 : 0;
}
