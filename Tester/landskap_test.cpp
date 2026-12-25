// Prøver lyden av landskapet: hva SeOmland finner i en ekte verden, og at hvert lag er lavt, mykt og billig. Med en mappe som argument skrives en lydtur å høre på (WAV).
//   g++ -std=c++20 -O2 -pthread Tester/landskap_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/landskap && /tmp/landskap [mappe]
#define _CRT_SECURE_NO_WARNINGS // fopen i Visual Studio
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Kart.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include "../Source/Gardsspill/Kjerne/Villfare.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
using namespace klang;
static int feil = 0;
static void Krev(bool b, const std::string& s) { if (!b) { ++feil; printf("  FEIL: %s\n", s.c_str()); } }
using Lyd = std::vector<float>;
static float Topp(const Lyd& d) { float t = 0; for (float v : d) t = std::isfinite(v) ? std::max(t, std::abs(v)) : 1e9f; return t; }
static double Snitt(const Lyd& d, size_t fra = 0, size_t til = 0) { if (!til) til = d.size(); double s = 0; for (size_t i = fra; i < til; ++i) s += double(d[i]) * d[i]; return std::sqrt(s / double(std::max<size_t>(1, til - fra))); }
static double Db(double x) { return 20 * std::log10(x + 1e-9); }
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Prove { const char* navn; float Omland::* lag; float natt, vinter; bool alltid; }; // alltid: skal høres hele tiden, ikke bare av og til
static const Prove PROVER[] = {{"hav", &Omland::hav, 0, 0, true}, {"stryk", &Omland::stryk, 0, 0, true}, {"innsjø", &Omland::sjo, 0, 0, false}, {"dyp skog", &Omland::dyp, 0, 0, true}, {"fjell", &Omland::tinde, 0, 0, false}, {"tørt land", &Omland::sand, 0, 0, true}, {"eng om våren", &Omland::eng, 0, 0, false}, {"ovner", &Omland::ovn, 1, 1, true}};

// de fire landene langt borte
struct Fjern { const char* navn; float Fjernland::* land; float natt; bool alltid; };
static const Fjern FJERNE[] = {{"ørkenen", &Fjernland::orken, 0, false}, {"regnskogen", &Fjernland::regnskog, 0, true}, {"regnskog, natt", &Fjernland::regnskog, 1, true}, {"kildelandet", &Fjernland::kilder, 0, true}, {"saltsletta", &Fjernland::salt, 0, false}};

static Lyd Spill(Landskapslyd& l, double sekunder) { Lyd d(size_t(sekunder * TAKT) * 2); for (size_t i = 0; i < d.size(); i += 2) l.Neste(d[i], d[i + 1]); return d; }

