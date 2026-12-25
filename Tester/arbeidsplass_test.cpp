// Prøver arbeidsplassene: hvem som jobber hvor, at arbeidet står når hytta er full, at bud henter, at skogen holder seg, og at ingen varer blir borte.
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <set>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> alle{0}; static thread_local long long sjekker = 0; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define Krev(b, ...) do { ++sjekker; if (!(b)) Feil(__VA_ARGS__); } while (0)

static bool Hytte(Slag s) { return s == Slag::Sankerhytte || s == Slag::Skogvokterhytte; }
static int Tell(const Bygd& g, Slag s) { int n = 0; for (auto& [id, t] : g.ting) n += t.slag == s; return n; }
static bool Tekst(const Folk& f, Grunn g) { return f.plan.gjor == Gjor::Ingenting && f.grunn == g; }

// Det som alltid skal stemme
static void Se(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; std::map<int, int> folk; std::set<std::pair<int, int>> tatt;
	for (auto& f : g.folk)
	{
		if (f.antall) n[f.vare] += f.antall;
		Krev(f.antall >= 0 && f.antall <= g.Baerer(f), hvor + ": bærer for mye"); if (f.hytte >= 0) ++folk[f.hytte];
		if (f.plan.gjor == Gjor::Arbeid && f.plan.jobb != Jobb::Bygg) Krev(tatt.insert({f.plan.maal, f.plan.maal >= 0 ? 0 : f.plan.sted >= 0 ? f.plan.sted : -1 - f.plan.rute}).second, hvor + ": to gjør samme arbeid");
	}
	for (auto& [id, t] : g.ting)
	{
		for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; Krev(t.varer[v] >= 0, hvor + ": negativt antall"); }
		if (!Hytte(t.slag)) continue;
		const Arbeidsplass& a = *Bygd::Plassen(t.slag); Krev(t.sum() <= a.rom && t.sum() == t.varer[a.vare], hvor + ": hytta er overfylt eller har feil vare"); Krev(folk[id] <= a.folk && folk[id] == int(g.Arbeidere(id).size()), hvor + ": for mange i hytta");
	}
	for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke");
}
static void Kjor(Bygd& g, int tikk, const std::string& hvor) { for (int i = 0; i < tikk; ++i) { g.Tikk(); Se(g, hvor); } }

// Åpent land med bål, lager med mat og ved, og trær i rader rundt der hytta skal stå
static constexpr int HX = 24, HY = 12;
static Bygd Land(int traer, int mat = 100)
{
	Bygd g; g.Start(44, 28); g.NyTing(Slag::Baal, 6, 12); const int l = g.NyTing(Slag::Lager, 2, 8, 3, 2); g.GiVarer(l, KAAL, mat); g.GiVarer(l, VED, 60);
	for (int y = HY - 6; y <= HY + 9; y += 2) for (int x = HX - 7; x <= HX + 9 && traer; ++x) if ((x < HX - 1 || x > HX + 3 || y < HY - 1 || y > HY + 2) && Bygd::Rekker(Slag::Sankerhytte, HX, HY, x, y)) { g.NyTing(Slag::Tre, x, y); --traer; }
	return g;
}
static int Lager(const Bygd& g) { for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) return id; return -1; }
static void Fyll(Bygd& g) { Ting& t = g.ting[Lager(g)]; if (t.varer[KAAL] < 60) g.GiVarer(t.id, KAAL, 60); if (t.varer[VED] < 60) g.GiVarer(t.id, VED, 60); } // ingen skal sulte eller fryse i en prøve om noe annet
static void Tom(Bygd& g, Vare v, int til) { Ting& t = g.ting[Lager(g)]; if (t.varer[v] > til) { g.brukt[v] += t.varer[v] - til; t.varer[v] = til; } }

static void Uovd(Bygd& g) { for (Folk& f : g.folk) { f.person.ferdighet[int(person::Fag::Bygg)] = 0; Bygd::Vis(f); } } // ingen kan bygge, så de rekker ikke å lære å spare materialer. Da kan prisen regnes ut. Sparingen prøves i bonus_test

