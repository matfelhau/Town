// Prøver de sjeldne stedene: at de ligger der man kan komme til, at samme land har de samme stedene, at ingenting kan hentes to ganger, og at lagring ikke endrer noe.
#include "../Source/Gardsspill/Kjerne/Steder.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
using namespace gard; using namespace gard::steder;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)
static std::string Tekst(const Verden& v) { std::ostringstream o; v.Skriv(o); return o.str(); }
static int Ned(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }

static std::atomic<int> antall[SLAG];
static void Landet(uint32_t fro)
{
	const std::string hvor = "land " + std::to_string(fro); const Kart start = LagKart(fro); int celler = 0, steder = 0;
	for (int cy = -4; cy <= 4; ++cy) for (int cx = -4; cx <= 4; ++cx)
	{
		const auto s = StedI(start, cx, cy); if (!Mulig(cx, cy)) { KREV(!s, hvor + ": et sted for nær start"); continue; }
		++celler; if (!s) continue;
		++steder; ++antall[int(s->slag)]; int b, h; Storrelse(s->slag, b, h); const int fx = Ned(s->x, FELTB) - 1, fy = Ned(s->y, FELTH) - 1; const Felt f = LagFelt(start, fx, fy); const int x = s->x - (fx + 1) * FELTB, y = s->y - (fy + 1) * FELTH;
		KREV(Ned(fx, CELLE) == cx && Ned(fy, CELLE) == cy && x + b <= FELTB && y + h <= FELTH, hvor + ": et sted ligger utenfor cellen sin"); KREV(std::max(std::abs(fx), std::abs(fy)) > 1 + NAERMEST, hvor + ": et sted for nær start");
		bool god = true; for (int v = y; v < y + h; ++v) for (int u = x; u < x + b; ++u) { const size_t r = size_t(v) * FELTB + u; god &= !f.vann[r] && !f.vad[r] && !f.sti[r] && f.Paa(u, v) == s->biom; } KREV(god, hvor + ": " + Navn(s->slag) + " ligger i vann, på en sti eller i feil biom");
		// ruten foran er tørr, uten berg, og henger sammen med en sti
		std::vector<char> fast(size_t(FELTB) * FELTH, 0), sett = fast; for (auto& p : f.berg) fast[size_t(p.y) * FELTB + p.x] = 1; std::vector<int> ko{(y + h) * FELTB + x}; KREV(!f.vann[size_t(ko[0])] && !fast[size_t(ko[0])], hvor + ": kan ikke stå foran"); sett[size_t(ko[0])] = 1; bool sti = false;
		for (size_t i = 0; i < ko.size(); ++i) { const int u = ko[i] % FELTB, v = ko[i] / FELTB; sti |= f.sti[size_t(ko[i])] != 0; const int n[4][2] = {{u + 1, v}, {u - 1, v}, {u, v + 1}, {u, v - 1}}; for (auto& p : n) if (p[0] >= 0 && p[1] >= 0 && p[0] < FELTB && p[1] < FELTH) { const size_t r = size_t(p[1]) * FELTB + p[0]; if (!sett[r] && !f.vann[r] && !fast[r]) { sett[r] = 1; ko.push_back(int(r)); } } } KREV(sti, hvor + ": ingen vei til " + Navn(s->slag));
	}
	KREV(steder * 100 >= celler * 20 && steder * 100 <= celler * 75, hvor + ": " + std::to_string(steder) + " steder i " + std::to_string(celler) + " celler");
}

