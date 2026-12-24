// Prøver det store kartet i reglene: ny verden, lagring med biomer, og at snarveiene for fart gir samme svar som å regne alt på nytt.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <queue>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

// Regner ut fra tingene hva som er stengt og hva som ligger hvor. Deler ingen kode med reglene
static void Rutene(const Bygd& g, const std::string& hvor)
{
	std::vector<uint8_t> stengt(g.vann); std::vector<int> hva(g.vann.size(), 0);
	for (auto& [id, t] : g.ting) for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const size_t r = size_t(y) * g.B + x; hva[r] = id; if (t.slag == Slag::Tre || t.slag == Slag::Berg || t.slag == Slag::Hus || t.slag == Slag::Baal) stengt[r] = 1; }
	int galt = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) { const size_t r = size_t(y) * g.B + x; const Ting* t = g.Paa(x, y); galt += g.Fri(x, y) == bool(stengt[r]) || (t ? t->id : 0) != hva[r]; }
	KREV(galt == 0, hvor + ": " + std::to_string(galt) + " ruter er ikke oppdatert");
}

// Er veien noen nettopp la, lovlig og så kort som mulig?
static void Veien(const Bygd& g, const Folk& f, const std::string& hvor)
{
	int lengde = 0, x = f.tx, y = f.ty; bool lovlig = true;
	for (size_t i = f.bane.size(); i-- > 0;) { const int a = f.bane[i] % g.B, b = f.bane[i] / g.B; lovlig &= std::abs(a - x) <= 1 && std::abs(b - y) <= 1 && g.Fri(a, b) && g.Fri(a, y) && g.Fri(x, b); lengde += a != x && b != y ? 7 : 5; x = a; y = b; }
	KREV(lovlig, hvor + ": " + f.navn + " går der det er stengt");
	std::vector<int> d(g.vann.size(), 1 << 29); using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q; d[size_t(f.ty) * g.B + f.tx] = 0; q.push({0, f.ty * g.B + f.tx});
	while (!q.empty())
	{
		const auto [n, r] = q.top(); q.pop(); if (n > d[r]) continue;
		for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) { const int u = r % g.B + a, v = r / g.B + b, m = n + (a && b ? 7 : 5); if ((a || b) && g.Fri(u, v) && g.Fri(u, r / g.B) && g.Fri(r % g.B, v) && m < d[size_t(v) * g.B + u]) { d[size_t(v) * g.B + u] = m; q.push({m, v * g.B + u}); } }
	}
	KREV(d[f.bane.front()] == lengde, hvor + ": " + f.navn + " går en omvei, " + std::to_string(lengde) + " mot " + std::to_string(d[f.bane.front()]));
}