static void Bygge()
{
	for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte})
	{
		Bygd g = Land(20); g.GiVarer(Lager(g), STEIN, 10); const Arbeidsplass& a = *Bygd::Plassen(s); Krev(Bygd::Plassen(a.jobb) == &a, "bygge: jobben og hytta hører sammen"); Krev(!g.KanBygge(s, 2, 8), "bygge: oppå lageret");
		const int h = g.Bygg(s, HX, HY), id = g.NyFolk("Ida", 10, 12); Uovd(g); Krev(h > 0 && g.ting[h].b == 3 && g.ting[h].h == 2, "bygge: gikk ikke"); Krev(g.JobbPaa(HX, HY) == Jobb::Bygg, "bygge: en tomt skal bygges"); g.GiOppgave(id, HX, HY); Kjor(g, NATT - 10, "bygge");
		Krev(g.ting[h].slag == s && g.brukt[VED] == tall::HYTTE_VED && g.brukt[STEIN] == tall::HYTTE_STEIN && !g.ting[h].sum(), "bygge: ble ikke ferdig eller feil pris"); Krev(!g.Fri(HX + 1, HY + 1) && g.JobbPaa(HX, HY) == a.jobb, "bygge: feil etterpå"); Krev(!g.Fjern(h), "bygge: en ferdig hytte rives ikke");
	}
	Krev(!Bygd::Plassen(Slag::Hus) && !Bygd::Plassen(Jobb::Hogg), "bygge: ikke alt er en arbeidsplass");
	{ // et smalt land: ingen hytte og ikke noe plantet tre får stenge det
		Bygd g; g.Start(30, 12); for (int y = 0; y < 12; ++y) for (int x = 0; x < 30; ++x) if (y < 4 || y > 5) g.vann[size_t(y) * 30 + x] = 1; g.NyTing(Slag::Baal, 3, 5); g.NyTing(Slag::Lager, 5, 4, 3, 2); g.NyFolk("Ned", 26, 5); for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte}) Krev(g.Hindring(s, 14, 4) == Byggfeil::Stenger, "stenger: hytta skal nektes");
	}
}

static void Hvem()
{
	Bygd g = Land(30); const int a = g.NyTing(Slag::Sankerhytte, HX, HY, 3, 2), b = g.NyTing(Slag::Sankerhytte, 12, 20, 3, 2); int id[5]; for (int i = 0; i < 5; ++i) id[i] = g.NyFolk("F" + std::to_string(i), 9 + i, 14);
	Krev(g.GiOppgave(id[0], HX, HY) && g.GiOppgave(id[1], HX + 2, HY + 1), "hvem: fikk ikke plass"); const Folk foer = *g.Finn(id[2]); Krev(!g.GiOppgave(id[2], HX, HY) && g.Finn(id[2])->jobb == foer.jobb, "hvem: en tredje skal ikke få plass"); Krev(g.GiOppgave(id[0], HX, HY), "hvem: den som er der, kan sendes dit igjen");
	Krev(g.Arbeidere(a) == std::vector<int>({id[0], id[1]}), "hvem: feil liste"); for (int i = 2; i < 5; ++i) Krev(g.GiJobb(id[i], Jobb::Sank), "hvem: fikk ikke jobben"); Kjor(g, 20, "hvem");
	Krev(g.Arbeidere(b) == std::vector<int>({id[2], id[3]}), "hvem: jobben alene skal gi den nærmeste hytta med plass"); Krev(g.Finn(id[4])->hytte == -1 && Tekst(*g.Finn(id[4]), Grunn::IngenHytte), "hvem: den siste skal si at det mangler plass");
	g.GiJobb(id[0], Jobb::Hogg); Krev(g.Arbeidere(a).size() == 1, "hvem: en ny jobb gir fra seg plassen"); Kjor(g, 20, "hvem"); Krev(g.Finn(id[4])->hytte == a, "hvem: den ledige plassen skal bli tatt");
	{ Bygd k = Land(30); const int c = k.NyFolk("Jo", 9, 9); k.GiJobb(c, Jobb::Skog); Kjor(k, 20, "hvem"); Krev(Tekst(*k.Finn(c), Grunn::IngenHytte), "hvem: uten hytte"); const int s = k.NyTing(Slag::Skogvokterhytte, HX, HY, 3, 2); Kjor(k, 20, "hvem"); Krev(k.Finn(c)->hytte == s, "hvem: skal ta hytta når den kommer"); }
}

