// Prøver at folk faktisk fungerer: ingen står fast uten grunn, ingen tar samme jobb, ingen varer forsvinner eller dobles.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <queue>
#include <set>
#include <thread>
#include <tuple>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> alle{0}; static thread_local long long sjekker = 0; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

// Egen, uavhengig utregning av hvor noen kan gå. Deler ingen kode med reglene.
static std::vector<char> Naabart(const Bygd& g, const Folk& f)
{
	std::vector<char> s(g.B * g.H, 0); std::queue<int> q; q.push(f.y * g.B + f.x); s[f.y * g.B + f.x] = 1;
	while (!q.empty()) { const int r = q.front(), x = r % g.B, y = r / g.B; q.pop(); const int n[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}}; for (auto& p : n) if (g.Fri(p[0], p[1]) && !s[p[1] * g.B + p[0]]) { s[p[1] * g.B + p[0]] = 1; q.push(p[1] * g.B + p[0]); } }
	return s;
}

static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {};
	for (auto& [id, t] : g.ting) { for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; KREV(t.varer[v] >= 0, hvor + ": negativt antall"); } if (t.slag == Slag::Lager) for (int m : t.varer) KREV(m <= g.Rommer(t), hvor + ": lageret er overfylt"); if (t.slag == Slag::Haug) KREV(t.sum() > 0, hvor + ": tom haug"); }
	for (auto& f : g.folk) { if (f.antall) n[f.vare] += f.antall; KREV(f.antall >= 0 && f.antall <= f.plass, hvor + ": " + f.navn + " bærer for mye"); }
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke, finnes " + std::to_string(n[v]) + ", skal være " + std::to_string(g.laget[v] - g.brukt[v]));
	std::set<std::pair<int, int>> tatt;
	for (auto& f : g.folk) if (f.plan.gjor == Gjor::Arbeid && f.plan.jobb != Jobb::Bygg) KREV(tatt.insert({f.plan.maal, f.plan.maal < 0 ? f.plan.rute : 0}).second, hvor + ": to gjør samme jobb");
}

