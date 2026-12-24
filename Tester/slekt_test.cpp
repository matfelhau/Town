// Prøver par og barn inne i bygda: bygder som går i flere år, familier som sover sammen, foreldre som dør, og lagring midt i oppveksten.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <set>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> alle{0}; static thread_local long long sjekker = 0; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

static constexpr int AAR = 4 * AARSDAGER;
static std::atomic<int> parTall{0}, fodtTall{0}, voksneTall{0}, vergeTall{0}, dodTall{0}, barnebarn{0}, sovSammen{0}, familienetter{0};
static void TilDag(Bygd& g, int dag, int tid = 0) { while (g.tikk < (dag - 1) * DOGN + tid) g.Tikk(); }
static int Antall(const Bygd& g, Hendelse::Slag s) { int n = 0; for (auto& h : g.hendelser) n += h.slag == s; return n; }
static int Lager(const Bygd& g) { for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) return id; return -1; }
static void Gift(Bygd& g, int a, int b) { g.Finn(a)->partner = b; g.Finn(b)->partner = a; }

// Bål, lager med mat og ved, og noen hus
static Bygd Grend(int hus, int folk, int mat = 150)
{
	Bygd g; g.Start(32, 20); g.NyTing(Slag::Baal, 16, 10); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, mat); g.GiVarer(l, VED, 150);
	for (int i = 0; i < hus; ++i) g.NyTing(Slag::Hus, 7 + 6 * (i % 4), 2 + 13 * (i / 4), 4, 3);
	static const char* N[] = {"Ida", "Bo", "Rosa", "Ned", "Liv", "Tor", "Una", "Sam"}; for (int i = 0; i < folk; ++i) g.NyFolk(N[i], 12 + i, 12);
	return g;
}

