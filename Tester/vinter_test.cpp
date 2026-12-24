// Prøver året, maten, veden og kulden: en forberedt bygd klarer vinteren, en uforberedt får to varsler før noen dør, og gamle lagringer kan lastes.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> alle{0}; static thread_local long long sjekker = 0; static std::mutex laas; // en delt teller ville bremset trådene
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

static constexpr int AAR = 4 * AARSDAGER, VINTERDAG = 3 * AARSDAGER + 1; // første vinterdag
static Bygd Tomt(int b = 24, int h = 16) { Bygd g; g.Start(b, h); g.fare = 0; return g; } // ulvene prøves i vakthold_test. Her skal bare sult og kulde kunne ta noen
static void TilDag(Bygd& g, int dag, int tid = 0) { while (g.tikk < (dag - 1) * DOGN + tid) g.Tikk(); }
static int Lager(const Bygd& g) { for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) return id; return -1; }
static int Antall(const Bygd& g, Hendelse::Slag s) { int n = 0; for (auto& h : g.hendelser) n += h.slag == s; return n; }

// Følger en bygd tikk for tikk og ser etter det som alltid skal gjelde, uansett hva spilleren gjør
struct Vitne
{
	std::map<int, int> sulten, kald, feber /* tikket det ble sagt at personen kan dø av feber */; std::map<int, std::vector<int>> varslet; /* tikkene personen ble varslet på siden faren sist var over */ int dode = 0, alleDode = 0 /* også av alder og drap, men ikke ulver */, brent = 0, mest = 0;
	void Tikk(Bygd& g, const std::string& hvor)
	{
		int voksne = 0;
		const size_t foer = g.folk.size(); const int graver = int(g.graver.size()); const long long ved = g.brukt[VED] - g.byggved - g.teller.tapt[VED]; const int maks = g.VedPerNatt(); const bool natt = g.Natt(); const auto tomter = [&] { int n = 0; for (auto& [id, t] : g.ting) n += t.slag == Slag::Tomt; return n; }; const int bygges = natt ? tomter() : 0;
		g.Tikk(); int meldt = 0, drept = 0, komNaa = 0, fulgte = 0, fodt = 0; for (auto& f : g.folk) voksne += !f.barn;
		for (auto& h : g.hendelser)
		{
			if (h.slag == Hendelse::Sulten) sulten[h.folk] = g.tikk; if (h.slag == Hendelse::Kaldt) kald[h.folk] = g.tikk;
			if (h.slag == Hendelse::Kom) { ++komNaa; KREV(g.Tid() != Aarstid::Vinter, hvor + ": noen kom om vinteren"); }
			fodt += h.slag == Hendelse::Fodt; meldt += h.slag == Hendelse::Dod;
			if (h.slag == Hendelse::Varsel) { const Folk* f = g.Finn(h.folk); KREV(!h.tekst.empty(), hvor + ": varsel uten tekst"); if (f && !std::max(f->liv.sult, f->liv.kulde)) varslet[h.folk].clear(); else varslet[h.folk].push_back(g.tikk); }
			if (h.slag == Hendelse::Ulver && h.hva == int(ulv::Hendelse::Drept)) { ++drept; KREV(!g.graver.empty() && g.graver.back().hvem.id == h.folk && !g.graver.back().hvem.barn && voksne >= tall::MINST_FOLK, hvor + ": ulvene drepte feil"); }
			if (h.slag == Hendelse::Nytt && h.tekst.find(" is dying of fever") != std::string::npos) feber[h.folk] = g.tikk;
			if (h.slag == Hendelse::Dro) { ++fulgte; KREV(false, hvor + ": noen dro"); }
		}
		g.hendelser.clear(); const int nye = int(g.graver.size()) - graver, borte = nye; KREV(meldt == nye, hvor + ": en grav uten beskjed, eller omvendt");
		for (size_t i = size_t(graver); i < g.graver.size(); ++i)
		{
			const auto& d = g.graver[i]; const int id = d.hvem.id; KREV(!g.Finn(id) && !d.historie.empty(), hvor + ": den døde er her ennå, eller graven er tom");
			if (d.av == person::Dodsfall::Drap || d.av == person::Dodsfall::Angrep || d.av == person::Dodsfall::Ulver) continue; // kan bli funnet lenge etter
			KREV(g.tikk % DOGN == 0 && d.dag == g.Dag(), hvor + ": noen døde utenom morgenen"); if (d.av == person::Dodsfall::Alder) continue;
			if (d.av == person::Dodsfall::Sykdom) { KREV(feber.count(id) && g.tikk - feber[id] >= DOGN, hvor + ": " + d.hvem.navn + " døde av feber uten varsel morgenen før"); continue; }
			++dode; const auto& l = varslet[id]; KREV(l.size() >= 2 && g.tikk - l.back() >= DOGN && l.back() - l[0] >= DOGN, hvor + ": " + d.hvem.navn + " døde uten to varsler hver sin morgen");
			if (d.hvem.barn) for (const Folk& f : g.folk) KREV(f.barn || std::max(f.liv.sult, f.liv.kulde) < livslop::KRITISK, hvor + ": et barn døde før en voksen som hadde det like ille");
		}
		KREV(borte >= 0 && borte <= 1 + drept, hvor + ": flere døde samme morgen"); KREV(int(g.folk.size()) == int(foer) - borte - fulgte + komNaa + fodt, hvor + ": folk ble borte uten hendelse"); KREV(!borte || voksne >= tall::MINST_FOLK, hvor + ": for få igjen"); alleDode += borte - drept;
		if (g.tikk % DOGN == NATT) brent = mest = 0; mest = std::max(mest, maks); // et hus som blir tettet om natten, senker anslaget for ved som alt er brent
		 if (g.Natt() && natt && g.Tid() == Aarstid::Vinter && tomter() == bygges) { // et bygg som blir ferdig, bruker også ved, og det gjør hus som bygges ut eller repareres
			 brent += int(g.brukt[VED] - g.byggved - g.teller.tapt[VED] - ved); KREV(brent <= mest, hvor + ": brente mer enn VedPerNatt sier"); }
		long long n[VARER] = {}; for (auto& [id, t] : g.ting) { for (int v = 0; v < VARER; ++v) { KREV(t.varer[v] >= 0, hvor + ": negativt antall"); n[v] += t.varer[v]; } if (g.Tid() == Aarstid::Vinter && t.slag == Slag::Aaker) KREV(!t.saadd || t.mengde >= Bygd::Moden(), hvor + ": noe vokser om vinteren"); }
		for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall;
		for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet for vare " + std::to_string(v) + " stemmer ikke");
	}
	void TilDag(Bygd& g, int dag, const std::string& hvor) { while (g.Dag() < dag) Tikk(g, hvor); }
};

