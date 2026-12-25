// Prøver skatten fra byer vi har vunnet over, se Skatt.h: at varene stemmer, at uroen følger det de må gi og hvordan de har det, at de slutter å betale før de gjør opprør, at de voksne her har siste ordet, og at lagringen er lik. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Skatt.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
using namespace gard; using namespace gard::skatt;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static Bygd Bygda(uint32_t fro) { Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 12; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 60); return g; }
static int Byen(const Bygd& g) { int by = -1; long best = 1L << 40; const nabo::Bygda vi = g.Vi(); for (int i = 0; i < int(g.utland.byer.size()); ++i) if (const nabo::By& b = g.utland.byer[size_t(i)]; b.lever && b.Voksne() >= 8) if (const long d = std::max(std::labs(b.x - vi.x), std::labs(b.y - vi.y)); d < best) { best = d; by = i; } return by; }
static void Sint(Bygd& g, int by, int tall) { for (const Folk& f : g.folk) if (!f.barn) g.hevner.folk[f.id].by[by] = tall; }
static long long Balanse(const nabo::Verden& v, int g) { long long n = 0; for (const nabo::By& b : v.byer) n += b.lager[g]; for (const nabo::Flokk& f : v.flokker) n += f.gods[g]; return n - (v.laget[g] - v.brukt[g] + v.inn[g] - v.ut[g]); }
static int Sagt(const Bygd& g, const char* ord) { return int(std::count_if(g.dagbok.linjer.begin(), g.dagbok.linjer.end(), [&](const byskjerm::Linje& l) { return l.ord.find(ord) != std::string::npos; })); }

static void Reglene()
{
	int slutt[TRINN] = {}; for (int t = 0; t < TRINN; ++t) { Avtale a = Ny(3, 0, 1); const int foer = a.uro; Sett(a, t); KREV(t == VANLIG ? a.uro == foer : t < VANLIG ? a.uro < foer : a.uro > foer, "å be om mindre letter med en gang"); int n = 0; while (!a.sluttet && n < 40 && a.uro < NEKTER) { Sesong(a, false, false); ++n; } slutt[t] = n; }
	printf("  uten sult blir det for mye etter %d, %d og %d årstider med lite, vanlig og mye skatt (40 er aldri)\n", slutt[0], slutt[1], slutt[2]); KREV(slutt[0] == 40 && slutt[1] > 8 && slutt[1] < 40 && slutt[2] >= 2 && slutt[2] <= 4, "uroen følger det de må gi");
	Avtale a = Ny(0, 10, 1), b = a; Sesong(b, true, false); Sesong(a, false, false); KREV(b.uro == a.uro + SULT, "den som sulter, blir sintere"); Hjulpet(b, 30, 5); KREV(b.uro == a.uro + SULT - HJELP && b.hjulpet == 5, "hjelp letter"); const int foer = b.uro; Hjulpet(b, 31, 6); KREV(b.uro == foer && b.tillit == 31, "det som bare blekner, er ikke hjelp");
	a.uro = SINTE - 1; const int hel = Del(a); a.uro = SINTE; KREV(Del(a) == 2 * hel, "sinte gir halvparten"); a.sluttet = 4; KREV(Del(a) == 0, "og så ingenting");
	Bok k; k.l[2] = a; k.l[0] = b; std::ostringstream o; Skriv(o, k); std::istringstream i(o.str()), j(o.str()); Bok n; KREV(Les(i, n, 3) && n.l == k.l, "boken er lik"); KREV(!Les(j, n, 2), "en by som ikke finnes"); for (int q = 0; q < int(Nytt::Antall); ++q) KREV(!Tekst(Nytt(q), "X").empty(), "tekst til alt");
}