// Full hytte: arbeidet står, sier hvorfor, og går videre når et bud har hentet
static void Full()
{
	for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte})
	{
		const Arbeidsplass& a = *Bygd::Plassen(s); const std::string hvor = a.navn; Bygd g = Land(100); const int h = g.NyTing(s, HX, HY, 3, 2); g.GiVarer(h, a.vare, a.rom - 2 * a.gir); int id[2]; for (int i = 0; i < 2; ++i) { id[i] = g.NyFolk("F" + std::to_string(i), HX + i, HY + 3); g.Finn(id[i])->sult = tall::METT; g.GiOppgave(id[i], HX, HY); }
		Krev(!g.VenterBud(h), hvor + ": er ikke full ennå"); const long long foer = g.laget[a.vare]; const int paaLager = g.Antall(a.vare); Kjor(g, 2000, hvor); /* før noen er sultne nok til å spise av bærene */
		Krev(g.VenterBud(h) && g.ting[h].sum() == a.rom && g.laget[a.vare] == foer + 2 * a.gir, hvor + ": skal stå når hytta er full"); Krev(g.Antall(a.vare) == paaLager, hvor + ": arbeiderne skal ikke bære til lageret selv"); for (int i : id) Krev(Tekst(*g.Finn(i), Grunn::VenterBud), hvor + ": skal si at de venter på bud");
		g.tikk = 2 * DOGN; const int bud = g.NyFolk("Leo", 8, 10); g.GiJobb(bud, Jobb::Baer); const int maks = NATT - 10; int hentet = 0; for (int i = 0; i < maks; ++i) { g.Tikk(); Se(g, hvor); hentet += g.Finn(bud)->plan.gjor == Gjor::Hent && g.Finn(bud)->plan.maal == h && g.Finn(bud)->bane.empty(); }
		Krev(hentet && g.Antall(a.vare) > paaLager, hvor + ": budet hentet ikke"); Krev(g.laget[a.vare] > foer + 2 * a.gir, hvor + ": arbeidet skal gå videre når budet har hentet");
	}
}

static void Bud()
{
	{ // den fulleste først
		Bygd g = Land(0); const int a = g.NyTing(Slag::Sankerhytte, 12, 10, 3, 2), b = g.NyTing(Slag::Skogvokterhytte, 34, 10, 3, 2); g.GiVarer(a, BAER, 10); g.GiVarer(b, VED, 40); const int bud = g.NyFolk("Leo", 10, 13); g.GiJobb(bud, Jobb::Baer); g.Tikk(); Krev(g.Finn(bud)->plan.gjor == Gjor::Hent && g.Finn(bud)->plan.maal == b, "bud: den fulleste hytta først"); Kjor(g, 3 * DOGN, "bud"); Krev(!g.ting[a].sum() && !g.ting[b].sum() && g.Antall(VED) == 100, "bud: alt skal hentes når ingen jobber der"); }
	{ // bare et bud henter, og et fullt lager gir beskjed
		Bygd g = Land(0); const int b = g.NyTing(Slag::Skogvokterhytte, 20, 10, 3, 2); g.GiVarer(b, VED, 40); const int id = g.NyFolk("Jo", 10, 13); Kjor(g, 600, "bud"); Krev(g.ting[b].sum() == 40, "bud: den som er fri, henter ikke fra hytta"); g.GiVarer(Lager(g), VED, Bygd::Rom() - g.Antall(VED)); g.GiJobb(id, Jobb::Baer); Kjor(g, 300, "bud"); Krev(g.ting[b].sum() == 40 && Tekst(*g.Finn(id), Grunn::FulltLager), "bud: lageret er fullt"); }
	{ // et tomt lager med mat i hytta: folk spiser der
		Bygd g = Land(0, 0); const int a = g.NyTing(Slag::Sankerhytte, 20, 10, 3, 2); g.GiVarer(a, BAER, 10); const int id = g.NyFolk("Jo", 10, 13); g.Finn(id)->sult = 1000; Kjor(g, 300, "spise"); Krev(g.brukt[BAER] >= 1 && g.Finn(id)->sult > 1000, "spise: bær er mat, også i hytta"); Krev(g.Mat() == 0, "spise: det i hytta er ikke på lager"); g.GiVarer(Lager(g), BAER, 7); Krev(g.Mat() == 7, "spise: bær på lager er mat"); }
}

