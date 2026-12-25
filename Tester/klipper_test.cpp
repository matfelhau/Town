// Prøver bildet som følger historien på «Film»: at det står lenge nok, ikke hopper mellom to hendelser, kommer tilbake til det som fortsetter, og ikke røper det bygda ikke vet.
// g++ -std=c++20 -O2 Tester/klipper_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/klipper && /tmp/klipper
#include "../Source/Gardsspill/Kjerne/Klipperkobling.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cmath>
#include <cstdio>
#include <sstream>
using namespace gard; using namespace gard::klipper;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
constexpr double DT = 0.05;

static Scene Ny(int vekt, std::vector<int> folk, std::string tekst = "x") { Scene s; s.slag = 1; s.vekt = vekt; s.folk = std::move(folk); s.tekst = std::move(tekst); return s; }
// en film uten bygd, der de rolige stundene er person 100, 101, 102 og så videre
struct Prove
{
	Film f; int dag = 1, rolig = 100; std::vector<int> familie, borte; std::vector<std::pair<double, Scene>> bytter; double tid = 0;
	void Gaa(double sek) { for (double t = 0; t < sek; t += DT) { tid += DT; if (f.Steg(DT, dag, familie, [&](const Scene& s) { return s.folk.empty() || std::find(borte.begin(), borte.end(), s.folk[0]) == borte.end(); }, [&] { Scene s = Ny(20, {rolig++}); s.stille = true; return s; })) bytter.push_back({tid, *f.Naa()}); } }
	bool Hos(int id) const { return f.Naa() && !f.Naa()->folk.empty() && f.Naa()->folk[0] == id; }
};

