// Prøver landet som vokser: tåke, utforsking, nye felt og lagring. Se Land.cpp.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Regner ut fra tingene hva som er stengt. Deler ingen kode med reglene
static void Rutene(const Bygd& g, const std::string& hvor)
{
	std::vector<uint8_t> stengt(g.vann.begin(), g.vann.end()); for (auto& [id, t] : g.ting) if (t.slag == Slag::Tre || t.slag == Slag::Berg || t.slag == Slag::Sted || t.slag == Slag::Hus || t.slag == Slag::Baal || t.slag == Slag::Sankerhytte || t.slag == Slag::Skogvokterhytte || t.slag == Slag::Plante) for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) stengt[size_t(y) * g.B + x] = 1;
	int galt = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) galt += g.Fri(x, y) != (g.Kjent(x, y) && !stengt[size_t(y) * g.B + x]);
	KREV(galt == 0, hvor + ": " + std::to_string(galt) + " ruter er ikke oppdatert");
}

static void Regnskap(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.vare == v) n += f.antall; KREV(n == g.laget[v] - g.brukt[v], hvor + ": varer er borte eller doblet"); }
}

static size_t Kjente(const Bygd& g) { size_t n = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) n += g.Kjent(x, y); return n; }

// En bygd der to utforsker og spilleren peker litt rundt i tåken
static void Verden(uint32_t fro)
{
	const std::string hvor = "land " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); KREV(g.Vokser() && g.B == 41 * FELTB && g.H == 41 * FELTH, hvor + ": feil ramme");
	const Ting* baal = nullptr; for (auto& [id, t] : g.ting) if (t.slag == Slag::Baal) baal = &t;
	const int bx = baal->x, by = baal->y; uint32_t rng = fro * 7717u + 3; const auto slump = [&](int n) { rng = rng * 1664525u + 1013904223u; return int((rng >> 9) % uint32_t(n)); };
	KREV(g.Kjent(bx, by) && g.Kjent(bx + 24, by) && !g.Kjent(bx + 25, by) && !g.Kjent(bx, by - 25), hvor + ": feil land er kjent den første dagen"); KREV(g.JobbPaa(bx + 40, by) == Jobb::Utforsk && g.Hindring(Slag::Aaker, bx + 40, by) == Byggfeil::Opptatt, hvor + ": i tåken kan man bare utforske");
	{ // startområdet er det samme som på det faste kartet
		Bygd s; s.NyVerden(fro); int ulikt = 0; const int ox = 19 * FELTB, oy = 19 * FELTH; for (int y = 0; y < s.H; ++y) for (int x = 0; x < s.B; ++x) { const size_t a = size_t(y) * s.B + x, b = size_t(y + oy) * g.B + x + ox; const Ting *p = s.Paa(x, y), *q = g.Paa(x + ox, y + oy); ulikt += s.vann[a] != g.vann[b] || s.vad[a] != g.vad[b] || s.biom[a] != g.biom[b] || !p != !q || (p && p->slag != q->slag); } KREV(ulikt == 0, hvor + ": startområdet er ikke som på det faste kartet"); }
	g.GiJobb(g.folk[0].id, Jobb::Utforsk); g.GiJobb(g.folk[1].id, Jobb::Utforsk); g.GiJobb(g.folk[2].id, Jobb::Dyrk); g.GiJobb(g.folk[3].id, Jobb::Fiske); for (int i = 0; i < 3; ++i) g.Bygg(Slag::Aaker, bx - 3 + i, by + 5);
	Bygd to; bool harTo = false; std::vector<uint8_t> sett(size_t(g.B) * g.H, 0); uint32_t biomer = 0; for (int y = by - 24; y <= by + 24; ++y) for (int x = bx - 24; x <= bx + 24; ++x) if (g.Kjent(x, y)) biomer |= 1u << int(g.BiomPaa(x, y));
	size_t foer = Kjente(g); int ute = 0, beskjed[2] = {}; // dagen de sist fikk en ny oppgave. Da kan de være langt borte
	for (int t = 1; t <= 5 * DOGN; ++t)
	{
		g.Tikk(); if (harTo) to.Tikk();
		for (const Folk& f : g.folk) KREV(g.Kjent(f.x, f.y) && g.Kjent(f.tx, f.ty), hvor + ": " + f.navn + " står i ukjent land");
		for (const Hendelse& h : g.hendelser) if (h.slag == Hendelse::Land) { KREV(h.biom >= 0 && h.biom < ALLE_BIOMER && !(biomer >> h.biom & 1) && int(g.BiomPaa(h.x, h.y)) == h.biom && g.Kjent(h.x, h.y) && g.Finn(h.folk), hvor + ": feil melding om nytt land"); biomer |= 1u << h.biom; }
		g.hendelser.clear(); to.hendelser.clear();
		if (g.tikk % DOGN == NATT + 60) for (int i = 0; i < 2; ++i) { const Folk& f = g.folk[size_t(i)]; ute += f.jobb == Jobb::Utforsk && beskjed[i] != g.Dag() && std::max(std::abs(f.x - bx), std::abs(f.y - by)) > 14; }
		if (t % 700 == 0) { const int hvem = slump(2); beskjed[hvem] = g.Dag(); Folk& f = g.folk[size_t(hvem)]; const int a = bx - 90 + slump(181), b = by - 70 + slump(141); g.GiOppgave(f.id, a, b); if (harTo) to.GiOppgave(f.id, a, b); }
		if (t % 1300 == 0) { Rutene(g, hvor); Regnskap(g, hvor); const size_t n = Kjente(g); KREV(n >= foer, hvor + ": kjent land ble ukjent"); foer = n; }
		if (t == 2 * DOGN + 333) { const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s && to.vann == g.vann && to.vad == g.vad && to.biom == g.biom, hvor + ": lagringen endret bygda"); harTo = true; }
	}
	KREV(harTo && to.Lagre() == g.Lagre(), hvor + ": en lastet bygd spiller annerledes enn den som ikke ble lagret"); KREV(foer > 6000, hvor + ": utforsket bare " + std::to_string(foer) + " ruter"); KREV(ute == 0, hvor + ": var ute " + std::to_string(ute) + " ganger etter mørkets frembrudd");
	for (int i = 0; i < ALLE_BIOMER; ++i) { bool finnes = false; for (int y = 0; y < g.H && !finnes; ++y) for (int x = 0; x < g.B && !finnes; ++x) finnes = g.Kjent(x, y) && int(g.BiomPaa(x, y)) == i; KREV(finnes == bool(biomer >> i & 1), hvor + ": biom " + std::to_string(i) + " ble ikke meldt riktig"); }
}