static void Lagene()
{
	{ Landskapslyd l(3); l.Sett({}, 0, 0, 0); Krev(Topp(Spill(l, 5)) == 0.0f, "ingenting rundt, men noe høres"); }
	const auto prov = [](const std::string& navn, const Omland& o, float natt, float vinter, bool alltid)
	{
		Landskapslyd l(5); l.Sett(o, natt, vinter, 0); const Lyd inn = Spill(l, 2), d = Spill(l, 60);
		printf("  %-15s topp %.3f, snitt %.1f dB\n", navn.c_str(), Topp(d), Db(Snitt(d))); Krev(Topp(d) > 0.004f, navn + " høres ikke"); Krev(Topp(d) < 0.15f && Db(Snitt(d)) < -36.0, navn + " er for høy");
		Krev(Topp(Lyd(inn.begin(), inn.begin() + TAKT / 10)) < 0.35f * Topp(d), navn + " kommer brått");
		if (alltid) for (size_t s = 0; s + size_t(TAKT) * 4 <= d.size(); s += size_t(TAKT) * 4) Krev(Snitt(d, s, s + size_t(TAKT) * 4) > 0.0002, navn + " faller ut");
		// glir bort når kameraet flytter seg, og blir helt stille
		l.Sett({}, natt, vinter, 0); const Lyd ut = Spill(l, 20); Krev(Topp(Lyd(ut.end() - TAKT, ut.end())) == 0.0f, navn + " blir hengende igjen");
	};
	for (const Prove& p : PROVER) { Omland o; o.*p.lag = 1.0f; prov(p.navn, o, p.natt, p.vinter, p.alltid); }
	for (const Fjern& p : FJERNE) { Omland o; o.fjernt.*p.land = 1.0f; prov(p.navn, o, p.natt, 0, p.alltid); }
	// geysiren: rumler svakt, bruser, og dør ut om spillet står stille midt i utbruddet
	{
		const auto trykk = [](Landskapslyd& l, float p, double s) { Omland o; o.fjernt.geysir = p; o.fjernt.geysirSide = 0.6f; l.Sett(o, 0, 0, 0); return Spill(l, s); };
		Landskapslyd l(5); const Lyd rumler = trykk(l, 0.35f, 5), sprut = trykk(l, 1, 6), ut = trykk(l, 0, 12); const double r = Db(Snitt(rumler, rumler.size() / 2)), p = Db(Snitt(sprut, sprut.size() / 2)); printf("  geysiren: rumler %.1f dB, spruter %.1f dB, topp %.3f\n", r, p, Topp(sprut));
		Krev(r > -62 && r < p - 6 && p < -36 && Topp(sprut) < 0.15f, "geysiren er for svak eller for høy"); Krev(Topp(Lyd(ut.end() - TAKT, ut.end())) == 0.0f, "geysiren blir hengende igjen"); Landskapslyd m(5); Krev(Snitt(trykk(m, 1, 40), size_t(TAKT) * 2 * 30) < 0.0003, "geysiren bruser mens spillet står stille");
	}
	// sandstormen: sanden visler tydelig mer i ørkenen, og ikke andre steder
	{ const auto sand = [](float orken, float uvaer) { Omland o; o.sand = 1; o.fjernt.orken = orken; Landskapslyd l(9); l.Sett(o, 0, 0, uvaer); Spill(l, 4); return Db(Snitt(Spill(l, 30))); }; const double foer = sand(1, 0), storm = sand(1, 1); printf("  sanden: %.1f dB til vanlig, %.1f dB i sandstorm\n", foer, storm); Krev(storm > foer + 5 && storm < -36, "sandstormen mangler sand, eller er for høy"); Krev(std::abs(sand(0, 1) - sand(0, 0)) < 0.5, "det fyker sand uten ørken"); }
	const auto snitt = [](float Omland::* lag, float natt, float vinter, float uvaer) { Omland o; o.*lag = 1; Landskapslyd l(9); l.Sett(o, natt, vinter, uvaer); Spill(l, 4); return Snitt(Spill(l, 30)); };
	Krev(snitt(&Omland::ovn, 0, 1, 0) == 0.0, "ovnene høres om dagen"); Krev(snitt(&Omland::eng, 1, 0, 0) == 0.0, "lerka synger om natten"); Krev(snitt(&Omland::eng, 0, 0, 1) == 0.0, "lerka synger i uvær"); Krev(snitt(&Omland::sjo, 0, 1, 0) < 0.3 * snitt(&Omland::sjo, 0, 0, 0), "innsjøen klukker under isen");
	{ Omland o; o.stryk = 1; o.strykSide = 0.8f; Landskapslyd l(4); l.Sett(o, 0, 0, 0); Spill(l, 6); const Lyd d = Spill(l, 5); double v = 0, h = 0; for (size_t i = 0; i < d.size(); i += 2) { v += d[i] * d[i]; h += d[i + 1] * d[i + 1]; } Krev(h > 2.0 * v, "stryket til høyre høres ikke fra høyre"); }
}

// Bytter sted så brått som mulig, og hører etter knepp i hele naturlyden: det største hoppet fra én prøve til den neste
static void Myke()
{
	Omgivelser hav, skog; hav.biom[int(gard::Biom::Kyst)] = 1; hav.vann = hav.land.hav = 1; hav.land.havSide = -0.8f; skog.biom[int(gard::Biom::Kjempe)] = 1; skog.skog = skog.land.dyp = 1; skog.land.stryk = 1; skog.vann = 0.5f; skog.land.elvSide = 0.8f;
	const auto hopp = [](const Omgivelser& a, const Omgivelser& b) { Lydbilde l(6); float mest = 0, fv = 0, fh = 0; Lyd d(size_t(TAKT) * 2); for (int s = 0; s < 40; ++s) { l.Sett(s % 2 ? a : b, 0.85f, 0, Stykke::Dag); l.Fyll(d.data(), TAKT); for (size_t i = 0; i < d.size(); i += 2) { mest = std::max({mest, std::abs(d[i] - fv), std::abs(d[i + 1] - fh)}); fv = d[i]; fh = d[i + 1]; } } return mest; };
	const float rolig = std::max(hopp(hav, hav), hopp(skog, skog)), bytte = hopp(hav, skog); printf("  største sprang: %.4f når kameraet står, %.4f når det hopper hvert sekund\n", rolig, bytte); Krev(bytte < 1.25f * rolig, "det knepper når stedet skifter");
}