static void Aaret()
{
	Bygd g = Tomt(); KREV(g.Tid() == Aarstid::Vaar && g.Aar() == 1 && g.DagerTilVinter() == 9, "året: dag 1 er vår, med ni dager til vinter");
	for (int d = 1; d <= 3 * AAR; ++d)
	{
		TilDag(g, d); const int i = (d - 1) % AAR; const std::string hvor = "året: dag " + std::to_string(d);
		KREV(int(g.Tid()) == i / AARSDAGER && g.Aar() == (d - 1) / AAR + 1, hvor + " har feil årstid"); KREV(g.DagerTilVinter() == (i >= 9 ? 0 : 9 - i), hvor + " teller feil til vinteren");
	}
	KREV(Antall(g, Hendelse::Vinter) == 3 && Antall(g, Hendelse::Vaar) == 2, "året: feil antall meldinger om vinter og vår");
}

static void Jordene()
{
	Bygd g = Tomt(); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, 60); g.GiVarer(l, VED, 60); g.NyTing(Slag::Baal, 12, 5); const int a = g.NyFolk("Ned", 5, 5);
	int aaker[4]; for (int i = 0; i < 4; ++i) aaker[i] = g.Bygg(Slag::Aaker, 8 + i, 8);
	TilDag(g, VINTERDAG - 1, NATT + 200); for (int i = 0; i < 4; ++i) { Ting& t = g.ting[aaker[i]]; t.saadd = i < 3; t.vaat = 1; t.mengde = i == 0 ? Bygd::Moden() : i == 1 ? Bygd::Moden() - 1000 : 5; }
	TilDag(g, VINTERDAG); KREV(g.ting[aaker[0]].saadd && g.ting[aaker[0]].mengde >= Bygd::Moden(), "jordene: det modne skal stå"); for (int i = 1; i < 4; ++i) KREV(!g.ting[aaker[i]].saadd && g.ting[aaker[i]].mengde == (i < 3 ? Bygd::VISNET : 0), "jordene: det umodne skal dø, og stå igjen vissent");
	g.GiJobb(a, Jobb::Dyrk); const long long foer = g.laget[KAAL]; TilDag(g, VINTERDAG, 900);
	KREV(g.laget[KAAL] == foer + tall::GIR_KAAL, "jordene: det modne skal kunne høstes om vinteren"); KREV(!g.ting[aaker[0]].saadd && g.ting[aaker[0]].mengde == Bygd::STUBB, "jordene: innhøstingen skal gi stubb");
	{ Bygd q; KREV(q.Last(g.Lagre()) && q.ting[aaker[0]].mengde == Bygd::STUBB && q.ting[aaker[1]].mengde == Bygd::VISNET, "jordene: stubben og det visne skal være der etter lasting"); } KREV(g.Finn(a)->grunn == Grunn::ForKaldt && g.Gjoremaal(*g.Finn(a)) == "Too cold to grow", "jordene: skal si at det er for kaldt");
	TilDag(g, AAR + 1, 900); KREV(g.ting[aaker[0]].saadd && g.ting[aaker[0]].mengde != Bygd::STUBB, "jordene: skal sås igjen til våren, over stubben");
}