static void Ny(uint32_t fro)
{
	const std::string hvor = "verden " + std::to_string(fro); const Kart k = LagKart(fro); Bygd g, h; g.NyVerden(fro); h.NyVerden(fro);
	KREV(g.B == KARTB && g.H == KARTH && g.vann == k.vann && g.biom == k.biom && g.vad == k.vad, hvor + ": kartet ble endret på veien"); KREV(g.Lagre() == h.Lagre(), hvor + ": samme tall ga en annen verden");
	int n[9] = {}; for (auto& [id, t] : g.ting) { ++n[int(t.slag)]; KREV(id == t.id && (t.slag != Slag::Berg || t.mengde == 40), hvor + ": feil i en ting"); }
	KREV(n[int(Slag::Tre)] == int(k.traer.size()) && n[int(Slag::Berg)] == int(k.berg.size()) && n[int(Slag::Baal)] == 1 && n[int(Slag::Lager)] == 1, hvor + ": feil antall ting");
	const Ting* b = g.Paa(k.sx, k.sy); KREV(b && b->slag == Slag::Baal, hvor + ": bålet står feil"); KREV(g.BiomPaa(k.sx, k.sy) == Biom::Skog, hvor + ": starter ikke i skogen");
	KREV(g.folk.size() == 4 && g.Antall(VED) == tall::START_VED && g.Antall(KAAL) == tall::START_KAAL, hvor + ": feil start"); for (auto& f : g.folk) KREV(g.Fri(f.x, f.y), hvor + ": " + f.navn + " står i noe");
	bool bygg = false; for (int r = 0; r < g.B * g.H; ++r) if (g.vad[r]) for (int s : {int(Slag::Aaker), int(Slag::Hus), int(Slag::Lager)}) bygg |= g.KanBygge(Slag(s), r % g.B, r / g.B); KREV(!bygg, hvor + ": kan bygge på et vadested"); Rutene(g, hvor);
	// alle fire jobbene som henter noe, virker første dag
	const Jobb j[] = {Jobb::Gruve, Jobb::Hogg, Jobb::Hogg, Jobb::Fiske}; for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[i].id, j[i]);
	for (int i = 0; i < NATT; ++i) g.Tikk(); KREV(g.laget[VED] > tall::START_VED && g.laget[STEIN] > 0 && g.laget[FISK] > 0, hvor + ": noen fikk ikke gjort jobben sin");
	const std::string s = g.Lagre(); Bygd o; KREV(o.Last(s) && o.Lagre() == s && o.biom == g.biom && o.vad == g.vad, hvor + ": lagring endrer noe"); for (int i = 0; i < 400; ++i) { o.Tikk(); g.Tikk(); } KREV(o.Lagre() == g.Lagre(), hvor + ": går annerledes etter lasting");
}

// Tilfeldig spill, der rutene og veiene regnes etter hele tiden
static void Rot(uint32_t fro, bool stort)
{
	Bygd g; if (stort) g.NyVerden(fro); else g.NyDal(fro); const std::string hvor = (stort ? "rot i verden " : "rot i dal ") + std::to_string(fro); const int hx = g.folk[0].x, hy = g.folk[0].y;
	uint32_t r = fro * 4711u + 3; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); }; for (auto& f : g.folk) g.GiJobb(f.id, Jobb(1 + slump(6)));
	for (int t = 0; t < 4 * DOGN; ++t)
	{
		if (slump(60) == 0)
		{
			const int k = slump(8), x = std::clamp(hx - 20 + slump(40), 0, g.B - 1), y = std::clamp(hy - 14 + slump(28), 0, g.H - 1);
			if (k < 3) g.GiJobb(g.folk[slump(int(g.folk.size()))].id, Jobb(1 + slump(6))); else if (k == 3) g.Bygg(Slag::Hus, x, y); else if (k == 4) g.Bygg(Slag::Lager, x, y); else if (k == 5) for (int i = 0; i < 6; ++i) g.Bygg(Slag::Aaker, std::min(x + i % 3, g.B - 1), std::min(y + i / 3, g.H - 1));
			else if (k == 6) { for (auto& [id, q] : g.ting) if ((q.slag == Slag::Tomt || q.slag == Slag::Aaker) && slump(4) == 0) { g.Fjern(id); break; } }
			else g.NyTing(Slag::Berg, x, y); // også oppå noe annet, så to ting deler rute
			Rutene(g, hvor);
		}
		std::vector<size_t> foer; for (auto& f : g.folk) foer.push_back(f.bane.size());
		const bool se = t % (stort ? 5 : 2) == 0; std::vector<uint8_t> fri; if (se) for (int i = 0; i < g.B * g.H; ++i) fri.push_back(g.Fri(i % g.B, i / g.B));
		g.Tikk(); if (t % 40 == 0) Rutene(g, hvor); if (!se || foer.size() != g.folk.size()) continue;
		bool likt = true; for (int i = 0; i < g.B * g.H; ++i) likt &= bool(fri[i]) == g.Fri(i % g.B, i / g.B); if (!likt) continue; // noe ble åpnet eller stengt i samme tikk
		for (size_t i = 0; i < foer.size(); ++i) if (g.folk[i].bane.size() > foer[i]) Veien(g, g.folk[i], hvor);
	}
	Rutene(g, hvor);
}