// Det som alltid skal gjelde
struct Vitne
{
	std::map<int, Folk> foer; size_t borte = 0; /* graver og savnede sist */ int sisteFodsel = -99; std::map<int, int> sisteBarn;
	void Se(Bygd& g, const std::string& hvor)
	{
		int fodt = 0, kom = 0; size_t drept = 0; std::set<int> dro;
		for (auto& h : g.hendelser)
		{
			const Folk* f = g.Finn(h.folk);
			if (h.slag == Hendelse::Par) { ++parTall; KREV(f && f->partner >= 0, hvor + ": hendelsen om et par stemmer ikke"); }
			if (h.slag == Hendelse::Kom) ++kom;
			if (h.slag == Hendelse::Voksen) { ++voksneTall; if (!f) { KREV(std::any_of(g.graver.begin(), g.graver.end(), [&](const auto& d) { return d.hvem.id == h.folk && !d.hvem.barn && d.dag == g.Dag(); }), hvor + ": " + h.navn + " ble voksen og borte"); continue; } /* døde samme morgen */ KREV(!f->barn && f->alder == familie::VOKSEN_ALDER && f->navn == foer[h.folk].navn, hvor + ": " + h.navn + " ble voksen på feil måte"); }
			if (h.slag == Hendelse::Dro) dro.insert(h.folk); if (h.slag == Hendelse::Ulver && h.hva == int(ulv::Hendelse::Drept)) { ++drept; KREV(!foer[h.folk].barn && !g.graver.empty() && g.graver.back().hvem.id == h.folk && g.graver.back().av == person::Dodsfall::Angrep, hvor + ": ulvene drepte et barn, eller den drepte fikk ingen grav"); }
			if (h.slag != Hendelse::Fodt) continue;
			++fodt; ++fodtTall; KREV(f && f->barn && f->alder == 0 && f->navn == h.navn, hvor + ": hendelsen om en fødsel stemmer ikke"); if (!f) continue;
			int hus = 0; for (auto& [id, t] : g.ting) hus += t.slag == Slag::Hus;
			KREV(g.tikk % DOGN == 0 && g.Tid() != Aarstid::Vinter, hvor + ": født utenom morgenen, eller om vinteren"); KREV(int(g.folk.size()) <= hus * Bygd::Senger(), hvor + ": født uten seng"); KREV(g.Antall(KAAL) + g.Antall(FISK) >= familie::BARN_MAT * int(g.folk.size() - 1), hvor + ": født uten nok mat");
			KREV(g.Dag() - sisteFodsel >= 2, hvor + ": fødsler for tett"); sisteFodsel = g.Dag(); for (int p : {f->mor, f->far}) { KREV(!sisteBarn.count(p) || g.Dag() - sisteBarn[p] >= 12, hvor + ": to barn på et år"); sisteBarn[p] = g.Dag(); const Folk* q = g.Finn(p); KREV(q && !q->barn, hvor + ": født uten foreldre"); if (q && q->mor >= 0) ++barnebarn; }
		}
		int voksneDro = 0, fulgte = 0; const size_t naa = g.graver.size() + g.savnede.size(), doede = naa - borte; borte = naa; dodTall += int(doede); for (int id : dro) { const Folk& f = foer[id]; if (!f.barn) { ++voksneDro; continue; } ++fulgte; KREV(dro.count(f.mor) || dro.count(f.far), hvor + ": " + f.navn + " dro uten en forelder"); KREV(!g.Finn(f.mor) && !g.Finn(f.far), hvor + ": " + f.navn + " dro fra en forelder"); }
		KREV(voksneDro <= 1 && fulgte + voksneDro == int(dro.size()) && doede <= drept + 1 && drept <= 1, hvor + ": flere døde eller ble sendt bort samme morgen"); KREV(!voksneDro || g.feider[feide::Hendelse::Dommen] + g.feider[feide::Hendelse::Romte] > 0, hvor + ": noen dro uten å være sendt bort eller rømme"); if (!foer.empty()) KREV(g.folk.size() == foer.size() - doede - dro.size() + fodt + kom, hvor + ": folk kom eller ble borte uten hendelse");
		g.hendelser.clear(); foer.clear(); std::set<std::string> navn;
		for (const Folk& f : g.folk)
		{
			foer[f.id] = f; const std::string h = hvor + ": " + f.navn;
			KREV(navn.insert(f.navn).second, h + " heter det samme som en annen"); KREV(!f.figur.empty() && (f.figur.rfind("barn", 0) == 0) == f.barn, h + " har feil figur, " + f.figur);
			if (f.partner >= 0) { const Folk* p = g.Finn(f.partner); KREV(p && p->partner == f.id && !p->barn && !f.barn, h + " har en partner som ikke stemmer"); if (p) KREV(p->id != f.mor && p->id != f.far && (f.mor < 0 || (f.mor != p->mor && f.mor != p->far)) && (f.far < 0 || (f.far != p->mor && f.far != p->far)), h + " er i slekt med partneren"); }
			for (auto& [id, k] : f.kjent) KREV(id > f.id && g.Finn(id) && !g.Finn(id)->barn && !f.barn && f.partner < 0, h + " husker noen feil");
			if (!f.barn) continue;
			const Folk* verge = g.Finn(f.verge); vergeTall += verge != nullptr; KREV(g.Finn(f.mor) || g.Finn(f.far) ? f.verge < 0 : verge && !verge->barn, h + " er alene, eller har en verge for mye"); KREV(f.alder < familie::VOKSEN_ALDER, h + " vokser aldri opp"); KREV(f.jobb == Jobb::Ingen || ((Bygd::Skolebarn(f) || Bygd::Ung(f)) && Bygd::Kan(f, f.jobb)), h + " har tungt arbeid"); KREV(f.alder >= skole::SKOLE_FRA || (!f.antall && (f.plan.gjor == Gjor::Ingenting || f.plan.gjor == Gjor::Sov || f.plan.gjor == Gjor::Spis || f.plan.gjor == Gjor::Dekk || (f.plan.gjor == Gjor::Gaa && samling::Finn(g.samlinger, f.id, g.Klokke())) /* på vei til en begravelse eller markedet */)), h + " er for liten til å arbeide"); KREV(f.plan.gjor != Gjor::Arbeid || Bygd::Kan(f, f.plan.jobb), h + " gjør noe som er bare for voksne"); KREV(f.antall <= Bygd::Baerer(f), h + " bærer for mye");
		}
		if (g.tikk % DOGN == NATT + 390) for (const Folk& f : g.folk) if (const int h = g.Hjem(f); h >= 0) { ++familienetter; sovSammen += f.plan.gjor == Gjor::Sov && f.plan.maal == h; }
	}
	void Tikk(Bygd& g, const std::string& hvor) { g.Tikk(); if (g.tikk % 29 == 0 || g.tikk % DOGN == 0 || g.tikk % DOGN == NATT + 390 || !g.hendelser.empty()) Se(g, hvor); }
};