// Står noen stille selv om det finnes noe å gjøre?
struct Vakt;
static int& Sett(Vakt& v, size_t i); // hvor mange tikk på rad noen sto stille med noe å gjøre
static void IngenLater(const Bygd& g, const std::string& hvor, Vakt& vakt)
{
	if (g.Natt()) return;
	for (auto& f : g.folk)
	{
		int& sett = Sett(vakt, size_t(&f - g.folk.data())); const int foer = sett; sett = 0; if (f.plan.gjor != Gjor::Ingenting || f.barn || g.Samlingen(f)) continue; // barn leker, og den som er på en begravelse eller et marked, skal stå der. Teksten om hva hen gjør, sier hvorfor
		bool unngaar = false; for (auto [k, t] : f.unngaa) unngaar |= t > g.tikk; if (unngaar) continue;
		const auto s = Naabart(g, f); auto ved = [&](const Ting& t, bool oppaa) { for (int y = t.y - 1; y <= t.y + t.h; ++y) for (int x = t.x - 1; x <= t.x + t.b; ++x) { const bool ix = x >= t.x && x < t.x + t.b, iy = y >= t.y && y < t.y + t.h; if (oppaa ? !(ix && iy) : ix == iy) continue; if (x >= 0 && y >= 0 && x < g.B && y < g.H && s[y * g.B + x]) return true; } return false; };
		int rom[VARER] = {}, paaLager[VARER] = {}; for (auto& [id, t] : g.ting) if ((t.slag == Slag::Lager || t.slag == Slag::Haug) && ved(t, true)) { for (int v = 0; v < VARER; ++v) { if (t.slag == Slag::Lager) rom[v] += g.Rommer(t) - t.varer[v]; paaLager[v] += t.varer[v]; } }
		for (auto& a : g.folk) { if (a.antall) rom[a.vare] -= a.antall; if (a.id != f.id && a.plan.vare >= 0) rom[a.plan.vare] -= a.plan.antall; if (a.plan.gjor == Gjor::Hent || a.plan.gjor == Gjor::Spis) paaLager[a.plan.vare] -= a.plan.antall; }
		std::set<int> tatt; for (auto& a : g.folk) if (a.id != f.id) tatt.insert(a.plan.maal);
		std::string kan; const int gir = f.jobb == Jobb::Hogg ? 4 : f.jobb == Jobb::Dyrk ? 3 : 2;
		for (auto& [id, t] : g.ting)
		{
			if (tatt.count(id)) continue;
			if (f.jobb == Jobb::Hogg && t.slag == Slag::Tre && rom[VED] >= gir && ved(t, false)) kan = "hogge";
			if (f.jobb == Jobb::Gruve && t.slag == Slag::Berg && rom[STEIN] >= gir && ved(t, false)) kan = "hakke stein";
			if (f.jobb == Jobb::Dyrk && t.slag == Slag::Aaker && ved(t, true) && ((g.Tid() != Aarstid::Vinter && (!t.saadd || (t.mengde < Bygd::Moden() && !t.vaat))) || (t.mengde >= Bygd::Moden() && rom[KAAL] >= gir))) kan = "dyrke";
			if (t.slag == Slag::Haug && ved(t, true)) for (int v = 0; v < VARER; ++v) if (t.varer[v] > 0 && rom[v] > 0) kan = "rydde";
			if ((f.jobb == Jobb::Bygg || f.jobb == Jobb::Baer) && t.slag == Slag::Tomt && ved(t, false))
			{
				int p[VARER] = {}; Bygd::Pris(t.blir, p[VED], p[STEIN]); bool alt = true;
				for (int v : {0, 1}) { int m = p[v] - t.varer[v]; if (m > 0) alt = false; for (auto& a : g.folk) if (a.tilTomt == id) m -= a.vare == v ? a.antall : 0, m -= a.plan.gjor == Gjor::Hent && a.plan.vare == v ? a.plan.antall : 0; if (m > 0 && paaLager[v] > (v == VED ? g.Vedreserve(t) : 0)) /* veden til vinternettene skal ligge */ kan = "hente til tomta"; }
				if (alt && f.jobb == Jobb::Bygg) kan = "bygge";
			}
		}
		if (!kan.empty()) sett = foer + 1;
		KREV(sett < 8, hvor + ": " + f.navn + " står stille, men kunne " + kan + ". Sier: " + Bygd::Tekst(f.grunn));
		KREV(f.grunn != Grunn::Ingen || f.neste <= g.tikk + 1, hvor + ": " + f.navn + " står stille uten å si hvorfor");
	}
}

struct Vakt // slår ut hvis noen har en plan som ikke kommer videre
{
	std::vector<std::tuple<int, int, int, int, int>> sist; std::vector<int> tid, sett, tomt, bar;
	void Se(const Bygd& g, const std::string& hvor)
	{
		sist.resize(g.folk.size()); tid.resize(g.folk.size(), g.tikk); tomt.resize(g.folk.size()); sett.resize(g.folk.size()); bar.resize(g.folk.size());
		for (size_t i = 0; i < g.folk.size(); ++i)
		{
			const Folk& f = g.folk[i]; const bool uten = f.plan.gjor == Gjor::Ingenting && !g.Samlingen(f);
			if (f.antall != bar[i]) { bar[i] = f.antall; sett[i] = 0; } // hentet eller leverte noe nå: det er framgang, også når lageret og tomta ligger inntil hverandre
			// å bytte plan hele tiden uten å si hvorfor er også å stå fast
			tomt[i] = uten && f.grunn == Grunn::Ingen ? tomt[i] + 10 : tomt[i] > 0 ? tomt[i] - 1 : 0; KREV(tomt[i] < 300, hvor + ": " + f.navn + " bytter plan uten å få gjort noe"); if (tomt[i] >= 300) tomt[i] = 0;
		}
		for (size_t i = 0; i < g.folk.size(); ++i) { auto& f = g.folk[i]; auto n = std::make_tuple(f.x, f.y, f.steg, f.plan.igjen - f.skoledag.tid /* et barn som hjelper, står stille mens tiden teller */, int(f.plan.gjor) * 1000 + f.antall); if (n != sist[i] || f.plan.gjor == Gjor::Sov || f.plan.gjor == Gjor::Ingenting) { sist[i] = n; tid[i] = g.tikk; } KREV(g.tikk - tid[i] < 50, hvor + ": " + f.navn + " står fast midt i en jobb"); if (g.tikk - tid[i] >= 50) tid[i] = g.tikk; }
	}
};
static int& Sett(Vakt& v, size_t i) { if (v.sett.size() <= i) v.sett.resize(i + 1); return v.sett[i]; }
// er noen mistenkt, ses det etter hvert eneste tikk til saken er klar. En jobb som er ledig i ett tikk mellom to andre, teller ikke
static bool Mistenkt(const Vakt& v) { for (int n : v.sett) if (n) return true; return false; }
static void Kjor(Bygd& g, int tikk, const std::string& hvor) { Vakt v; for (int i = 0; i < tikk; ++i) { g.Tikk(); Regnskap(g, hvor); v.Se(g, hvor); if (i % 7 == 0 || Mistenkt(v)) IngenLater(g, hvor, v); } }
static Bygd Tomt(int b = 24, int h = 16) { Bygd g; g.Start(b, h); return g; }

