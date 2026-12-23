// Prøver dagliglivet i bygda: at folk tar seg av behovene selv, at ordrer går foran jobben, at vennskap og uvennskap oppstår av seg selv, og at alt lagres.
// g++ -std=c++20 -O2 Tester/dagligliv_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/dagligliv && /tmp/dagligliv
#include "storbygd.h"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace gard; using behov::Ordre; using Trang = behov::Slag; using person::Forhold;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static const Trang ALLE[] = {Trang::Sovn, Trang::Do, Trang::Vask, Trang::Prat, Trang::Moro};
static int Verdi(const Folk& f, Trang s) { return behov::Verdi(f.behov, s, f.sult); }
static void Sett(Folk& f, Trang s, int prosent) { f.behov.tall[int(s)] = behov::Prosent(prosent); }

// Bål, lager med mat, elv nederst og skog til høyre
static Bygd Land(int bredde = 40)
{
	Bygd g; g.Start(bredde, 20); for (int x = 0; x < bredde; ++x) g.vann[size_t(19) * bredde + x] = 1;
	g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 2, 8, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, 60);
	for (int i = 0; i < 12; ++i) g.NyTing(Slag::Tre, bredde - 8 + i % 4 * 2, 2 + i / 4 * 4);
	return g;
}
static bool Til(Bygd& g, int tikk, auto ferdig) { for (int i = 0; i < tikk; ++i) { g.Tikk(); if (ferdig()) return true; } return false; }

static void Selv()
{
	for (Trang s : ALLE)
	{
		Bygd g = Land(); const int a = g.NyFolk("Bo", 20, 10), b = g.NyFolk("Ada", 22, 10); g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 200; ++i) g.Tikk();
		Sett(*g.Finn(a), s, 8); KREV(Til(g, 1500, [&] { return Verdi(*g.Finn(a), s) >= 35; }), std::string(behov::Navn(s)) + ": gjorde ingenting med det selv"); KREV(g.Finn(a)->jobb == Jobb::Hogg, "mistet jobben av å ta en pause");
		KREV(Til(g, 1500, [&] { return g.Finn(a)->plan.gjor == Gjor::Arbeid; }), std::string(behov::Navn(s)) + ": kom ikke tilbake til arbeidet"); (void)b;
	}
	{ // uten vann, trær og bål går det også
		Bygd g; g.Start(20, 14); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, 50); const int a = g.NyFolk("Bo", 8, 8); int uhell = 0; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); for (auto& h : g.hendelser) uhell += h.slag == Hendelse::Uhell; g.hendelser.clear(); } KREV(!uhell, "noen rakk ikke fram på åpen mark"); KREV(Verdi(*g.Finn(a), Trang::Vask) < 10, "det finnes ikke noe sted å vaske seg"); }
	{ // den som ikke får sove, segner om, og våkner igjen av seg selv
		Bygd g = Land(); const int a = g.NyFolk("Bo", 20, 10); g.GiJobb(a, Jobb::Hogg); g.Finn(a)->behov.tall[int(Trang::Sovn)] = 1; for (int i = 0; i < 5; ++i) g.Tikk(); KREV(g.Finn(a)->plan.gjor == Gjor::Sov, "utmattet, men sovnet ikke"); KREV(Til(g, 1200, [&] { return g.Finn(a)->plan.gjor == Gjor::Arbeid; }), "våknet ikke igjen"); }
}

static void Langt()
{
	int prat[2]; for (int k = 0; k < 2; ++k) { Bygd g = Land(k ? 120 : 34); const int a = g.NyFolk("Bo", k ? 108 : 22, 8); g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 1500; ++i) g.Tikk(); prat[k] = Verdi(*g.Finn(a), Trang::Prat); } KREV(prat[1] < prat[0] - 3, "den som jobber langt unna, skal bli fortere ensom");
	Bygd g = Land(); const int a = g.NyFolk("Bo", 30, 8), b = g.NyFolk("Tor", 31, 9); g.GiJobb(a, Jobb::Hogg); g.GiJobb(b, Jobb::Hogg); for (int i = 0; i < 1500; ++i) g.Tikk(); KREV(Verdi(*g.Finn(a), Trang::Prat) > prat[0], "selskap på jobben skal hjelpe");
}