static long long Plukket(int traer, int tikk) { Bygd g = Land(traer); const int h = g.NyTing(Slag::Sankerhytte, HX, HY, 3, 2), id = g.NyFolk("Vera", HX, HY + 3); g.GiOppgave(id, HX, HY); for (int i = 0; i < tikk; ++i) { if (g.ting[h].sum() > 10) { g.brukt[BAER] += g.ting[h].sum(); g.ting[h].varer[BAER] = 0; } Fyll(g); g.Tikk(); Se(g, "sanking"); } return g.laget[BAER]; }
static void Sanking()
{
	const long long lite = Plukket(20, 5 * DOGN), mye = Plukket(80, 5 * DOGN); Krev(lite > 0 && mye >= 2 * lite, "sanking: flere trær skal gi mer, " + std::to_string(lite) + " og " + std::to_string(mye)); printf("  En sanker på fem dager: %lld bær med 20 trær, %lld med 80\n", lite, mye);
	Krev(Plukket(tall::SANK_MINST - 1, DOGN) == 0, "sanking: nesten ingen trær"); { Bygd g = Land(tall::SANK_MINST - 1); g.NyTing(Slag::Sankerhytte, HX, HY, 3, 2); const int id = g.NyFolk("Vera", HX, HY + 3); g.GiOppgave(id, HX, HY); Kjor(g, 50, "sanking"); Krev(Tekst(*g.Finn(id), Grunn::FaaTraer), "sanking: skal si at det er for få trær"); }
	{ // vinter
		Bygd g = Land(80); g.NyTing(Slag::Sankerhytte, HX, HY, 3, 2); const int id = g.NyFolk("Vera", HX, HY + 3); g.GiOppgave(id, HX, HY); g.tikk = 3 * AARSDAGER * DOGN - 300; Kjor(g, 2000, "sanking om vinteren"); Krev(g.Tid() == Aarstid::Vinter && Tekst(*g.Finn(id), Grunn::IngenBaer), "sanking: skal si at det er vinter"); const long long n = g.laget[BAER]; Kjor(g, DOGN, "sanking om vinteren"); Krev(g.laget[BAER] == n, "sanking: ingenting om vinteren"); }
	{ // avbrutt av mat: kurven går ikke tapt, og treet er ikke halvveis hogd
		Bygd g = Land(80); g.NyTing(Slag::Sankerhytte, HX, HY, 3, 2); const int id = g.NyFolk("Vera", HX, HY + 3); g.GiOppgave(id, HX, HY); g.Finn(id)->person = person::Person(); while (!g.Finn(id)->plan.begynt) g.Tikk(); for (int i = 0; i < 100; ++i) g.Tikk(); g.Finn(id)->sult = 700; while (g.Finn(id)->plan.gjor == Gjor::Arbeid) g.Tikk(); const int kurv = g.Finn(id)->kurv; Krev(kurv > 0 && kurv < 2 * tall::ARBEID_BAER, "kurv: skal huskes"); for (auto& [i, t] : g.ting) Krev(!t.arbeid, "kurv: treet er rørt");
		int n = 0; for (int i = 0; i < 3000 && !g.laget[BAER]; ++i) { g.Tikk(); n += g.Finn(id)->plan.jobb == Jobb::Sank && g.Finn(id)->plan.begynt; } Krev(g.laget[BAER] && n <= kurv / 85 + 3 && !g.Finn(id)->kurv, "kurv: begynte på nytt"); }
}

