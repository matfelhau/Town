// Prøver at ingen blir stengt inne: bygg som stenger, blir nektet, hus venter til alle er ute, og den som alt er innestengt, kommer seg ut.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <queue>
#include <set>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static std::atomic<int> husTall{0}, nektetTall{0};
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

static bool Fast(Slag s) { return s == Slag::Hus || s == Slag::Sankerhytte || s == Slag::Skogvokterhytte; } // ingen går gjennom dem
// Egen utregning av hvor noen kan gå. Deler ingen kode med reglene
// Med planlagt regnes hus som ennå ikke er bygd, som ferdige
static std::vector<char> Naabart(const Bygd& g, int x, int y, bool planlagt = false)
{
	std::vector<char> s(size_t(g.B) * g.H, 0); std::queue<std::pair<int, int>> q; q.push({x, y}); s[size_t(y) * g.B + x] = 1;
	while (!q.empty()) { const auto [a, b] = q.front(); q.pop(); const int n[4][2] = {{a + 1, b}, {a - 1, b}, {a, b + 1}, {a, b - 1}}; for (auto& p : n) if (g.Fri(p[0], p[1]) && !(planlagt && g.Paa(p[0], p[1]) && g.Paa(p[0], p[1])->slag == Slag::Tomt && Fast(g.Paa(p[0], p[1])->blir)) && !s[size_t(p[1]) * g.B + p[0]]) { s[size_t(p[1]) * g.B + p[0]] = 1; q.push({p[0], p[1]}); } }
	return s;
}
static bool Ved(const Bygd& g, const std::vector<char>& s, const Ting& t) { for (int y = t.y - 1; y <= t.y + t.h; ++y) for (int x = t.x - 1; x <= t.x + t.b; ++x) { const bool ix = x >= t.x && x < t.x + t.b, iy = y >= t.y && y < t.y + t.h; if ((ix || iy) && x >= 0 && y >= 0 && x < g.B && y < g.H && s[size_t(y) * g.B + x]) return true; } return false; }
static bool TilLager(const Bygd& g, const Folk& f) { const auto s = Naabart(g, f.tx, f.ty); for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager && Ved(g, s, t)) return true; return false; }
// Den som sto der huset nettopp ble ferdig, flyttes ut på neste tikk
static bool SlippesUt(const Bygd& g, int id) { Bygd n = g; const Folk* f = n.Finn(id); if (n.Fri(f->tx, f->ty)) return false; n.Tikk(); f = n.Finn(id); return n.Fri(f->tx, f->ty) && TilLager(n, *f); }
static int Tell(const Bygd& g, Slag s) { int n = 0; for (auto& [id, t] : g.ting) n += t.slag == s; return n; }

// Et smalt land med vann over og under, så et hus på fire ganger tre kan fylle hele bredden
static Bygd Stripe(int hoyde)
{
	Bygd g; g.Start(30, 12); for (int y = 0; y < 12; ++y) for (int x = 0; x < 30; ++x) if (y < 4 || y >= 4 + hoyde) g.vann[size_t(y) * 30 + x] = 1;
	g.NyTing(Slag::Baal, 3, 5); const int l = g.NyTing(Slag::Lager, 5, 4, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, 100); g.GiVarer(l, STEIN, 50); return g;
}