static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v];
	for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke");
}

static void Enkelt()
{
	{ Bygd g = Grend(0, 2); const Folk &a = g.folk[0], &b = g.folk[1]; KREV(a.kvinne && !b.kvinne && !a.barn && a.figur == "ida" && b.figur == "bo" && a.partner == -1 && a.alder >= familie::VOKSEN_ALDER, "nye folk: feil utseende"); g.NyFolk("Ada", 9, 9); KREV(g.folk[2].gammel, "nye folk: Ada er gammel"); g.NyFolk("Ukjent", 9, 9); KREV(!g.folk[3].figur.empty(), "nye folk: figuren er tom"); }
	{ // ledige folk som prater, blir par etter noen dager, men ikke den første
		Bygd g = Grend(0, 2); TilDag(g, 3); KREV(!Antall(g, Hendelse::Par), "par: for fort"); TilDag(g, 13); KREV(Antall(g, Hendelse::Par) == 1 && g.folk[0].partner == g.folk[1].id && g.folk[1].partner == g.folk[0].id, "par: to som prater hver dag, skal bli par"); }
	{ // noen som alltid jobber, rekker ikke å prate, men blir kjent når de bor sammen
		Bygd g = Grend(1, 2); g.NyTing(Slag::Berg, 20, 12); g.NyTing(Slag::Berg, 22, 12); for (auto& f : g.folk) g.GiJobb(f.id, Jobb::Gruve); for (auto& [id, t] : g.ting) if (t.slag == Slag::Berg) t.mengde = 1 << 20; for (int d = 2; d <= 12; ++d) { TilDag(g, d); g.brukt[STEIN] += g.ting[Lager(g)].varer[STEIN]; g.ting[Lager(g)].varer[STEIN] = 0; } KREV(Antall(g, Hendelse::Par) >= 1, "par: naboer skal bli kjent"); }
	{ // søsken blir aldri par, samme hvor mye de prater
		Bygd g = Grend(0, 2); for (Folk& f : g.folk) { f.mor = 900; f.far = 901; } const int a = g.folk[0].id, b = g.folk[1].id; for (int d = 2; d <= 30; ++d) { TilDag(g, d); if (g.Antall(KAAL) < 100) g.GiVarer(Lager(g), KAAL, 50); const Folk *p = g.Finn(a), *q = g.Finn(b); KREV(p && q && p->partner != b && q->partner != a, "par: søsken ble par"); if (d == 4 * AARSDAGER) KREV(!Antall(g, Hendelse::Par), "par: ingen andre å bli par med det første året"); } }
	{ // barn tar ikke jobber, og bærer ingenting
		Bygd g = Grend(2, 2); Gift(g, g.folk[0].id, g.folk[1].id); for (int d = 2; d < 10 && !Antall(g, Hendelse::Fodt); ++d) TilDag(g, d); const auto b = std::find_if(g.folk.begin(), g.folk.end(), [](const Folk& f) { return f.barn; }); KREV(b != g.folk.end(), "barn: et par med seng og mat skal få barn"); if (b == g.folk.end()) return; const int id = b->id;
		KREV(!g.GiJobb(id, Jobb::Hogg) && !g.GiOppgave(id, 5, 5) && g.Finn(id)->jobb == Jobb::Ingen && !g.Finn(id)->gaaDit, "barn: tok en jobb"); g.GiVarer(g.NyTing(Slag::Haug, 15, 14), STEIN, 5); KREV(g.Finn(id)->mor == g.folk[0].id && g.Finn(id)->far == g.folk[1].id, "barn: feil foreldre");
		std::set<int> ruter; bool lekte = false; const int dag = g.Dag(); while (g.tikk % DOGN < NATT - 1) { g.Tikk(); const Folk& f = *g.Finn(id); ruter.insert(f.y * g.B + f.x); lekte |= g.Gjoremaal(f) == "Playing"; } KREV(ruter.size() > 25 && lekte, "barn: lekte ikke, " + std::to_string(ruter.size()) + " ruter");
		const auto mett = [&](int d) { while (g.Dag() < d) { g.Tikk(); for (Folk& q : g.folk) { q.sult = tall::METT; q.sultet = q.frost = 0; } } TilDag(g, d, 500); return g.Finn(id) != nullptr; };
		if (!mett(dag + familie::VOKSEN_ALDER - 1)) { KREV(false, "barn: ble borte"); return; } KREV(g.Finn(id)->barn, "barn: ble voksen for tidlig"); if (!mett(dag + familie::VOKSEN_ALDER)) { KREV(false, "barn: ble borte"); return; } KREV(!g.Finn(id)->barn && g.GiJobb(id, Jobb::Gruve) && familie::FinnVoksen(std::string(1, char(g.Finn(id)->figur[0] - 32)) + g.Finn(id)->figur.substr(1)), "barn: skal kunne jobbe som voksen"); }
	{ // barn spiser halvparten
		Bygd g = Grend(0, 2); const int to = g.MatPerDag(); Folk& f = g.folk[1]; f.barn = true; f.figur = "barn1"; f.mor = g.folk[0].id; for (Folk& p : g.folk) p.person = person::Person(); /* uten trekk har alle samme matlyst */ const int s = g.folk[0].sult; for (int i = 0; i < 100; ++i) g.Tikk(); KREV(s - g.folk[0].sult == 2 * (s - g.folk[1].sult), "barn: skal bli halvparten så fort sultne"); KREV(g.MatPerDag() < to, "barn: MatPerDag skal vite om barn"); }
	{ // et par uten barn får holde av den siste sengen, andre må vente
		Bygd g = Grend(1, 3); g.folk[2].barn = true; g.folk[2].figur = "barn0"; g.folk[2].alder = 1; g.folk[2].mor = g.folk[0].id; g.folk[0].partner = g.folk[1].id; g.folk[1].partner = g.folk[0].id; g.tikk = DOGN - 1; g.Tikk(); KREV(Antall(g, Hendelse::Kom) == 1, "seng: et par som nettopp har fått barn, holder ikke av noen");
		for (uint32_t i = 0; i < 9; ++i) { Bygd h = Grend(1, 3); Gift(h, h.folk[0].id, h.folk[1].id); for (uint32_t j = 0; j < i; ++j) h.NyTing(Slag::Berg, 20 + int(j), 9); h.tikk = DOGN - 1; h.Tikk(); KREV(!Antall(h, Hendelse::Kom), "seng: en ny tok sengen til paret"); } }
	{ // uten hus fødes ingen
		Bygd g = Grend(0, 2); Gift(g, g.folk[0].id, g.folk[1].id); TilDag(g, 9); KREV(!Antall(g, Hendelse::Fodt), "barn: født uten seng"); }
	{ // familier sover sammen, også når andre ligger nærmere
		Bygd g = Grend(2, 8); const std::vector<Folk> f = g.folk; Gift(g, f[0].id, f[7].id); Gift(g, f[1].id, f[6].id); for (int id : {f[2].id, f[3].id}) { Folk& b = *g.Finn(id); b.barn = true; b.figur = "barn0"; b.mor = f[0].id; b.far = f[7].id; } TilDag(g, 1, NATT + 350); int hus[8]; for (int i = 0; i < 8; ++i) hus[i] = g.Finn(f[i].id)->plan.maal; KREV(hus[0] == hus[7] && hus[0] == hus[2] && hus[0] == hus[3], "hjem: familien sov ikke sammen"); KREV(hus[1] == hus[6] && hus[1] != hus[0], "hjem: paret sov ikke sammen"); for (int i = 0; i < 8; ++i) KREV(g.ting[hus[i]].slag == Slag::Hus, "hjem: en seng sto tom"); }
}