// Fem år rundt en skogvokter med to folk og et bud. Skogen skal holde seg, og det skal komme ved hvert år
static void Skog(uint32_t fro)
{
	const std::string hvor = "skog i dal " + std::to_string(fro); Bygd g; g.NyDal(fro); int hx = -1, hy = 0, flest = 0;
	std::vector<int> naa{(g.folk[0].y) * g.B + g.folk[0].x}; std::set<int> sett(naa.begin(), naa.end()); while (!naa.empty()) { const int q = naa.back(); naa.pop_back(); for (int d : {1, -1, g.B, -g.B}) if (g.Fri((q + d) % g.B, (q + d) / g.B) && sett.insert(q + d).second) naa.push_back(q + d); } // dit folk kan gå
	for (int y = 3; y < g.H - 4; ++y) for (int x = 3; x < 34; ++x) if (sett.count((y + 2) * g.B + x) && g.KanBygge(Slag::Skogvokterhytte, x, y)) if (const int n = g.Skogen(Slag::Skogvokterhytte, x, y).gamle; n > flest) { flest = n; hx = x; hy = y; }
	Krev(flest > 30, hvor + ": fant ingen skog"); if (hx < 0) return;
	const int h = g.Bygg(Slag::Skogvokterhytte, hx, hy); { Ting& t = g.ting[h]; t.varer[VED] = tall::HYTTE_VED; t.varer[STEIN] = tall::HYTTE_STEIN; g.laget[VED] += t.varer[VED]; g.laget[STEIN] += t.varer[STEIN]; } for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Bygg);
	const int l = Lager(g); int minst = 1 << 20; long long ved = 0; int plantet = 0, hogd = 0; bool satt = false; std::map<int, Slag> foer;
	for (int t = 0; t < 5 * 4 * AARSDAGER * DOGN; ++t)
	{
		if (t % 200 == 0) { Fyll(g); Tom(g, VED, 80); }
		if (!satt && g.ting[h].slag == Slag::Skogvokterhytte) { satt = true; for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, i < 2 ? Jobb::Skog : i == 2 ? Jobb::Baer : Jobb::Ingen); }
		g.Tikk(); if (t % 10) continue;
		Se(g, hvor); for (auto& [id, q] : g.ting) { if (q.slag == Slag::Plante && !foer.count(id)) ++plantet; if (q.slag == Slag::Spire && foer.count(id) && foer[id] != Slag::Spire) ++hogd; if (q.slag == Slag::Tre || q.slag == Slag::Plante || q.slag == Slag::Spire) foer[id] = q.slag; }
		const Skogtall s = g.Skogen(Slag::Skogvokterhytte, hx, hy); minst = std::min(minst, s.gamle + s.unge); Krev(s.gamle + s.unge >= std::min(flest, 30) - 2, hvor + ": skogen er nesten borte, " + std::to_string(s.gamle) + " gamle og " + std::to_string(s.unge) + " unge");
		if (t && t % (4 * AARSDAGER * DOGN) == 0) { const long long na = g.laget[VED]; ved = na; }
	}
	int tett = 0; for (auto& [id, b] : g.ting) if (b.slag == Slag::Berg) for (int y = -1; y <= 2; ++y) for (int x = -1; x <= 1; ++x) if (const Ting* q = g.Paa(b.x + x, b.y + y)) tett += q->slag == Slag::Tre || q->slag == Slag::Plante || q->slag == Slag::Spire;
	Krev(tett == 0, hvor + ": " + std::to_string(tett) + " trær er plantet for tett på et berg");
	const Skogtall s = g.Skogen(Slag::Skogvokterhytte, hx, hy); Krev(satt, hvor + ": hytta ble aldri ferdig"); Krev(hogd >= 200 && plantet >= 200, hvor + ": for lite arbeid, hogde " + std::to_string(hogd) + " og plantet " + std::to_string(plantet)); Krev(g.ting[l].varer[VED] > 0 && ved > 0, hvor + ": ingen ved");
	if (fro <= 3) { std::lock_guard k(laas); printf("  Dal %u: %d trær først, minst %d, til slutt %d gamle og %d unge. %d hogd og %d plantet på fem år\n", fro, flest, minst, s.gamle, s.unge, hogd, plantet); }
}