static void Nekter()
{
	{ Bygd g = Stripe(3); g.NyFolk("Bo", 2, 4); KREV(g.KanBygge(Slag::Hus, 14, 4), "nekter: ingen er på den andre siden"); g.NyFolk("Ned", 25, 5); KREV(g.Hindring(Slag::Hus, 14, 4) == Byggfeil::Stenger && g.Bygg(Slag::Hus, 14, 4) < 0, "nekter: Ned ville blitt stengt inne"); KREV(g.KanBygge(Slag::Lager, 14, 4), "nekter: et lager kan man gå over"); KREV(g.Hindring(Slag::Hus, 5, 4) == Byggfeil::Opptatt, "nekter: feil grunn"); KREV(std::string(Bygd::Tekst(Byggfeil::Stenger)) == "This would block the way", "nekter: feil tekst"); }
	for (Slag s : {Slag::Lager, Slag::Aaker, Slag::Hus}) { Bygd g = Stripe(3); int b, h; Bygd::Storrelse(s, b, h); g.NyTing(s, 24, 4, b, h); KREV(!g.KanBygge(Slag::Hus, 14, 4), "nekter: noe spilleren har bygd, ville blitt stengt ute"); }
	{ Bygd g = Stripe(4); g.NyFolk("Ned", 25, 5); KREV(g.KanBygge(Slag::Hus, 14, 4), "nekter: det er plass til å gå forbi"); }
	{ // to tomter som stenger sammen
		Bygd g = Stripe(6); g.NyFolk("Ned", 25, 5); KREV(g.Bygg(Slag::Hus, 14, 4) > 0, "nekter: det første huset er greit"); KREV(g.Hindring(Slag::Hus, 14, 7) == Byggfeil::Stenger, "nekter: to tomter stenger sammen"); KREV(g.KanBygge(Slag::Hus, 20, 4), "nekter: to hus med vei mellom er greit"); }
	{ // ingenting nytt bak et hus som snart stenger
		Bygd g = Stripe(3); g.NyFolk("Bo", 2, 4); KREV(g.Bygg(Slag::Hus, 14, 4) > 0, "nekter: ingen er der ennå"); for (Slag s : {Slag::Lager, Slag::Aaker, Slag::Hus}) KREV(g.Hindring(s, 22, 4) == Byggfeil::Stenger, "nekter: kan ikke bygge der ingen snart kommer til"); KREV(g.KanBygge(Slag::Aaker, 10, 5), "nekter: på denne siden er det greit"); }
	for (Slag s : {Slag::Hus, Slag::Lager, Slag::Aaker, Slag::Sankerhytte, Slag::Skogvokterhytte}) // en glenne bak trær: ingen kommer fram før ett av dem er hogd
	{
		Bygd g = Stripe(5); for (int y = 4; y < 9; ++y) g.NyTing(Slag::Tre, 14, y); KREV(g.Hindring(s, 20, 5) == Byggfeil::IngenVei && g.Bygg(s, 20, 5) < 0, "nekter: ingen kommer fram til glennen"); KREV(g.KanBygge(s, 9, 5), "nekter: foran trærne skal det gå");
		const int bo = g.NyFolk("Bo", 10, 6); g.GiJobb(bo, Jobb::Hogg); for (int i = 0; i < DOGN && Tell(g, Slag::Tre) == 5; ++i) g.Tikk(); KREV(Tell(g, Slag::Tre) < 5 && g.KanBygge(s, 20, 5), "nekter: med et hogd tre er det vei");
	}
	{ // en lomme mellom vann og egne hus: et nytt hus der ville stått som tomt for alltid
		Bygd g = Stripe(3); g.NyFolk("Bo", 2, 4); g.NyTing(Slag::Hus, 14, 4, 4, 3); for (Slag s : {Slag::Hus, Slag::Lager, Slag::Aaker, Slag::Sankerhytte}) KREV(g.Hindring(s, 21, 4) == Byggfeil::IngenVei && g.Bygg(s, 21, 4) < 0, "nekter: lommen er alt stengt av vann og et hus");
		Bygd t = Stripe(3); t.NyFolk("Bo", 2, 4); KREV(t.Bygg(Slag::Hus, 14, 4) > 0 && t.Bygg(Slag::Hus, 21, 4) < 0, "nekter: lommen blir stengt når det første huset står ferdig");
	}
	{ Bygd g; g.Start(20, 12); g.NyFolk("Bo", 5, 5); KREV(g.KanBygge(Slag::Hus, 0, 0) && g.KanBygge(Slag::Hus, 16, 9), "nekter: uten bål og i hjørnene skal det gå"); }
}