static void Ordrer()
{
	for (Ordre o : {Ordre::Spis, Ordre::Sov, Ordre::Do, Ordre::Vask, Ordre::Prat, Ordre::Slapp})
	{
		Bygd g = Land(); const int a = g.NyFolk("Bo", 20, 10), b = g.NyFolk("Ada", 24, 12); g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 300; ++i) g.Tikk();
		Folk& f = *g.Finn(a); const Trang s = behov::Gjelder(o); if (o == Ordre::Spis) f.sult = tall::METT / 2; else Sett(f, s, 50); const int foer = Verdi(f, s);
		KREV(g.GiOrdre(a, o, o == Ordre::Prat ? b : -1), std::string(behov::Navn(o)) + ": gikk ikke"); KREV(g.Finn(a)->plan.gjor != Gjor::Arbeid, "ordren skal gå foran jobben"); int mest = 0;
		KREV(Til(g, 1500, [&] { mest = std::max(mest, Verdi(*g.Finn(a), s)); return g.Finn(a)->ordre == Ordre::Ingen; }), std::string(behov::Navn(o)) + ": ble aldri ferdig"); KREV(mest > foer + 20, std::string(behov::Navn(o)) + ": hjalp ikke, " + std::to_string(mest));
		KREV(g.Finn(a)->jobb == Jobb::Hogg && Til(g, 1200, [&] { return g.Finn(a)->plan.gjor == Gjor::Arbeid; }), std::string(behov::Navn(o)) + ": gikk ikke tilbake til jobben");
	}
	Bygd g = Land(); const int a = g.NyFolk("Bo", 20, 10); g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 100; ++i) g.Tikk();
	KREV(!g.GiOrdre(a, Ordre::Prat) && !g.GiOrdre(a, Ordre::Prat, a) && !g.GiOrdre(a, Ordre::Gaa, -1) && !g.GiOrdre(999, Ordre::Vask) && g.Finn(a)->ordre == Ordre::Ingen, "det som ikke går, skal gi nei med en gang");
	KREV(g.GiOrdre(a, Ordre::Gaa, 5 * g.B + 12), "gå hit: gikk ikke"); KREV(Til(g, 500, [&] { return g.Finn(a)->x == 12 && g.Finn(a)->y == 5; }), "gå hit: kom ikke fram"); KREV(Til(g, 600, [&] { return g.Finn(a)->plan.gjor == Gjor::Arbeid; }) && g.Finn(a)->jobb == Jobb::Hogg, "gå hit: mistet jobben");
	KREV(g.GiOrdre(a, Ordre::Arbeid), "arbeid videre: gikk ikke"); for (Trang s : {Trang::Vask, Trang::Prat, Trang::Moro}) Sett(*g.Finn(a), s, 5); bool pause = false; for (int i = 0; i < 1200; ++i) { g.Tikk(); pause |= g.Finn(a)->plan.gjor == Gjor::Dekk && g.Finn(a)->plan.behov != int(Trang::Do); } KREV(!pause, "den som er bedt om å arbeide videre, tok pause");
	KREV(g.GiOrdre(a, Ordre::Ingen) && Til(g, 800, [&] { return g.Finn(a)->plan.gjor == Gjor::Dekk; }), "etter at ordren er tatt tilbake, skal behovene dekkes igjen");
	g.tikk = g.tikk / DOGN * DOGN + NATT + 20; for (int i = 0; i < 300; ++i) g.Tikk(); KREV(g.Finn(a)->plan.gjor == Gjor::Sov, "sover ikke om natten"); KREV(g.GiOrdre(a, Ordre::Vask) && Til(g, 550, [&] { return g.Finn(a)->ordre == Ordre::Ingen; }), "en ordre skal også virke om natten"); KREV(Til(g, 60, [&] { return g.Finn(a)->plan.gjor == Gjor::Sov; }), "la seg ikke igjen");
	KREV(!g.GiOrdre(a, Ordre::Arbeid), "ingen skal jobbe hele natten"); KREV(g.GiJobb(a, Jobb::Bygg) && g.Finn(a)->ordre == Ordre::Ingen, "en ny jobb skal ta over for ordren");
}