static void Roen()
{
	{ Prove p; p.Gaa(0.1); KREV(p.Hos(100), "bildet begynner med en rolig stund"); p.f.Hendt(Ny(60, {1, 2})); p.Gaa(MINST - 1); KREV(p.Hos(100), "et vanlig bilde ble avbrutt for tidlig"); p.Gaa(1.2); KREV(p.Hos(1), "krangelen ble ikke vist"); p.Gaa(VANLIG - 1); KREV(p.Hos(1), "krangelen ble kuttet midt i"); }
	{ Prove p; p.Gaa(0.1); p.f.Hendt(Ny(100, {1})); p.Gaa(4); KREV(p.Hos(100), "selv et angrep skal ikke rykke bildet bort med en gang"); p.Gaa(1.2); KREV(p.Hos(1), "det som haster, brøt ikke inn"); p.f.Hendt(Ny(100, {2})); p.Gaa(VANLIG - 2); KREV(p.Hos(1), "noe like viktig skal vente på tur"); p.Gaa(2.5); KREV(p.Hos(2), "det som ventet, ble glemt"); }
	// to krangler som fortsetter samtidig, i to minutter
	{
		Prove p; for (int i = 0; i < 240; ++i) { p.f.Hendt(Ny(60, {1, 2})); p.f.Hendt(Ny(60, {3, 4})); p.Gaa(0.5); }
		for (size_t i = 1; i < p.bytter.size(); ++i) KREV(p.bytter[i].first - p.bytter[i - 1].first >= MINST - DT, "bildet byttet for fort mellom to krangler");
		for (size_t i = 2; i < p.bytter.size(); ++i) if (!p.bytter[i].second.stille && Nokkel(p.bytter[i].second) == Nokkel(p.bytter[i - 2].second)) KREV(p.bytter[i].first - p.bytter[i - 1].first >= RO - DT, "bildet hoppet fram og tilbake mellom to krangler");
		int en = 0, to = 0; for (const auto& [t, s] : p.bytter) { en += s.folk[0] == 1; to += s.folk[0] == 3; } KREV(en >= 1 && to >= 1 && en + to >= 3, "bildet kom aldri tilbake til kranglene"); KREV(p.bytter.size() <= 9, "for mange bytter på to minutter");
	}
	// en krangel bildet har vist, går foran en ny som er like viktig, også dagen etter
	{ Prove p; p.Gaa(0.1); p.f.Hendt(Ny(60, {1, 2})); p.Gaa(9); KREV(p.Hos(1), "tråden begynte ikke"); p.Gaa(70); p.dag = 2; KREV(p.f.Traad({2}, 2) && !p.f.Traad({3}, 2) && !p.f.Traad({2}, 9), "tråden huskes i noen dager"); p.f.Hendt(Ny(65, {3, 4})); p.f.Hendt(Ny(60, {2, 1}, "igjen")); p.Gaa(MINST + 1); KREV(p.f.Naa()->tekst == "igjen", "bildet kom ikke tilbake til tråden"); }
	// det samme paret mens bildet er der: linjen skifter, bildet blir
	{ Prove p; p.Gaa(0.1); p.f.Hendt(Ny(60, {1, 2}, "krangler")); p.Gaa(9); const int nr = p.f.Nummer(); p.f.Hendt(Ny(60, {2, 1}, "venner igjen")); KREV(p.f.Naa()->tekst == "venner igjen" && p.f.Nummer() == nr, "forsoningen skal komme i det samme bildet"); for (int i = 0; i < 60; ++i) { p.f.Hendt(Ny(60, {2, 1})); p.Gaa(0.5); } p.Gaa(1); KREV(p.f.Nummer() > nr, "bildet ble stående for alltid"); }
	{ Prove p; p.f.Hendt(Ny(60, {1})); p.Gaa(0.1); p.borte = {1}; p.Gaa(4); KREV(p.Hos(1), "bildet skal ikke rykke bort når noen blir borte"); p.Gaa(1.5); KREV(!p.Hos(1), "bildet ble stående ved en som er borte"); }
	{ Prove p; p.Gaa(0.1); p.f.Hendt(Ny(60, {7})); p.borte = {7}; p.Gaa(20); KREV(!p.Hos(7), "viste en som var borte"); p.f.Hendt(Ny(60, {8})); p.f.Slipp(); KREV(!p.f.Naa(), "bildet skal slippe med en gang"); }
	{ Prove p; p.familie = {1, 2}; p.Gaa(0.1); p.f.Hendt(Ny(60, {5})); p.f.Hendt(Ny(40, {2})); p.Gaa(9); KREV(p.Hos(2), "familien man følger, går foran"); p.f.Hendt(Ny(60, {5})); p.Gaa(18); KREV(!p.Hos(5), "noe lite tok bildet fra familien"); p.f.Hendt(Ny(85, {6})); p.Gaa(9); KREV(p.Hos(6), "noe stort skal vises også når man følger en familie"); }
	{ Prove p; for (int i = 0; i < 500; ++i) p.f.Hendt(Ny(30 + i % 40, {i + 1})); p.Gaa(9); KREV(p.f.Naa()->vekt == 69, "den viktigste av mange skal velges"); }
	for (double dt : {1.0 / 240, 1.0 / 30, 0.1}) { double x = 0, v = 0, foer = 0, mestA = 0; for (double t = 0; t < 8; t += dt) { const double fv = v; Glid(x, v, 100, dt, 1.2); KREV(x >= foer - 1e-9 && x <= 100 + 1e-9, "bildet gled forbi målet eller tilbake"); mestA = std::max(mestA, std::abs(v - fv) / dt); foer = x; } KREV(std::abs(x - 100) < 0.1, "bildet kom ikke fram"); KREV(mestA < 400, "bildet rykket"); }
}