static void Veden()
{
	const auto natt = [](int hus, int folk, int ved) { Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, 150); for (int i = 0; i < hus; ++i) g.NyTing(Slag::Hus, 6 + 5 * i, 2, 4, 3); for (int i = 0; i < folk; ++i) g.NyFolk("F" + std::to_string(i), 9 + i % 6, 10 + i / 6); TilDag(g, VINTERDAG, NATT - 1); for (auto& [id, h] : g.hus) h.slitt = 0; /* nettopp reparert. Slitte hus prøves i husarbeid_test */ g.GiVarer(l, VED, ved); g.hendelser.clear(); return g; };
	{ Bygd g = natt(0, 4, 50); KREV(g.VedPerNatt() == tall::VED_BAAL, "veden: feil anslag for bålet"); TilDag(g, VINTERDAG + 1); KREV(g.brukt[VED] == tall::VED_BAAL, "veden: bålet brente " + std::to_string(g.brukt[VED])); KREV(!Antall(g, Hendelse::Kaldt), "veden: ingen skal fryse ved bålet"); }
	{ Bygd g = natt(1, 4, 50); KREV(g.VedPerNatt() == tall::VED_HUS, "veden: feil anslag for ett hus"); TilDag(g, VINTERDAG + 1); KREV(g.brukt[VED] == tall::VED_HUS, "veden: huset brente " + std::to_string(g.brukt[VED])); KREV(!Antall(g, Hendelse::Kaldt), "veden: ingen skal fryse i huset"); }
	{ Bygd g = natt(1, 6, 50); KREV(g.VedPerNatt() == tall::VED_HUS + tall::VED_BAAL, "veden: feil anslag for hus og bål"); TilDag(g, VINTERDAG + 1); KREV(g.brukt[VED] == tall::VED_HUS + tall::VED_BAAL, "veden: hus og bål brente " + std::to_string(g.brukt[VED])); }
	{ Bygd g = natt(0, 4, 0); TilDag(g, VINTERDAG + 1); KREV(Antall(g, Hendelse::Kaldt) == 4, "veden: alle skal fryse uten ved"); for (auto& f : g.folk) KREV(f.kulde == 1 && f.kald(), "veden: skal være kald dagen etter"); }
	{ Bygd g = natt(0, 4, tall::VED_BAAL - 1); TilDag(g, VINTERDAG + 1); KREV(!Antall(g, Hendelse::Kaldt) && g.Antall(VED) == 0, "veden: litt for lite ved skal ikke gi en kald natt"); }
	{ Bygd g = natt(0, 4, 1); TilDag(g, VINTERDAG + 1); KREV(Antall(g, Hendelse::Kaldt) == 4, "veden: én ved er ikke nok for en natt"); }
	{ Bygd g = natt(0, 4, 0); TilDag(g, VINTERDAG + 1); g.GiVarer(Lager(g), VED, 50); TilDag(g, VINTERDAG + 2); for (auto& f : g.folk) KREV(!f.kald(), "veden: en varm natt skal gjøre folk friske"); }
	{ Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); g.GiVarer(g.NyTing(Slag::Lager, 2, 2, 3, 2), VED, 20); g.NyFolk("Jo", 9, 9); TilDag(g, VINTERDAG); KREV(g.brukt[VED] == 0, "veden: det skal bare fyres om vinteren"); }
}