// Et tre i en lang vegg felles. Den som felte det, skal bære veden rett gjennom åpningen og ikke rundt veggen
static void Apning()
{
	Bygd g; g.Start(12, 10); const int l = g.NyTing(Slag::Lager, 8, 0, 3, 2); for (int y = 0; y < 9; ++y) g.NyTing(Slag::Tre, 5, y); const int a = g.NyFolk("Jo", 4, 1); g.GiJobb(a, Jobb::Hogg) /* står alt ved treet, så avstandene herfra er regnet ut før det faller */; int turer = 0;
	for (int i = 0; i < 600; ++i) { const size_t foer = g.Finn(a)->bane.size(); g.Tikk(); const Folk& f = *g.Finn(a); if (f.bane.size() > foer) { ++turer; Veien(g, f, "åpning"); } }
	KREV(turer > 2 && g.ting[l].varer[VED] >= 4, "åpning: veden kom ikke fram");
}

static void Lagring()
{
	static const char* DAL = "GARD4 12 8 2300 7 76067969 0 -2 3 24 0 0 0 18 0 30 4 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 1 3 1 8 6 4 1 1 0 0 0 0 0 0 0 0 7 0 2 4 1 1 3 2 24 0 16 26 0 0 0 0 7 0 4 2 8 6 1 1 0 0 0 0 40 0 0 0 7 0 2 Ned 5 4 3 4 3 0 7 1 4 5 0 -1 0 -1 4800 5 2305 2 0 0 -1 -1 -1 0 0 0 2 189 -1 100 102 100 100 150 100 100 0 0 0 ned 0 0 0 25 -1 -1 -1 0 0 0 Rosa 6 10 5 10 5 0 5 3 5 5 0 2 2 -1 4800 5 2233 0 1 3 -1 70 2 2 11639 1 0 0 -1 100 100 100 143 100 100 100 0 0 0 rosa 1 0 0 25 -1 -1 -1 0 0 0 SLUTT"; // laget av koden slik den var før det store kartet
	Bygd g; KREV(g.Last(DAL), "lagring: GARD4 skal kunne lastes"); if (feil) return;
	KREV(g.folk.size() == 2 && g.maalnr == 3 && g.biom.size() == 96 && std::count(g.biom.begin(), g.biom.end(), uint8_t(Biom::Skog)) == 96 && std::count(g.vad.begin(), g.vad.end(), 1) == 0, "lagring: en gammel bygd skal være ren skog");
	KREV(g.Dag() == 2 && g.tikk % DOGN == 500 * NATT / 1400 && g.folk[0].navn == "Ned" && g.folk[0].evne[int(Jobb::Hogg)] == 102 && g.folk[1].sult == 2 * 4800 && g.folk[1].plan.igjen == 11639 && g.folk[1].alder == 25 && g.Antall(VED) == 24 && g.Antall(KAAL) == 26 && g.Antall(FISK) == 16, "lagring: den gamle bygda ble endret");
	const int fisk = int(g.laget[FISK]); for (int i = 0; i < 3000; ++i) g.Tikk(); KREV(g.laget[FISK] > fisk && g.folk.size() == 2, "lagring: den gamle bygda lever ikke videre");
	KREV(g.Lagre().compare(0, 7, "GARD12 ") == 0, "lagring: feil merke");
	Bygd v, k; v.NyVerden(2); const std::string s = v.Lagre(); KREV(!k.Last(s.substr(0, s.size() / 2)), "lagring: halv fil skal avvises");
	v.biom[5] = ALLE_BIOMER; KREV(!k.Last(v.Lagre()), "lagring: et biom som ikke finnes, skal avvises"); KREV(k.BiomPaa(-1, 0) == Biom::Skog && k.BiomPaa(0, 9999) == Biom::Skog, "utenfor kartet skal telle som skog");
}