// Hva som skjer med familien når noen dør. At barn følger en forelder som blir sendt bort, prøves i livsgang_test
static void Dodsfall()
{
	const auto sulter = [](Folk& f, int n) { f.sult = 0; f.doegn.sulten = DOGN; f.doegn.maaltider = 0; f.liv.sult = n; };
	const auto familie = [&](int doer) { Bygd g = Grend(2, 4); const int a = g.folk[0].id, b = g.folk[1].id; Gift(g, a, b); const int k = g.NyFolk("Pip", 10, 10); Folk& f = *g.Finn(k); f.barn = true; f.figur = "barn1"; f.alder = 3; f.mor = a; f.far = b; g.tikk = DOGN - 1; sulter(*g.Finn(doer ? b : a), livslop::KRITISK); return g; };
	for (int i : {0, 1})
	{
		Bygd g = familie(i); const int a = g.folk[0].id, b = g.folk[1].id, doer = i ? b : a, blir = i ? a : b, k = g.folk[4].id; g.Tikk(); KREV(!g.Finn(doer) && g.Finn(blir) && g.Finn(k), "dødsfall: barnet skal bli hos den som er igjen"); if (!g.Finn(blir) || !g.Finn(k)) continue; KREV(g.Finn(blir)->partner == -1 && g.Finn(k)->verge == -1, "dødsfall: den som er igjen, er ikke i et par"); KREV(g.Finn(k)->mor == a && g.Finn(k)->far == b, "dødsfall: barnet skal huske begge");
		g.tikk = 2 * DOGN - 1; sulter(*g.Finn(blir), livslop::KRITISK); g.hendelser.clear(); g.Tikk(); const Folk* p = g.Finn(k); KREV(!g.Finn(blir) && p && g.Finn(p->verge) && !Antall(g, Hendelse::Dro), "dødsfall: barnet skal få en verge, og ikke dra"); if (!p) continue; KREV(g.Hjem(*p) == g.Hjem(*g.Finn(p->verge)), "dødsfall: barnet skal bo hos vergen");
	}
	{ Bygd g = Grend(0, 4); const int k = g.NyFolk("Pip", 10, 10); Folk& f = *g.Finn(k); f.barn = true; f.figur = "barn1"; f.alder = 3; f.mor = g.folk[0].id; sulter(f, livslop::KRITISK); g.tikk = DOGN - 1; g.Tikk(); KREV(g.folk.size() == 5, "dødsfall: et barn holder ut en dag lenger enn en voksen"); }
	{ Bygd g = Grend(0, 2); const int k = g.NyFolk("Pip", 10, 10); Folk& f = *g.Finn(k); f.barn = true; f.figur = "barn1"; f.alder = 3; f.mor = g.folk[0].id; for (Folk& q : g.folk) sulter(q, livslop::KRITISK + 1); g.tikk = DOGN - 1; g.Tikk(); KREV(g.folk.size() == 3, "dødsfall: barn teller ikke når det skal være to voksne igjen"); }
}