static void Uovd(Bygd& g) { for (Folk& f : g.folk) { f.person.ferdighet[int(person::Fag::Bygg)] = 0; Bygd::Vis(f); } } // ingen kan bygge, så de rekker ikke å lære å spare materialer. Da kan prisen regnes ut. Sparingen prøves i bonus_test

static void Hver()
{
	{ Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); for (int i = 0; i < 6; ++i) g.NyTing(Slag::Tre, 15 + i, 8); const int a = g.NyFolk("Bo", 5, 5); KREV(g.GiOppgave(a, 16, 8), "hogst: fikk ikke oppgaven"); KREV(g.Finn(a)->jobb == Jobb::Hogg, "hogst: feil jobb"); Kjor(g, 1300, "hogst"); KREV(g.Antall(VED) == 24, "hogst: ventet 24 ved, fikk " + std::to_string(g.Antall(VED))); KREV(g.Finn(a)->grunn == Grunn::IngenTraer, "hogst: skal si at trærne er borte"); }
	{ Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Berg, 12, 8); const int a = g.NyFolk("Mira", 5, 5); g.GiOppgave(a, 12, 8); Kjor(g, 1300, "gruve"); KREV(g.Antall(STEIN) >= 10, "gruve: for lite stein"); }
	{ Bygd g = Tomt(); for (int x = 0; x < 24; ++x) g.vann[15 * 24 + x] = 1; g.NyTing(Slag::Lager, 2, 2, 3, 2); int a = g.NyFolk("Ada", 5, 5), b = g.NyFolk("Tor", 6, 5); g.GiOppgave(a, 9, 15); g.GiOppgave(b, 9, 15); Kjor(g, 2600, "fiske"); KREV(g.Antall(FISK) >= 10, "fiske: for lite fisk"); }
	{ Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Lager, 6, 2, 3, 2); g.GiVarer(l, KAAL, 10); for (int i = 0; i < 8; ++i) g.Bygg(Slag::Aaker, 8 + i % 4, 8 + i / 4); const int a = g.NyFolk("Ned", 5, 5); g.GiOppgave(a, 9, 8); Kjor(g, DOGN * 6, "dyrking"); KREV(g.laget[KAAL] >= 10 + 48, "dyrking: for små avlinger, " + std::to_string(g.laget[KAAL])); KREV(g.Finn(a)->sult > 0, "dyrking: Ned sulter selv om det finnes mat"); }
	{ Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, 40); const int a = g.NyFolk("Ida", 5, 5), b = g.NyFolk("Jo", 6, 5), h = g.Bygg(Slag::Hus, 12, 6); Uovd(g); g.GiOppgave(a, 12, 6); g.GiOppgave(b, 13, 7); Kjor(g, 1000, "bygging"); KREV(g.ting[h].slag == Slag::Tomt && g.Finn(a)->grunn == Grunn::ManglerStein, "bygging: skal si at det mangler stein"); g.GiVarer(l, STEIN, husbygg::HUS_STEIN); Kjor(g, 1700, "bygging"); KREV(g.ting[h].slag == Slag::Hus, "bygging: huset ble ikke ferdig"); KREV(g.brukt[VED] == husbygg::HUS_VED && g.brukt[STEIN] == husbygg::HUS_STEIN, "bygging: feil pris"); Kjor(g, NATT + 300 - g.tikk, "bygging"); KREV(g.Finn(a)->plan.gjor == Gjor::Sov && g.Finn(a)->plan.maal == h, "bygging: skal sove i huset"); }
}