// Hvor mange som står for tett: berg side ved side, og trær eller spirer oppå, like ved eller foran et berg
static int Tett(const Bygd& g)
{
	const auto er = [&](int x, int y, Slag s) { const Ting* t = g.Paa(x, y); return t && t->slag == s; }; int n = 0;
	for (auto& [id, t] : g.ting) if (t.slag == Slag::Berg) { for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) n += er(t.x + a, t.y + b, Slag::Tre) + er(t.x + a, t.y + b, Slag::Spire); }
	return n;
}

// Trær, spirer og planter som står inntil vann, også på skrå. Kjempetrærne skal ha to ruter fri til siden
static int Vaate(const Bygd& g)
{
	int n = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Tre || t.slag == Slag::Spire || t.slag == Slag::Plante) { const int l = g.BiomPaa(t.x, t.y) == Biom::Kjempe ? 2 : 1; bool vaat = false; for (int y = std::max(0, t.y - 1); y <= std::min(g.H - 1, t.y + 1); ++y) for (int x = std::max(0, t.x - l); x <= std::min(g.B - 1, t.x + l); ++x) vaat |= g.vann[size_t(y) * g.B + x] || g.vad[size_t(y) * g.B + x]; n += vaat; }
	return n;
}

// Trær og stein er tegnet større enn ruten sin, og skal ha luft i nye daler. Gamle bygder ryddes når de lastes, uten at noe spilleren har, blir borte
static void Luft()
{
	for (uint32_t fro = 0; fro < 300; ++fro)
	{
		const std::string hvor = "luft i dal " + std::to_string(fro); Bygd g; g.NyDal(fro); int berg = 0, traer = 0; for (auto& [id, t] : g.ting) { berg += t.slag == Slag::Berg; traer += t.slag == Slag::Tre; }
		KREV(Vaate(g) == 0, hvor + ": trær i vannkanten"); KREV(Tett(g) == 0, hvor + ": " + std::to_string(Tett(g)) + " trær og berg står for tett"); KREV(berg >= 10 && traer >= 300, hvor + ": bare " + std::to_string(berg) + " berg og " + std::to_string(traer) + " trær");
	}
	for (uint32_t fro = 0; fro < 40; ++fro)
	{
		const std::string hvor = "gammel, tett bygd " + std::to_string(fro); Bygd g; g.NyDal(fro); uint32_t r = fro * 4711u + 3; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); };
		for (int i = 0; i < 3; ++i) g.Bygg(i ? Slag::Hus : Slag::Lager, g.folk[0].x - 4 + 5 * i, g.folk[0].y + 4); for (auto& f : g.folk) g.GiJobb(f.id, Jobb(1 + slump(6)));
		for (int i = 0; i < DOGN; ++i) g.Tikk(); // så noen er midt i arbeidet
		for (int i = 0; i < 400; ++i) { const int x = slump(g.B), y = slump(g.H); bool folk = false; for (auto& f : g.folk) folk |= (f.x == x && f.y == y) || (f.tx == x && f.ty == y); if (g.Fri(x, y) && !g.Paa(x, y) && !folk) g.NyTing(i % 3 ? Slag::Berg : Slag::Tre, x, y); }
		for (auto& f : g.folk) { f.plan = Plan(); f.bane.clear(); } for (int i = 0; i < 300; ++i) g.Tikk();
		std::string gammel = g.Lagre(); { Bygd k; KREV(k.Last(gammel) && k.Lagre() == gammel, hvor + ": en ny lagring skal lastes urørt"); }
		const size_t merke = gammel.rfind("KNAUS "); KREV(merke != std::string::npos, hvor + ": lagringen mangler merke"); if (merke != std::string::npos) gammel.erase(merke, 6); // slik så lagringene ut før
		Bygd n; KREV(Tett(g) > 0 && n.Last(gammel), hvor + ": kunne ikke lastes"); KREV(Tett(n) == 0, hvor + ": " + std::to_string(Tett(n)) + " står fortsatt for tett"); KREV(Vaate(g) > 0 && Vaate(n) == 0, hvor + ": trær står fortsatt i vannkanten");
		{ std::string midt = gammel; midt.insert(merke, "LUFT "); Bygd q; KREV(q.Last(midt) && Vaate(q) == 0 && Tett(q) >= Tett(n), hvor + ": lagringen fra før trærne gikk bort fra vannet"); size_t berg = 0, igjen = 0; long long stein = 0, stein2 = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Berg) { ++berg; stein += t.mengde; } for (auto& [id, t] : q.ting) if (t.slag == Slag::Berg) { ++igjen; stein2 += t.mengde; const auto f = g.ting.find(id); KREV(f != g.ting.end() && f->second.x == t.x && f->second.y == t.y, hvor + ": et berg flyttet seg"); } KREV(igjen > 0 && igjen < berg && stein == stein2, hvor + ": bergene samles, og all steinen skal være med"); }
		long long foer = 0, etter = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Berg) foer += t.mengde; for (auto& [id, t] : n.ting) if (t.slag == Slag::Berg) etter += t.mengde; KREV(foer == etter, hvor + ": stein i bergene ble borte");
		bool likt = n.folk.size() == g.folk.size(); for (auto& [id, t] : g.ting) if (t.slag != Slag::Berg && t.slag != Slag::Tre && t.slag != Slag::Spire) { const auto i = n.ting.find(id); likt &= i != n.ting.end() && i->second.slag == t.slag && i->second.x == t.x && i->second.y == t.y && std::equal(t.varer, t.varer + VARER, i->second.varer); }
		KREV(likt, hvor + ": noe spilleren har, ble endret"); for (int v = 0; v < VARER; ++v) KREV(n.Antall(Vare(v)) == g.Antall(Vare(v)) && n.laget[v] == g.laget[v] && n.brukt[v] == g.brukt[v], hvor + ": varer ble borte");
		Bygd to; const std::string s = n.Lagre(); KREV(to.Last(s) && to.Lagre() == s, hvor + ": ryddes to ganger"); for (int i = 0; i < 2000; ++i) { n.Tikk(); to.Tikk(); } KREV(n.Lagre() == to.Lagre(), hvor + ": går annerledes etter lasting"); Rutene(n, hvor);
		for (int v = 0; v < VARER; ++v) { long long finnes = 0; for (auto& [id, t] : n.ting) finnes += t.varer[v]; for (auto& f : n.folk) if (f.vare == v) finnes += f.antall; KREV(finnes == n.laget[v] - n.brukt[v], hvor + ": regnskapet stemmer ikke"); }
	}
}

int main()
{
	Apning(); Lagring(); Luft(); printf("Enkeltprøver ferdige\n");
	std::vector<std::thread> t; std::atomic<int> n{0}; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) t.emplace_back([&] { for (int k; (k = n++) < 72;) { if (k < 12) Rot(uint32_t(k + 1), true); else if (k < 32) Rot(uint32_t(k), false); else Ny(uint32_t(k - 31)); } });
	for (auto& q : t) q.join();
	{ // bare til opplysning, for tiden avhenger av maskinen
		Bygd g; g.NyVerden(1); for (int i = 0; i < 8; ++i) g.NyFolk("F" + std::to_string(i), g.folk[0].x - 2 + i % 4, g.folk[0].y + 1 + i / 4); for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, Jobb(1 + i % 6));
		const auto a = std::chrono::steady_clock::now(); for (int i = 0; i < DOGN; ++i) g.Tikk(); printf("12 folk på det store kartet: %.2f ms per tikk\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / DOGN);
	}
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