static void Lagring()
{
	static const char* TRE = "GARD3 12 8 17700 8 590468588 0 2 20 2 0 0 0 0 40 40 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 3 1 8 6 4 1 1 0 0 0 0 0 0 0 0 7 0 2 4 1 1 3 2 18 0 0 0 0 0 0 0 7 0 3 7 7 0 4 3 0 0 0 0 0 0 0 0 7 15 2 Ned 4 6 2 6 2 0 5 0 5 5 0 -1 0 -1 0 5 17605 0 5 0 3 30 -1 0 0 0 0 0 -1 100 100 100 100 150 100 100 7534 0 0 0 0 Bo 5 6 2 6 2 0 5 0 4 5 0 -1 0 -1 0 5 17609 0 5 0 3 30 -1 0 0 0 0 0 -1 100 160 100 100 100 100 100 7534 0 0 0 0 SLUTT"; // laget av koden slik den var før familiene, midt på en vinternatt
	Bygd g; KREV(g.Last(TRE), "lagring: GARD3 skal kunne lastes"); KREV(g.folk.size() == 2 && g.folk[0].navn == "Ned" && g.folk[0].figur == "ned" && g.folk[1].figur == "bo" && g.folk[0].partner == -1 && !g.folk[0].barn && g.folk[0].alder > familie::VOKSEN_ALDER && g.folk[0].sultet == 3 * 7534 && g.Tid() == Aarstid::Vinter && g.maalnr == 0, "lagring: den gamle bygda ble endret"); for (int i = 0; i < DOGN; ++i) g.Tikk();
	Bygd a = Grend(3, 4); a.maalnr = 5; Gift(a, a.folk[0].id, a.folk[1].id); Bygd k; KREV(k.Last(a.Lagre()) && k.maalnr == 5 && k.Lagre() == a.Lagre(), "lagring: målet skal være med");
	{ // en bygd fra da oppveksten tok ett år: barnet er like gammelt og vokser videre, og den som var voksen med 14 dager, er det fortsatt
		Bygd b = Grend(2, 4); b.folk[2].barn = true; b.folk[2].alder = 8; b.folk[3].alder = 14; const int barn = b.folk[2].id, ung = b.folk[3].id; std::string s = b.Lagre(); Bygd q; KREV(q.Last(s) && q.Finn(barn)->alder == 8 && q.Finn(barn)->barn && q.Finn(ung)->alder == 14 && !q.Finn(ung)->barn, "oppvekst: alderen ble endret");
		for (int dag = 1; dag <= familie::VOKSEN_ALDER - 8; ++dag) { const int l = Lager(q); for (int v : {int(KAAL), int(VED)}) if (q.ting[l].varer[v] < 100) q.GiVarer(l, Vare(v), 50); KREV(q.Finn(barn) && q.Finn(barn)->barn, "oppvekst: voksen for tidlig"); do q.Tikk(); while (q.tikk % DOGN); KREV(q.Finn(ung) && !q.Finn(ung)->barn, "oppvekst: en voksen ble barn igjen"); if (!q.Finn(barn)) return; }
		KREV(!q.Finn(barn)->barn && q.Finn(barn)->alder == familie::VOKSEN_ALDER, "oppvekst: ble ikke voksen");
	}
	int medBarn = 0;
	for (int d = 1; d < 2 * AAR; ++d) for (int t : {0, 333, 1111, NATT + 100})
	{
		TilDag(a, d, t); if (t == 0) { const int l = Lager(a); for (int v : {int(KAAL), int(VED)}) if (a.ting[l].varer[v] < 100) a.GiVarer(l, Vare(v), 50); }
		const std::string s = a.Lagre(); Bygd n; KREV(n.Last(s) && n.Lagre() == s, "lagring: endrer noe"); medBarn += std::any_of(a.folk.begin(), a.folk.end(), [](const Folk& f) { return f.barn; });
		Bygd o = a; for (int i = 0; i < 500; ++i) { n.Tikk(); o.Tikk(); } KREV(n.Lagre() == o.Lagre(), "lagring: går annerledes etter lasting, dag " + std::to_string(d));
	}
	KREV(medBarn > 40, "lagring: for få barn til å prøve noe");
	{ Bygd o = a; o.folk[0].partner = 9999; KREV(!k.Last(o.Lagre()), "lagring: partner som ikke finnes, skal avvises"); }
}

