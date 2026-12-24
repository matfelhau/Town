// Prøver den som styrer byen inne i bygda: en leder fra den andre dagen, at bare den som skal avgjøre, gjør det, arbeidet, folk som drar, lagringen og gamle lagringer, og noen år med ekte byer.
// g++ -std=c++20 -O2 Tester/styring_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/styring && /tmp/styring. Med ordet «maal» følges åtte byer i ti år, eller bare den med nummeret som står etter.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Deler.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <cstdlib>
using namespace gard; using styre::Form;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (const Folk& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke");
}
static Bygd By(uint32_t fro, int flere) { Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < flere; ++i) Juks::NyVoksen(g, i % 2 != 0, i % 6 == 0, 0, 0); return g; }
static void Dager(Bygd& g, int n) { for (int i = 0; i < n * DOGN; ++i) { if (i % 400 == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(g, v, 100); g.Tikk(); } }
static int Sagt(const Bygd& g, const std::string& s) { int n = 0; for (const auto& h : g.hendelser) n += h.tekst.find(s) != std::string::npos; return n; }

static void Styret()
{
	Bygd g = By(3, 6); KREV(g.styret == styre::Tilstand(), "ingen leder før den første morgenen"); Dager(g, 2); KREV(g.styret.ledere.size() == 1 && g.Finn(g.styret.ledere[0]) && !g.Finn(g.styret.ledere[0])->barn, "en leder"); KREV(Sagt(g, " now leads the elders") == 1, "alle får vite hvem som leder");
	const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.styret == g.styret && k.Lagre() == s, "lagringen"); for (int i = 0; i < DOGN + 200; ++i) { g.Tikk(); k.Tikk(); } KREV(k.Lagre() == g.Lagre(), "går likt etter lasting"); Regnskap(g, "styret");
	{ Bygd q = By(3, 6); Dager(q, 2); q.styret.dag = 500; Bygd l; KREV(!l.Last(q.Lagre()), "en dag som ikke har vært"); }
	{ Bygd q = By(3, 6); Dager(q, 2); std::vector<Del> uten = Deler::Alle(); std::erase_if(uten, [](const Del& d) { return std::string(d.navn) == "STYRE"; }); q.styret = {}; const std::string gammel = q.Lagre(); Bygd l; KREV(gammel.find("STYRE") == std::string::npos && l.Last(gammel), "en lagring uten styre skal åpnes"); Dager(l, 1); KREV(l.styret.ledere.size() == 1 && l.styret.form == Form::Eldste, "en gammel bygd får de eldste"); }
	const int leder = g.styret.ledere[0]; g.Finn(leder)->alder = 100000; int dager = 0; while (g.Finn(leder) && ++dager < 30) Dager(g, 1); Dager(g, 1); KREV(!g.Finn(leder) && g.styret.ledere.size() == 1 && g.styret.ledere[0] != leder && Sagt(g, "We lost our leader") == 1, "den neste tar over når lederen dør");
}
static void Avgjor()
{
	Bygd g = By(5, 12); Dager(g, 2); const int by = Juks::NaermesteBy(g); KREV(by >= 0, "ingen by"); for (Folk& f : g.folk) { const bool ja = f.id % 5 > 1; f.person.trekk[int(person::Akse::Selskap)] = ja ? 1 : -1; f.person.saertrekk = ja ? person::Saer::Gavmild : person::Saer::Ingen; } const auto alle = g.Stemmer(avgjorelse::Slag::Flyktninger, by); KREV(int(alle.svar.size()) > 10, "de eldste: alle voksne svarer, som før");
	int ulik = 0; for (const auto& s : alle.svar) { g.styret.form = Form::Hovding; g.styret.ledere = {s.id}; const auto u = g.Stemmer(avgjorelse::Slag::Flyktninger, by); KREV(u.svar.size() == 1 && u.valg == s.valg, "høvdingen avgjør alene"); ulik += u.valg != alle.valg; } KREV(ulik > 0, "en høvding kan være uenig med byen");
	std::vector<int> ja, nei; for (const auto& s : alle.svar) (s.valg ? ja : nei).push_back(s.id); g.styret.form = Form::Raad; KREV(ja.size() >= 3 && nei.size() >= 2, "for lik mening til å prøve rådet"); if (ja.size() >= 3 && nei.size() >= 2) { g.styret.ledere = {ja[0], nei[0], ja[1], nei[1], ja[2]}; KREV(g.Stemmer(avgjorelse::Slag::Flyktninger, by).valg == 1, "tre av fem"); g.styret.ledere = {ja[0], nei[0], ja[1], nei[1]}; KREV(g.Stemmer(avgjorelse::Slag::Flyktninger, by).valg == 0, "likt i rådet"); }
	g.styret.form = Form::Hovding; g.styret.ledere = {999999}; KREV(g.Stemmer(avgjorelse::Slag::Flyktninger, by).svar.size() == alle.svar.size(), "er lederen borte, avgjør de andre");
}
static void Misnoye()
{
	// dagene uten leder gir mindre gjort, og en som er sint lenge nok, drar. Aldri så mange at bygda dør ut
	long long gjort[2] = {}; for (int i = 0; i < 2; ++i) for (uint32_t fro = 1; fro <= 5; ++fro) { Bygd g = By(fro, 8); for (Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, Jobb::Hogg); for (int t = 0; t < DOGN; ++t) g.Tikk(); if (i) g.styret.ledigTil = 1000; const long long foer = g.laget[VED]; for (int t = 0; t < 2 * DOGN; ++t) { for (auto& [id, q] : g.ting) if (q.slag == Slag::Lager && q.varer[VED] > 40) { g.brukt[VED] += q.varer[VED] - 40; q.varer[VED] = 40; } g.Tikk(); } gjort[i] += g.laget[VED] - foer; }
	KREV(gjort[1] < gjort[0], "uten leder går arbeidet tregere: " + std::to_string(gjort[1]) + " mot " + std::to_string(gjort[0]));
	Bygd g = By(4, 12); Dager(g, 2); const int foer = int(g.folk.size()); for (int d = 0; d < 20; ++d) { for (Folk& f : g.folk) if (!f.barn && !styre::Leder(g.styret, f.id)) { f.person.trekk[int(person::Akse::Mot)] = 0; g.styret.folk[f.id] = {-100, 40, 0, styre::Motstand::Flytte}; } g.styret.uro = g.Dag(); Dager(g, 1); Regnskap(g, "flytter"); const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s, "flytter: lagringen"); }
	int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn; KREV(int(g.folk.size()) < foer && voksne >= 5, "noen drar, men ikke alle: " + std::to_string(foer) + " ble " + std::to_string(voksne)); KREV(Sagt(g, " wants to leave because of how we are led") > 0, "alle får vite hvorfor");
}
// Der området står på folkene, gjør de som lederen sier. Ellers har valget ingen virkning
static void Valgene()
{
	// En halv dag, for om morgenen velger lederen selv på nytt
	const auto ute = [](bool folkene, int valg) { Bygd g = By(7919u, 6); while (g.styret.ledere.empty()) Dager(g, 1); g.selvstyre[size_t(selvstyre::Omraade::Utforsking)] = folkene; int n = 0; for (int i = 0; i < DOGN / 2; ++i) { if (i % 400 == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(g, v, 100); g.styret.valg[size_t(styre::Omraade::Utforsking)] = valg; g.Tikk(); for (const Folk& f : g.folk) n += f.jobb == Jobb::Utforsk; } return n; };
	KREV(ute(true, 1) > 0, "lederen ville sende noen ut, men ingen dro"); KREV(!ute(true, 0), "lederen ville holde folk hjemme, men noen dro ut"); KREV(!ute(false, 1), "noen dro ut uten at spilleren ba om det");
	{ Bygd g = By(7919u, 6); g.selvstyre[size_t(selvstyre::Omraade::Utforsking)] = true; int n = 0; for (int i = 0; i < DOGN / 2; ++i) { if (i % 400 == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(g, v, 100); g.styret.ledere.clear(); g.Tikk(); for (const Folk& f : g.folk) n += f.jobb == Jobb::Utforsk; } KREV(n > 0, "uten leder skal folkene utforske som før"); }
	Bygd g = By(7919u, 6); KREV((g.Styrebyen().folkene == decltype(g.Styrebyen().folkene){false, false, false, false, true, false}), "lederen skal vite hva folkene bestemmer"); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); for (const bool b : g.Styrebyen().folkene) KREV(b, "i Film bestemmer folkene alt");
}

static void Aarene(int fra, int byer, int aar, bool vis)
{
	int former[styre::FORMER] = {}, bytter = 0, uro = 0, protest = 0, drar = 0, ledere = 0, folk = 0;
	for (int i = fra; i < fra + byer; ++i)
	{
		const std::string hvor = "by " + std::to_string(i); Bygd g; g.NyVerden(uint32_t(i) * 7919u, 41); Provespiller p; int dag = 0; for (int t = 0; t < aar * 4 * AARSDAGER * DOGN; ++t)
		{
			p.Tikk(g, 100); g.Tikk(); if (g.Dag() == dag) { g.hendelser.clear(); continue; }
			dag = g.Dag(); protest += Sagt(g, "protesting in the open"); drar += Sagt(g, "because of how we are led"); uro += Sagt(g, "no longer leads us") + Sagt(g, "led an uprising"); bytter += Sagt(g, "We changed how we are led"); ledere += Sagt(g, " now leads the elders") + Sagt(g, " is the new chief") + Sagt(g, " was elected mayor"); g.hendelser.clear();
			for (const int id : g.styret.ledere) KREV(g.Finn(id) || g.Borte(id), hvor + ": lederen er ikke her"); KREV(!g.styret.ledere.empty() || dag < 2 || dag < g.styret.ledigTil || g.folk.empty(), hvor + ": uten leder"); if (dag % 24 == 0) { const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s, hvor + ": lagringen"); }
		}
		++former[int(g.styret.form)]; folk += int(g.folk.size()); if (vis) printf("  %s: %d folk, %s, tillit %d\n", hvor.c_str(), int(g.folk.size()), styre::Navn(g.styret.form), styre::Tillit(g.styret));
	}
	printf("  %d byer i %d år: %d folk, %d ledere, %d bytter, %d protester, %d avsatt eller opprør, %d dro.", byer, aar, folk, ledere, bytter, protest, uro, drar); for (int f = 0; f < styre::FORMER; ++f) printf(" %s %d", styre::Navn(Form(f)), former[f]); printf("\n"); KREV(ledere >= byer, "ingen ledere");
}
int main(int argc, char** argv)
{
	if (argc < 2) { Styret(); Avgjor(); Misnoye(); Valgene(); } if (argc > 1) Aarene(argc > 2 ? std::atoi(argv[2]) : 1, argc > 2 ? 1 : 8, 10, true); else Aarene(1, 3, 2, false);
	printf("styring_test: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
