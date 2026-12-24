// Prøver mur og port, se Mur.cpp: ringen kan ikke lukkes uten port, folk går gjennom porten, varene stemmer når mur bygges og rives, og fienden må hogge seg gjennom.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <queue>
#include <set>
#include <string>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 30) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
using Ruter = std::vector<std::pair<int, int>>;

static Ruter Ring(int x0, int y0, int x1, int y1) { Ruter r; for (int x = x0; x <= x1; ++x) r.push_back({x, y0}); for (int y = y0 + 1; y <= y1; ++y) r.push_back({x1, y}); for (int x = x1 - 1; x >= x0; --x) r.push_back({x, y1}); for (int y = y1 - 1; y > y0; --y) r.push_back({x0, y}); return r; }
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": en vare forsvant eller ble doblet"); }
static int Tell(const Bygd& g, Slag s) { return int(g.Alle(s).size()); }
static int Tomter(const Bygd& g, Slag s) { int n = 0; for (const int id : g.Alle(Slag::Tomt)) n += g.ting.at(id).blir == s; return n; }
// Egen utregning av hvor noen kan gå. Planlagt mur regnes som ferdig
static bool Vei(const Bygd& g, int x, int y, int a, int b)
{
	std::set<std::pair<int, int>> s{{x, y}}; std::queue<std::pair<int, int>> q; q.push({x, y});
	while (!q.empty()) { const auto [i, j] = q.front(); q.pop(); if (i == a && j == b) return true; for (const auto& [c, d] : Ruter{{i + 1, j}, {i - 1, j}, {i, j + 1}, {i, j - 1}}) if (const Ting* t = g.Fri(c, d) ? g.Paa(c, d) : nullptr; g.Fri(c, d) && !(t && t->slag == Slag::Tomt && Bygd::Vegger(t->blir)) && s.insert({c, d}).second) q.push({c, d}); }
	return false;
}
static Bygd Slette(int voksne)
{
	Bygd g; g.Start(60, 50); g.NyTing(Slag::Baal, 30, 25); const int l = g.NyTing(Slag::Lager, 33, 24, 3, 2); g.GiVarer(l, VED, 150); g.GiVarer(l, KAAL, 150); g.GiVarer(l, FISK, 150);
	const int m = g.NyTing(Slag::Lager, 33, 28, 3, 2); g.GiVarer(m, VED, 150); g.GiVarer(m, KAAL, 150); for (int i = 0; i < voksne; ++i) g.GiJobb(g.NyFolk("Bo" + std::to_string(i), 27 + i % 5, 27), Jobb::Bygg); return g;
}