// Hard vinter: mer ved for hver natt, og mindre fisk i hver fangst. Anslaget til spilleren skal si det samme som det som brennes
static void Hard()
{
	for (const Vanskelighet v : {Vanskelighet::Rolig, Vanskelighet::Vanlig, Vanskelighet::Hard}) for (int hus : {0, 1})
	{
		Bygd g = Tomt(); g.vanskelighet = v; g.NyTing(Slag::Baal, 12, 8); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, 150); g.GiVarer(l, VED, 100); if (hus) g.NyTing(Slag::Hus, 6, 2, 4, 3); for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 9 + i, 10);
		const int natt = (hus ? tall::VED_HUS : tall::VED_BAAL) * tall::VINTERVED[int(v)] / 100, start = 4 * AARSDAGER - g.Vinterdager() + 1; const std::string hvor = "hard vinter: " + std::to_string(int(v)) + ", " + std::to_string(hus) + " hus";
		KREV(g.VedPerNatt() == natt, hvor + ": feil anslag"); g.tikk = (start - 1) * DOGN - 100; TilDag(g, start); KREV(g.brukt[VED] == 0, hvor + ": brant før vinteren"); TilDag(g, start + 1); KREV(g.brukt[VED] == natt && !Antall(g, Hendelse::Kaldt), hvor + ": brente " + std::to_string(g.brukt[VED]));
	}
	for (const Vanskelighet v : {Vanskelighet::Vanlig, Vanskelighet::Hard}) for (const bool vinter : {false, true})
	{
		Bygd g; g.NyVerden(3); g.vanskelighet = v; g.tikk = vinter ? (4 * AARSDAGER - 2) * DOGN + 100 : 100; const int id = g.folk[1].id; KREV(g.GiJobb(id, Jobb::Fiske), "hard vinter: kan ikke fiske");
		long long foer = g.laget[FISK]; for (int t = 0; t < NATT && g.laget[FISK] == foer; ++t) g.Tikk(); KREV(g.laget[FISK] - foer == (vinter ? tall::VINTERFISK[int(v)] : tall::GIR_FISK), "hard vinter: feil fangst, " + std::to_string(g.laget[FISK] - foer));
	}
}