static void Venner()
{
	Bygd g = storbygd::Verden(144, 102, 144, 102, 14); int slag[32] = {}; std::string midt, slutt; int uhell = 0; const int DAGER = 9;
	for (int i = 0; i < DAGER * DOGN; ++i)
	{
		g.Tikk(); for (auto& h : g.hendelser) { ++slag[h.slag]; uhell += h.slag == Hendelse::Uhell; if (h.slag >= Hendelse::Venner && h.slag <= Hendelse::Krangel) KREV(h.med >= 0 && !h.medNavn.empty() && h.med != h.folk, "en hendelse mellom to mangler den andre"); } g.hendelser.clear();
		if (g.tikk % 977 == 0) { Bygd k; const std::string s = g.Lagre(); KREV(k.Last(s) && k.Lagre() == s, "lagringen endret noe"); }
		if (i == (DAGER - 1) * DOGN + 1234) midt = g.Lagre();
	}
	slutt = g.Lagre(); Bygd k; KREV(k.Last(midt), "kunne ikke lastes"); while (k.tikk < g.tikk) k.Tikk(); k.hendelser.clear(); KREV(k.Lagre() == slutt, "gikk annerledes etter lasting");
	int venner = 0, uvenner = 0; for (auto& f : g.folk) { venner += person::Venner(f.person); uvenner += person::Uvenner(f.person); for (Trang s : {Trang::Sovn, Trang::Vask, Trang::Prat, Trang::Moro}) KREV(Verdi(f, s) >= 15, f.navn + " har det ikke bra: " + behov::Navn(s) + " " + std::to_string(Verdi(f, s))); KREV(!g.Grunner(f).empty(), "ingen grunner til humøret"); }
	KREV(venner >= 8, "for få vennskap, " + std::to_string(venner)); KREV(uvenner >= 1, "ingen uvenner"); KREV(uvenner < venner, "flere uvenner enn venner"); KREV(slag[Hendelse::Venner] && slag[Hendelse::Uvenner], "vennskap og uvennskap skal meldes"); KREV(uhell <= DAGER, "for mange uhell, " + std::to_string(uhell));
	printf("  %d dager med %zu folk: %d vennskap, %d uvennskap, %d krangler, %d uhell\n", DAGER, g.folk.size(), slag[Hendelse::Venner], slag[Hendelse::Uvenner], slag[Hendelse::Krangel], uhell);
}

static void Unna()
{
	for (int k = 0; k < 2; ++k)
	{
		Bygd g = Land(); const int a = g.NyFolk("Bo", 10, 12), b = g.NyFolk("Ada", 12, 12);
		if (k) KREV(g.HoldUnna(a, b, true) && g.Finn(b)->unna.count(a), "å holde seg unna gjelder begge"); else { person::Endre(g.Finn(a)->person, b, "Ada", -60, person::Aarsak::Svik, 1); person::Endre(g.Finn(b)->person, a, "Bo", -60, person::Aarsak::Svik, 1); }
		bool prat = false; for (int i = 0; i < NATT; ++i) { g.Tikk(); prat |= !g.Finn(a)->pratet.empty(); } KREV(!prat, k ? "pratet selv om de er bedt om å holde seg unna" : "uvenner gikk bort til hverandre");
		KREV(g.GiOrdre(a, Ordre::Prat, b) || g.Natt(), "spilleren kan likevel be dem snakke sammen"); if (k) KREV(g.HoldUnna(a, b, false) && g.Finn(a)->unna.empty(), "kunne ikke tas tilbake");
	}
	Bygd g; KREV(!g.HoldUnna(1, 2, true), "ukjente folk");
}

static void Gammel()
{
	for (int n = 2; n <= 9; ++n) { std::ifstream i("Tester/lagringer/GARD" + std::to_string(n) + ".txt"); std::stringstream s; s << i.rdbuf(); Bygd g; if (!i) continue; KREV(g.Last(s.str()), "gammel bygd kunne ikke lastes"); for (auto& f : g.folk) for (Trang t : ALLE) KREV(Verdi(f, t) >= 55, "folk i en gammel bygd skal starte med det bra"); }
}

static void Helse() // den som får mat hver gang, blir friskere og ikke sykere
{
	Bygd g = Land(); for (int i = 0; i < 4; ++i) { g.NyFolk("Bo", 18 + i, 10); g.folk.back().person.helse = 60; }
	for (int i = 0; i < 6 * DOGN; ++i) g.Tikk();
	for (auto& f : g.folk) KREV(f.person.helse >= 85, "mett, men helsen er bare " + std::to_string(f.person.helse));
}

int main()
{
	Selv(); Langt(); Ordrer(); Unna(); Gammel(); Helse(); Venner();
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) { Bygd::Deler = k; Venner(); } else KREV(false, "fant ikke folk.txt. Kjør fra prosjektroten");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