static void Problemer()
{
	{ // fullt lager, så et nytt
		Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, Bygd::Rom() - 4); for (int i = 0; i < 9; ++i) g.NyTing(Slag::Tre, 12 + i, 8); const int a = g.NyFolk("Bo", 5, 5); g.GiOppgave(a, 14, 8); Kjor(g, 600, "fullt lager"); KREV(g.Antall(VED) == Bygd::Rom() && g.Finn(a)->grunn == Grunn::FulltLager, "fullt lager: skal stoppe og si fra"); g.NyTing(Slag::Lager, 2, 8, 3, 2); Kjor(g, 500, "fullt lager"); KREV(g.Antall(VED) > Bygd::Rom(), "fullt lager: skal fortsette når det blir plass"); }
	{ // lageret er fullt av ved og stein: maten skal likevel inn
		Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, Bygd::Rom()); g.GiVarer(l, STEIN, Bygd::Rom()); for (int i = 0; i < 6; ++i) g.Bygg(Slag::Aaker, 8 + i % 3, 8 + i / 3); const int a = g.NyFolk("Ned", 5, 5); g.GiOppgave(a, 9, 8); Kjor(g, DOGN * 3, "mat i fullt lager"); KREV(g.laget[KAAL] >= 12, "mat i fullt lager: maten ble ikke høstet"); }
	{ // ledige folk finner på noe selv, og kommer straks når det trengs
		Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Baal, 12, 8); for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 10 + i, 10); std::set<int> gikk, satt, pratet, eget; Vakt v;
		for (int t = 0; t < 1300; ++t) { g.Tikk(); v.Se(g, "fritid"); if (t % 7 == 0 || Mistenkt(v)) IngenLater(g, "fritid", v); for (auto& f : g.folk) { KREV(f.plan.gjor == Gjor::Ingenting, "fritid: det finnes ikke noe å gjøre"); KREV(g.Fri(f.tx, f.ty), "fritid: går der det er stengt"); if (f.steg) gikk.insert(f.id); if (f.steg || !f.bane.empty()) continue; if (f.fritid == Fritid::Sitt) satt.insert(f.id); if (f.fritid == Fritid::Egen) eget.insert(f.id); if (f.fritid == Fritid::Prat) { pratet.insert(f.id); const Folk* m = g.Finn(f.med); KREV(m && m->id != f.id && std::abs(m->x - f.x) <= 2, "fritid: prater med ingen"); } } }
		KREV(gikk.size() == 4 && satt.size() >= 3 && pratet.size() >= 3 && eget.size() >= 2, "fritid: for lite liv, " + std::to_string(gikk.size()) + " gikk, " + std::to_string(satt.size()) + " satt, " + std::to_string(pratet.size()) + " pratet, " + std::to_string(eget.size()) + " egne ting");
		const int h = g.NyTing(Slag::Haug, 20, 12); g.GiVarer(h, STEIN, 3); for (int i = 0; i < 8; ++i) g.Tikk(); bool paa = false; for (auto& f : g.folk) paa |= f.plan.maal == h; KREV(paa, "fritid: ingen kom da det trengtes"); }
	{ // hver sin plass rundt bålet om natten
		Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); for (int i = 0; i < 8; ++i) g.NyFolk("F" + std::to_string(i), 9 + i, 10); Kjor(g, NATT + 150, "soving"); for (auto& a : g.folk) for (auto& b : g.folk) if (a.id < b.id) KREV(a.plan.gjor == Gjor::Sov && (a.y != b.y || std::abs(a.x - b.x) >= 3), "soving: to ligger oppå hverandre"); }
	{ // stengt vei midt i arbeidet, så åpen igjen
		Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); for (int i = 0; i < 6; ++i) g.NyTing(Slag::Tre, 16 + i, 6 + i % 2 * 3); const int a = g.NyFolk("Bo", 5, 5); g.GiOppgave(a, 17, 9); Kjor(g, 25, "stengt vei"); std::vector<int> m; for (int y = 0; y < 16; ++y) m.push_back(g.NyTing(Slag::Berg, 13, y)); Kjor(g, 200, "stengt vei"); KREV(g.Finn(a)->grunn == Grunn::IngenTraer, "stengt vei: skal si at trærne ikke kan nås"); KREV(g.Finn(a)->plan.gjor == Gjor::Ingenting, "stengt vei: skal vente"); g.GiOppgave(a, 13, 8); Kjor(g, 1000, "stengt vei"); KREV(g.Antall(STEIN) > 0, "stengt vei: ny oppgave virker ikke"); }
	{ // ny oppgave med noe i hendene: leverer først
		Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Tre, 14, 8); g.NyTing(Slag::Berg, 18, 8); const int a = g.NyFolk("Jo", 13, 9); g.GiOppgave(a, 14, 8); for (int i = 0; i < 400 && !g.Finn(a)->antall; ++i) g.Tikk(); KREV(g.Finn(a)->antall == 4, "ny oppgave: fikk ikke ved"); g.GiOppgave(a, 18, 8); Kjor(g, 500, "ny oppgave"); KREV(g.Antall(VED) == 4 && g.Antall(STEIN) > 0, "ny oppgave: veden skal leveres før steinen"); }
	{ // tomta fjernes mens materialene er på vei
		Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, 30); const int a = g.NyFolk("Jo", 5, 5), h = g.Bygg(Slag::Hus, 14, 6); g.GiOppgave(a, 14, 6); for (int i = 0; i < 300 && !g.ting[h].sum(); ++i) g.Tikk(); KREV(g.Fjern(h), "fjernet tomt: gikk ikke"); Kjor(g, 500, "fjernet tomt"); KREV(g.Antall(VED) == 30, "fjernet tomt: all veden skal tilbake på lager"); }
	for (Slag s : {Slag::Aaker, Slag::Hus}) // den som er på vei til noe som fjernes, snur med en gang
	{
		Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, 60); g.GiVarer(l, STEIN, 30); const int a = g.NyFolk("Bo", 5, 5), h = g.Bygg(s, 18, 6); g.GiOppgave(a, 18, 6); const auto paaVei = [&] { const Folk& f = *g.Finn(a); return (f.plan.maal == h || f.tilTomt == h) && f.bane.size() > 4; };
		for (int i = 0; i < 400 && !paaVei(); ++i) g.Tikk(); KREV(paaVei(), "snur: kom aldri på vei"); const int x = g.Finn(a)->x; KREV(g.Fjern(h), "snur: gikk ikke"); KREV(g.Finn(a)->plan.maal != h && g.Finn(a)->tilTomt != h && g.Finn(a)->bane.empty(), "snur: er fortsatt på vei til det som er borte");
		for (int i = 0; i < 40; ++i) g.Tikk(); KREV(g.Finn(a)->x <= x + 1, "snur: gikk videre mot det som er borte"); Kjor(g, 300, "snur"); KREV(g.Antall(VED) == 60, "snur: veden skal være på lager");
	}
	{ // ingen oppgave: rydder likevel, og spør
		Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); const int h = g.NyTing(Slag::Haug, 12, 8); g.GiVarer(h, STEIN, 9); const int a = g.NyFolk("Jo", 5, 5); Kjor(g, 400, "uten oppgave"); KREV(g.Antall(STEIN) == 9 && g.Finn(a)->grunn == Grunn::TrengerOppgave, "uten oppgave: skal rydde og så spørre"); g.GiOppgave(a, 20, 12); Kjor(g, 100, "uten oppgave"); KREV(g.Finn(a)->x == 20 && g.Finn(a)->y == 12, "uten oppgave: skal gå dit jeg peker"); }
	{ Bygd g; KREV(!g.Last("") && !g.Last("GARD1 5 5 tull") && !g.Last("GARD1 9999999 2"), "lagring: ødelagte filer skal avvises"); g.NyDal(3); std::string s = g.Lagre(); KREV(!g.Last(s.substr(0, s.size() / 2)), "lagring: halv fil skal avvises"); }
}