static void Foelger()
{
	const auto fart = [](int sult, int kulde) { Bygd g = Tomt(); g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Berg, 8, 8); Folk& f = *g.Finn(g.NyFolk("Jo", 7, 8)); f.sult = sult; f.kulde = kulde; g.GiJobb(f.id, Jobb::Gruve); int n = 0; while (!g.laget[STEIN] && n < 1000) { g.Tikk(); ++n; } return n; };
	const int frisk = fart(9000, 0); KREV(fart(700, 0) > frisk * 3 / 2 && fart(9000, 1) > frisk * 3 / 2, "følger: sultne og kalde skal jobbe saktere");
	{ Bygd g = Tomt(); Folk& a = *g.Finn(g.NyFolk("Jo", 7, 8)); a.kulde = 1; for (int i = 0; i < 100; ++i) g.Tikk(); KREV(g.folk[0].sult == tall::START_METT - 100 * tall::SULT_DAG * tall::KULDE_SULT, "følger: den som er kald, skal bli fortere sulten"); }
	{ // ett måltid visker ikke ut lang sult, men den går sakte tilbake
		Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); g.GiVarer(g.NyTing(Slag::Lager, 2, 2, 3, 2), KAAL, 1); Folk& f = *g.Finn(g.NyFolk("Jo", 5, 5)); f.sult = 0; f.sultet = 900; int n = 0; while (!f.sult && n++ < 200) g.Tikk(); const int s = f.sultet; KREV(f.sult > 0 && s >= 899, "følger: ett måltid skal ikke viske ut sulten"); for (int i = 0; i < 100; ++i) g.Tikk(); KREV(f.sultet == s - 100, "følger: sulten skal gå sakte tilbake"); }
	{ // MatPerDag skal stemme med det folk faktisk spiser
		Bygd g = Tomt(); g.fare = 0; g.GiVarer(g.NyTing(Slag::Lager, 2, 2, 3, 2), KAAL, 150); g.NyTing(Slag::Baal, 12, 8); for (int i = 0; i < 6; ++i) g.NyFolk("F" + std::to_string(i), 9 + i, 10); TilDag(g, 9); const double n = double(g.brukt[KAAL]) / 8; KREV(n <= g.MatPerDag() && n > g.MatPerDag() * 0.75, "følger: spiste " + std::to_string(n) + " om dagen, MatPerDag sier " + std::to_string(g.MatPerDag())); }
	{ // uten mat dør folk én etter én, til det er to igjen. De får to varsler først
		Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); for (int i = 0; i < 5; ++i) g.NyFolk("F" + std::to_string(i), 9 + i, 10); Vitne v; v.TilDag(g, 2, "sult"); KREV(v.sulten.size() == 5, "sult: alle skal varsle"); v.TilDag(g, 1 + livslop::KRITISK, "sult"); KREV(!v.dode, "sult: noen døde for tidlig"); v.TilDag(g, 12, "sult"); KREV(v.dode == 3 && int(g.folk.size()) == tall::MINST_FOLK, "sult: tre skulle dø, og to bli igjen"); }
	{ // det den døde bar, blir liggende
		Bygd g = Tomt(); for (int i = 0; i < 3; ++i) { Folk& f = *g.Finn(g.NyFolk("F" + std::to_string(i), 9 + i, 10)); f.sult = 0; f.doegn.sulten = DOGN; f.doegn.maaltider = 0; f.liv.sult = livslop::KRITISK + (i == 2); } g.tikk = DOGN - 1; g.laget[VED] = 3; g.folk[2].vare = VED; g.folk[2].antall = 3; g.Tikk(); int n = 0; for (auto& [id, t] : g.ting) n += t.varer[VED]; KREV(g.folk.size() == 2 && n == 3, "sult: varene til den døde ble borte"); }
}