// I et lite land når folk det meste de rekker på en dagstur. Når alt er sett, skal de si det og ikke bli stående og lete
static void Ferdig(uint32_t fro)
{
	const std::string hvor = "lite land " + std::to_string(fro); Bygd g; g.NyVerden(fro, 5); for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Utforsk);
	for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { for (int i = 0; i < 3; ++i) g.GiVarer(id, KAAL, 40); break; }
	for (int d = 0; d < 9; ++d) { for (int t = 0; t < DOGN; ++t) g.Tikk(); g.hendelser.clear(); }
	int land = 0, sett = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) { ++land; sett += g.Kjent(x, y); } KREV(sett * 2 > land, hvor + ": bare " + std::to_string(sett * 100 / land) + " % ble sett");
	while (g.Natt() || g.tikk % DOGN < 200) g.Tikk();
	Rutene(g, hvor); Regnskap(g, hvor);
	// alt er kjent: en utforsker skal ha en grunn til å stå stille
	Bygd h; h.NyVerden(fro, 5); Juks::Avdekk(h, h.B / 2, h.H / 2, h.B); KREV(Kjente(h) == size_t(h.B) * h.H, hvor + ": ikke alt ble kjent"); h.GiVarer(h.Alle(Slag::Lager)[0], KAAL, 60); /* med nok mat finner ingen på å fiske i stedet */ h.GiJobb(h.folk[0].id, Jobb::Utforsk); for (int t = 0; t < 40; ++t) h.Tikk();
	KREV(h.folk[0].grunn == Grunn::AltSett && h.Gjoremaal(h.folk[0]) == "Nothing new I can reach", hvor + ": sier ikke at alt er sett, men " + h.Gjoremaal(h.folk[0])); Rutene(h, hvor);
}