// Jobben alene, slik jobbpanelet gir den: personen finner selv et sted i nærheten
static void Panel()
{
	const auto dal = [] { Bygd g = Tomt(); for (int x = 0; x < 24; ++x) g.vann[15 * 24 + x] = 1; const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, VED, 30); g.GiVarer(l, STEIN, 10); g.GiVarer(l, KAAL, 10); for (int i = 0; i < 5; ++i) { g.NyTing(Slag::Tre, 15 + i, 4); g.NyTing(Slag::Berg, 15 + i, 11); g.Bygg(Slag::Aaker, 8 + i, 12); } g.Bygg(Slag::Hus, 8, 6); return g; };
	const struct { Jobb j; Vare v; } gir[] = {{Jobb::Hogg, VED}, {Jobb::Gruve, STEIN}, {Jobb::Fiske, FISK}};
	for (auto& q : gir) { Bygd g = dal(); const long long foer = g.laget[q.v]; const int a = g.NyFolk("Jo", 6, 5); KREV(g.GiJobb(a, q.j), "panel: fikk ikke jobben"); KREV(g.Finn(a)->jobb == q.j && !g.Finn(a)->gaaDit, "panel: feil jobb"); Kjor(g, 1500, "panel"); KREV(g.laget[q.v] > foer, std::string("panel: ingenting kom ut av ") + Bygd::Tekst(q.j)); }
	{ Bygd g = dal(); const int a = g.NyFolk("Jo", 6, 5); g.GiJobb(a, Jobb::Dyrk); Kjor(g, 1500, "panel"); int n = 0; for (auto& [id, t] : g.ting) n += t.slag == Slag::Aaker && t.saadd; KREV(n == 5, "panel: jordene ble ikke sådd"); }
	{ Bygd g = dal(); const int a = g.NyFolk("Jo", 6, 5); g.GiJobb(a, Jobb::Bygg); Kjor(g, 3300, "panel"); int n = 0; for (auto& [id, t] : g.ting) n += t.slag == Slag::Hus; KREV(n == 1, "panel: huset ble ikke bygget"); }
	{ Bygd g = dal(); const int a = g.NyFolk("Jo", 6, 5), h = g.NyTing(Slag::Haug, 20, 8); g.GiVarer(h, STEIN, 9); g.GiJobb(a, Jobb::Baer); Kjor(g, 600, "panel"); KREV(!g.ting.count(h), "panel: haugen ble ikke båret bort"); }
	for (const bool baal : {false, true}) { Bygd g = dal(); if (baal) { for (int y = 0; y < 16; ++y) g.vann[y * 24 + 14] = 1; g.NyTing(Slag::Baal, 20, 8); } const int a = g.NyFolk("Jo", 6, 5); g.GiJobb(a, Jobb::Vakt); g.tikk = DOGN + NATT + 10; Kjor(g, 100, "panel, vakt uten post"); KREV(g.Finn(a)->plan.gjor == Gjor::Arbeid, "panel: vakten som ikke når bålet, holder ikke vakt der den står"); }
	{ // ny jobb med noe i hendene, så fri: ingenting blir borte, og personen slutter å jobbe
		Bygd g = dal(); const int a = g.NyFolk("Jo", 14, 5); g.GiJobb(a, Jobb::Hogg); for (int i = 0; i < 400 && !g.Finn(a)->antall; ++i) g.Tikk(); KREV(g.Finn(a)->antall > 0, "panel: fikk ikke ved"); g.GiJobb(a, Jobb::Gruve); Kjor(g, 300, "panel"); g.GiJobb(a, Jobb::Ingen); Kjor(g, 200, "panel"); const long long n = g.laget[STEIN]; Kjor(g, 300, "panel"); KREV(g.laget[STEIN] == n && g.Finn(a)->jobb == Jobb::Ingen && g.Finn(a)->grunn == Grunn::TrengerOppgave, "panel: den som er fri, skal ikke jobbe"); }
	{ Bygd g = dal(); const int a = g.NyFolk("Jo", 6, 5); KREV(!g.GiJobb(a + 99, Jobb::Hogg) && !g.GiJobb(a, Jobb::Antall) && !g.GiJobb(a, Jobb(-1)) && g.Finn(a)->jobb == Jobb::Ingen, "panel: ugyldige valg skal avvises"); }
}