// En enkel spiller: to hogger, resten på jordet, og Ida bygger. Sløs lar være å tenke på vinteren
static void Spill(uint32_t fro, bool sloes, bool stort = false)
{
	const std::string hvor = (sloes ? "uforberedt " : "forberedt ") + std::string(stort ? "verden " : "dal ") + std::to_string(fro); Bygd g; if (stort) g.NyVerden(fro); else g.NyDal(fro); Vitne v;
	int cx = 0, cy = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Baal) { cx = t.x; cy = t.y; }
	const auto sett = [&](Slag s) { int bx = -1, by = 0, bd = 1 << 29; for (int y = 1; y < g.H; ++y) for (int x = 1; x < g.B; ++x) { const int d = (x - cx) * (x - cx) + (y - cy) * (y - cy) * 2; if (d > 12 && d < bd && g.KanBygge(s, x, y)) { bd = d; bx = x; by = y; } } return bx < 0 ? -1 : g.Bygg(s, bx, by); };
	if (sloes) { for (auto& f : g.folk) g.GiJobb(f.id, Jobb::Gruve); v.TilDag(g, AAR + 1, hvor); KREV(!v.sulten.empty() && v.dode > 0, hvor + ": skulle merke at det ikke er mat"); KREV(int(g.folk.size()) >= tall::MINST_FOLK, hvor + ": for få igjen"); return; }
	for (int i = 0; i < 12; ++i) sett(Slag::Aaker); sett(Slag::Hus);
	for (auto& f : g.folk) g.GiJobb(f.id, f.navn == "Ned" ? Jobb::Dyrk : f.navn == "Ida" ? Jobb::Bygg : f.navn == "Ada" ? Jobb::Gruve : Jobb::Hogg);
	v.TilDag(g, 4, hvor); for (auto& f : g.folk) if (f.navn != "Bo" && f.navn != "Ned") g.GiJobb(f.id, f.navn == "Ada" ? Jobb::Hogg : Jobb::Dyrk);
	v.TilDag(g, VINTERDAG, hvor); const int folk = int(g.folk.size()), mat = g.Antall(KAAL) + g.Antall(FISK), ved = g.Antall(VED); KREV(mat >= AARSDAGER * g.MatPerDag() && ved >= AARSDAGER * g.VedPerNatt(), hvor + ": rakk ikke å samle nok, mat " + std::to_string(mat) + ", ved " + std::to_string(ved));
	v.TilDag(g, AAR + 2, hvor); KREV(!v.alleDode && v.sulten.empty() && v.kald.empty() && int(g.folk.size()) >= folk, hvor + ": skulle klare vinteren uten sult, kulde eller tap");
}

static void Kalde()
{
	// nok mat, men ingen ved: varsel etter første natt, og først natten etter det siste trinnet kan én dø
	Bygd g = Tomt(); g.NyTing(Slag::Baal, 12, 8); g.GiVarer(g.NyTing(Slag::Lager, 2, 2, 3, 2), KAAL, 150); for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 9 + i, 10);
	Vitne v; v.TilDag(g, VINTERDAG + 1, "kulde"); KREV(v.kald.size() == 4 && !v.dode, "kulde: alle skal varsle etter første natt"); v.TilDag(g, VINTERDAG + livslop::KRITISK, "kulde"); KREV(!v.dode, "kulde: noen døde for tidlig"); v.TilDag(g, VINTERDAG + livslop::KRITISK + 1, "kulde"); KREV(v.dode == 1 && g.graver[0].av == person::Dodsfall::Kulde, "kulde: én skal dø"); v.TilDag(g, AAR + 3, "kulde"); for (auto& f : g.folk) KREV(!f.kald(), "kulde: skal være varm igjen til våren");
}