// Om vinteren kan ingenting plantes. Da skal skogvokterne slutte å hogge før skogen er borte, også når hytta tømmes hele tiden
static void Vinterhogst()
{
	Bygd g = Land(100); const int h = g.NyTing(Slag::Skogvokterhytte, HX, HY, 3, 2), foer = g.Skogen(Slag::Skogvokterhytte, HX, HY).gamle; int id[2]; for (int i = 0; i < 2; ++i) { id[i] = g.NyFolk("F" + std::to_string(i), HX + i, HY + 3); g.GiOppgave(id[i], HX, HY); }
	g.tikk = 3 * AARSDAGER * DOGN; for (int i = 0; i < 3 * DOGN - 1000; ++i) { if (i % 100 == 0) { Fyll(g); g.brukt[VED] += g.ting[h].varer[VED]; g.ting[h].varer[VED] = 0; } g.Tikk(); } Se(g, "vinterhogst");
	const int igjen = g.Skogen(Slag::Skogvokterhytte, HX, HY).gamle; Krev(igjen < foer && igjen >= foer / 3, "vinterhogst: " + std::to_string(igjen) + " av " + std::to_string(foer) + " trær igjen"); Krev(Tell(g, Slag::Plante) == 0, "vinterhogst: plantet om vinteren"); for (int i : id) { for (int n = 0; n < 600 && !Tekst(*g.Finn(i), Grunn::SkogVokser); ++n) g.Tikk(); /* en som vasker seg, blir ferdig først */ Krev(Tekst(*g.Finn(i), Grunn::SkogVokser), "vinterhogst: skal si at skogen må vokse"); }
}

// Et plantet tre er lite, kan ikke hogges, står stille om vinteren, og blir et vanlig tre
static void Plante()
{
	Bygd g = Land(0); const int p = g.NyTing(Slag::Plante, 20, 10), id = g.NyFolk("Bo", 18, 10); g.GiJobb(id, Jobb::Hogg); g.ting[p].mengde = tall::TRE_VOKSER - 2 * DOGN; for (int i = 0; i < 2 * DOGN - 1; ++i) { if (i % 200 == 0) Fyll(g); g.Tikk(); } Krev(g.ting[p].slag == Slag::Plante && !g.Fri(20, 10), "plante: vokste for fort"); g.Tikk(); Krev(g.ting[p].slag == Slag::Tre, "plante: skal være et tre nå"); for (int i = 0; i < DOGN; ++i) g.Tikk(); Krev(g.ting[p].slag != Slag::Tre, "plante: skal kunne hogges til slutt");
	Bygd v = Land(0); const int q = v.NyTing(Slag::Plante, 20, 10); v.tikk = 3 * AARSDAGER * DOGN; for (int i = 0; i < DOGN; ++i) v.Tikk(); Krev(v.ting[q].mengde == 0, "plante: vokser ikke om vinteren"); Krev(v.Skogen(Slag::Skogvokterhytte, 20, 12).unge == 1 && v.Skogen(Slag::Skogvokterhytte, 20, 12).gamle == 0, "plante: feil tall"); Krev(v.KanBygge(Slag::Hus, 19, 9) && v.Bygg(Slag::Hus, 19, 9) > 0 && !v.ting.count(q), "plante: et bygg kan ta plassen");
}