// En by som styrer seg selv, sett på skjermen på vanlig og på høyeste fart
static size_t lengst = 0; static std::map<int, int> slagene;
static void Byen(uint32_t fro, int fart, int fra, int dager)
{
	Bygd g; g.NyVerden(fro, 41); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); for (int i = 0; i < fra * DOGN; ++i) { g.Tikk(); g.hendelser.clear(); }
	Bygd uten; KREV(uten.Last(g.Lagre()), "bygda lot seg ikke laste"); Bygd med; med.Last(g.Lagre()); Film f; double rest = 0, siste = 0, tid = 0; std::vector<int> n1, n2; double slutt1 = 0; int bytter = 0; std::map<int, double> tidmed;
	const int til = med.tikk + dager * DOGN; while (med.tikk < til)
	{
		tid += DT; rest += DT * 12 * fart; while (rest >= 1) { rest -= 1; med.Tikk(); Les(med, f); med.hendelser.clear(); uten.Tikk(); uten.hendelser.clear(); }
		const bool borte = f.Naa() && !Lever(med, *f.Naa()); const int foer = f.Nummer(); const bool nytt = Steg(med, f, DT); const Scene* s = f.Naa(); if (s && !s->folk.empty()) tidmed[s->folk[0]] += DT;
		KREV(nytt == (f.Nummer() != foer), "et bytte som ikke ble meldt"); if (s) { KREV(!s->tekst.empty(), "linjen er tom"); lengst = std::max(lengst, s->navn.size() + s->tekst.size()); for (const char c : s->navn + s->tekst) if (c < 32 || c > 126) KREV(false, "et tegn skriften ikke har: " + s->tekst); }
		if (!nytt) continue;
		++slagene[s->slag]; if (++bytter > 1) { KREV(tid - siste >= HASTER_ETTER - DT, "et bilde sto for kort"); if (tid - siste < MINST - DT) KREV(borte || s->vekt >= HASTER, "noe lite brøt inn: " + s->tekst); }
		const std::vector<int> n = Nokkel(*s); if (n == n1) KREV(tid - slutt1 >= 5 && (s->stille || s->vekt >= HASTER || tid - slutt1 >= RO - DT), "bildet hoppet fram og tilbake: " + s->tekst); n1 = n2; slutt1 = siste = tid; n2 = n;
		// alle nevnte er her, og bildet går aldri til land ingen har sett
		for (const int id : s->folk) KREV(Synlig(med, id), "viste en som ikke er her"); if (s->folk.empty()) KREV(med.Kjent(s->x, s->y), "viste land ingen har sett");
	}
	KREV(uten.Lagre() == med.Lagre(), "bildet endret det som skjer i bygda"); const double snitt = tid / std::max(1, bytter); KREV(snitt > 9 && snitt < 32, "bildet byttet hvert " + std::to_string(snitt) + ". sekund");
	KREV(tidmed.size() >= std::min<size_t>(4, med.folk.size()), "bare de samme ble vist"); for (const auto& [id, t] : tidmed) KREV(t < tid * 0.6, "nesten bare én person ble vist");
}

// Et skjult drap: bildet, linjen og stedet er de samme som om ingen hadde ført boken over dem som er borte
static int skjulte = 0;
static void Hemmelig(uint32_t fro)
{
	Bygd g; g.NyVerden(fro, 41); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); for (int i = 0; i < 9 * DOGN - 200; ++i) { g.Tikk(); g.hendelser.clear(); }
	int a = -1; for (const Folk& f : g.folk) if (!f.barn && Juks::Offer(g, f.id) >= 0) { a = f.id; break; } if (a < 0) return; const int b = Juks::Offer(g, a);
	Film f; for (int i = 0; i < 200; ++i) { g.Tikk(); Les(g, f); g.hendelser.clear(); Steg(g, f, DT); } // bildet kan ha vært hos dem før
	const Folk offer = *g.Finn(b); if (!Juks::Drep(g, a, b, Juks::Drap::Skjult) || g.savnede.empty()) return; ++skjulte; bool funnet = false; Les(g, f);
	for (const Hendelse& h : g.hendelser) { const Scene s = Fra(g, h); if (h.folk == b) { KREV(s.folk.empty(), "den savnede er i bildet"); KREV(s.x < 0 || s.x != offer.x || s.y != offer.y, "bildet går til der den savnede sist var"); } }
	g.hendelser.clear();
	for (int i = 0; i < 4 * DOGN && !funnet; ++i)
	{
		g.Tikk(); funnet = g.savnede.empty(); if (funnet) break; for (const Hendelse& h : g.hendelser) if (h.folk == b) KREV(Fra(g, h).folk.empty(), "den savnede er i en ny hendelse"); Les(g, f); g.hendelser.clear();
		Steg(g, f, DT); const Scene* s = f.Naa(); if (!s) continue; for (const int id : s->folk) KREV(id != b || i * DT < (s->stille ? HASTER_ETTER + 1 : LENGST), "bildet ble hos den savnede"); if (s->stille && i * DT > HASTER_ETTER + 1) KREV((s->navn + s->tekst).find(offer.navn) == std::string::npos, "linjen nevner den savnede: " + s->tekst);
		if (i % 97) continue;
		Bygd uvitende = g; uvitende.savnede.clear(); uvitende.uvenner = {}; const Scene x = Stille(g, f, g.film), y = Stille(uvitende, f, uvitende.film); KREV(x == y, "det rolige bildet vet om drapet"); for (const Folk& q : g.folk) KREV(Innsats(g, q) == Innsats(uvitende, q), "linjen vet om drapet");
	}
}

