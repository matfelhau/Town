// Prøver lyden uten Unreal, med den samme koden som spillet bruker. Med en mappe som argument skrives også prøver å høre på (WAV).
// På PC-en: Tester\lyd.bat [mappe]. Ellers:
//   g++ -std=c++20 -O2 -o Saved/lyd_test Tester/lyd_test.cpp Source/Gardsspill/Kjerne/*.cpp
#define _CRT_SECURE_NO_WARNINGS // fopen i Visual Studio
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include "../Source/Gardsspill/Kjerne/Miks.h"
#include "../Source/Gardsspill/Kjerne/Stedlyd.h"
#include "../Source/Gardsspill/Kjerne/Farelyd.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
using namespace klang;
static int feil = 0;
static void Krev(bool b, const std::string& s) { if (!b) { ++feil; printf("  FEIL: %s\n", s.c_str()); } }
static const char* NAVN[] = {"klikk", "loft", "slipp", "kort", "feil", "hogg", "hakke", "hamre", "plask", "grav", "knak", "trefall", "plukk", "spis", "fottrinn", "maal", "ferdig", "ny-dag", "kveld", "velkommen", "kurv", "planting", "gruvehakke", "ambolt", "blasebelg", "smidd", "brakk", "horn", "klinge", "stoet", "ramme", "gjennom", "falt", "trygt", "tent", "boette", "raser", "farvel", "sorgklokke", "ulvehyl", "knurr", "klynk", "varsko", "torden", "lynnedslag", "hone", "hane", "sau", "lam", "geit", "ku", "hest", "hov", "hund", "katt", "rotte", "gaas", "orn", "bjorn", "and", "frosk", "kvitter", "vinger", "rev", "snork", "gjesp", "skje", "vask", "doer", "vinsj", "uhell", "venner", "uvenner", "klokker", "jubel", "frieri", "spedbarn", "handel", "vogn", "reisende", "tegn-fugl", "tegn-drom", "tegn-ild", "tolket", "allianse", "brutt", "sendebud", "port-opp", "port-igjen", "murbrudd", "morter", "frisk", "skaal", "krus", "benk", "skritt-stein", "skritt-planke", "brostein", "gnag", "hjelpere", "avmarsj", "skvulp", "baatklokke", "fortoyd", "seil", "avslag", "stillehjem", "leder", "styreform", "stemt", "protest", "oppror", "krigstale", "fjernkamp"};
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
static std::vector<float> Bakgrunn(const Omgivelser& o, float natur, float musikk, Stykke stykke, double sekunder)
{
	Lydbilde l(7); l.Sett(o, natur, musikk, stykke); std::vector<float> d(size_t(sekunder * TAKT) * 2); l.Fyll(d.data(), int(d.size() / 2)); return d;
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
	// venner og uvenner: samme person, ulik tone. Uten forhold skal alt låte som før
	const auto tone = [&](const gard::Folk& f, float varme) { std::vector<float> d; for (uint32_t i = 1; i <= 8; ++i) { const auto r = Snakk(StemmeTil(f), 0, i, varme); Krev(double(r.size()) / TAKT < REPLIKK_MAKS && Topp(r) > 0.15f && Topp(r) < 0.5f, "rar replikk mellom venner eller uvenner"); d.insert(d.end(), r.begin(), r.end()); d.insert(d.end(), size_t(TAKT) / 4, 0.0f); } return d; };
	for (int id : {3, 5, 6}) { const auto f = person(id, id != 3, false); const auto god = tone(f, 1), sur = tone(f, -1); Krev(Tone(sur) < Tone(god) * 0.93, "uvenner skal høres mørkere ut enn venner"); Krev(sur.size() < god.size(), "uvenner skal si mindre"); Krev(Snakk(StemmeTil(f), 0, 4, 0) == Snakk(StemmeTil(f), 0, 4), "nøytral er ikke som før"); }
	for (int id = 1; id < 20; ++id) for (bool ja : {false, true}) { const auto d = Svar(StemmeTil(person(id, id % 2 == 0, id % 5 == 0)), ja); Krev(d.size() > size_t(TAKT) / 6 && d.size() < size_t(TAKT) && Topp(d) > 0.15f && std::abs(d.back()) < 0.001f, "rart ja eller nei"); }
	if (mappe.empty()) return;
	{ std::vector<float> d; for (int id : {3, 5, 4, 7}) for (bool ja : {true, false}) { const auto x = Svar(StemmeTil(person(id, id > 4, id == 7)), ja); d.insert(d.end(), x.begin(), x.end()); d.insert(d.end(), size_t(TAKT) / 2, 0.0f); } Skriv(mappe + "svar.wav", d, 1); }
	for (auto [navn, varme] : {std::pair{"prat-venner", 1.0f}, std::pair{"prat-uvenner", -1.0f}, std::pair{"prat-kjente", 0.0f}}) { std::vector<float> d; for (uint32_t i = 1; i <= 6; ++i) { const auto x = Snakk(StemmeTil(person(i % 2 ? 5 : 4, i % 2, false)), 0, i + 20, varme); d.insert(d.end(), x.begin(), x.end()); d.insert(d.end(), size_t(TAKT) / 5, 0.0f); } Skriv(mappe + navn + ".wav", d, 1); }
	struct { const char* navn; gard::Folk f; } hvem[] = {{"stemme-mann", person(3, false, false)}, {"stemme-mann-2", person(4, false, false)}, {"stemme-kvinne", person(5, true, false)}, {"stemme-kvinne-2", person(6, true, false)}, {"stemme-barn", person(7, true, true)}, {"stemme-sulten", person(5, true, false, 0)}};
	for (auto& q : hvem) Skriv(mappe + q.navn + ".wav", prat(q.f, 4), 1);

}