// Alt på en gang, med folk som bytter jobb og hytter overalt. Lagret og lastet underveis
static void Rot(uint32_t fro)
{
	const std::string hvor = "rot " + std::to_string(fro); Bygd g; g.NyDal(fro); uint32_t r = fro * 9176u + 3; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); };
	for (int i = 0; i < 8; ++i) g.NyFolk("F" + std::to_string(i), 18 + i % 6, 19 + i / 6); if (fro % 3 == 0) g.tikk = (2 * AARSDAGER + int(fro % 2)) * DOGN; std::map<int, int> stille;
	for (int t = 0; t < 14 * DOGN; ++t)
	{
		if (t % 300 == 0) { Fyll(g); g.GiVarer(Lager(g), STEIN, g.Antall(STEIN) < 20 ? 10 : 0); Tom(g, VED, 100); Tom(g, BAER, 100); }
		if (t % 500 == 0) for (int i = 0; i < 30; ++i) if (g.Bygg(slump(3) ? slump(2) ? Slag::Sankerhytte : Slag::Skogvokterhytte : slump(2) ? Slag::Hus : Slag::Lager, 3 + slump(30), 3 + slump(27)) >= 0) break;
		if (t % 250 == 0) for (auto& f : g.folk) if (!f.barn && slump(4) == 0) { const int k = slump(10); g.GiJobb(f.id, k < 3 ? Jobb::Sank : k < 6 ? Jobb::Skog : k < 8 ? Jobb::Baer : k == 8 ? Jobb::Bygg : Jobb(slump(int(Jobb::Antall)))); }
		if (t % 330 == 0) for (auto& [id, q] : g.ting) if (Hytte(q.slag) && slump(3) == 0) { g.GiOppgave(g.folk[size_t(slump(int(g.folk.size())))].id, q.x, q.y); break; }
		g.Tikk(); Se(g, hvor);
		for (auto& f : g.folk)
		{
			const bool ventet = f.plan.gjor == Gjor::Ingenting && !g.Natt() && f.grunn == Grunn::VenterBud; if (ventet) { const auto h = g.ting.find(f.hytte); if (h == g.ting.end()) continue; /* har nettopp fått en ny jobb */ int paa = h->second.sum(); for (auto& a : g.folk) if (a.hytte == f.hytte) paa += a.antall + (a.plan.gjor == Gjor::Arbeid ? a.plan.antall : 0); const Arbeidsplass& p = *Bygd::Plassen(h->second.slag); stille[f.id] = paa + p.gir <= p.rom ? stille[f.id] + 1 : 0; Krev(stille[f.id] < 10, hvor + ": venter på bud selv om det er plass"); }
			Krev(g.Samlingen(f) || f.grunn != Grunn::Ingen || f.plan.gjor != Gjor::Ingenting || f.neste <= g.tikk + 1, hvor + ": står stille uten å si hvorfor");
		}
		if (t % 3001 == 3000) { Bygd k, o = g; const std::string s = g.Lagre(); Krev(k.Last(s) && k.Lagre() == s, hvor + ": lagring endrer noe"); for (int i = 0; i < 400; ++i) { k.Tikk(); o.Tikk(); } Krev(k.Lagre() == o.Lagre(), hvor + ": går annerledes etter lasting"); }
	}
	Krev(Tell(g, Slag::Sankerhytte) + Tell(g, Slag::Skogvokterhytte) > 0, hvor + ": ingen hytter"); Krev(g.laget[BAER] + Tell(g, Slag::Plante) > 0, hvor + ": hyttene gjorde ingenting");
}

// Strendene er åpne når landet lages, og skogvokteren skal ikke plante der heller. Innenfor, og i skogen, kan det stå trær
static void Strender()
{
	int strand = 0, trer = 0, gikk = 0, inne = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g; g.NyVerden(fro, 41); const Kart& k = *g.Startkart(); const Kart::Punkt h = g.Starthjorne(); const int r = Juks::Finn(g, Biom::Kyst, k.sx + h.x, k.sy + h.y); if (r < 0) continue; Juks::Avdekk(g, r % g.B, r / g.B, 60);
		const int mx = r % g.B, my = r / g.B; for (int y = my - 50; y <= my + 50; ++y) for (int x = mx - 60; x <= mx + 60; ++x) if (x >= 0 && y >= 0 && x < g.B && y < g.H && g.Kjent(x, y) && !g.vann[size_t(y) * g.B + x])
		{
			const Ting* t = g.Paa(x, y); const bool kan = g.KanPlante(y * g.B + x); if (g.PaaStranden(x, y)) { ++strand; trer += t && t->slag == Slag::Tre; gikk += kan; } else inne += kan && g.BiomPaa(x, y) == Biom::Kyst;
		}
	}
	printf("  Strender: %d ruter, %d trær der fra før, %d der det kan plantes, og %d ruter ellers ved kysten\n", strand, trer, gikk, inne); Krev(strand > 300 && inne > 1000, "strender: for lite å se på"); Krev(gikk == 0, "strender: det kan plantes på stranden"); Krev(trer * 50 <= strand, "strender: landet har andre strender enn skogvokteren");
}