// Spilleren peker på et sted i tåken, og noen går dit
static void Peker(uint32_t fro)
{
	const std::string hvor = "peker " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); const int id = g.folk[1].id, x = g.folk[1].x + 45, y = g.folk[1].y; KREV(g.GiOppgave(id, x, y) && g.Finn(id)->jobb == Jobb::Utforsk && g.Finn(id)->gaaDit, hvor + ": fikk ikke oppgaven");
	int t = 0; while (t < 2 * DOGN && !g.Kjent(x, y)) { g.Tikk(); ++t; } KREV(g.Kjent(x, y), hvor + ": fant ikke fram"); g.GiOppgave(id, g.folk[0].x, g.folk[0].y); KREV(g.Finn(id)->jobb != Jobb::Utforsk, hvor + ": fikk ikke gå tilbake");
}

// Hytter helt ute ved tåken: de settes bare på kjent land, og arbeiderne der bruker bare det som er sett
static void Hytter(uint32_t fro)
{
	const std::string hvor = "hytter " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); const Ting* baal = nullptr; for (auto& [id, t] : g.ting) if (t.slag == Slag::Baal) baal = &t; const int bx = baal->x, by = baal->y;
	std::vector<uint8_t> vei(size_t(g.B) * g.H, 0); std::vector<int> ko; const auto til = [&](int a, int b) { if (g.Fri(a, b) && !vei[size_t(b) * g.B + a]) { vei[size_t(b) * g.B + a] = 1; ko.push_back(b * g.B + a); } }; // dit det går an å gå
	const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; for (auto& d : D) til(bx + d[0], by + d[1]); for (size_t i = 0; i < ko.size(); ++i) { const int r = ko[i]; for (auto& d : D) til(r % g.B + d[0], r / g.B + d[1]); }
	int id[2] = {-1, -1}, tett = 0; const Slag S[2] = {Slag::Skogvokterhytte, Slag::Sankerhytte}; const auto R = [](Slag s) { return Bygd::Plassen(s)->sirkel; };
	for (int i = 0; i < 2; ++i)
	{
		int best = -1, bv = -1;
		for (int y = by - 30; y <= by + 30; ++y) for (int x = bx - 30; x <= bx + 30; ++x)
		{
			bool sett = true; for (int b = 0; b < 2; ++b) for (int a = 0; a < 3; ++a) sett &= g.Kjent(x + a, y + b);
			if (!sett) { KREV(g.Hindring(S[i], x, y) == Byggfeil::Opptatt && !Juks::KanSette(g, S[i], x, y) && g.Bygg(S[i], x, y) < 0, hvor + ": en hytte kan settes i ukjent land"); continue; }
			if (std::max(std::abs(x - bx), std::abs(y - by)) < 14 || !vei[size_t(y) * g.B + x] || !g.KanBygge(S[i], x, y)) continue;
			int ukjent = 0, traer = 0; for (int b = y - R(S[i]); b <= y + R(S[i]); ++b) for (int a = x - R(S[i]); a <= x + R(S[i]); ++a) if (Bygd::Rekker(S[i], x, y, a, b)) { ukjent += !g.Kjent(a, b); traer += g.Kjent(a, b) && g.Paa(a, b) && g.Paa(a, b)->slag == Slag::Tre; }
			if (ukjent > 20 && traer > bv) { bv = traer; best = y * g.B + x; }
		}
		if (best >= 0) id[i] = Juks::Sett(g, S[i], best % g.B, best / g.B);
		if (id[i] >= 0) { ++tett; for (int k = 0; k < 2; ++k) KREV(g.GiOppgave(g.folk[size_t(2 * i + k)].id, best % g.B, best / g.B), hvor + ": fikk ikke arbeid i hytta"); }
	}
	KREV(tett > 0, hvor + ": fant ikke noe sted til hyttene"); const size_t foer = Kjente(g); int arbeid = 0;
	for (int t = 0; t < 2 * DOGN; ++t)
	{
		g.Tikk(); g.hendelser.clear();
		for (const Folk& f : g.folk) if (f.plan.jobb == Jobb::Skog || f.plan.jobb == Jobb::Sank)
		{
			const auto m = g.ting.find(f.plan.maal); arbeid += f.plan.gjor == Gjor::Arbeid;
			KREV((f.plan.sted < 0 || g.Kjent(f.plan.sted % g.B, f.plan.sted / g.B)) && (f.plan.rute < 0 || g.Kjent(f.plan.rute % g.B, f.plan.rute / g.B)) && (m == g.ting.end() || g.Kjent(m->second.x, m->second.y)), hvor + ": " + f.navn + " arbeider i ukjent land");
		}
		if (t % 900 == 0) for (int i = 0; i < 2; ++i) if (id[i] >= 0)
		{
			const Ting h = g.ting.at(id[i]); Skogtall n; for (auto& [k, q] : g.ting) if (g.Kjent(q.x, q.y) && Bygd::Rekker(h.slag, h.x, h.y, q.x, q.y)) { n.gamle += q.slag == Slag::Tre; n.unge += q.slag == Slag::Plante; }
			const Skogtall m = g.Skogen(h.slag, h.x, h.y); KREV(m.gamle == n.gamle && m.unge == n.unge, hvor + ": teller trær ingen har sett"); Rutene(g, hvor); Regnskap(g, hvor);
		}
	}
	KREV(arbeid > 500, hvor + ": ingen arbeidet i hyttene"); KREV(Kjente(g) >= foer, hvor + ": kjent land ble ukjent");
	Bygd h; const std::string s = g.Lagre(); KREV(h.Last(s) && h.Lagre() == s, hvor + ": lagringen endret bygda"); for (int t = 0; t < 500; ++t) { g.Tikk(); h.Tikk(); } KREV(g.Lagre() == h.Lagre(), hvor + ": en lastet bygd spiller annerledes");
}