// Besteforelder og barnebarn, der forelderen imellom er død eller har dratt, også etter lagring
// Mormor er eneste felles ane. Mor kan være hjemme, på gaveferd eller gravlagt.
static void SlektPaaReise()
{
	enum class Hvor { Hjemme, Reise, Dod };
	for (Hvor hvor : {Hvor::Hjemme, Hvor::Reise, Hvor::Dod})
	{
		Bygd g; g.NyVerden(1, 41);
		const int by = Juks::NaermesteBy(g); Juks::FinnBy(g); g.Tikk();
		Folk &m = g.folk.at(0), &a = g.folk.at(1), &b = g.folk.at(2), &e = g.folk.at(3);
		m.alder = 54; a.alder = 26; b.alder = 44; e.alder = 84;
		m.gammel = a.gammel = b.gammel = false; e.gammel = true;
		m.kvinne = b.kvinne = e.kvinne = true; a.kvinne = false;
		uint32_t fro = 1; while (familie::Legningen(fro) != familie::Legning::Andre) ++fro;
		a.utseende.fro = b.utseende.fro = fro;
		a.mor = m.id; m.mor = b.mor = e.id;
		const int mor = m.id, gutt = a.id, tante = b.id, mormor = e.id;
		if (hvor == Hvor::Reise)
		{
			byskjerm::Svar s; s.hva = byskjerm::Svar::Sendt; s.by = by;
			s.flokk = g.utland.nesteFlokk; s.folk = 1; s.tar[nabo::Ved] = 1;
			const bool sendt = by >= 0 && nabo::Gave(g.utland, g.Vi(), by, s.tar, 1);
			KREV(sendt, "slekt: gaveferden måtte kunne starte"); if (!sendt) continue;
			g.Gjennomfor(s);
		}
		if (hvor == Hvor::Dod) KREV(Juks::Do(g, mor, person::Dodsfall::Alder), "slekt: mor skulle dø");
		Bygd lest; const bool ok = lest.Last(g.Lagre());
		KREV(ok, "slekt: kunne ikke laste familien"); if (!ok) continue;
		for (Bygd* p : {&g, &lest})
		{
			KREV(bool(p->Finn(mor)) == (hvor == Hvor::Hjemme) && bool(p->Borte(mor)) == (hvor == Hvor::Reise), "slekt: mor på feil sted");
			KREV(!p->KanBliPar(gutt, tante) && !p->KanBliPar(tante, gutt), "slekt: tante og nevø kan bli par");
			p->Finn(tante)->mor = -1;
			KREV(p->KanBliPar(gutt, tante), "slekt: samme to uten felles ane skal kunne bli par");
			p->Finn(tante)->mor = mormor;
			KREV(Juks::FinnPartner(*p, gutt) < 0 && p->Finn(gutt)->partner < 0, "slekt: nevøen fant en partner i familien");
		}
		if (hvor != Hvor::Reise) continue;
		for (int t = 0; g.Borte(mor) && t < 5 * DOGN; ++t) { g.Tikk(); lest.Tikk(); }
		KREV(g.Finn(mor) && !g.Borte(mor) && g.Finn(gutt) && g.Finn(gutt)->partner != tante, "slekt: tante og nevø etter hjemkomst");
		KREV(g.Lagre() == lest.Lagre(), "slekt: ulik fortsettelse fra gaveferden");
	}
}


