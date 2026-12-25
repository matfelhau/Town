// Måler hele lydbildet slik det høres: lydstyrken med ørets vekting, hvor ofte hver lyd kommer, og hvor mykt landskap, årstid og døgn glir over i hverandre.
//   g++ -std=c++20 -O2 -pthread Tester/miks_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/miks && /tmp/miks [mappe]
// Med en mappe skrives en tur gjennom overgangene som WAV.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include "../Source/Gardsspill/Kjerne/Miks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace klang;
using Lyd = std::vector<float>; // stereo
static int feil = 0;
static void Krev(bool ok, const std::string& hva) { if (!ok) { ++feil; printf("  FEIL: %s\n", hva.c_str()); } }

/** Lydstyrken slik øret hører den: høye toner teller mer og rumling mindre (K-vekting, ITU-R BS.1770). Ett tall for hvert vindu, i LUFS. */
static std::vector<double> Styrker(const Lyd& d, double vindu = 0.4, double hopp = 0.1)
{
	// de to filtrene fra standarden, regnet om til 44,1 kHz
	struct Biquad { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double operator()(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
	const auto hylle = [] { const double f = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = std::tan(3.14159265358979 * f / TAKT), Vh = std::pow(10, G / 20), Vb = std::pow(Vh, 0.4996667741545416), a0 = 1 + K / Q + K * K; return Biquad{(Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0}; };
	const auto bunn = [] { const double f = 38.13547087602444, Q = 0.5003270373238773, K = std::tan(3.14159265358979 * f / TAKT), a0 = 1 + K / Q + K * K; return Biquad{1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0}; };
	const size_t n = d.size() / 2, w = size_t(vindu * TAKT), s = size_t(hopp * TAKT); std::vector<double> sum(n + 1, 0.0);
	for (size_t k = 0; k < 2; ++k) { auto a = hylle(), b = bunn(); for (size_t i = 0; i < n; ++i) { const double x = b(a(d[i * 2 + k])); sum[i + 1] += x * x; } }
	for (size_t i = 0; i < n; ++i) sum[i + 1] += sum[i];
	std::vector<double> ut; for (size_t i = 0; i + w <= n; i += s) ut.push_back(-0.691 + 10 * std::log10((sum[i + w] - sum[i]) / double(w) + 1e-12)); return ut;
}
static double Del(std::vector<double> v, double del) { std::sort(v.begin(), v.end()); return v.empty() ? -120 : v[size_t(del * double(v.size() - 1))]; }
static Lyd Bakgrunn(const Omgivelser& o, float natur, float musikk, Stykke s, double sek, double hopp = 4) { Lydbilde l(7); l.Sett(o, natur, musikk, s); Lyd d(size_t((sek + hopp) * TAKT) * 2); l.Fyll(d.data(), int(d.size() / 2)); return Lyd(d.begin() + long(hopp * TAKT) * 2, d.end()); }

static const char* BIOMER[] = {"skog", "eng", "fjell", "myr", "lauvskog", "kyst", "tundra", "blomst", "kløft", "aske", "kjempe", "ørken", "regnskog", "kilder", "salt"};
static_assert(sizeof(BIOMER) / sizeof(*BIOMER) >= size_t(BIOMSLAG));
static Omgivelser Land(int i) { Omgivelser o; o.biom[i] = 1; o.skog = i == 0 || i == 4 || i == 10 || i == 12 ? 0.9f : i == 3 || i == 7 ? 0.3f : 0.05f; o.vann = i == 5 ? 0.8f : i == 3 ? 0.3f : 0; if (i == 5) o.land.hav = 0.8f; if (i == 2) o.land.tinde = 1; if (i == 8 || i == 11) o.land.sand = 1; if (i == 7 || i == 1) o.land.eng = 0.7f; if (i == 4 || i == 0 || i == 10) o.land.dyp = 0.7f; return o; }

int main(int antall, char** arg)
{
	const std::string mappe = antall > 1 ? arg[1] : "";
	printf("Bakgrunnen, median og de sterkeste øyeblikkene (LUFS)\n                 dag            natt           vinter\n");
	for (int i = 0; i < BIOMSLAG; ++i)
	{
		printf("  %-10s", BIOMER[i]);
		for (int k = 0; k < 3; ++k) { Omgivelser o = Land(i); o.natt = k == 1; o.vinter = k == 2; const auto s = Styrker(Bakgrunn(o, 0.85f, 0, Stykke::Dag, 30)); printf("  %6.1f %6.1f", Del(s, 0.5), Del(s, 0.98)); Krev(Del(s, 0.5) > -42 && Del(s, 0.98) < -21, std::string(BIOMER[i]) + " er for svak eller for høy"); }
		printf("\n");
	}
	{
		Omgivelser o = Land(0), v = o; const auto vis = [](const char* n, const Lyd& d) { const auto s = Styrker(d); printf("  %-14s %6.1f %6.1f\n", n, Del(s, 0.5), Del(s, 0.98)); };
		v.baal = 1; vis("ved bålet", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v = o; v.vann = 1; v.land.elv = 1; vis("bekk", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v = o; v.land.stryk = 1; vis("stryk", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v = o; v.regn = 0.35f; vis("yr", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v.regn = 1; vis("regn", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v.storm = 1; vis("storm", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v = o; v.brann = 1; vis("brann", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40)); v = o; v.folkeliv = 1; vis("annen by", Bakgrunn(v, 0.85f, 0, Stykke::Dag, 40));
		const char* navn[] = {"musikk dag", "musikk natt", "forside", "sorg", "fare", "fest"}; for (int s = 0; s < int(Stykke::Antall); ++s) vis(navn[s], Bakgrunn({}, 0, s == int(Stykke::Forside) ? 0.8f : 0.65f, Stykke(s), 45, 4));
	}
	printf("Enkeltlydene slik spillet spiller dem (sterkeste 0,4 s)\n");
	struct { const char* navn; Effekt e; float styrke; } SLAG[] = {{"klikk", Effekt::Klikk, 1}, {"løft", Effekt::Loft, 1}, {"slipp", Effekt::Slipp, 1}, {"kort", Effekt::Kort, 1}, {"feil", Effekt::Feil, 1}, {"hogg", Effekt::Hogg, .5f}, {"hakke", Effekt::Hakke, .6f}, {"hamre", Effekt::Hamre, .5f}, {"plask", Effekt::Plask, .5f}, {"grav", Effekt::Grav, .5f}, {"kurv", Effekt::Kurv, .6f}, {"planting", Effekt::Planting, .6f}, {"gruvehakke", Effekt::Gruvehakke, .5f}, {"ambolt", Effekt::Ambolt, .5f}, {"blåsebelg", Effekt::Blasebelg, .5f}, {"smidd", Effekt::Smidd, .7f}, {"brakk", Effekt::Brakk, .8f}, {"plukk", Effekt::Plukk, .5f}, {"legg", Effekt::Slipp, .35f}, {"fottrinn", Effekt::Fottrinn, .8f}, {"spis", Effekt::Spis, 1}, {"snork", Effekt::Snork, .64f}, {"gjesp", Effekt::Gjesp, .7f}, {"vask", Effekt::Vask, 1}, {"skje", Effekt::Skje, 1}, {"dør", Effekt::Doer, 1}, {"vinsj", Effekt::Vinsj, 1}, {"knak", Effekt::Knak, 1}, {"trefall", Effekt::Trefall, .8f}, {"mål", Effekt::Maal, .7f}, {"ferdig", Effekt::Ferdig, 1}, {"ny dag", Effekt::NyDag, .6f}, {"kveld", Effekt::Kveld, .8f}, {"velkommen", Effekt::Velkommen, .9f}, {"frieri", Effekt::Frieri, .8f}, {"spedbarn", Effekt::Spedbarn, .7f}, {"reisende", Effekt::Reisende, .7f}, {"uhell", Effekt::Uhell, .6f}, {"venner", Effekt::Venner, .6f}, {"uvenner", Effekt::Uvenner, .6f}, {"farvel", Effekt::Farvel, .7f}, {"sorgklokke", Effekt::Sorgklokke, 1}, {"klokker", Effekt::Klokker, 1}, {"jubel", Effekt::Jubel, 1}, {"handel", Effekt::Handel, 1}, {"horn", Effekt::Horn, 1}, {"klinge", Effekt::Klinge, .8f}, {"støt", Effekt::Stoet, .8f}, {"ramme", Effekt::Ramme, 1}, {"gjennom", Effekt::Gjennom, 1}, {"falt", Effekt::Falt, .8f}, {"trygt", Effekt::Trygt, 1}, {"tent", Effekt::Tent, 1}, {"bøtte", Effekt::Boette, .8f}, {"raser", Effekt::Raser, 1}, {"torden", Effekt::Torden, 1}, {"lyn", Effekt::Lynnedslag, 1}, {"ulv", Effekt::Ulvehyl, 1}, {"knurr", Effekt::Knurr, .8f}, {"klynk", Effekt::Klynk, .8f}, {"varsko", Effekt::Varsko, 1}, {"and", Effekt::And, 1}, {"frosk", Effekt::Frosk, 1}, {"kvitter", Effekt::Kvitter, 1}, {"vinger", Effekt::Vinger, 1}, {"rev", Effekt::Rev, 1}, {"høne", Effekt::Hone, 1}, {"sau", Effekt::Sau, 1}, {"ku", Effekt::Ku, 1}, {"hund", Effekt::Hund, 1}, {"hane", Effekt::Hane, 1}, {"lam", Effekt::Lam, 1}, {"geit", Effekt::Geit, 1}, {"hest", Effekt::Hest, 1}, {"hov", Effekt::Hov, .5f}, {"katt", Effekt::Katt, 1}, {"rotte", Effekt::Rotte, 1}, {"gås", Effekt::Gaas, 1}, {"ørn", Effekt::Orn, 1}, {"bjørn", Effekt::Bjorn, 1}, {"vogn", Effekt::Vogn, 1}, {"tegn, fugl", Effekt::TegnFugl, 1}, {"tegn, drøm", Effekt::TegnDrom, 1}, {"tegn, ild", Effekt::TegnIld, 1}, {"tolket", Effekt::Tolket, 1}, {"allianse", Effekt::Allianse, 1}, {"brutt", Effekt::Brutt, 1}, {"sendebud", Effekt::Sendebud, 1}, {"port opp", Effekt::PortOpp, 1}, {"port igjen", Effekt::PortIgjen, 1}, {"murbrudd", Effekt::Murbrudd, 1}, {"morter", Effekt::Morter, .5f}, {"frisk", Effekt::Frisk, .7f}, {"skål", Effekt::Skaal, .8f}, {"krus", Effekt::Krus, .6f}, {"benk", Effekt::Benk, .6f}, {"skritt på stein", Effekt::SkrittStein, .8f}, {"skritt på planker", Effekt::SkrittPlanke, .8f}, {"brostein", Effekt::Brostein, .5f}, {"gnag", Effekt::Gnag, .7f}, {"hjelpere", Effekt::Hjelpere, .7f}, {"avmarsj", Effekt::Avmarsj, 1}, {"skvulp", Effekt::Skvulp, 1}, {"båtklokke", Effekt::Baatklokke, .8f}, {"fortøyd", Effekt::Fortoyd, .8f}, {"seil", Effekt::Seil, .8f}, {"avslag", Effekt::Avslag, .7f}, {"stille hjem", Effekt::Stillehjem, .75f}, {"leder", Effekt::Leder, .75f}, {"styreform", Effekt::Styreform, .8f}, {"stemt", Effekt::Stemt, .7f}, {"protest", Effekt::Protest, .6f}, {"opprør", Effekt::Oppror, .9f}, {"krigstale", Effekt::Krigstale, .75f}, {"fjernkamp", Effekt::Fjernkamp, .6f}};
	std::map<int, double> hvor;
	int kol = 0; for (auto& s : SLAG) { double mest = -120, minst = 0; for (int u = 0; u < Utgaver(s.e); ++u) { const auto m = Lydeffekt(s.e, u); Lyd d(size_t(TAKT) * 2 / 5 * 2, 0.0f); for (float x : m) { const float y = x * std::min(1.5f, s.styrke * std::pow(10.0f, Nivaa(s.e) / 20.0f)); d.push_back(y); d.push_back(y); } d.resize(d.size() + size_t(TAKT), 0.0f); const double t = Del(Styrker(d, 0.4, 0.02), 1); mest = std::max(mest, t); minst = std::min(minst, t); } hvor[int(s.e)] = std::max(mest, hvor.count(int(s.e)) ? hvor[int(s.e)] : -120.0); printf("  %-11s%6.1f (%.1f)%s", s.navn, mest, mest - minst, ++kol % 5 ? "" : "\n"); }
	{
		const auto S = [&](Effekt e) { return hvor.at(int(e)); }; const double horn = S(Effekt::Horn); using E = Effekt;
		for (auto& s : SLAG) if (s.e != E::Horn && s.e != E::Trygt) Krev(hvor[int(s.e)] < horn - 1.0, std::string(s.navn) + " er like høy som alarmen");
		for (E e : {E::Ferdig, E::Velkommen, E::Maal, E::NyDag, E::Kveld, E::Frieri, E::Sorgklokke, E::Allianse, E::Brutt, E::Sendebud, E::Frisk, E::Hjelpere, E::Avmarsj, E::Baatklokke, E::Fortoyd, E::Seil, E::Avslag, E::Stillehjem, E::Leder, E::Styreform, E::Stemt, E::Protest, E::Oppror, E::Krigstale, E::Fjernkamp}) Krev(S(e) < horn - 3.0, "gode og triste nyheter skal ligge godt under alarmen");
		for (E e : {E::Hogg, E::Hakke, E::Hamre, E::Plask, E::Grav, E::Fottrinn, E::Spis, E::Snork, E::Gjesp, E::Vask, E::Skje, E::Doer, E::Vinsj, E::Morter, E::Skaal, E::Krus, E::Benk, E::SkrittStein, E::SkrittPlanke, E::Brostein, E::Gnag, E::Skvulp}) Krev(S(e) < -23, "det folk gjør hele dagen, er for høyt");
		for (E e : {E::Hone, E::Hane, E::Sau, E::Lam, E::Geit, E::Ku, E::Hest, E::Hund, E::Katt, E::Rotte, E::Gaas}) Krev(S(e) < -20 && S(e) > -27, "et dyr er for høyt eller for svakt");
		Krev(S(E::Kort) - S(E::Klikk) < 7 && S(E::Kort) > S(E::Klikk), "knappene spriker");
		Omgivelser verst = Land(0); verst.storm = verst.regn = verst.brann = 1; const Lyd d = Bakgrunn(verst, .85f, .65f, Stykke::Fare, 20); float topp = 0; for (float x : d) topp = std::max(topp, std::abs(x)); printf("\n  storm, brann og fare på en gang: topp %.2f\n", topp); Krev(topp < 0.7f, "uvær og brann lar ikke lydene få plass");
	}
	printf("\nOvergangene: høyeste øyeblikk og største hopp på 0,2 s\n");
	{
		double verst = 0; std::string hvilken; const auto over = [&](const std::string& navn, const Omgivelser& a, const Omgivelser& b) { Lydbilde l(5); Lyd d(size_t(TAKT) * 32 * 2); l.Sett(a, .85f, 0, Stykke::Dag); l.Fyll(d.data(), TAKT * 16); l.Sett(b, .85f, 0, Stykke::Dag); l.Fyll(d.data() + TAKT * 32, TAKT * 16); const auto s = Styrker(d, 0.4, 0.1); const double f = Del({s.begin() + 40, s.begin() + 150}, .9), e = Del({s.begin() + 210, s.end()}, .9), midt = Del({s.begin() + 158, s.begin() + 200}, 1); double hopp = 0; for (size_t i = 158; i < 200; ++i) hopp = std::max(hopp, std::abs(s[i + 2] - s[i])); if (hopp > verst) { verst = hopp; hvilken = navn; } Krev(hopp < 9 && midt < std::max(f, e) + 7, navn + " kommer brått"); if (hopp > 6 || midt > std::max(f, e) + 4) printf("  %-24s før %.1f, midt %.1f, etter %.1f, hopp %.1f\n", navn.c_str(), f, midt, e, hopp); };
		for (int i = 0; i < BIOMSLAG; ++i) { for (int k : {1, 4, 7}) if (const int j = (i + k) % BIOMSLAG; i != j) over(std::string(BIOMER[i]) + " til " + BIOMER[j], Land(i), Land(j)); Omgivelser n = Land(i), v = n; n.natt = 1; v.vinter = 1; over(std::string(BIOMER[i]) + " dag til natt", Land(i), n); over(std::string(BIOMER[i]) + " natt til dag", n, Land(i)); over(std::string(BIOMER[i]) + " til vinter", Land(i), v); }
		printf("  størst hopp: %.1f dB, %s\n", verst, hvilken.c_str());
	}
	printf("Hvor ofte hver lyd kommer i minuttet, i en bygd i vanlig fart\n");
	std::vector<std::vector<std::vector<float>>> lyder; std::vector<std::vector<float>> sekunder; for (int e = 0; e < int(Effekt::Antall); ++e) { lyder.emplace_back(); sekunder.emplace_back(); for (int u = 0; u < Utgaver(Effekt(e)); ++u) { lyder.back().push_back(Lydeffekt(Effekt(e), u)); sekunder.back().push_back(float(lyder.back().back().size()) / TAKT); } }
	for (const int mange : {8, 30, 100})
	{
		gard::Bygd b; b.NyDal(7); int bx = 0, by = 0; for (auto& [id, t] : b.ting) if (t.slag == gard::Slag::Baal) { bx = t.x; by = t.y; }
		for (int i = 0; int(b.folk.size()) < mange && i < 4000; ++i) b.NyFolk("F", bx - 9 + i % 19, by - 6 + i / 19 % 13);
		const gard::Jobb jobber[] = {gard::Jobb::Hogg, gard::Jobb::Gruve, gard::Jobb::Fiske, gard::Jobb::Baer, gard::Jobb::Hogg, gard::Jobb::Ingen}; for (size_t i = 0; i < b.folk.size(); ++i) b.GiJobb(b.folk[i].id, jobber[i % 6]); for (int i = 0; i < 400; ++i) b.Tikk();
		constexpr int BILDER = 60, SEK = 90, BIT = TAKT / BILDER; Lyd spor(size_t(SEK + 8) * TAKT * 2, 0.0f), bunn(spor.size(), 0.0f); Miks m(sekunder); Lytter l; Lydbilde lyd(3); std::vector<Lytter::Hendelse> h; std::map<int, int> hender, tatt, bedt;
		for (int n = 0; n < SEK * BILDER; ++n)
		{
			const double naa = double(n) / BILDER; const auto spill = [&](Effekt e, float styrke) { if (styrke <= 0) return; ++bedt[int(e)]; if (const auto v = m.Spill(e, styrke, naa); v.stemme >= 0) { ++tatt[int(e)]; const auto& d = lyder[size_t(e)][size_t(v.utgave)]; const size_t s = size_t(naa * TAKT) * 2; for (size_t i = 0; i < d.size() && s + i * 2 + 1 < spor.size(); ++i) for (size_t k = 0; k < 2; ++k) spor[s + i * 2 + k] += d[i] * std::min(1.5f, v.styrke); } };
			if (n % (BILDER / 10) == 0) b.Tikk();
			h.clear(); l.Folg(b, bx, by, 1.0 / BILDER, naa, h); for (auto& e : h) spill(e.lyd, e.styrke);
			for (const gard::Folk& f : b.folk)
			{
				const float naer = std::max(0.0f, 1.0f - float(std::hypot(f.x - bx, f.y - by)) / 14.6f); if (f.antall > hender[f.id]) spill(Effekt::Plukk, 0.5f * naer); else if (f.antall < hender[f.id] && f.plan.gjor != gard::Gjor::Arbeid) spill(Effekt::Slipp, 0.35f * naer); hender[f.id] = f.antall;
				if (f.plan.gjor == gard::Gjor::Arbeid && f.plan.begynt && std::fmod(naa * 1.7 + f.id * 0.37, 1.0) < std::fmod((naa - 1.0 / BILDER) * 1.7 + f.id * 0.37 + 1.0, 1.0)) spill(f.plan.jobb == gard::Jobb::Gruve ? Effekt::Hakke : f.plan.jobb == gard::Jobb::Fiske ? Effekt::Plask : Effekt::Hogg, 0.5f * naer);
			}
			const float vik = m.Bakgrunn(naa); lyd.Sett(l.Rundt(), 0.85f * vik, 0.65f * vik, Stykke::Dag); lyd.Fyll(bunn.data() + size_t(n * BIT) * 2, BIT);
		}
		for (auto& [e, k] : tatt) if (Vekten(Effekt(e)) == Vekt::Smaa) Krev(k * 60.0 / SEK < 125, "lyd nummer " + std::to_string(e) + " gjentar seg for ofte");
		const auto se = Styrker(spor), sb = Styrker(bunn); printf("  %3d folk: slagene %.1f / %.1f, bakgrunn og musikk %.1f / %.1f\n    ", int(b.folk.size()), Del(se, .5), Del(se, .98), Del(sb, .5), Del(sb, .98)); for (auto& [e, k] : tatt) printf("%d: %.1f (av %.1f)  ", e, k * 60.0 / SEK, bedt[e] * 60.0 / SEK); printf("\n");
	}
	printf("MIKS: %d feil\n", feil); return feil != 0;
}