static void Familien()
{
	Bygd g; g.NyVerden(11, 41); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); const int a = g.folk[0].id, b = g.folk[1].id; g.folk[0].partner = b; g.folk[1].partner = a;
	KREV(g.Lagre().find("FILM") == std::string::npos, "uten familie skal ingenting lagres"); g.film = Velg(g, a); KREV(g.film.folk == (std::vector<int>{a, b}) && g.film.til == g.Dag() + 4 * AARSDAGER, "et par er en familie i ett år");
	Folk barn = g.folk[2]; g.folk[2].barn = true; g.folk[2].mor = a; g.folk[2].far = b; g.folk[2].alder = 3; KREV(Stell(g, g.film) && g.film.folk.size() == 3, "et nytt barn blir med"); { const Familie f = Velg(g, g.folk[2].id); KREV(f.folk.size() == 3 && f.folk[0] == g.folk[2].id, "barnets familie er foreldrene"); }
	Bygd h; KREV(h.Last(g.Lagre()) && h.film == g.film && h.Lagre() == g.Lagre(), "familien ble ikke lagret"); g.folk[2] = barn;
	Film f; for (int i = 0; i < 6000; ++i) { Steg(g, f, DT); g.Tikk(); Les(g, f); g.hendelser.clear(); const Scene* s = f.Naa(); if (s && s->stille && !s->folk.empty()) KREV(std::find(g.film.folk.begin(), g.film.folk.end(), s->folk[0]) != g.film.folk.end(), "en rolig stund med noen utenfor familien"); }
	Familie k = g.film; g.tikk += (k.til - g.Dag()) * DOGN; KREV(Stell(g, k), "familien varer hele året"); g.tikk += DOGN; KREV(!Stell(g, k) && k.Tom(), "etter et år er det over"); k = {99, {987654}}; KREV(!Stell(g, k), "uten noen igjen er det over"); KREV(Velg(g, 987654).Tom(), "en som ikke finnes");
	for (const char* t : {"", "5", "5 2 1", "-1 1 1", "5 1 0", "5 999999 1"}) { Familie q; std::istringstream i(t); KREV(!klipper::Les(i, q) && q.Tom(), std::string("leste noe galt: ") + t); }
}

int main()
{
	Roen(); Familien(); for (uint32_t i = 0; i < 4; ++i) Byen(101 + i * 7919, i % 2 ? 4 : 1, i < 2 ? 2 : 20, i % 2 ? 8 : 3); for (uint32_t i = 0; i < 6; ++i) Hemmelig(31 + i * 104729);
	KREV(skjulte >= 3, "for få skjulte drap å prøve på: " + std::to_string(skjulte)); KREV(slagene.size() >= 8, "for lite variasjon"); printf("skjulte drap: %d, lengste linje: %zu tegn, slag:", skjulte, lengst); for (const auto& [s, n] : slagene) printf(" %d:%d", s, n);
	printf("\n%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