static void Lagring()
{
	static const char* SEKS = "GARD6 12 8 2100 6 76067969 0 -2 2 20 0 0 0 10 0 30 4 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 2 7 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 3 1 4 2 2 3 2 20 0 8 26 0 0 0 0 7 0 2 0 7 2 1 1 0 0 0 0 0 0 0 0 7 0 3 8 5 5 1 1 0 0 0 0 0 0 0 0 7 0 2 Ned 4 10 3 10 3 0 4 3 6 6 0 2 2 -1 6000 5 1908 0 1 3 -1 46 2 2 792 1 0 0 -1 100 100 100 136 150 100 100 0 0 0 ned 0 0 0 25 -1 -1 -1 24064 0 0 0 Rosa 5 3 4 3 4 0 7 0 4 6 0 -1 0 -1 6000 5 2105 1 0 0 -1 -1 -1 0 0 0 2 74 -1 100 100 100 100 100 100 100 0 0 0 rosa 1 0 0 25 -1 -1 -1 0 0 0 0 SLUTT";
	Bygd g; KREV(g.Last(SEKS), "lagring: GARD6 skal kunne lastes"); if (feil) return;
	KREV(!g.Vokser() && Kjente(g) == 96 && g.B == 12 && g.vann[11] == 1 && g.vann[10] == 0 && g.BiomPaa(1, 1) == Biom::Fjell && g.BiomPaa(2, 1) == Biom::Myr && g.vad[14] == 1 && g.vad[13] == 0 && g.maalnr == 2 && g.folk.size() == 2 && g.folk[0].navn == "Ned" && g.folk[1].navn == "Rosa" && g.folk[0].evne[int(Jobb::Utforsk)] == 100, "lagring: GARD6 ble lest feil");
	KREV(g.GiJobb(g.folk[0].id, Jobb::Utforsk), "lagring: gamle bygder kan også spørre om å utforske"); for (int t = 0; t < 2000; ++t) g.Tikk(); { Bygd h; KREV(h.Last(g.Lagre()) && h.Lagre() == g.Lagre(), "lagring: en gammel bygd overlever ikke en ny lagring"); }
	// fra koden med hytter, men uten land som vokser: Ned er skogvokter og planter et tre
	static const char* AATTE = "GARD8 12 8 5400 4500 3 900 15 3912971766 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12 1 8 6 6 1 1 0 0 0 0 0 0 0 0 0 7 0 2 4 8 5 3 2 0 0 0 0 0 0 0 0 0 7 0 3 10 2 3 3 2 0 0 0 0 0 0 0 0 0 7 0 4 0 0 1 1 1 0 0 0 0 0 0 0 0 0 7 0 5 0 2 1 1 1 0 0 0 0 0 0 0 0 0 7 0 6 0 4 1 1 1 0 0 0 0 0 0 0 0 0 7 0 7 0 6 1 1 1 0 0 0 0 0 0 0 0 0 7 0 8 0 8 1 1 1 0 0 0 0 0 0 0 0 0 7 0 9 0 10 1 1 1 0 0 0 0 0 0 0 0 0 7 0 12 11 0 4 1 1 0 0 0 0 0 680 0 0 0 7 0 13 11 9 0 1 1 0 0 0 0 0 439 0 0 0 7 0 14 11 3 0 1 1 0 0 0 0 0 211 0 0 0 7 0 2 Ned 10 8 3 8 3 0 5 8 3 2 0 -1 0 -1 12600 5 695 0 1 8 -1 44 -1 0 622 1 0 0 -1 100 100 100 100 150 100 100 100 105 0 0 0 ned 0 0 0 24 -1 -1 -1 0 3 0 45 0 0 0 Rosa 11 5 7 5 7 0 7 6 7 5 0 -1 0 -1 12600 5 902 12 0 0 -1 -1 -1 0 0 0 2 156 -1 100 100 100 100 100 100 100 100 100 0 0 0 rosa 1 0 0 24 -1 -1 -1 0 -1 0 -1 0 0 0 SLUTT";
	{
		Bygd h; KREV(h.Last(AATTE), "lagring: GARD8 skal kunne lastes"); if (feil) return; const Folk& n = h.folk[0]; const Skogtall skog = h.Skogen(Slag::Skogvokterhytte, 2, 3);
		KREV(!h.Vokser() && Kjente(h) == 96 && h.tikk == 900 && h.vann[11] == 1 && h.BiomPaa(1, 1) == Biom::Eng && h.vad[14] == 1 && n.hytte == 3 && n.jobb == Jobb::Skog && n.plan.igjen == 622 && n.evne[int(Jobb::Skog)] == 105 && n.evne[int(Jobb::Utforsk)] == 100 && skog.gamle == 4 /* to av de seks sto i vannkanten */ && n.plan.sted == 45 && skog.unge == 2 /* og ett av de tre plantede */ && h.folk[1].jobb == Jobb::Baer && h.folk[1].grunn == Grunn::IngentingAaBaere, "lagring: GARD8 ble lest feil, " + std::to_string(skog.gamle) + " gamle trær");
		for (int t = 0; t < 2000; ++t) h.Tikk(); KREV(h.Skogen(Slag::Skogvokterhytte, 2, 3).unge > 3, "lagring: arbeidet i hytta går ikke videre"); Regnskap(h, "GARD8"); Bygd q; KREV(q.Last(h.Lagre()) && q.Lagre() == h.Lagre(), "lagring: GARD8 overlever ikke en ny lagring");
	}
	// ødelagte filer skal avvises eller lastes, aldri krasje
	Bygd v; v.NyVerden(5, 7); v.GiJobb(v.folk[0].id, Jobb::Utforsk); for (int t = 0; t < 900; ++t) v.Tikk(); const std::string s = v.Lagre(); uint32_t r = 9; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 8) % uint32_t(n)); };
	for (int i = 0; i < 60; ++i) { Bygd h; KREV(!h.Last(s.substr(0, size_t(slump(int(s.size()) - 1)))), "lagring: en avkuttet fil ble lastet"); }
	for (int i = 0; i < 150; ++i) { std::string q = s; const int hvor = i % 2 ? slump(3000) : slump(int(q.size())); for (int j = 0; j < 3; ++j) q[size_t(std::min(int(q.size()) - 1, hvor + j))] = char('0' + slump(10)); Bygd h; if (h.Last(q)) h.Lagre(); ++sjekker; }
}