static void Ringen()
{
	Bygd g = Slette(2); const Ruter r = Ring(22, 18, 40, 34); const auto h = g.HindringMur(r); KREV(std::count(h.begin(), h.end(), Byggfeil::Stenger) == 1 && h.back() == Byggfeil::Stenger, "ringen: bare den siste ruten blir nektet"); KREV(std::count(h.begin(), h.end(), Byggfeil::Ingen) == int(r.size()) - 1, "ringen: resten går");
	KREV(g.ByggMur(r) == int(r.size()) - 1 && Tomter(g, Slag::Mur) == int(r.size()) - 1, "ringen: alle de andre ble satt ned"); KREV(Vei(g, 30, 26, 2, 2), "ringen: det er en vei ut"); KREV(!g.ByggMur({r.back()}) && !g.KanBygge(Slag::Mur, r.back().first, r.back().second), "ringen: den siste går heller ikke for seg");
	for (const Slag s : {Slag::Hus, Slag::Sankerhytte}) { int b, hh; Bygd::Storrelse(s, b, hh); KREV(g.Hindring(s, 22 - b + 1, 19) != Byggfeil::Ingen && g.Hindring(s, 22 - b, 19) == Byggfeil::Stenger, "ringen: et hus foran åpningen stenger den også"); } KREV(g.KanBygge(Slag::Hus, 5, 5), "ringen: lenger unna kan det stå et hus");
	// en port i ringen gjør at resten kan lukkes
	KREV(g.HindringPort(30, 34, false) == Byggfeil::Ingen && g.ByggPort(30, 34, false) > 0 && Tomter(g, Slag::Port) == 1 && Tomter(g, Slag::Mur) == int(r.size()) - 3, "ringen: porten tar plassen til to ruter mur"); KREV(g.ByggMur({r.back()}) == 1, "ringen: med port kan den lukkes"); KREV(Vei(g, 30, 26, 2, 2), "ringen: porten er veien ut"); Regnskap(g, "ringen");
	int bb, hh; Bygd::Storrelse(Slag::Hus, bb, hh); KREV(g.Hindring(Slag::Hus, 29, 35) == Byggfeil::Stenger && g.Hindring(Slag::Hus, 29, 34 - hh) == Byggfeil::Stenger, "ringen: ingen bygger seg inne ved å sette et hus i porten"); KREV(g.Hindring(Slag::Hus, 31, 35) == Byggfeil::Ingen, "ringen: halve porten er nok");
	KREV(g.ByggMur({{29, 35}, {30, 36}, {31, 36}, {32, 35}}) == 3 && Vei(g, 30, 26, 2, 2), "ringen: mur foran porten kan heller ikke stenge den");
	const std::string l = g.Lagre(); Bygd n; KREV(n.Last(l) && n.Lagre() == l, "ringen: lagringen er lik");
	// steder det ikke går
	Bygd v = Slette(1); v.vann[size_t(10) * 60 + 10] = 1; v.NyTing(Slag::Tre, 12, 10); v.Last(v.Lagre()); const auto e = v.HindringMur({{10, 10}, {11, 10}, {12, 10}, {30, 25}, {34, 24}, {11, 10}, {-1, 4}, {60, 4}}); for (const size_t i : {0, 2, 3, 4, 5, 6, 7}) KREV(e[i] == Byggfeil::Opptatt, "ringen: rute " + std::to_string(i) + " er opptatt"); KREV(e[1] == Byggfeil::Ingen, "ringen: mellom vannet og treet er det plass");
	Ruter tykk; for (int y = 5; y < 8; ++y) for (int x = 5; x < 8; ++x) tykk.push_back({x, y}); const auto t = v.HindringMur(tykk); KREV(std::count(t.begin(), t.end(), Byggfeil::Ingen) == 8, "ringen: ingen kommer til midten av en klump");
}

static void Bygging()
{
	Bygd g = Slette(6); const Ruter r = Ring(24, 20, 38, 32); KREV(g.ByggPort(29, 32, false) > 0, "bygging: porten"); const int n = g.ByggMur(r); KREV(n == int(r.size()) - 2, "bygging: hele ringen rundt porten"); g.ByggPort(24, 25, true); const long long brukt = g.brukt[VED];
	int dager = 0; while (Tell(g, Slag::Tomt) && dager < 12 * DOGN) { g.Tikk(); ++dager; if (dager % 97 == 0) Regnskap(g, "bygging"); } KREV(!Tell(g, Slag::Tomt), "bygging: den ble aldri ferdig"); KREV(Tell(g, Slag::Mur) == n - 2 && Tell(g, Slag::Port) == 2, "bygging: feil antall"); (void)brukt;
	const Ting p = g.ting.at(g.Alle(Slag::Port)[0]); KREV(g.Fri(p.x, p.y) && g.Fri(p.x + p.b - 1, p.y + p.h - 1) && Vei(g, 30, 26, 2, 2), "bygging: porten er åpen for folk herfra"); KREV(!g.Fri(24, 20) && g.Murliv(g.Paa(24, 20)->id) == tall::MUR_HEL && g.Murliv(p.id) == tall::MUR_HEL && g.Murliv(g.Alle(Slag::Lager)[0]) == -1, "bygging: muren stenger og er hel");
	printf("  %d ruter mur og to porter tok %.1f dager for seks\n", n - 2, dager / double(DOGN));
	// noen går ut gjennom porten og hjem igjen
	g.NyTing(Slag::Tre, 30, 40); const int bo = g.folk[0].id; g.GiOppgave(bo, 30, 40); bool ute = false, porten = false; for (int i = 0; i < 2 * DOGN && !(ute && porten); ++i) { g.Tikk(); const Folk& f = *g.Finn(bo); ute |= f.y > 33; porten |= g.Paa(f.x, f.y) && g.Paa(f.x, f.y)->slag == Slag::Port; } KREV(ute && porten, "bygging: Bo kom aldri ut gjennom porten");
	// lapping
	const int m = g.Paa(24, 20)->id; g.ting.at(m).mengde = 200; KREV(g.Bygges(g.ting.at(m)) && g.JobbPaa(24, 20) == Jobb::Bygg && g.Murliv(m) == 100, "bygging: en skadet mur er arbeid"); int i = 0; while (g.ting.at(m).mengde && ++i < 3 * DOGN) g.Tikk(); KREV(!g.ting.at(m).mengde && !g.Bygges(g.ting.at(m)), "bygging: muren ble ikke lappet"); Regnskap(g, "lapping");
	// riving
	const long long laget = g.laget[VED]; KREV(g.RivMur({{25, 20}, {26, 20}, {27, 20}, {30, 25}}) == 3 && g.Rives(g.Paa(25, 20)->id), "bygging: tre ruter skal rives"); KREV(g.RivMur({{27, 20}}, false) == 1 && !g.Rives(g.Paa(27, 20)->id), "bygging: en får stå likevel");
	{ const std::string l = g.Lagre(); Bygd b; KREV(l.find(" DEL MUR 1 ") != std::string::npos && b.Last(l) && b.Lagre() == l && b.Rives(b.Paa(25, 20)->id), "bygging: det som skal rives, er med i lagringen"); Bygd c = g; for (int k = 0; k < 400; ++k) { b.Tikk(); c.Tikk(); } KREV(b.Lagre() == c.Lagre(), "bygging: et lagret spill går likt videre"); std::string skadet = l; const size_t q = skadet.find(" DEL MUR 1 "); skadet[q + 13] = 'x'; Bygd d; KREV(!d.Last(skadet), "bygging: en skadet del avvises"); }
	for (i = 0; i < 3 * DOGN && g.Paa(25, 20) && g.Paa(26, 20) && Bygd::ErMur(g.Paa(25, 20)->slag); ++i) g.Tikk(); while ((!g.Fri(25, 20) || !g.Fri(26, 20)) && ++i < 6 * DOGN) g.Tikk(); KREV(g.Fri(25, 20) && g.Fri(26, 20) && !g.Fri(27, 20), "bygging: muren ble ikke revet"); KREV(g.laget[VED] >= laget + 2 * (tall::MUR_VED / 2), "bygging: halve veden kommer igjen"); Regnskap(g, "riving");
	KREV(g.ByggPort(28, 20, false) > 0, "bygging: en port i en ferdig mur"); Regnskap(g, "port i ferdig mur"); KREV(g.RivMur({{28, 20}}) == 1 && !Tell(g, Slag::Tomt), "bygging: en tomt kan angres"); Regnskap(g, "angret port");
}