static void Lagring()
{
	// laget av spillet slik det var før vinteren kom, på dag 11, som ellers ville vært midt på vinteren
	static const char* GAMMEL = "GARD2 12 8 18500 11 3084727870 24 0 0 0 0 0 96 68 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 5 1 8 5 4 1 1 0 0 0 0 0 0 0 0 7 2 4 1 1 3 2 24 0 0 28 0 0 0 0 7 3 7 7 1 4 3 0 0 0 0 0 0 0 0 7 5 5 1 6 1 1 0 0 0 0 2101 0 1 1 7 6 5 2 6 1 1 0 0 0 0 2182 0 1 1 7 4 Ned 7 6 6 7 5 3 7 4 4 5 0 -1 0 -1 4000 5 18501 6 0 0 -1 -1 -1 0 0 0 1 53 -1 100 100 100 100 160 100 100 0 0 Bo 8 5 2 5 2 0 7 1 6 5 0 -1 0 -1 4000 5 18505 2 0 0 -1 -1 -1 0 0 0 3 119 10 100 161 100 100 100 100 100 0 0 Rosa 9 3 2 3 2 0 5 0 5 5 0 -1 0 -1 8194 5 18502 1 0 0 -1 -1 -1 0 0 0 0 6 -1 100 100 100 100 100 100 100 0 0 Tor 10 4 2 4 2 0 6 0 5 5 0 -1 0 -1 7394 5 18501 1 0 0 -1 -1 -1 0 0 0 3 118 8 100 100 100 100 100 100 100 0 0 SLUTT";
	Bygd g; KREV(g.Last(GAMMEL), "lagring: GARD2 skal kunne lastes"); KREV(g.folk.size() == 4 && g.Finn(7) && g.Finn(7)->navn == "Ned" && g.Finn(10)->sult == 2 * 7394 && g.Antall(VED) == 24 && g.Antall(KAAL) == 28 && g.Dag() == 11, "lagring: den gamle bygda ble endret");
	KREV(g.Tid() == Aarstid::Vaar && g.DagerTilVinter() == 9 && g.Aar() == 1, "lagring: en gammel bygd skal få et helt år før vinteren"); KREV(g.Lagre().compare(0, 7, "GARD17 ") == 0, "lagring: feil merke");
	{ Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "lagring: gammel bygd skal kunne lagres på nytt"); std::string s = g.Lagre(); for (const std::string& c : {std::string("1"), std::to_string(std::stoi(s.substr(4)) + 1), std::string("99"), std::string("-3"), std::string("x")}) { KREV(!k.Last("GARD" + c + s.substr(s.find(' '))), "lagring: ukjent versjon skal avvises"); } }
	Vitne v; v.TilDag(g, 24, "gammel bygd");
	// midt i en kald natt: alt om sult, kulde og varme skal være med
	Bygd a = Tomt(); a.NyTing(Slag::Baal, 12, 8); const int l = a.NyTing(Slag::Lager, 2, 2, 3, 2); a.GiVarer(l, VED, 3); for (int i = 0; i < 4; ++i) a.NyFolk("F" + std::to_string(i), 9 + i, 10);
	for (int t : {NATT + 120, NATT + 350, DOGN + 700, DOGN + NATT + 300}) { TilDag(a, VINTERDAG, t); Bygd k; const std::string s = a.Lagre(); KREV(k.Last(s) && k.Lagre() == s, "lagring: vinternatten ble endret"); Bygd o = a; for (int i = 0; i < 2 * DOGN; ++i) { k.Tikk(); o.Tikk(); } KREV(k.Lagre() == o.Lagre(), "lagring: går annerledes etter lasting"); }
}

static void Rot(uint32_t fro)
{
	Bygd g; g.NyDal(fro); uint32_t r = fro * 7331u + 11; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % n); }; Vitne v; const std::string hvor = "rot " + std::to_string(fro);
	for (int i = 0; i < int(fro % 7); ++i) g.NyFolk("N" + std::to_string(i), 18 + i % 3, 20 + i / 3);
	for (int t = 0; t < 2 * AAR * DOGN; ++t)
	{
		if (slump(300) == 0) { const int k = slump(8), x = slump(g.B), y = slump(g.H); if (k < 4) g.GiJobb(g.folk[slump(int(g.folk.size()))].id, Jobb(slump(int(Jobb::Antall)))); else if (k == 4) g.Bygg(Slag::Hus, x, y); else if (k == 5) g.Bygg(Slag::Lager, x, y); else for (int i = 0; i < 6; ++i) g.Bygg(Slag::Aaker, x + i % 3, y + i / 3); }
		v.Tikk(g, hvor);
	}
}

int main()
{
	std::vector<std::thread> t; std::atomic<int> n{0};
	for (auto* p : {Aaret, Jordene, Veden, Hard, Foelger, Kalde, Lagring}) p();
	printf("Enkeltprøver ferdige\n");
	for (int i = 0; i < 8; ++i) t.emplace_back([&] { for (int k; (k = n++) < 60;) { if (k >= 48) Spill(uint32_t(k - 47), false, true); else if (k < 12) Spill(uint32_t(k + 1), false); else if (k < 18) Spill(uint32_t(k), true); else Rot(uint32_t(k)); } alle += sjekker; });
	for (auto& q : t) q.join();
	alle += sjekker; printf("%lld sjekker, %d feil\n", alle.load(), feil.load()); return feil ? 1 : 0;
}