// Det er ikke fisk i de varme kildene og saltsjøene, og den som fisker, går et annet sted
static void Fiskevann()
{
	for (const Biom b : {Biom::Kilder, Biom::Salt}) for (uint32_t fro = 1; fro <= 3; ++fro)
	{
		const std::string hvor = "fisk i biom " + std::to_string(int(b)) + ", verden " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); const Kart& k = *g.Startkart(); const Kart::Punkt h = g.Starthjorne(); const int r = Juks::Finn(g, b, k.sx + h.x, k.sy + h.y); Krev(r >= 0, hvor + ": fant ikke landet"); if (r < 0) continue;
		Juks::Avdekk(g, r % g.B, r / g.B, 20); int vaatt = 0, fisk = 0; for (int y = r / g.B - 20; y <= r / g.B + 20; ++y) for (int x = r % g.B - 20; x <= r % g.B + 20; ++x) if (x >= 0 && y >= 0 && x < g.B && y < g.H && g.vann[size_t(y) * g.B + x] && g.BiomPaa(x, y) == b) { ++vaatt; fisk += g.JobbPaa(x, y) == Jobb::Fiske; }
		Krev(vaatt > 10 && !fisk, hvor + ": " + std::to_string(fisk) + " av " + std::to_string(vaatt) + " ruter har fisk"); const int id = g.folk[0].id; g.GiJobb(id, Jobb::Fiske); Juks::Flytt(g, id, r % g.B, r / g.B);
		for (int i = 0; i < 1500; ++i) { g.Tikk(); const Folk* f = g.Finn(id); if (!f) break; if (f->plan.gjor != Gjor::Arbeid || f->plan.jobb != Jobb::Fiske) continue; const int x = f->plan.rute % g.B, y = f->plan.rute / g.B; Krev(g.Fiskevann(x + 1, y) || g.Fiskevann(x - 1, y) || g.Fiskevann(x, y + 1) || g.Fiskevann(x, y - 1), hvor + ": fisker der det ikke er fisk"); }
	}
	Bygd g; g.NyVerden(1, 41); int n = 0; for (size_t r = 0; r < g.vann.size(); ++r) n += g.vann[r] && g.Fiskevann(int(r) % g.B, int(r) / g.B); Krev(n > 0, "fisk: ingen fisk hjemme");
}

int main()
{
	Bygge(); Hvem(); Full(); Bud(); Sanking(); Plante(); Vinterhogst(); Strender(); Fiskevann(); printf("Enkeltprøver ferdige\n");
	std::vector<std::thread> t; std::atomic<int> n{0}; const int antall = std::getenv("GARD_ALLE_FRO") ? 52 : 24; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) t.emplace_back([&] { for (int k; (k = n++) < antall;) if (k < 12) Skog(uint32_t(k + 1)); else Rot(uint32_t(k)); alle += sjekker; }); for (auto& q : t) q.join();
	{ // farten på det store kartet med to skogvokterhytter
		Bygd g; g.NyVerden(1); const int x = g.folk[0].x, y = g.folk[0].y; int satt = 0; for (int d = 6; d < 30 && satt < 2; ++d) if (g.KanBygge(Slag::Skogvokterhytte, x + d, y + (satt ? 9 : -9))) { const int h = g.NyTing(Slag::Skogvokterhytte, x + d, y + (satt ? 9 : -9), 3, 2); (void)h; ++satt; }
		for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Skog); const auto foer = std::chrono::steady_clock::now(); for (int i = 0; i < 1000; ++i) g.Tikk(); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - foer).count() / 1000; Krev(satt == 2 && Tell(g, Slag::Plante) + Tell(g, Slag::Spire) > 0, "farten: ingen jobbet"); printf("  Fire skogvoktere på det store kartet: %.2f ms per tikk\n", ms); Krev(ms < 10, "farten: for tregt"); }
	printf("%lld sjekker, %d feil\n", (alle += sjekker, alle.load()), feil.load()); return feil ? 1 : 0;
}