// Tre ganger tre felt av det ekte landet rundt midt, lagt inn på et kart der alt er kjent. Trærne blir de som sto i startområdet
static gard::Bygd Land(uint32_t fro, int midt)
{
	using namespace gard; Bygd g; g.NyVerden(fro); if (!midt) return g; const Kart start = LagKart(fro);
	for (int fy = 0; fy < 3; ++fy) for (int fx = 0; fx < 3; ++fx) { const Felt f = LagFelt(start, midt + fx, fy - 1); for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) { const size_t n = size_t(y) * FELTB + x, r = size_t(fy * FELTH + y) * g.B + fx * FELTB + x; g.biom[r] = f.biom[n]; g.vann[r] = f.vann[n]; g.vad[r] = f.vad[n]; } }
	return g;
}

static void Verden(const std::string& mappe)
{
	Omland mest; struct Sted { double x = -1, y = -1; } best[8]; const float Omland::* felt[8] = {&Omland::hav, &Omland::elv, &Omland::stryk, &Omland::sjo, &Omland::dyp, &Omland::tinde, &Omland::sand, &Omland::eng}; float topp[8] = {}; const char* navn[8] = {"hav", "elv", "stryk", "innsjø", "dyp skog", "fjell", "tørt land", "eng"}; std::pair<uint32_t, int> hvor[8]; int leste = 0; double ms = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro) for (int midt : {0, 4, 9, 14, -10, -16})
	{
		const gard::Bygd g = Land(fro, midt); const std::string foer = g.Lagre(); const double t0 = Naa();
		for (int y = 4; y < g.H; y += 9) for (int x = 4; x < g.B; x += 9)
		{
			const Omland o = SeOmland(g, x, y); ++leste; for (float v : {o.hav, o.elv, o.stryk, o.sjo, o.dyp, o.tinde, o.sand, o.eng, o.ovn}) Krev(v >= 0 && v <= 1, "tall utenfor 0 til 1"); for (float v : {o.havSide, o.elvSide, o.strykSide, o.ovnSide}) Krev(v >= -1 && v <= 1, "siden er utenfor -1 til 1");
			for (int i = 0; i < 8; ++i) if (o.*felt[i] > topp[i]) { topp[i] = o.*felt[i]; best[i] = {double(x), double(y)}; hvor[i] = {fro, midt}; }
		}
		ms += Naa() - t0; Krev(g.Lagre() == foer, "SeOmland endret bygda");
	}
	for (int i = 0; i < 8; ++i) { printf("  %-10s %.2f i verden %u, %d felt unna, ved %.0f, %.0f\n", navn[i], double(topp[i]), hvor[i].first, hvor[i].second, best[i].x, best[i].y); Krev(topp[i] > 0.4f, std::string(navn[i]) + " finnes ikke i noen verden"); }
	printf("  å se seg rundt tar %.3f ms, fire ganger i sekundet\n", ms / leste); Krev(ms / leste < 2.0, "å se seg rundt tar for lang tid");
	{ gard::Bygd g; g.NyVerden(3, 8); const Omland o = SeOmland(g, 3, 3); Krev(!g.Kjent(3, 3) && o.hav + o.elv + o.stryk + o.sjo + o.dyp + o.tinde + o.sand + o.eng == 0.0f, "ukjent land høres"); }
	// en ekte geysir: lyden følger den når kameraet er ved den, og høres aldri langt unna
	{
		using namespace gard; Bygd g; g.NyDal(4); const uint32_t fro = g.Startkart() ? g.Startkart()->fro : 0; const Kart::Punkt h = g.Starthjorne(); int gx = -1, gy = -1; for (const auto& [id, t] : g.ting) if (t.slag == Slag::Baal) { gx = t.x; gy = t.y; }
		for (int y = gy - 12; y <= gy + 12 && gy > 0; ++y) for (int x = gx - 12; x <= gx + 12; ++x) if (g.Kjent(x, y) && !g.Vann(x, y)) if (const Ting* t = g.Paa(x, y); !t && villfare::Steinen(fro, x - h.x, y - h.y) == villfare::Kildestein::Geysir) { g.NyTing(Slag::Berg, x, y, 1, 1); g.biom[size_t(y) * g.B + x] = uint8_t(Biom::Kilder); gx = x; gy = y; y = 1 << 20; break; }
		Krev(SeOmland(g, gx, gy).fjernt.kilder > 0.9f, "fant ikke plass til en geysir"); int sprut = 0, rumlet = 0; for (int i = 0; i < 3000; ++i, ++g.tikk) { const float p = SeOmland(g, gx + 0.5, gy + 0.5).fjernt.geysir; Krev(p >= 0 && p <= 1, "rart trykk"); if (p > 0.0f && p <= 0.36f) ++rumlet; if (p > 0.9f) ++sprut; const auto n = villfare::Geysiren(fro, gx - h.x, gy - h.y, g.tikk); Krev(n == villfare::Geysir::Rolig ? p == 0.0f : n == villfare::Geysir::Rumler ? p > 0.0f && p < 0.4f : p > 0.0f, "lyden følger ikke geysiren"); if (i % 50 == 0) Krev(SeOmland(g, gx + 25, gy).fjernt.geysir == 0.0f, "geysiren høres langt borte"); }
		Krev(sprut > 60 && rumlet > 60, "geysiren spruter aldri");
	}
	// et hus som fyrer om vinteren
	{
		gard::Bygd g; g.NyDal(4); const gard::Folk& f = g.folk.front(); const int id = g.NyTing(gard::Slag::Hus, f.x, f.y, 2, 2); const double x = f.x + 1.0, y = f.y + 1.0;
		g.ting.at(id).varme = 100; Krev(g.Tid() != gard::Aarstid::Vinter && SeOmland(g, x, y).ovn == 0.0f, "ovnene høres utenom vinteren"); while (g.Tid() != gard::Aarstid::Vinter) g.tikk += gard::DOGN;
		Krev(SeOmland(g, x, y).ovn > 0.9f, "huset som fyrer, høres ikke"); const Omland o = SeOmland(g, x - 8, y); Krev(o.ovn > 0.0f && o.ovn < 0.5f && o.ovnSide > 0.3f, "avstand og side til huset er feil"); Krev(SeOmland(g, x + 25, y).ovn == 0.0f, "huset høres langt unna"); g.ting.at(id).varme = 0; Krev(SeOmland(g, x, y).ovn == 0.0f, "et kaldt hus knitrer");
	}
	if (mappe.empty()) return;
	// en tur innom alle stedene, fem til ti sekunder på hvert
	Lydbilde l(8); Lyd alt; for (int i = 0; i < 8; ++i) { const gard::Bygd g = Land(hvor[i].first, hvor[i].second); Lytter lytt; std::vector<Lytter::Hendelse> h; lytt.Folg(g, best[i].x, best[i].y, 0.3, 0, h); l.Sett(lytt.Rundt(), 0.85f, 0, Stykke::Dag); Lyd d(size_t(TAKT) * 2 * 12); l.Fyll(d.data(), TAKT * 12); alt.insert(alt.end(), d.begin(), d.end()); }
	{ Omgivelser o; o.natt = o.vinter = 1; o.land.ovn = 1; l.Sett(o, 0.85f, 0, Stykke::Natt); Lyd d(size_t(TAKT) * 2 * 14); l.Fyll(d.data(), TAKT * 14); alt.insert(alt.end(), d.begin(), d.end()); }
	FILE* f = fopen((mappe + "/landskapstur.wav").c_str(), "wb"); if (!f) { Krev(false, "kan ikke skrive"); return; }
	const auto u4 = [&](uint32_t v) { fwrite(&v, 4, 1, f); }; const uint32_t n = uint32_t(alt.size() * 2), hode[] = {0x00020001u, uint32_t(TAKT), uint32_t(TAKT * 4), 0x00100004u}; fwrite("RIFF", 1, 4, f); u4(36 + n); fwrite("WAVEfmt ", 1, 8, f); u4(16); for (uint32_t v : hode) u4(v); fwrite("data", 1, 4, f); u4(n);
	for (float v : alt) { const int16_t s = int16_t(std::clamp(v, -1.0f, 1.0f) * 32000.0f); fwrite(&s, 2, 1, f); } fclose(f);
}

// Alt på en gang, som aldri skjer i spillet
static void Fart()
{
	Omland o; for (const Prove& p : PROVER) o.*p.lag = 1; for (const Fjern& p : FJERNE) o.fjernt.*p.land = 1; Landskapslyd l(2); l.Sett(o, 0.5f, 0.5f, 0); Spill(l, 2); double best = 1e9; for (int i = 0; i < 5; ++i) { const double t0 = Naa(); Spill(l, 4); best = std::min(best, (Naa() - t0) / 240.0); }
	printf("  alle lagene på en gang: %.3f ms per 1/60 sekund, %d byte\n", best, int(sizeof(Landskapslyd))); Krev(best < 1.0, "lagene koster for mye"); Krev(sizeof(Landskapslyd) < 1024, "lagene bruker for mye minne");
}

int main(int antall, char** ord)
{
	Lagene(); Myke(); Verden(antall > 1 ? ord[1] : ""); Fart(); printf("LANDSKAP: %d feil\n", feil); return feil ? 1 : 0;
}