// Et nytt bygg kan ta den siste ruten ved naboen, og nye folk skal ikke havne i en lomme ved bålet
static void Lommer()
{
	for (Slag nabo : {Slag::Hus, Slag::Sankerhytte}) for (Slag ny : {Slag::Hus, Slag::Skogvokterhytte})
	{
		Bygd g; g.Start(36, 20); g.NyTing(Slag::Baal, 3, 15); g.NyTing(Slag::Lager, 5, 14, 3, 2); int b, h; Bygd::Storrelse(nabo, b, h); g.NyTing(nabo, 10, 5, b, h); KREV(g.KanBygge(ny, 10 + b, 5), "lommer: det er fortsatt vei rundt");
		for (int x = 10; x < 10 + b; ++x) { g.NyTing(Slag::Berg, x, 4); g.NyTing(Slag::Berg, x, 5 + h); }
		for (int y = 5; y < 5 + h; ++y) g.NyTing(Slag::Berg, 9, y);
		int nb, nh; Bygd::Storrelse(ny, nb, nh); for (int y = 5 + nh; y < 5 + h; ++y) g.NyTing(Slag::Berg, 10 + b, y); // er det nye bygget lavere, står det ellers igjen en rute
		KREV(g.Hindring(ny, 10 + b, 5) == Byggfeil::Stenger, "lommer: tok den siste ruten ved naboen"); KREV(g.KanBygge(ny, 11 + b, 5), "lommer: med en rute imellom går det bra");
	}
	Bygd g; g.Start(30, 20); g.NyTing(Slag::Baal, 12, 8); const int l = g.NyTing(Slag::Lager, 4, 3, 3, 2); g.GiVarer(l, KAAL, 100); g.NyTing(Slag::Hus, 20, 3, 4, 3); g.NyTing(Slag::Berg, 11, 9); g.NyTing(Slag::Berg, 13, 9); g.NyTing(Slag::Berg, 12, 10); g.NyFolk("Bo", 8, 8); g.NyFolk("Ned", 9, 8);
	for (int i = 0; i < 3 * DOGN && g.folk.size() < 3; ++i) g.Tikk(); KREV(g.folk.size() == 3, "lommer: ingen kom"); const auto s = Naabart(g, g.ting[l].x, g.ting[l].y); for (auto& f : g.folk) KREV(s[size_t(f.ty) * g.B + f.tx], "lommer: " + f.navn + " kom inn i en lomme");
}

static void Venter()
{
	// Ned går inn bak huset etter at tomta er satt. Huset skal vente til Ned er ute igjen
	Bygd g = Stripe(3); const int bo = g.NyFolk("Bo", 10, 5), ned = g.NyFolk("Ned", 11, 5), h = g.Bygg(Slag::Hus, 14, 4); g.Finn(bo)->evne[int(Jobb::Bygg)] = 200; Bygd::Husker(*g.Finn(bo)); g.GiJobb(bo, Jobb::Bygg); bool inne = false, utenfor = true, ventet = false;
	for (int i = 0; i < 6000 && g.ting[h].slag == Slag::Tomt; ++i) { if (i < 1700 && (i % 90 == 0 || g.Finn(ned)->plan.jobb != Jobb::Ingen)) g.GiOppgave(ned, 24, 5); /* ellers går Ned tilbake av seg selv, eller for å hjelpe til med huset */ g.Tikk(); const Folk& n = *g.Finn(ned); inne |= n.x > 17; if (i == 1700) { ventet = g.ting[h].arbeid <= 1; KREV(n.x > 17, "venter: Ned skulle vært på den andre siden"); g.GiOppgave(ned, 9, 5); } if (g.ting[h].slag == Slag::Hus) for (auto& f : g.folk) utenfor &= TilLager(g, f); }
	KREV(inne && utenfor, "venter: noen ble stengt inne"); KREV(ventet, "venter: huset var ikke klart til å bli ferdig mens Ned var bak det"); KREV(g.ting[h].slag == Slag::Hus, "venter: huset ble aldri ferdig");
	{ // byggeren kommer fra feil side
		Bygd k = Stripe(3); const int t = k.Bygg(Slag::Hus, 14, 4); k.ting[t].varer[VED] = husbygg::HUS_VED; k.ting[t].varer[STEIN] = husbygg::HUS_STEIN; k.laget[VED] += husbygg::HUS_VED; k.laget[STEIN] += husbygg::HUS_STEIN; const int a = k.NyFolk("Ida", 22, 5); k.GiJobb(a, Jobb::Bygg); for (int i = 0; i < 2 * husbygg::ARBEID_HUS / 100; ++i) k.Tikk(); KREV(k.ting[t].slag == Slag::Hus && TilLager(k, *k.Finn(a)), "venter: byggeren stengte seg selv inne"); }
}