// En utforsker går rundt i landet i mange dager. Et lagret spill skal gå nøyaktig likt, og en annen vei gjennom landet skal finne de samme stedene
static void Tur(uint32_t fro)
{
	const std::string hvor = "tur " + std::to_string(fro); const Kart start = LagKart(fro); uint32_t r = fro * 7919u + 3; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); };
	Verden v; v.fro = fro; int x = start.sx, y = start.sy, rykter = 0, sett = 0, funn = 0; const int rx = slump(2) ? 1 : -1, ry = slump(3) - 1; std::set<int> tomt;
	for (int dag = 1; dag <= 60; ++dag)
	{
		x += rx * (30 + slump(40)); y += ry * (20 + slump(30)); v.Morgen(dag); v.Vekk(x, y); int n = 0; while (v.Steg(start, dag)) KREV(++n < 2000, hvor + ": blir aldri ferdig");
		if (dag % 9 == 0) { const std::string s = Tekst(v); Verden w; std::istringstream i(s); KREV(w.Les(i) && Tekst(w) == s, hvor + ": lagring endrer noe"); const uint32_t foer = r; w.Vekk(x + 500, y); v.Vekk(x + 500, y); for (int k = 0; k < 5; ++k) { w.Steg(start, dag); v.Steg(start, dag); } KREV(Tekst(w) == Tekst(v) && r == foer, hvor + ": går annerledes etter lasting"); std::istringstream halv(s.substr(0, s.size() / 2)); const std::string for2 = Tekst(w); KREV(!w.Les(halv) && Tekst(w) == for2, hvor + ": halv fil skal avvises"); }
		v.Se(x, y, 60, dag, 1); v.Tegn(LagFelt(start, Ned(x, FELTB) - 1, Ned(y, FELTH) - 1).Paa(FELTB / 2, FELTH / 2), dag, uint32_t(slump(1 << 20)), 1);
		if (slump(6) == 0) v.Uvaer({{x + 5, y}, {x + 9, y}}, dag, uint32_t(slump(1 << 20)));
		std::vector<int> kjente; for (auto& [nr, p] : v.poster) if (p.sett >= 0) kjente.push_back(nr);
		for (int nr : kjente)
		{
			const Slag s = v.poster.at(nr).sted.slag; const auto bad = v.poster.at(nr).hvilt.find(1); const int sist = s != Slag::Kilde ? v.poster.at(nr).undersokt : bad == v.poster.at(nr).hvilt.end() ? -1 : bad->second; const Funn f = v.Undersok(nr, dag, 1), g = v.Undersok(nr, dag, 1); KREV(!g.noe, hvor + ": " + Navn(s) + " ga noe to ganger på en dag"); funn += f.noe;
			if (s != Slag::Bier && s != Slag::Kilde) KREV(f.noe == (sist < 0), hvor + ": " + Navn(s) + " ga noe på nytt"); else if (sist >= 0) KREV(f.noe == (dag - sist >= (s == Slag::Bier ? HONNING_IGJEN : HVILE)), hvor + ": feil ventetid");
			int alt = f.ved + f.stein + f.frisk + f.kart; for (int k : f.sjeldne) { KREV(k >= 0, hvor + ": mindre enn ingenting"); alt += k; } KREV(f.noe == (alt > 0), hvor + ": tomt funn"); if (s == Slag::Kilde) { const Funn a = v.Undersok(nr, dag, 100 + dag); KREV(a.frisk, hvor + ": en annen skal også kunne bade"); }
		}
		for (const Nyhet& n2 : v.nyheter) { sett += n2.slag == Nyhet::Sett; rykter += n2.slag == Nyhet::Rykte; if (n2.slag == Nyhet::Rykte) KREV(v.poster.at(n2.sted).sett < 0 || v.poster.at(n2.sted).sett >= v.poster.at(n2.sted).rykte, hvor + ": kartet viste et sted de alt kjente"); if (n2.slag == Nyhet::Tegnet) KREV(*Tegning(n2.biom, n2.side), hvor + ": tom side i boken"); } v.nyheter.clear();
	}
	for (auto& [c, nr] : v.celler) { const auto s = StedI(start, c.first, c.second); KREV(bool(s) == (nr != 0), hvor + ": rekkefølgen endret landet"); if (s && nr) { const Sted& t = v.poster.at(nr).sted; KREV(s->x == t.x && s->y == t.y && s->slag == t.slag, hvor + ": stedet er flyttet"); KREV(v.Paa(t.x, t.y) == nr, hvor + ": finner ikke stedet på kartet"); } }
	KREV(v.celler.size() > 10, hvor + ": ingen celler ble sett etter");
}

int main()
{
	{ Verden v; for (int d = 1; d <= SIDER; ++d) { KREV(!v.Trygg(Biom::Myr), "bok: full for tidlig"); v.Tegn(Biom::Myr, d, 7, 1); v.Tegn(Biom::Myr, d, 8, 1); } KREV(v.Trygg(Biom::Myr) && !v.Trygg(Biom::Skog) && v.nyheter.size() == size_t(SIDER) + 1 && v.nyheter.back().slag == Nyhet::FullBok, "bok: skal være full etter én side om dagen"); }
	{ Verden v; v.Uvaer({}, 1, 5); KREV(v.poster.empty(), "drivgods: uten strand"); v.Uvaer({{10, 10}}, 1, 5); KREV(v.Paa(10, 10) == 1, "drivgods: ligger ikke der"); v.Morgen(3); KREV(v.poster.size() == 1, "drivgods: borte for tidlig"); v.Morgen(1 + DRIVER); KREV(v.poster.empty(), "drivgods: havet tok det ikke"); KREV(!v.Undersok(1, 9, 1).noe, "drivgods: fant noe som er borte"); }
	{ // skuta har et kart, og det viser et sted ingen vet om
		int viste = 0; for (uint32_t fro = 1; fro <= 6; ++fro) { const Kart k = LagKart(fro); bool prov = false; for (int c = -4; c <= 4 && !prov; ++c) for (int d = -6; d <= -2 && !prov; ++d) if (const auto s = StedI(k, c, d); s && s->slag == Slag::Skute) { prov = true; Verden v; v.fro = fro; v.poster[1].sted = *s; v.celler[{c, d}] = 1; v.neste = 2; KREV(v.Undersok(1, 5, 1).kart, "kart: skuta skal ha et kart"); while (v.Steg(k, 5)) {} int rykter = 0; for (auto& [nr, p] : v.poster) rykter += p.rykte == 5; KREV(rykter <= 1 && (rykter || !v.nyheter.empty()), "kart: viste flere steder"); viste += rykter; } } KREV(viste >= 2, "kart: bare " + std::to_string(viste) + " kart viste noe"); }
	std::vector<std::thread> t; std::atomic<int> n{0}; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) t.emplace_back([&] { for (int k; (k = n++) < 48;) k < 24 ? Landet(uint32_t(k + 1)) : Tur(uint32_t(k - 23)); }); for (auto& q : t) q.join();
	for (int s = 0; s < SLAG; ++s) { printf("%s: %d\n", Navn(Slag(s)), antall[s].load()); if (Slag(s) != Slag::Drivgods) KREV(antall[s] >= 15, std::string("for få av ") + Navn(Slag(s))); }
	{ const Kart k = LagKart(3); Verden v; v.fro = 3; v.Vekk(900, 0); double verst = 0; int steg = 0; for (;; ++steg) { const auto a = std::chrono::steady_clock::now(); if (!v.Steg(k, 1)) break; verst = std::max(verst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count()); } printf("%d steg, %.1f ms på det verste\n", steg, verst); }
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