static void Bygdene()
{
	int byer = 0, sluttet[TRINN] = {}, opproer[TRINN] = {}, angrep = 0, igjen = 0, mindre = 0; long long fikk[TRINN] = {};
	for (uint32_t fro = 1; fro <= 10; ++fro) for (int t = 0; t < TRINN; ++t)
	{
		Bygd g = Bygda(fro); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro) + " trinn " + std::to_string(t); nabo::By& b = g.utland.byer[size_t(by)]; nabo::Se(g.utland, by, g.Dag()); b.skatt = g.Dag() + nabo::AAR; g.skattbok.l[by] = Ny(3, b.tillit, g.Dag()); Sett(g.skattbok.l[by], t); ++byer;
		long long balanse[nabo::GODS]; for (int i = 0; i < nabo::GODS; ++i) balanse[i] = Balanse(g.utland, i); Bygd to; bool har = false, var = false, betalte = true;
		for (int dag = 0; dag < 2 * nabo::AAR; ++dag)
		{
			for (Bygd* q : {&g, &to}) if (q == &g || har) { Sint(*q, by, 80); for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(*q, v, 30); }
			for (int i = 0; i < DOGN; ++i) { g.Tikk(); if (har) to.Tikk(); }
			for (const nabo::Flokk& f : g.utland.flokker) angrep += f.fra == by && f.til == nabo::VI && f.aerend == nabo::Aerend::Angrep && f.gikk == g.Dag();
			if (dag == 7) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l && to.skattbok.l == g.skattbok.l, hvor + ": lagringen er ikke lik"); }
			const auto a = g.skattbok.l.find(by); if (a == g.skattbok.l.end()) { KREV(b.skatt <= g.Dag(), hvor + ": den som er fri, betaler ikke"); break; }
			KREV(b.skatt > g.Dag(), hvor + ": det varer"); const bool naa = !a->second.sluttet; if (betalte && !naa) { ++sluttet[t]; var = true; } if (!betalte && naa) ++igjen; betalte = naa; const auto s = g.Skattesiden(by); KREV(s.betaler && s.uro == a->second.kjentUro && s.ja + s.nei == int(s.stemmer.size()) && s.kan[0] && s.sluttet == !naa, hvor + ": siden");
		}
		for (int i = 0; i < nabo::GODS; ++i) KREV(Balanse(g.utland, i) == balanse[i], hvor + ": varene ute stemmer ikke"); for (int v = 0; v < VARER; ++v) KREV(!Juks::Avvik(g, Vare(v)), hvor + ": varene i bygda stemmer ikke");
		if (Sagt(g, "has risen against us")) { ++opproer[t]; KREV(var && Sagt(g, "has stopped paying tribute"), hvor + ": de slutter å betale før de gjør opprør"); } mindre += Sagt(g, "ask less of"); fikk[t] += Sagt(g, "paid tribute"); if (har) KREV(to.Lagre() == g.Lagre(), hvor + ": går likt etter lasting");
	}
	printf("  %d byer i to år. Sluttet å betale: %d, %d og %d. Opprør: %d, %d og %d. Betalte igjen %d ganger, og gikk til angrep %d. Vi ba om mindre %d ganger. De betalte %lld, %lld og %lld ganger\n", byer, sluttet[0], sluttet[1], sluttet[2], opproer[0], opproer[1], opproer[2], igjen, angrep, mindre, fikk[0], fikk[1], fikk[2]);
	KREV(opproer[0] <= opproer[2] && opproer[2] > 2 && opproer[0] + opproer[1] < byer / 4 && angrep > 0, "opprør kommer av å be om for mye");
}

static void Valget()
{
	int nektet = 0, slapp = 0, lov = 0, ned = 0; for (uint32_t fro = 1; fro <= 10; ++fro)
	{
		Bygd g = Bygda(fro); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro); nabo::By& b = g.utland.byer[size_t(by)]; nabo::Se(g.utland, by, g.Dag()); KREV(!g.Krevskatt(by, 1) && !g.Krevskatt(by, -1), hvor + ": den som ikke betaler"); b.skatt = g.Dag() + nabo::AAR; g.skattbok.l[by] = Ny(3, b.tillit, g.Dag());
		{ Bygd rolig = g; Sett(rolig.skattbok.l[by], 2); for (int i = 0; i < 3 * DOGN; ++i) rolig.Tikk(); const auto q = rolig.skattbok.l.find(by); ned += q != rolig.skattbok.l.end() && q->second.trinn < 2 && Sagt(rolig, "ask less of"); }
		g.skattbok.l[by].kjentUro = 90; const bool vil = g.KanKreve(by, 2); nektet += !vil; KREV(vil || !g.Krevskatt(by, 2), hvor + ": et nei er et nei"); g.skattbok.l[by].kjentUro = 10; Sint(g, by, 90); lov += g.Krevskatt(by, 2); KREV(g.Krevskatt(by, 0) && g.skattbok.l[by].trinn == 0, hvor + ": mindre går alltid");
		{ const auto om = g.Tegnsaker(); KREV(std::any_of(om.begin(), om.end(), [&](const auto& s) { return s.slag == avgjorelse::Slag::Skatt && s.gjelder.by == by; }), hvor + ": det kan sendes tegn om det"); }
		byskjerm::Svar s; s.hva = byskjerm::Svar::Skatt; s.by = by; s.folk = -1; const int foer = b.tillit; g.Gjennomfor(s); slapp += g.skattbok.l.empty() && b.skatt <= g.Dag() && b.tillit > foer; KREV(g.skattbok.l.empty(), hvor + ": de slipper fri");
	}
	printf("  de voksne sa nei til mer skatt i %d bygder når det var uro der, og ja i %d når de var sinte. %d slapp fri. Uten sinne ba de selv om mindre i %d\n", nektet, lov, slapp, ned); KREV(nektet >= 8 && lov >= 8 && slapp >= 8 && ned >= 5, "de voksne har siste ordet");
}

int main() { Reglene(); Bygdene(); Valget(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