static void Ut()
{
	const auto prov = [](const char* hva, Slag s, bool barn, int tykk)
	{
		Bygd g = Stripe(3); for (int i = 0; i < tykk; ++i) { if (s == Slag::Hus) { g.NyTing(s, 14 + 4 * i, 4, 4, 3); continue; } for (int y = 4; y < 7; ++y) g.NyTing(s, 14 + i, y); } if (s == Slag::Berg) for (auto& [id, t] : g.ting) if (t.slag == s) t.mengde = 6;
		const int bo = g.NyFolk("Bo", 2, 4), a = g.NyFolk("Ned", 25, 5); if (barn) { Folk& f = *g.Finn(a); f.barn = true; f.alder = 1; f.figur = "barn1"; f.mor = bo; }
		bool fri = false; int n = 0; for (; n < DOGN && !fri; ++n) { g.Tikk(); fri = TilLager(g, *g.Finn(a)); } KREV(fri, std::string("ut: kom seg ikke ut gjennom ") + hva);
		for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); if (const Folk* f = g.Finn(a)) KREV(f->sult > 0, std::string("ut: sultet bak ") + hva); } long long v[VARER] = {}; for (auto& [id, t] : g.ting) for (int i = 0; i < VARER; ++i) v[i] += t.varer[i]; for (auto& f : g.folk) if (f.antall) v[f.vare] += f.antall; for (int i = 0; i < VARER; ++i) KREV(v[i] == g.laget[i] - g.brukt[i], std::string("ut: regnskapet stemmer ikke etter ") + hva);
	};
	prov("trær", Slag::Tre, false, 3); prov("berg", Slag::Berg, false, 1); prov("et hus", Slag::Hus, false, 1); prov("to hus på rad", Slag::Hus, false, 2); prov("trær som barn", Slag::Tre, true, 3); prov("et hus som barn", Slag::Hus, true, 1);
	{ // helt omgitt av vann: sier fra, men gjør ingenting rart
		Bygd g = Stripe(3); for (int y = 0; y < 12; ++y) g.vann[size_t(y) * 30 + 15] = 1; g.NyTing(Slag::Haug, 1, 6); g.NyFolk("Ned", 25, 5); for (int i = 0; i < 500; ++i) g.Tikk(); KREV(g.folk[0].x > 15, "ut: gikk over vannet"); }
}

// Bygger så tett det går, overalt der det er lov, og ser at alle alltid kan nå lageret
static void Tett(uint32_t fro)
{
	const std::string hvor = "tett dal " + std::to_string(fro); Bygd g; g.NyDal(fro); int l = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) l = id;
	uint32_t r = fro * 6151u + 9; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); }; for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[i].id, i < 2 ? Jobb::Bygg : i == 2 ? Jobb::Hogg : Jobb::Ingen); int nektet = 0; std::set<int> naadd, midt;
	for (int t = 0; t < 10 * DOGN; ++t)
	{
		if (t % 200 == 0) for (int v : {int(VED), int(STEIN), int(KAAL)}) if (g.ting[l].varer[v] < 100) g.GiVarer(l, Vare(v), 40);
		if (t % 150 == 0) for (int i = 0; i < 40; ++i) { const int x = 12 + slump(22), y = 8 + slump(18); const Slag s = slump(5) ? slump(4) ? Slag::Hus : slump(2) ? Slag::Sankerhytte : Slag::Skogvokterhytte : slump(2) ? Slag::Aaker : Slag::Lager; if (g.Hindring(s, x, y) == Byggfeil::Stenger) ++nektet; if (Tell(g, Slag::Tomt) < 4 && g.Bygg(s, x, y) >= 0) break; }
		if (t % 400 == 0) for (auto& f : g.folk) if (!f.barn && slump(3) == 0) g.GiJobb(f.id, slump(2) ? Jobb::Bygg : Jobb(slump(int(Jobb::Antall))));
		if (t % 700 == 0 && slump(2)) { auto& f = g.folk[size_t(slump(int(g.folk.size())))]; g.GiOppgave(f.id, 12 + slump(22), 8 + slump(18)); }
		g.Tikk(); if (t % 25) continue;
		const auto s = Naabart(g, g.ting[l].x, g.ting[l].y), p = Naabart(g, g.ting[l].x, g.ting[l].y, true); for (auto& f : g.folk) { KREV(s[size_t(f.ty) * g.B + f.tx] || SlippesUt(g, f.id), hvor + ": " + f.navn + " er stengt inne dag " + std::to_string(g.Dag())); KREV(f.sult > 0, hvor + ": " + f.navn + " sulter"); }
		for (auto& [id, q] : g.ting) if (Fast(q.slag) || q.slag == Slag::Lager || q.slag == Slag::Aaker || q.slag == Slag::Tomt) { if (Ved(g, p, q)) naadd.insert(id); KREV(!naadd.count(id) || Ved(g, s, q), hvor + ": noe bygd kan ikke nås lenger"); } // en glenne i skogen kan ha vært stengt hele tiden, eller åpnet seg bare over en tomt
	}
	for (Slag s : {Slag::Hus, Slag::Sankerhytte, Slag::Skogvokterhytte}) husTall += Tell(g, s); nektetTall += nektet;
}