// Hele bygda med mur rundt: fienden bryter seg gjennom, og det de ødela, står igjen som byggeplass
static void Angrep()
{
	int slag = 0, brutt = 0, skadet = 0, aapen = 0, stengt = 0, vunnet[2] = {}, brent[2] = {}, falt[2] = {}, lagret = 0; long long tid[2] = {};
	for (uint32_t fro = 1; fro <= 14; ++fro) for (const bool mur : {false, true})
	{
		const std::string hvor = "angrep " + std::to_string(fro) + (mur ? " med mur" : " uten mur"); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]);
		for (int r = 3, n = 0; r < 14 && n < 4; ++r) for (int x = -r; x <= r && n < 4; x += 6) n += Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0;
		for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 90);
		if (mur)
		{
			const Ruter ring = Ring(b.x - 17, b.y - 12, b.x + 19, b.y + 19); for (const auto& [x, y] : ring) if (const Ting* t = g.Paa(x, y); t && (t->slag == Slag::Tre || t->slag == Slag::Berg || t->slag == Slag::Spire)) Juks::Rydd(g, x, y);
			int porter = 0; for (size_t i = 0; i + 1 < ring.size() && porter < 3; i += 5) porter += ring[i].second == ring[i + 1].second && g.ByggPort(std::min(ring[i].first, ring[i + 1].first), ring[i].second, false) > 0; g.ByggMur(ring);
			for (auto& [id, t] : g.ting) if (t.slag == Slag::Tomt && Bygd::ErMur(t.blir)) { t.arbeid = 1; t.varer[VED] += (t.blir == Slag::Port ? tall::PORT_VED : tall::MUR_VED); g.laget[VED] += t.blir == Slag::Port ? tall::PORT_VED : tall::MUR_VED; } for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Bygg); for (int i = 0; i < 2 * DOGN && (Tomter(g, Slag::Mur) || Tomter(g, Slag::Port)); ++i) g.Tikk(); KREV(!Tomter(g, Slag::Mur) && Tell(g, Slag::Mur) > 25 && Tell(g, Slag::Port), hvor + ": muren ble ikke ferdig"); Regnskap(g, hvor);
		}
		for (Folk& f : g.folk) g.GiJobb(f.id, f.id % 2 ? Jobb::Fiske : Jobb::Hogg);
		while (g.tikk % DOGN != DOGN - 30) g.Tikk(); const bool varsel = fro % 2 == 0; if (Juks::Angrep(g, 8, varsel) < 0) continue; while (!g.strid.flokk && g.tikk % DOGN != 5) g.Tikk(); KREV(g.strid.flokk, hvor + ": ingen kom"); if (!g.strid.flokk) continue; ++slag;
		const int foer = Tell(g, Slag::Mur), porter = Tell(g, Slag::Port), start = g.tikk; const size_t graver = g.graver.size(); if (mur) for (const int id : g.Alle(Slag::Port)) { const bool lukket = g.PortStengt(g.ting.at(id)); ++(lukket ? stengt : aapen); KREV(!varsel || lukket, hvor + ": bygda var varslet, så porten er lukket"); KREV(g.Murliv(id) == tall::MUR_HEL, hvor + ": porten er hel"); }
		if (mur) for (const auto& k : g.strid.slag.folk) KREV(g.strid.slag.flate[size_t(k.y) * g.strid.slag.B + k.x] == herjing::Flate::Fri || !k.angriper, hvor + ": fienden begynner ikke i muren");
		Bygd to; bool har = false; while (g.strid.flokk && g.tikk < start + DOGN)
		{
			g.Tikk(); if (har) to.Tikk(); if ((g.tikk - start) % 41 == 0) Regnskap(g, hvor); if (g.strid.flokk && g.tikk - start == 200) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l, hvor + ": en lagring midt i slaget er ikke lik"); lagret += har; }
		}
		KREV(!g.strid.flokk, hvor + ": slaget ble aldri ferdig"); if (har) KREV(to.Lagre() == g.Lagre(), hvor + ": et lagret slag går ikke likt videre"); Regnskap(g, hvor); tid[mur] += g.tikk - start; vunnet[mur] += g.teller.vunnet > 0; brent[mur] += int(g.teller.husbrent); falt[mur] += int(g.graver.size() - graver);
		const int nede = Tomter(g, Slag::Mur) + Tomter(g, Slag::Port); brutt += nede > 0; KREV(Tell(g, Slag::Mur) + Tell(g, Slag::Port) + nede == foer + porter, hvor + ": mur forsvant"); for (const Slag s : {Slag::Mur, Slag::Port}) for (const int id : g.Alle(s)) skadet += g.ting.at(id).mengde > 0; for (const int id : g.Alle(Slag::Tomt)) if (Bygd::ErMur(g.ting.at(id).blir)) KREV(g.ting.at(id).mengde == 1 && !g.ting.at(id).sum(), hvor + ": det ligger igjen en ødelagt mur");
		for (int i = 0; i < 2 * DOGN; ++i) g.Tikk(); Regnskap(g, hvor + " to dager etter"); const std::string e = g.Lagre(); Bygd l; KREV(l.Last(e) && l.Lagre() == e, hvor + ": lagringen etterpå er ikke lik");
	}
	printf("  %d slag, %d lagret underveis. Muren ble brutt i %d, og %d ruter sto igjen skadet. Porten var stengt %d ganger og åpen %d\n", slag, lagret, brutt, skadet, stengt, aapen);
	for (const int m : {0, 1}) printf("    %s mur: %d slått tilbake, %d hus brent, %d falt, %lld tikk i snitt\n", m ? "med" : "uten", vunnet[m], brent[m], falt[m], 2 * tid[m] / std::max(1, slag)); KREV(slag > 20 && brutt && lagret > 10 && stengt, "angrep: for lite skjedde");
}

static void Fart()
{
	Bygd g; g.NyVerden(3, 41); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); const Ruter ring = Ring(b.x - 22, b.y - 16, b.x + 22, b.y + 16); const auto t0 = std::chrono::steady_clock::now(); const auto l = g.HindringMur(ring); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	g.ByggMur(ring); const auto t1 = std::chrono::steady_clock::now(); g.HindringMur({{b.x + 3, b.y + 5}}); g.KanBygge(Slag::Hus, b.x + 3, b.y + 5); const double ms2 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
	printf("  å se på %zu ruter tok %.1f ms (%d går), og et hus ved en planlagt mur %.1f ms\n", ring.size(), ms, int(std::count(l.begin(), l.end(), Byggfeil::Ingen)), ms2); KREV(ms < 400, "fart: for tregt til å dra muren med musa");
}

int main() { Ringen(); Bygging(); Angrep(); Fart(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