// 30 folk, der noen utforsker, med 81 felt som er sett. Kravet er slakkere enn i Dokumenter/Ytelse.md, så en travel maskin ikke gir falsk alarm
static void Fart(bool skriv)
{
	Bygd g; g.NyVerden(7, 41); int bx = 0, by = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Baal) { bx = t.x; by = t.y; }
	for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) Juks::Avdekk(g, g.B / 2 + x * FELTB, g.H / 2 + y * FELTH, 30);
	const Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Utforsk, Jobb::Baer}; for (int i = 0; int(g.folk.size()) < 30 && i < 90; ++i) Juks::NyVoksen(g, i % 2, false, bx, by + 2);
	for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, J[i % 6]);
	std::vector<double> t; double sum = 0; for (int i = 0; i < DOGN; ++i) { if (i % 500 == 250) g.GiOppgave(g.folk[4].id, bx + 150 - i / 5, by - 160); const double a = Naa(); g.Tikk(); t.push_back(Naa() - a); sum += t.back(); g.hendelser.clear(); }
	const double forste = t[0]; t.erase(t.begin()); // i det første tikket velger alle 30 noe å gjøre på en gang, og ingenting er regnet ut fra før. Det skjer bare her
	std::sort(t.begin(), t.end()); double a = Naa(); const std::string s = g.Lagre(); const double lagre = Naa() - a; a = Naa(); Bygd h; const bool ok = h.Last(s); const double laste = Naa() - a;
	if (skriv) printf("%zu folk, %zu ting: snitt %.3f ms, 99%% %.2f, verst %.2f ms per tikk, det første %.2f. Lagre %.1f ms, %.2f MB, laste %.0f ms\n", g.folk.size(), g.ting.size(), sum / DOGN, t[t.size() * 99 / 100], t.back(), forste, lagre, double(s.size()) / 1e6, laste);
	KREV(ok && g.folk.size() == 30, "fart: bygda ble ikke som den skulle"); KREV(sum / DOGN < 3.0 && t.back() < 25.0 && forste < 100.0, "fart: snitt " + std::to_string(sum / DOGN) + " ms, verst " + std::to_string(t.back()) + " ms per tikk, og det første " + std::to_string(forste) + " ms");
}

int main(int n, char** a)
{
	Fart(true); if (n > 1 && !strcmp(a[1], "fart")) return feil > 0;
	const int antall = n > 1 ? atoi(a[1]) : 32; std::atomic<int> neste{0}; std::vector<std::thread> traader;
	for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) traader.emplace_back([&] { for (int j; (j = neste++) < antall * 3 + 1;) if (j == antall * 3) Lagring(); else if (j % 3 == 0) Verden(uint32_t(j / 3 + 1)); else if (j % 3 == 1) Peker(uint32_t(j / 3 + 1)); else { Hytter(uint32_t(j / 3 + 1)); if (j < 24) Ferdig(uint32_t(j / 3 + 1)); } });
	for (auto& t : traader) t.join();
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil > 0;
}