/** Et angrep på en liten bygd. Lytteren skal høre alarmen, slagene og ilden, og aldri endre slaget. */
static void Angrepet()
{
	using namespace gard::herjing; int sett[int(Effekt::Antall)] = {}; int brant = 0, slag = 0;
	for (uint32_t fro = 1; fro <= 12; ++fro)
	{
		const auto lag = [&] { Slag s = NyttSlag(80, 60, fro); int id = 0; for (int i = 0; i < 4; ++i) { Hus h; h.id = 100 + i; h.x = 27 + i % 2 * 9; h.y = 20 + i / 2 * 9; h.b = 5; h.h = 4; s.hus.push_back(h); } Lager l; l.id = 200; l.x = 38; l.y = 40; l.b = 4; l.h = 3; l.gods[0] = 200; s.lager.push_back(l);
			for (int x = 20; x < 60; ++x) { Mur(s, x, 14, x == 40); Mur(s, x, 47, false); } for (int y = 15; y < 47; ++y) { Mur(s, 20, y, false); Mur(s, 59, y, false); }
			for (int i = 0; i < 22; ++i) { Kar k; k.id = ++id; k.angriper = i >= 12; k.rolle = i < 2 ? Rolle::Vakt : Rolle::Voksen; k.x = k.angriper ? 36 + i % 10 : 24 + i * 7 % 30; k.y = k.angriper ? 1 : 34 + i % 4; k.mot = k.angriper ? 70 : 20 + i * 6; k.hjem = 100 + i % 4; s.folk.push_back(k); } Start(s, fro % 2 == 0); return s; };
		Slag s = lag(), uten = lag(); Slaglytter l; std::vector<Lytter::Hendelse> h; bool fare = false; int horn = 0, trygt = 0;
		for (int n = 0; n < 20000 && !s.ferdig; ++n)
		{
			Tikk(s); Tikk(uten); h.clear(); l.Folg(s, 40, 30, 0.1, h); fare |= l.Fare(); brant += l.Brann() > 0.1f; Krev(l.Brann() >= 0 && l.Brann() <= 1, "rar brann");
			for (auto& e : h) { ++sett[int(e.lyd)]; horn += e.lyd == Effekt::Horn; trygt += e.lyd == Effekt::Trygt; Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke i slaget"); }
			h.clear(); l.Folg(s, 40, 30, 0.1, h); Krev(h.empty(), "pause i slaget skal ikke gi hendelser");
		}
		std::ostringstream a, b; Skriv(a, s); Skriv(b, uten); Krev(a.str() == b.str(), "lytteren endret slaget"); Krev(horn <= 1 && trygt <= 1, "horn mer enn én gang"); Krev(!l.Fare(), "faren gikk aldri over"); slag += fare;
	}
	{ Slag s = NyttSlag(30, 30, 1); Hus hus1; hus1.id = 1; hus1.x = 10; hus1.y = 10; hus1.b = hus1.h = 4; s.hus.push_back(hus1); Slaglytter l; std::vector<Lytter::Hendelse> h; l.Folg(s, 12, 12, 0.1, h); Krev(h.empty(), "et nytt slag begynner med lyd"); // et hus som brenner ned
		s.tikk = 1; s.hus[0].brenner = true; s.hus[0].brann = 600; l.Folg(s, 12, 12, 0.1, h); Krev(h.size() == 1 && h[0].lyd == Effekt::Tent && l.Brann() > 0.5f, "huset tok fyr uten lyd"); h.clear(); s.tikk = 2; s.hus[0].brenner = false; s.hus[0].nede = true; l.Folg(s, 12, 12, 0.1, h); Krev(h.size() == 1 && h[0].lyd == Effekt::Raser && l.Brann() == 0.0f, "huset raste uten lyd"); }
	const auto S = [&](Effekt e) { return sett[int(e)]; }; printf("  12 angrep: %d horn, %d klinger, %d støt, %d ramming, %d brudd, %d falt, %d tent, %d bøtter, %d raste, %d trygt\n", S(Effekt::Horn), S(Effekt::Klinge), S(Effekt::Stoet), S(Effekt::Ramme), S(Effekt::Gjennom), S(Effekt::Falt), S(Effekt::Tent), S(Effekt::Boette), S(Effekt::Raser), S(Effekt::Trygt));
	Krev(slag == 12, "et angrep uten fare"); for (Effekt e : {Effekt::Horn, Effekt::Klinge, Effekt::Stoet, Effekt::Ramme, Effekt::Gjennom, Effekt::Falt, Effekt::Tent, Effekt::Trygt}) Krev(S(e) > 0, std::string(NAVN[int(e)]) + " ble aldri hørt"); Krev(brant > 0, "ilden høres ikke");
}

/** En flokk på jordet: rolige dyr sier litt, urolige mye, om natten er det stille, og hanen galer bare om morgenen. */
static void Dyrene()
{
	const auto tell = [](bool uro, bool natt, double borte) { Flokk f; std::vector<Flokk::Dyr> d; for (int i = 0; i < 12; ++i) d.push_back({i, i < 6 ? Effekt::Hone : i < 10 ? Effekt::Sau : i == 10 ? Effekt::Hund : Effekt::Hane, 20.0 + i % 4 + borte, 20.0 + i / 4, uro}); std::vector<Lytter::Hendelse> h; int n = 0, hane = 0; for (int t = 0; t < 6000; ++t) { h.clear(); f.Folg(d, 20, 20, 0.02, natt, h); for (auto& e : h) { ++n; hane += e.lyd == Effekt::Hane; Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke på et dyr"); } } Krev(hane == 0, "hanen galer midt på dagen eller natten"); return n; };
	const int rolig = tell(false, false, 0), uro = tell(true, false, 0), natt = tell(false, true, 0); printf("  tolv dyr i to minutter: %d lyder, %d når de er urolige, %d om natten\n", rolig, uro, natt); Krev(rolig > 8 && rolig < 90, "flokken er stum eller bråker"); Krev(uro > rolig * 2, "urolige dyr skal høres mer"); Krev(natt < rolig / 2, "dyrene skal sove om natten"); Krev(tell(false, false, 60) == 0, "dyr høres langt borte");
	{ const auto alene = [](Effekt e, bool natt) { Flokk f; std::vector<Lytter::Hendelse> h; int n = 0; for (int t = 0; t < 12000; ++t) { h.clear(); f.Folg({{7, e, 21, 20, false}}, 20, 20, 0.02, natt, h); n += int(h.size()); } return n; }; for (Effekt e : {Effekt::And, Effekt::Frosk, Effekt::Kvitter}) Krev(alene(e, false) >= 3 && alene(e, false) < 45, std::string(NAVN[int(e)]) + " høres for ofte eller for sjelden"); Krev(alene(Effekt::Frosk, true) > alene(Effekt::Kvitter, true) * 2, "frosken skal høres om natten, og småfuglene sove"); }
	Flokk f; std::vector<Lytter::Hendelse> h; const std::vector<Flokk::Dyr> d = {{1, Effekt::Hane, 20, 20, false}}; for (int t = 0; t < 1000; ++t) f.Folg(d, 20, 20, 0.02, t % 500 < 250, h); Krev(h.size() == 2, "hanen skal gale én gang hver morgen");
}

/** Folk som dekker behovene sine: døra går to ganger på utedoen, de andre lydene kommer i takt, og langt borte er det stille. */
static void Hverdagen()
{
	using G = Hverdag::Gjor; int sett[int(Effekt::Antall)] = {}; std::vector<Lytter::Hendelse> h; Hverdag d; const auto kjor = [&](const std::vector<Hverdag::En>& alle, int bilder, double kx) { for (int i = 0; i < bilder; ++i) { h.clear(); d.Folg(alle, kx, 20, 0.02, h); for (auto& e : h) { ++sett[int(e.lyd)]; Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke på et behov"); } } };
	const auto S = [&](Effekt e) { return sett[int(e)]; }; const std::vector<Hverdag::En> alle = {{1, G::Do, 20, 20}, {2, G::Vasker, 21, 20}, {3, G::Spiser, 19, 20}, {4, G::Bronn, 20, 22}};
	kjor(alle, 500, 60); Krev(std::all_of(std::begin(sett), std::end(sett), [](int n) { return n == 0; }), "behov høres langt borte"); kjor({}, 1, 60); kjor(alle, 500, 20); Krev(S(Effekt::Doer) == 1, "døra skal gå én gang inn"); Krev(S(Effekt::Vask) >= 6 && S(Effekt::Vask) <= 13, "rar takt i vasken"); Krev(S(Effekt::Skje) >= 5 && S(Effekt::Skje) <= 13, "rar takt i maten"); Krev(S(Effekt::Vinsj) >= 5 && S(Effekt::Vinsj) <= 8, "rar takt i brønnen");
	const int vask = S(Effekt::Vask); kjor({}, 100, 20); Krev(S(Effekt::Doer) == 2 && S(Effekt::Vask) == vask + 1, "døra ut, eller vannet opp av brønnen, mangler");
}

/** Kroa: stille når den er tom, benk og skål når noen kommer til, tettere krus med flere gjester, og ingenting langt borte. */
static void Kroa()
{
	int sett[int(Effekt::Antall)] = {}; std::vector<Lytter::Hendelse> h; Kroliv k; const auto S = [&](Effekt e) { return sett[int(e)]; };
	const auto kjor = [&](std::vector<Kroliv::Kro> alle, double sekunder, double kx) { std::fill(std::begin(sett), std::end(sett), 0); for (int i = 0; i < int(sekunder * 50); ++i) { h.clear(); k.Folg(alle, kx, 20, 0.02, h); for (auto& e : h) { ++sett[int(e.lyd)]; Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke i kroa"); Krev(e.lyd == Effekt::Skaal || e.lyd == Effekt::Krus || e.lyd == Effekt::Benk, "noe annet enn kroa lager lyd"); } } return S(Effekt::Skaal) + S(Effekt::Krus) + S(Effekt::Benk); };
	Krev(kjor({{1, 4, 20, 20}}, 1, 20) == 0 && k.Ild() > 0.5f, "en kro spilleren kommer til, skal ikke begynne med en skål"); kjor({}, 1, 20); Krev(k.Ild() == 0.0f, "ilden brenner uten kro");
	Krev(kjor({{1, 0, 20, 20}}, 60, 20) == 0 && k.Ild() == 0.0f, "en tom kro skal være stille");
	kjor({{1, 1, 20, 20}}, 60, 20); const int en = S(Effekt::Krus); Krev(S(Effekt::Benk) == 1 && S(Effekt::Skaal) == 0 && en >= 8 && en <= 21, "den første gjesten setter seg, uten å skåle alene");
	kjor({{1, 6, 20, 20}}, 60, 20); const int seks = S(Effekt::Krus); Krev(S(Effekt::Benk) == 1 && S(Effekt::Skaal) == 1 && seks > en && seks <= 50, "seks gjester skal høres mer enn én, men ikke tromme");
	kjor({{1, 40, 20, 20}}, 60, 20); Krev(S(Effekt::Krus) <= 50, "førti gjester trommer med krusene"); Krev(kjor({{1, 41, 20, 20}}, 60, 60) == 0 && k.Ild() == 0.0f, "kroa høres langt borte");
	kjor({{1, 2, 20, 20}}, 60, 20); Krev(S(Effekt::Benk) == 0 && S(Effekt::Skaal) == 0, "de som går, skal ikke skåles for"); Krev(kjor({{1, 0, 20, 20}}, 60, 20) == 0, "kroa er stengt, men ikke stille");
	printf("  kroa i et minutt: %d krus med én gjest, %d med seks\n", en, seks);
}

/** Skrittene følger det folk går på, og bare det. */
static void Skrittene()
{
	using U = Lytter::Underlag; const auto tell = [](std::function<U(int, int)> grunn) { std::array<int, 3> n{}; gard::Bygd b; b.NyDal(7); double kx = 20, ky = 17; for (auto& [id, t] : b.ting) if (t.slag == gard::Slag::Baal) { kx = t.x + 0.5; ky = t.y + 0.5; } for (auto& f : b.folk) b.GiJobb(f.id, gard::Jobb::Hogg); Lytter l; l.underlag = std::move(grunn); std::vector<Lytter::Hendelse> h; for (int i = 0; i < 1500; ++i) { b.Tikk(); h.clear(); l.Folg(b, kx, ky, 0.1, i * 0.1, h); for (auto& e : h) { n[0] += e.lyd == Effekt::Fottrinn; n[1] += e.lyd == Effekt::SkrittStein; n[2] += e.lyd == Effekt::SkrittPlanke; } } return n; };
	const auto uten = tell(nullptr), mark = tell([](int, int) { return U::Mark; }), delt = tell([](int x, int y) { return U((x + y) % 3); });
	printf("  skritt: %d uten vei; %d på mark, %d på stein og %d på planker\n", uten[0], delt[0], delt[1], delt[2]);
	Krev(uten[0] > 20 && !uten[1] && !uten[2] && uten == mark, "uten veier skal alt være som før"); Krev(delt[0] + delt[1] + delt[2] == uten[0] && delt[0] && delt[1] && delt[2], "skrittene følger ikke det folk går på");
}

/** Vinterfarene og de allierte: bare når de er her, bare nær det de gjelder, sjelden nok, og aldri om noe som alt var i gang. */
static void Farene()
{
	using gard::DOGN; using gard::NATT; using Fare = gard::vinterfare::Slag; gard::Bygd b; b.NyDal(7); const int dag = 40, lager = b.Alle(gard::Slag::Lager).empty() ? b.NyTing(gard::Slag::Lager, b.folk[0].x, b.folk[0].y, 3, 2) : *b.Alle(gard::Slag::Lager).begin();
	const double kx = b.ting.at(lager).x + 1.5, ky = b.ting.at(lager).y + 1.0; int sett[int(Effekt::Antall)] = {}; std::vector<Lytter::Hendelse> h; float lavest = 1, hoyest = 0; const auto S = [&](Effekt e) { return sett[int(e)]; };
	const auto fare = [&](Fare s, int fra, int til) { b.farer = {}; b.farer.f[int(s)] = {fra, til}; };
	// lar klokka gå fra ett tikk i døgnet til et annet, uten reglene
	const auto kjor = [&](Farelyd& l, int fra, int til, double x) { std::fill(std::begin(sett), std::end(sett), 0); lavest = 1; hoyest = 0; int alt = 0; for (int i = fra; i < til; ++i) { b.tikk = (dag - 1) * DOGN + i; h.clear(); l.Folg(b, x, ky, 0.1, h); lavest = std::min(lavest, l.Storm()); hoyest = std::max(hoyest, l.Storm()); for (auto& e : h) { ++sett[int(e.lyd)]; ++alt; Krev(e.styrke > 0 && e.styrke <= 0.75f, "farene er ikke dempet"); } } return alt; };
	const std::string foer = (b.tikk = (dag - 1) * DOGN, b.Lagre()); { Farelyd l; Krev(b.Dag() == dag && kjor(l, 0, DOGN, kx) == 0 && hoyest == 0.0f, "en vanlig dag skal være stille"); } b.tikk = (dag - 1) * DOGN; Krev(b.Lagre() == foer, "lyden endret bygda");

	fare(Fare::Rotter, dag, dag); { Farelyd l; Krev(kjor(l, 0, NATT, kx) == 0, "rottene høres om dagen"); const int n = kjor(l, NATT, DOGN, kx); printf("  rotter en natt: %d gnag og %d pip\n", S(Effekt::Gnag), S(Effekt::Rotte)); Krev(S(Effekt::Gnag) >= 3 && n <= 13 && n == S(Effekt::Gnag) + S(Effekt::Rotte), "rottene høres for lite eller for ofte"); Krev(kjor(l, NATT, DOGN, kx + 40) == 0, "rottene høres langt borte"); }

	fare(Fare::Brann, dag, dag); for (auto& f : b.folk) f.jobb = gard::Jobb::Vakt; { Farelyd l; Krev(kjor(l, 0, NATT - 900, kx) == 0, "ilden høres før røyken"); kjor(l, NATT - 900, DOGN, kx); printf("  brannen i lageret: ilden tar tak %d gang, og %d bøttekast\n", S(Effekt::Tent), S(Effekt::Boette)); Krev(S(Effekt::Tent) == 1 && S(Effekt::Boette) >= 12 && S(Effekt::Boette) <= 35, "rar takt i brannen"); }
	{ Farelyd l; kjor(l, NATT, DOGN, kx); Krev(S(Effekt::Tent) == 0 && S(Effekt::Boette) > 3, "en brann som alt var i gang, tar ikke fyr på nytt"); }
	for (auto& f : b.folk) f.jobb = gard::Jobb::Hogg; { Farelyd l; Krev(kjor(l, 0, DOGN, kx) == 1 && S(Effekt::Tent) == 1, "ingen slukker, men bøttene høres"); } { Farelyd l; Krev(kjor(l, 0, DOGN, kx + 40) == 0, "brannen høres langt borte"); }

	fare(Fare::Storm, dag, dag); { Farelyd l; kjor(l, 0, 5, kx); Krev(hoyest < 0.02f, "stormen kommer brått"); Krev(kjor(l, 5, 600, kx) == 0, "stormen skal bare være vind"); kjor(l, 600, DOGN - 600, kx); printf("  vinterstormen: %.2f til %.2f\n", double(lavest), double(hoyest)); Krev(lavest > 0.25f && hoyest < 0.6f && hoyest - lavest > 0.1f, "stormen er for svak, for sterk eller helt jevn"); kjor(l, DOGN - 5, DOGN, kx); Krev(hoyest < 0.02f, "stormen slutter brått"); }
	fare(Fare::Storm, dag, dag + 1); { Farelyd l; kjor(l, DOGN - 300, DOGN, kx); Krev(lavest > 0.25f, "stormen legger seg mellom to stormdager"); }

	b.farer = {}; gard::nabo::Flokk f; f.id = 71; f.aerend = gard::nabo::Aerend::Vern; f.fra = 0; f.til = gard::nabo::VI; f.folk = 3; { Farelyd l; b.utland.flokker = {f}; Krev(kjor(l, 0, 50, kx) == 0, "de allierte høres før de er framme"); b.utland.flokker[0].vist = true; Krev(kjor(l, 50, 400, kx + 60) == 1 && S(Effekt::Hjelpere) == 1, "luren skal høres én gang, uansett hvor kameraet er"); b.utland.flokker[0].hjem = true; Krev(kjor(l, 400, 500, kx) == 0, "de blåser når de går hjem"); }
	{ Farelyd l; b.utland.flokker[0].hjem = false; Krev(kjor(l, 0, 100, kx) == 0, "de som alt var her, blåser på nytt etter lasting"); }
}

/** Hele miksen slik spillet spiller den: hundre folk i full jobb rundt kameraet. Skal verken bråke, sprenge eller gjemme varslene. */
static void Miksen(const std::string& mappe, const std::vector<std::vector<std::vector<float>>>& lyder)
{
	std::vector<std::vector<float>> sekunder; for (const auto& e : lyder) { sekunder.emplace_back(); for (const auto& u : e) sekunder.back().push_back(float(u.size()) / float(TAKT)); }
	{ Miks m(sekunder); int falt = 0; for (int n = 0; n < 600; ++n) falt += m.Spill(Effekt::Trefall, 0.8f, n * 0.05).stemme >= 0; Krev(falt >= 10 && falt <= 21, "mange trær som faller, skal verken bråke eller bli borte"); } // tretti sekunder
	for (const int mange : {8, 100}) for (const int tikkfart : {1, 3})
	{
		gard::Bygd b; b.NyDal(7); int bx = 0, by = 0; for (auto& [id, t] : b.ting) if (t.slag == gard::Slag::Baal) { bx = t.x; by = t.y; }
		for (int i = 0; int(b.folk.size()) < mange && i < 4000; ++i) b.NyFolk("F", bx - 9 + i % 19, by - 6 + i / 19 % 13);
		const gard::Jobb jobber[] = {gard::Jobb::Hogg, gard::Jobb::Gruve, gard::Jobb::Fiske, gard::Jobb::Baer, gard::Jobb::Hogg, gard::Jobb::Ingen}; for (size_t i = 0; i < b.folk.size(); ++i) b.GiJobb(b.folk[i].id, jobber[i % 6]); for (int i = 0; i < 400; ++i) b.Tikk();
		constexpr int BILDER = 60, SEK = 40, BIT = TAKT / BILDER; std::vector<float> spor(size_t(SEK + 8) * TAKT * 2, 0.0f), varsler(spor.size(), 0.0f); Miks m(sekunder); Lytter l; l.forhold = [](int p, int q) { return (p + q) % 3 == 0 ? 1.0f : (p + q) % 5 == 0 ? -1.0f : 0.0f; }; Lydbilde lyd(3); Hverdag dag; std::vector<Lytter::Hendelse> h; std::map<int, int> hender; int smaa = 0, bedt = 0, prat = 0; std::map<int, double> opptatt;
		const auto legg = [&](const std::vector<float>& d, Miks::Valg v, double naa, bool varsel) { Krev(v.stemme >= 0 && v.stemme < Miks::STEMMER, "stemme utenfor"); Krev(!opptatt.count(v.stemme) || opptatt[v.stemme] <= naa, "to lyder på samme stemme"); opptatt[v.stemme] = naa + double(d.size()) / TAKT; const size_t s = size_t(naa * TAKT) * 2; for (size_t n = 0; n < d.size() && s + n * 2 + 1 < spor.size(); ++n) for (size_t k = 0; k < 2; ++k) (varsel ? varsler : spor)[s + n * 2 + k] += d[n] * std::min(1.5f, v.styrke); };
		for (int n = 0; n < SEK * BILDER; ++n)
		{
			const double naa = double(n) / BILDER; const auto spill = [&](Effekt e, float styrke) { ++bedt; if (const auto v = m.Spill(e, styrke, naa); v.stemme >= 0) { smaa += Vekten(e) == Vekt::Smaa; legg(lyder[size_t(e)][size_t(v.utgave)], v, naa, Vekten(e) == Vekt::Varsel); return true; } return false; };
			if (n % (BILDER / 10) == 0) for (int i = 0; i < tikkfart; ++i) b.Tikk();
			h.clear(); l.Folg(b, bx, by, 1.0 / BILDER, naa, h); std::vector<Hverdag::En> behov; if (mange > 50) for (int i = 0; i < 12; ++i) behov.push_back({i, Hverdag::Gjor(i % 4), double(bx - 6 + i), double(by + i % 5)}); dag.Folg(behov, bx, by, 1.0 / BILDER, h); for (auto& e : h) spill(e.lyd, e.styrke);
			for (const gard::Folk& f : b.folk) // slagene og varene, som i Spill.cpp
			{
				const float naer = std::max(0.0f, 1.0f - float(std::hypot(f.x - bx, f.y - by)) / 14.6f); if (f.antall > hender[f.id]) spill(Effekt::Plukk, 0.5f); else if (f.antall < hender[f.id] && f.plan.gjor != gard::Gjor::Arbeid) spill(Effekt::Slipp, 0.35f); hender[f.id] = f.antall;
				if (f.plan.gjor == gard::Gjor::Arbeid && f.plan.begynt && std::fmod(naa * 1.7 + f.id * 0.37, 1.0) < std::fmod((naa - 1.0 / BILDER) * 1.7 + f.id * 0.37 + 1.0, 1.0)) spill(f.plan.jobb == gard::Jobb::Gruve ? Effekt::Hakke : f.plan.jobb == gard::Jobb::Fiske ? Effekt::Plask : Effekt::Hogg, 0.5f * naer);
			}
			for (const auto& q : l.Replikker()) { const auto d = Snakk(q.stemme, q.sliten, q.fro, q.varme); if (const auto v = m.Prat(float(d.size()) / float(TAKT), q.styrke, naa); v.stemme >= 0) { ++prat; legg(d, v, naa, false); } }
			if (n == 15 * BILDER) Krev(spill(Effekt::Feil, 0.5f), "varselet ble borte i mengden"); if (n == 28 * BILDER) Krev(spill(Effekt::Horn, 0.9f), "alarmen ble borte i mengden");
			const float vik = m.Bakgrunn(naa); lyd.Sett(l.Rundt(), 0.85f * vik, 0.65f * vik, Stykke::Dag); std::vector<float> d(size_t(BIT) * 2); lyd.Fyll(d.data(), BIT); for (size_t i = 0; i < d.size(); ++i) spor[size_t(n * BIT) * 2 + i] += d[i];
		}
		const auto del = [](const std::vector<float>& d, double fra, double til) { return std::vector<float>(d.begin() + long(fra * TAKT) * 2, d.begin() + long(til * TAKT) * 2); }; const auto db = [](double x) { return 20 * std::log10(x + 1e-9); };
		const double feilen = db(Snitt(del(varsler, 15, 15.3))) - db(Snitt(del(spor, 15, 15.3))), hornet = db(Snitt(del(varsler, 28.1, 29.5))) - db(Snitt(del(spor, 28.1, 29.5))); std::vector<float> alt = spor; for (size_t i = 0; i < alt.size(); ++i) alt[i] += varsler[i];
		printf("  %3d folk i fart %d: %.1f små lyder i sekundet av %.1f, %.2f replikker, topp %.2f, snitt %.1f dB, feil %+.1f dB og horn %+.1f dB over resten\n", int(b.folk.size()), tikkfart, double(smaa) / SEK, double(bedt) / SEK, double(prat) / SEK, Topp(alt), db(Snitt(del(spor, 0, 28))), feilen, hornet);
		Krev(int(b.folk.size()) >= mange, "bygda ble ikke full"); Krev(double(smaa) / SEK < 8.0, "for mange små lyder"); Krev(Topp(alt) < 0.98f, "miksen sprenger"); Krev(feilen > 0 && hornet > 6, "varslene drukner"); if (!mappe.empty()) Skriv(mappe + "bygd-" + std::to_string(mange) + "-fart-" + std::to_string(tikkfart) + ".wav", alt, 2);
	}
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

	Stemmer(mappe); Angrepet(); Dyrene(); Hverdagen(); Kroa(); Skrittene(); Farene(); Miksen(mappe, lyder);

	Omgivelser dag{0.8f, 0, 0, 0}, elv{0.6f, 1, 0, 0}, baal{0.6f, 0, 1, 1}, natt{0.8f, 0, 0, 1}, brann{0.4f, 0, 0, 0, 0, 1}, yr{0.8f, 0, 0, 0, 0, 0, 0.35f, 0}, regn{0.8f, 0, 0, 0, 0, 0, 1, 0.1f}, storm{0.8f, 0, 0, 0, 0, 0, 1, 1}, by{0.3f, 0, 0, 0, 0, 0, 0, 0, 1};
	struct { const char* navn; Omgivelser o; float natur, musikk; Stykke stykke; double s; } bak[] = {{"natur-dag", dag, 0.85f, 0, Stykke::Dag, 30}, {"natur-elv", elv, 0.85f, 0, Stykke::Dag, 20}, {"natur-baal-natt", baal, 0.85f, 0, Stykke::Natt, 25}, {"natur-natt", natt, 0.85f, 0, Stykke::Natt, 25}, {"musikk-dag", {}, 0, 0.65f, Stykke::Dag, 68}, {"musikk-natt", {}, 0, 0.65f, Stykke::Natt, 50}, {"musikk-forside", {}, 0, 0.65f, Stykke::Forside, 74}, {"musikk-sorg", {}, 0, 0.65f, Stykke::Sorg, 45}, {"musikk-fare", {}, 0, 0.65f, Stykke::Fare, 34}, {"musikk-fest", {}, 0, 0.65f, Stykke::Fest, 50}, {"annen-by", by, 0.85f, 0, Stykke::Dag, 20}, {"natur-brann", brann, 0.85f, 0, Stykke::Dag, 15}, {"vaer-yr", yr, 0.85f, 0, Stykke::Dag, 12}, {"vaer-regn", regn, 0.85f, 0, Stykke::Dag, 12}, {"vaer-storm", storm, 0.85f, 0, Stykke::Dag, 20}};
	for (auto& b : bak) { const auto d = Bakgrunn(b.o, b.natur, b.musikk, b.stykke, b.s); printf("  %-16s topp %.2f, snitt %.1f dB\n", b.navn, Topp(d), 20 * std::log10(Snitt(d))); Krev(Topp(d) > 0.02f && Topp(d) < 0.95f, std::string(b.navn) + ": stille eller for høy"); if (!mappe.empty()) Skriv(mappe + b.navn + ".wav", d, 2); }
	// hvert biom skal høres, og ingen skal låte som skogen
	const char* biomer[BIOMPLASS] = {"skog", "eng", "fjell", "myr", "lauvskog", "kyst", "tundra", "blomst", "kloft", "aske", "kjempe", "orken", "regnskog", "kilder", "salt"}; std::vector<float> skogen;
	for (int i = 0; i < BIOMSLAG; ++i) { Omgivelser o; o.biom[i] = 1; o.skog = i == 0 || i == 4 || i == 10 || i == 12 ? 0.9f : i == 3 || i == 7 ? 0.3f : 0.05f; o.vann = i == 5 ? 0.8f : i == 3 ? 0.3f : 0; const auto d = Bakgrunn(o, 0.85f, 0, Stykke::Dag, 14); printf("  biom %-11s topp %.2f, snitt %.1f dB\n", biomer[i], Topp(d), 20 * std::log10(Snitt(d))); Krev(Topp(d) > 0.02f && Topp(d) < 0.6f && Snitt(d) > 0.002, std::string(biomer[i]) + ": stille eller for høy"); if (i == 0) skogen = d; else Krev(d != skogen, std::string(biomer[i]) + " låter som skogen"); if (!mappe.empty()) Skriv(mappe + "biom-" + biomer[i] + ".wav", d, 2); }
	{ Omgivelser o = dag; Lydbilde l(5); std::vector<float> d(size_t(TAKT) * 2); double hoyest = 0; for (int s = 0; s < 40; ++s) { l.Sett(o, 0.5f, 0.65f, Stykke(s * 7 % int(Stykke::Antall))); l.Fyll(d.data(), TAKT); hoyest = std::max(hoyest, double(Topp(d))); } Krev(hoyest < 0.95 && hoyest > 0.05, "hyppige bytter av musikk"); }
	const auto hoyt = [&](const Omgivelser& o) { return Snitt(Bakgrunn(o, 0.85f, 0, Stykke::Dag, 12)); }; Krev(hoyt(yr) < hoyt(regn) && hoyt(regn) < hoyt(storm), "uværet skal bli sterkere og sterkere");
	Krev(Topp(Bakgrunn(dag, 0, 0, Stykke::Dag, 3)) < 0.0001f, "styrke null skal være helt stille");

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
		lyd.Sett(l.Rundt(), 0.85f, 0.65f, g.Natt() ? Stykke::Natt : Stykke::Dag); std::vector<float> d(size_t(BIT) * 2); const auto t0 = std::chrono::steady_clock::now(); lyd.Fyll(d.data(), BIT); lydms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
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