static void Borte()
{
	for (bool dod : {false, true})
	{
		Bygd g = Grend(3, 3); const int mor = g.folk[0].id, far = g.folk[1].id, ny = g.folk[2].id; Gift(g, mor, far); const auto voksen = [&](int id) { Folk& f = *g.Finn(id); f.barn = false; f.alder = 40; f.figur = "ida"; };
		const int barn = Juks::NyttBarn(g, mor, 14, 12); voksen(barn); Gift(g, barn, ny); const int barnebarn = Juks::NyttBarn(g, barn, 14, 12); voksen(barnebarn); KREV(barn >= 0 && barnebarn >= 0 && g.Finn(barnebarn)->mor == barn && g.Finn(barn)->far == far, "borte: familien ble ikke som den skulle");
		if (dod) { Folk& f = *g.Finn(barn); f.sult = 0; f.doegn.sulten = DOGN; f.doegn.maaltider = 0; f.liv.sult = livslop::KRITISK; g.tikk = DOGN - 1; g.Tikk(); KREV(!g.Finn(barn), "borte: forelderen skal dø"); } else KREV(Juks::Reis(g, barn), "borte: forelderen skal dra");
		size_t foedt = dod ? 0 : 1; for (const Folk& f : g.folk) foedt += f.id != barnebarn && f.mor >= 0; // den samme morgenen som noen dør, kan det også bli født et barn her
		for (const Folk& f : std::vector<Folk>(g.folk)) if (f.id != mor && f.id != barnebarn && g.Finn(f.id)) Juks::Reis(g, f.id);
		KREV(g.folk.size() == 2 && g.Finn(mor) && g.Finn(barnebarn), "borte: bare besteforelder og barnebarn skal være igjen");
		KREV(g.graver.size() == size_t(dod) && g.dratt.size() == foedt, "borte: bare den som er født her, skal huskes");
		const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s && k.dratt == g.dratt, "borte: slekten skal være med i lagringen");
		KREV(Juks::FinnPartner(k, mor) < 0 && Juks::FinnPartner(k, barnebarn) < 0, "borte: besteforelder og barnebarn ble et par");
		const int fremmed = k.NyFolk("Bo", 15, 12); { uint32_t fro = 1; while (familie::Legningen(fro) != familie::Legning::Begge) ++fro; k.Finn(fremmed)->utseende.fro = k.Finn(barnebarn)->utseende.fro = fro; } KREV(Juks::FinnPartner(k, barnebarn) == fremmed, "borte: en som ikke er i slekt, skal gå bra");
	}
}

