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

// Personligheten skal merkes i arbeidet, og vanene skal ikke koste varer
static long long Finnes(const Bygd& g, int v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.vare == v) n += f.antall; return n; }
static void Regnskap(const Bygd& g, const char* hvor) { for (int v = 0; v < VARER; ++v) KREV(Finnes(g, v) == g.laget[v] - g.brukt[v], std::string(hvor) + ": varer ble borte eller doblet"); }
static Folk& Blank(Bygd& g, int id) { Folk& f = *g.Finn(id); f.person = person::Person(); Bygd::Vis(f); return f; }

static void Vaner()
{
	{ // den som kan mer, blir fortere ferdig, og øvelse gjør en flinkere
		long long ved[2]; for (int k = 0; k < 2; ++k) { Bygd g = Land(); const int a = g.NyFolk("Bo", 28, 6); Folk& f = Blank(g, a); if (k) { f.person.ferdighet[1] = f.person.topp[1] = 8000; Bygd::Vis(f); } g.GiJobb(a, Jobb::Hogg); const int foer = f.person.ferdighet[1]; const long long v = g.laget[VED]; for (int i = 0; i < 3000; ++i) g.Tikk(); ved[k] = g.laget[VED] - v; KREV(g.Finn(a)->person.ferdighet[1] > foer, "ble ikke flinkere"); KREV(g.Finn(a)->evne[1] == 100 + g.Finn(a)->person.ferdighet[1] / 100, "evne skal vise ferdigheten"); }
		KREV(ved[1] > ved[0], "den flinke hogde ikke mer, " + std::to_string(ved[1]) + " mot " + std::to_string(ved[0]));
	}
	{ // et skjult talent oppdages én gang
		Bygd g = Land(); const int a = g.NyFolk("Bo", 28, 6); Folk& f = Blank(g, a); f.person.talent = int(Jobb::Hogg); f.person.ferdighet[1] = f.person.topp[1] = person::TALENT_VISES - 40; g.GiJobb(a, Jobb::Hogg); int n = 0; for (int i = 0; i < 3000; ++i) { g.Tikk(); for (auto& h : g.hendelser) if (h.slag == Hendelse::Talent) { ++n; KREV(h.fag == int(Jobb::Hogg) && h.folk == a, "talent: feil hendelse"); } g.hendelser.clear(); } KREV(n == 1 && g.Finn(a)->person.talentKjent, "talentet skal oppdages én gang, " + std::to_string(n));
	}
	{ // den som alltid kommer for sent, står opp sist og legger seg sist
		Bygd g = Land(); const int a = g.NyFolk("Bo", 20, 10), b = g.NyFolk("Ada", 22, 10); Blank(g, a).person.saertrekk = person::Saer::Sein; Blank(g, b); int opp[2] = {}, ned[2] = {}; const int id[2] = {a, b};
		for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); const int k = g.tikk % DOGN; for (int j = 0; j < 2; ++j) { const bool sover = g.Finn(id[j])->plan.gjor == Gjor::Sov; if (g.tikk >= NATT && !ned[j] && sover && k >= NATT) ned[j] = k; if (g.tikk > DOGN && !opp[j] && !sover) opp[j] = k + 1; } }
		KREV(opp[0] >= person::TIME && opp[1] < person::TIME / 2, "den seine skal stå opp senere, " + std::to_string(opp[0]) + " mot " + std::to_string(opp[1])); KREV(ned[0] >= NATT + person::TIME && ned[1] < NATT + person::TIME, "den seine skal legge seg senere, " + std::to_string(ned[0]) + " mot " + std::to_string(ned[1]));
	}
	{ // den gavmilde gir bort måltidet sitt, og det føres én gang
		Bygd g = Land(); const int a = g.NyFolk("Bo", 4, 11), b = g.NyFolk("Ada", 6, 11), c = g.NyFolk("Ned", 5, 11); Blank(g, a).person.saertrekk = person::Saer::Gavmild; Blank(g, b); Blank(g, c); person::Endre(g.Finn(c)->person, a, "Bo", 60, person::Aarsak::Ingen, 1); g.Finn(b)->sult = 100; g.Finn(b)->plan.gjor = Gjor::Sov; g.Finn(b)->plan.igjen = 2; Sett(*g.Finn(b), Trang::Sovn, 5); g.Finn(a)->sult = tall::SULT_SPISER - 100; const long long spist = g.brukt[KAAL]; int delte = 0;
		for (int i = 0; i < 400 && !delte; ++i) { g.Tikk(); for (auto& h : g.hendelser) if (h.slag == Hendelse::Delte) { ++delte; KREV(h.folk == a && h.med == b, "delte: feil folk"); } g.hendelser.clear(); }
		KREV(delte == 1 && g.brukt[KAAL] == spist + 1 && g.Finn(b)->sult > tall::MAALTID - 200, "den som sulter, skal få måltidet"); KREV(g.Finn(b)->person.kjente.count(a) && g.Finn(b)->person.kjente.at(a).tall > 0, "den som fikk mat, husker det"); KREV(g.Finn(c)->person.deler, "en venn som så det, lærer å dele"); Regnskap(g, "deling");
	}
	{ // den rotete slipper noe ved døra, og alt står fortsatt i regnskapet
		Bygd g = Land(); const int a = g.NyFolk("Bo", 28, 6); Blank(g, a).person.saertrekk = person::Saer::Rotete; g.GiJobb(a, Jobb::Hogg); bool haug = false; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); haug |= !g.Alle(Slag::Haug).empty(); if (i % 50 == 0) Regnskap(g, "rot"); } KREV(haug, "den rotete la alt på plass");
	}
	{ // treet spilleren peker på, hogges også når lageret er fullt
		Bygd g = Land(); g.GiVarer(g.Alle(Slag::Lager)[0], VED, Bygd::Rom() - g.Antall(VED)); const int a = g.NyFolk("Bo", 20, 10), tre = g.Alle(Slag::Baal).empty() ? -1 : g.Paa(g.B - 8, 2)->id; g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 600; ++i) g.Tikk(); KREV(g.ting.at(tre).slag == Slag::Tre, "fullt lager: skal ikke hogge på egen hånd");
		KREV(g.GiOppgave(a, g.B - 8, 2) && Til(g, 900, [&] { return !g.ting.count(tre) || g.ting.at(tre).slag != Slag::Tre; }), "fullt lager: treet man peker på, skal hogges"); const long long v = g.laget[VED]; for (int i = 0; i < 1500; ++i) g.Tikk(); KREV(g.laget[VED] == v, "fullt lager: bare det ene treet"); Regnskap(g, "fullt lager");
	}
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
	Selv(); Langt(); Ordrer(); Unna(); Vaner(); Gammel(); Helse(); Venner();
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) { Bygd::Deler = k; Venner(); } else KREV(false, "fant ikke folk.txt. Kjør fra prosjektroten");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