// Skogvoktere i den tetteste skogen planter i tre år. Den som kunne nå lageret før et tre ble satt, skal kunne det etterpå
static std::atomic<int> plantetTall{0};
static void Skogvoktere(uint32_t fro)
{
	const std::string hvor = "skogvoktere i dal " + std::to_string(fro); Bygd g; g.NyDal(fro); int l = 0, hytter = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) l = id;
	for (int n = 0; n < 2; ++n)
	{
		const auto s = Naabart(g, g.folk[0].tx, g.folk[0].ty); int flest = -1, hx = 0, hy = 0; for (int y = 3; y < g.H - 4; ++y) for (int x = 3; x < g.B - 4; ++x) if (g.KanBygge(Slag::Skogvokterhytte, x, y)) { Ting t; t.x = x; t.y = y; t.b = 3; t.h = 2; if (!Ved(g, s, t)) continue; if (const int k = g.Skogen(Slag::Skogvokterhytte, x, y).gamle; k > flest) { flest = k; hx = x; hy = y; } }
		if (flest >= 0) { g.NyTing(Slag::Skogvokterhytte, hx, hy, 3, 2); ++hytter; }
	}
	KREV(hytter > 0, hvor + ": ingen hytte"); for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Skog); std::set<int> foer; for (auto& [id, t] : g.ting) if (t.slag == Slag::Plante) foer.insert(id);
	std::vector<char> da = Naabart(g, g.ting[l].x, g.ting[l].y);
	for (int t = 0; t < 3 * 4 * AARSDAGER * DOGN; ++t)
	{
		if (t % 200 == 0) { for (int v : {int(VED), int(KAAL)}) if (g.ting[l].varer[v] < 100) g.GiVarer(l, Vare(v), 40); for (auto& [id, q] : g.ting) if (q.slag == Slag::Skogvokterhytte) { g.brukt[VED] += q.varer[VED]; q.varer[VED] = 0; } }
		if (t % 1500 == 0) for (int i = 0; i < 4; ++i) g.GiOppgave(g.folk[size_t(i)].id, g.ting[l].x + 4 + i, g.ting[l].y + 3); // ut av skogen og inn igjen
		if (t % 1500 == 40) for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Skog);
		g.Tikk(); bool ny = false; for (int id : g.Alle(Slag::Plante)) ny |= foer.insert(id).second && ++plantetTall; if (!ny && t % 10) continue;
		const auto s = Naabart(g, g.ting[l].x, g.ting[l].y); if (ny) for (auto& f : g.folk) KREV(s[size_t(f.ty) * g.B + f.tx] || !da[size_t(f.ty) * g.B + f.tx], hvor + ": " + f.navn + " ble plantet inne dag " + std::to_string(g.Dag()));
		if (ny) for (auto& [id, q] : g.ting) if (Fast(q.slag) || q.slag == Slag::Lager) KREV(Ved(g, s, q) || !Ved(g, da, q), hvor + ": et bygg ble plantet inne dag " + std::to_string(g.Dag()));
		da = s;
	}
}

int main(int antall, char** ord)
{
	if (antall == 3) { for (int k = std::atoi(ord[1]); k <= std::atoi(ord[2]); ++k) Tett(uint32_t(k)); printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0; } // bare dalene fra og med det første tallet til og med det andre
	Nekter(); Lommer(); Venter(); Ut(); printf("Enkeltprøver ferdige\n");
	std::vector<std::thread> t; std::atomic<int> n{0}; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) t.emplace_back([&] { for (int k; (k = n++) < 116;) if (k < 96) Tett(uint32_t(k + 1)); else Skogvoktere(uint32_t(k - 95)); }); for (auto& q : t) q.join();
	KREV(plantetTall > 2000, "skogvoktere: for lite plantet til å prøve noe"); printf("%d trær plantet av skogvoktere i 20 daler\n", plantetTall.load());
	KREV(husTall > 700 && nektetTall > 100, "tett: for lite bygd til å prøve noe"); printf("%d hus og hytter i 96 daler, %d plasser nektet fordi de ville stengt\n", husTall.load(), nektetTall.load());
	{ // bare til opplysning: det spørres for hvert bilde mens spilleren peker
		Bygd g; g.NyVerden(1); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 40; ++i) g.Bygg(Slag::Hus, x - 12 + 7 * (i % 5), y - 8 + 5 * (i / 5)); int ja = 0; const auto a = std::chrono::steady_clock::now(); for (int i = 0; i < 1000; ++i) ja += g.KanBygge(Slag::Hus, x - 15 + i % 30, y - 10 + i / 30 % 20);
		printf("KanBygge på det store kartet: %.0f mikrosekunder i snitt, %d av 1000 var lov\n", std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count() / 1000, ja);
	}
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