// Mange år i en bygd. Knapp betyr at maten noen ganger tar slutt, så folk dør
static void Aar(uint32_t fro, int aar, bool knapp)
{
	uint32_t r = fro * 7331u + 11; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); }; const std::string hvor = (knapp ? "knapp bygd " : "bygd ") + std::to_string(fro);
	Bygd g = Grend(2 + slump(6), 4); { std::string s = g.Lagre(); const size_t byer = s.rfind("BYER "), liv = s.rfind("LIV "), sum = s.rfind("SUM "); s = "GARD15" + s.substr(6, byer - 6) + s.substr(liv, sum - liv) + s.substr(s.rfind("KNAUS")); /* merket uten kontrollsum, for tallet byttes */ size_t p = 0; for (int i = 0; i < 8; ++i) p = s.find(' ', p) + 1; KREV(g.Last(s.substr(0, p) + std::to_string(fro * 99991u) + s.substr(s.find(' ', p))), hvor + ": kunne ikke lages"); } // hver bygd får sitt eget tilfeldige tall
	for (int i = 0; i < 6; ++i) g.NyTing(Slag::Berg, 25 + i, 9); const int l = Lager(g); Vitne v; v.Se(g, hvor); int lagret = 0;
	for (int d = 1; d <= aar * AAR; ++d)
	{
		if (!knapp || (d / 9) % 3 != 1) for (int q : {int(KAAL), int(VED)}) if (g.ting[l].varer[q] < 110) g.GiVarer(l, Vare(q), Bygd::Rom() - 10 - g.ting[l].varer[q]);
		if (knapp && (d / 9) % 3 == 1) { g.brukt[KAAL] += g.ting[l].varer[KAAL]; g.ting[l].varer[KAAL] = 0; }
		for (auto& f : g.folk) if (slump(4) == 0) { const Jobb j = slump(2) ? Jobb::Ingen : Jobb(slump(int(Jobb::Antall))); KREV(g.GiJobb(f.id, j) == (!f.barn || (Bygd::Skolebarn(f) && Bygd::Kan(f, j)) || (Bygd::Ung(f) && (j == Jobb::Ingen || Bygd::Kan(f, j)))), hvor + ": feil svar på en ny jobb"); }
		while (g.tikk < d * DOGN) { v.Tikk(g, hvor); if (++lagret % 7001 == 0) { Bygd k; const std::string s = g.Lagre(); KREV(k.Last(s) && k.Lagre() == s, hvor + ": lagring endrer noe"); Bygd o = g; for (int i = 0; i < 400; ++i) { k.Tikk(); o.Tikk(); } KREV(k.Lagre() == o.Lagre(), hvor + ": går annerledes etter lasting"); } }
		Regnskap(g, hvor);
	}
}

int main()
{
	Enkelt(); Dodsfall(); Lagring(); Borte(); SlektPaaReise(); printf("Enkeltprøver ferdige\n");
	std::vector<std::thread> t; std::atomic<int> n{0}; for (int i = 0; i < 8; ++i) t.emplace_back([&] { for (int k; (k = n++) < 24;) Aar(uint32_t(k + 1), 7, k % 2 != 0); alle += sjekker; }); for (auto& q : t) q.join();
	KREV(parTall > 50 && fodtTall > 60 && voksneTall > 50 && vergeTall > 0 && dodTall > 0 && barnebarn > 0, "bygder: for lite skjedde til å prøve noe"); KREV(sovSammen > familienetter * 95 / 100, "bygder: familier sover for ofte hver for seg");
	printf("%d par, %d fødsler, %d ble voksne, %d døde, og barn hadde en verge %d ganger, %d ganger var en forelder født her, %d av %d netter hjemme\n", parTall.load(), fodtTall.load(), voksneTall.load(), dodTall.load(), vergeTall.load(), barnebarn.load(), sovSammen.load(), familienetter.load());
	alle += sjekker; printf("%lld sjekker, %d feil\n", alle.load(), feil.load()); return feil ? 1 : 0;
}