static void Nye()
{
	Bygd g; g.NyDal(5); int l = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) l = id;
	g.GiVarer(l, KAAL, 24); Kjor(g, DOGN + 5, "nye folk"); KREV(g.folk.size() == 4, "nye folk: ingen kommer uten ledige senger");
	g.NyTing(Slag::Hus, 18, 20, 4, 3); g.NyTing(Slag::Hus, 23, 20, 4, 3); Kjor(g, DOGN, "nye folk"); KREV(g.folk.size() == 5, "nye folk: en skal komme når det er seng og mat");
}

static void Rot(uint32_t fro, int dager, bool stort = false)
{
	Bygd g; if (stort) g.NyVerden(fro); else g.NyDal(fro); uint32_t r = fro * 31337u + 5; auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % n); };
	const std::string hvor = (stort ? "verden " : "dal ") + std::to_string(fro); const int hx = g.folk[0].x, hy = g.folk[0].y; for (int i = 0; i < int(fro % 9); ++i) g.NyFolk("N" + std::to_string(i), hx - 1 + i % 3, hy + 1 + i / 3);
	Vakt v; int nettopp = 0;
	for (int t = 0; t < DOGN * dager; ++t)
	{
		if (slump(90) == 0)
		{
			nettopp = 25; const int k = slump(10), x = stort ? hx - 24 + slump(48) : slump(g.B), y = stort ? hy - 17 + slump(34) : slump(g.H); // på det store kartet skjer det meste rundt bygda
			if (k < 5) { auto& f = g.folk[slump(int(g.folk.size()))]; int a = x, b = y; const Slag onske = Slag(slump(9)); for (auto& [id, q] : g.ting) if (q.slag == onske && slump(3) == 0) { a = q.x; b = q.y; break; } if (slump(3) == 0) g.GiJobb(f.id, Jobb(slump(int(Jobb::Antall)))); else g.GiOppgave(f.id, a, b); }
			else if (k == 5) g.Bygg(Slag::Hus, x, y); else if (k == 6) g.Bygg(Slag::Lager, x, y);
			else if (k == 7) for (int i = 0; i < 9; ++i) g.Bygg(Slag::Aaker, x + i % 3, y + i / 3);
			else if (k == 8) { for (auto& [id, q] : g.ting) if ((q.slag == Slag::Tomt || q.slag == Slag::Aaker) && slump(6) == 0) { g.Fjern(id); break; } }
			else for (int i = 0; i < 8; ++i) if (g.Fri(x + i, y) && !g.Paa(x + i, y)) g.NyTing(Slag::Berg, x + i, y);
		}
		g.Tikk(); Regnskap(g, hvor); v.Se(g, hvor); if (nettopp > 0) { --nettopp; std::fill(v.sett.begin(), v.sett.end(), 0); } else if (t % 7 == 0 || Mistenkt(v)) IngenLater(g, hvor, v);
		if (t % 4001 == 4000) { Bygd k; const std::string s = g.Lagre(); KREV(k.Last(s) && k.Lagre() == s, hvor + ": lagring endrer noe"); Bygd o = g; for (int i = 0; i < 300; ++i) { k.Tikk(); o.Tikk(); } KREV(k.Lagre() == o.Lagre(), hvor + ": går annerledes etter lasting"); }
	}
	long long alt = 0; for (long long n : g.laget) alt += n; KREV(alt > 40, hvor + ": nesten ingenting ble gjort");
}

int main()
{
	Hver(); Problemer(); Panel(); Nye(); printf("Enkeltprøver ferdige\n");
	std::atomic<int> n{1}; std::vector<std::thread> t; for (int i = 0; i < 12; ++i) t.emplace_back([&] { for (int k; (k = n++) <= 56;) if (k <= 48) Rot(k, 14); else Rot(k, 5, true); alle += sjekker; }); for (auto& q : t) q.join();
	alle += sjekker; printf("%lld sjekker, %d feil\n", alle.load(), feil.load()); return feil ? 1 : 0;
}
