// Rotter, storm og brann om vinteren: når de kommer, varslene, det de tar, hjelpen som virker, lagring, og at de kan slås av
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
#include <sstream>

using namespace gard; using S = vinterfare::Slag; using vinterfare::REGLER; using vinterfare::SLAG;
static long long sjekker = 0; static int feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static void Modulen()
{
	uint32_t r = 1; for (int v = 0; v < 3; ++v)
	{
		int kom[SLAG] = {}; constexpr int N = 8000; const int dager = tall::VINTERDAGER[v], vinter = 20; for (int i = 0; i < N; ++i)
		{
			r = r * 1664525u + 1013904223u; vinterfare::Farene a; vinterfare::Trekk(a, vinter, dager, v, r >> 8);
			for (int k = 0; k < SLAG; ++k)
			{
				const S s = S(k); const auto& f = a.f[k]; if (!f.fra) { for (int d = 15; d < 30; ++d) KREV(!vinterfare::Naa(a, s, d) && !vinterfare::Varsles(a, s, d) && !vinterfare::Kjent(a, s, d, vinterfare::ROYK), "det som ikke kommer, skal ikke merkes"); continue; }
				++kom[k]; KREV(f.fra >= vinter && f.til < vinter + dager && f.til - f.fra + 1 == REGLER[k].dager[v], "skal ligge i vinteren"); int naa = 0, varsler = 0, dag = 0; for (int d = vinter - 5; d < vinter + dager + 3; ++d) { naa += vinterfare::Naa(a, s, d); if (vinterfare::Varsles(a, s, d)) { ++varsler; dag = d; } KREV(vinterfare::Kjent(a, s, d, vinterfare::SKJER) >= vinterfare::Naa(a, s, d), "det som skjer, skal være kjent"); }
				KREV(naa == REGLER[k].dager[v] && varsler == 1 && dag == f.fra - (s != S::Brann), "skal varsles én gang");
			}
			std::stringstream o; vinterfare::Skriv(o, a); vinterfare::Farene b; KREV(vinterfare::Les(o, b) && a == b, "lagres ikke likt");
		}
		for (int k = 0; k < SLAG; ++k) KREV(REGLER[k].paa ? std::abs(kom[k] - N / 100 * REGLER[k].sjanse[v]) < 250 : !kom[k], "sjansen stemmer ikke");
	}
	for (int k = 0; k < SLAG; ++k) for (int v = 0; v < 3; ++v) for (int folk : {1, 9, 10, 40, 200})
	{
		const S s = S(k); int foer = 101; for (int h = 0; h <= vinterfare::Trengs(s, folk) + 3; ++h) { const int t = vinterfare::Tap(s, v, h, folk); KREV(t >= 0 && t <= foer && t >= REGLER[k].tap[v] * (100 - REGLER[k].hjelp) / 100, "hver hjelper skal gjøre tapet mindre, men aldri borte"); foer = t; } if (REGLER[k].hjelp) KREV(foer * 2 < REGLER[k].tap[v], "nok hjelp skal berge det meste");
	}
	for (const char* t : {"", "4 0 0 0 0 0 0 0 0", "-1", "3 5 4 0 0 0 0", "3 0 7 0 0 0 0", "3 5 90 0 0 0 0", "3 5 6"}) { std::istringstream i(t); vinterfare::Farene a; KREV(!vinterfare::Les(i, a), std::string("ødelagt: ") + t); }
	{ std::istringstream i("1 20 22"); vinterfare::Farene a; KREV(vinterfare::Les(i, a) && a.f[0].fra == 20 && !a.f[1].fra, "en eldre lagring med færre hendelser"); }
}

// Seks folk med to lagre, den siste høstdagen i det andre året
static Bygd Land(Vanskelighet v = Vanskelighet::Hard, int ved = 140)
{
	Bygd g; g.Start(40, 30); g.vanskelighet = v; g.NyTing(Slag::Baal, 20, 15); g.NyTing(Slag::Hus, 24, 10, 4, 3); const int l = g.NyTing(Slag::Lager, 12, 10, 3, 2), m = g.NyTing(Slag::Lager, 12, 14, 3, 2);
	g.GiVarer(l, KAAL, 140); g.GiVarer(l, VED, ved); g.GiVarer(l, STEIN, 50); g.GiVarer(m, FISK, 140); g.GiVarer(m, VED, ved * 2 / 3); for (int y = 21; y < 29; y += 2) for (int x = 1; x < 39; x += 2) g.NyTing(Slag::Tre, x, y);
	for (int i = 0; i < 6; ++i) g.NyFolk("F" + std::to_string(i), 18 + i, 17); g.tikk = (8 * AARSDAGER - g.Vinterdager() - 1) * DOGN - 1; return g;
}
static void Regnskap(const Bygd& g) { for (int v = 0; v < VARER; ++v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.antall && f.vare == v) n += f.antall; KREV(n == g.laget[v] - g.brukt[v], "regnskapet for vare " + std::to_string(v)); KREV(g.teller.tapt[v] <= g.brukt[v], "tapt er en del av brukt"); } }
static int Tell(const Bygd& g, const std::string& s) { int n = 0; for (auto& h : g.hendelser) n += h.tekst.find(s) == 0; return n; }
static void Fram(Bygd& g, int tikk) { for (int i = 0; i < tikk; ++i) g.Tikk(); }
static void Alene(Bygd& g, S s, int fra) { g.farer = {}; g.farer.f[int(s)] = {fra, fra + REGLER[int(s)].dager[int(g.vanskelighet)] - 1}; }

static int Rottene(int bud)
{
	Bygd g = Land(); g.GiVarer(g.NyTing(Slag::Lager, 12, 18, 3, 2), BAER, 140); g.Tikk(); for (int i = 0; i < bud; ++i) g.GiJobb(g.folk[i].id, Jobb::Baer); const int fra = g.Dag() + 1; Alene(g, S::Rotter, fra); int tatt = 0;
	for (int n = 0; n < 5; ++n)
	{
		Fram(g, vinterfare::SKJER - 1 - g.tikk % DOGN); const int mat = g.Mat(), ved = g.Antall(VED); int stein = g.Antall(STEIN); g.hendelser.clear(); g.Tikk(); const bool her = g.Dag() >= fra && g.Dag() < fra + 3; KREV(her ? mat > g.Mat() : mat - g.Mat() < 7, "rottene spiser de nettene de er her");
		KREV(ved - g.Antall(VED) < 7 && stein == g.Antall(STEIN), "rottene tar bare mat"); KREV(Tell(g, "Rats ate ") == her, "beskjed om hva de tok"); if (her) tatt += mat - g.Mat(); Regnskap(g); Fram(g, DOGN / 2);
	}
	return tatt;
}

static void Brannen(int vakter, int& mat, int& ved)
{
	Bygd g = Land(); g.Tikk(); for (int i = 0; i < vakter; ++i) g.GiJobb(g.folk[i].id, i % 2 ? Jobb::Baer : Jobb::Vakt); Alene(g, S::Brann, g.Dag()); const int l = g.Alle(Slag::Lager)[0], m = g.Alle(Slag::Lager)[1]; g.hendelser.clear();
	Fram(g, vinterfare::ROYK - g.tikk % DOGN); KREV(Tell(g, "Someone smells smoke") == 1, "røyken varsles samme kveld"); Fram(g, vinterfare::SKJER - 1 - g.tikk % DOGN); const Ting a = g.ting.at(l), b = g.ting.at(m); g.Tikk(); KREV(g.teller.tapt[KAAL] == a.varer[KAAL] - g.ting.at(l).varer[KAAL], "statistikken skal vite hva brannen tok"); const Ting &c = g.ting.at(l), &d = g.ting.at(m);
	mat = a.varer[KAAL] - c.varer[KAAL]; ved = a.varer[VED] - c.varer[VED]; KREV(mat > 0 && ved > 0 && a.varer[STEIN] == c.varer[STEIN], "brannen tar mat og ved, ikke stein"); KREV(b.sum() - d.sum() < 4, "bare det største lageret brenner"); KREV(Tell(g, vakter ? "The fire is out" : "A fire in the storage took ") == 1, "beskjed om brannen"); Regnskap(g);
}

static void Stormen()
{
	Bygd g = Land(Vanskelighet::Hard, 60); g.Tikk(); const Jobb J[] = {Jobb::Hogg, Jobb::Hogg, Jobb::Baer, Jobb::Vakt}; for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[i].id, J[i]); const int fra = g.Dag() + 2; Alene(g, S::Storm, fra); int ute[8] = {}, varslet = 0, over = 0; g.hendelser.clear();
	for (int d = 0; d < 6; ++d)
	{
		const long long foer = g.laget[VED]; do { const int dag = g.Dag(); g.Tikk(); if (g.Storm()) for (const Folk& f : g.folk) { KREV(f.plan.gjor != Gjor::Arbeid || !Bygd::Utearbeid(f.plan.jobb), "ingen arbeider ute i storm"); if (f.jobb == Jobb::Hogg && g.tikk % DOGN == DOGN / 2) KREV(f.grunn == Grunn::Uvaer || f.plan.gjor != Gjor::Ingenting, "den som venter, sier hvorfor"); } if (g.Dag() != dag) break; } while (true);
		ute[d] = int(g.laget[VED] - foer); if (g.Dag() == fra - 1) varslet += Tell(g, "A snowstorm comes tomorrow"); over += Tell(g, "The snowstorm is over"); g.hendelser.clear();
	}
	KREV(varslet == 1 && over == 1, "stormen varsles dagen før og meldes over"); KREV(ute[1] > 0, "de hogger før stormen"); KREV(ute[2] < ute[1] && ute[3] == 0, "de hogger ikke i storm"); KREV(ute[4] > 0, "de hogger igjen etterpå"); KREV(g.folk.size() == 6, "ingen dør av stormen alene"); Regnskap(g);
}

// Gjennom hele spillet: trekkes, varsles, skjer og blir borte igjen. Lagringen gir samme fortsettelse
// Kommer rotter og brann samme natt, tar bare brannen noe. Rottene er tilbake natten etter
static void Samtidig()
{
	Bygd g = Land(); g.Tikk(); const int fra = g.Dag() + 1; Alene(g, S::Rotter, fra); g.farer.f[int(S::Brann)] = {fra + 1, fra + 1};
	for (int n = 0; n < 3; ++n)
	{
		Fram(g, (g.Dag() < fra ? DOGN : 0) + vinterfare::SKJER - 1 - g.tikk % DOGN); const int l = g.Brannlager(); int trygt = 0; for (int id : g.Alle(Slag::Lager)) if (id != l) trygt += g.ting.at(id).varer[KAAL] + g.ting.at(id).varer[FISK]; g.hendelser.clear(); g.Tikk();
		const bool brenner = n == 1; KREV(g.Dag() == fra + n, "natten"); KREV(Tell(g, "Rats ate ") == !brenner, "rottene spiser ikke den natten det brenner"); KREV(Tell(g, "A fire in the storage took ") == brenner, "brannen kommer");
		int etter = 0; for (int id : g.Alle(Slag::Lager)) if (id != l) etter += g.ting.at(id).varer[KAAL] + g.ting.at(id).varer[FISK]; if (brenner) KREV(trygt - etter < 7, "det andre lageret er trygt når det brenner"); Regnskap(g); Fram(g, DOGN / 2);
	}
}

static void Vintrene()
{
	int kom[SLAG] = {}, uten = 0; for (int v = 0; v < 3; ++v) for (int i = 0; i < 25; ++i)
	{
		Bygd g = Land(Vanskelighet(v)); g.GiVarer(g.Alle(Slag::Lager)[0], JERN, i); g.tikk -= DOGN * 2; Fram(g, 30 * i); g.tikk -= 30 * i; g.GiJobb(g.folk[0].id, Jobb::Hogg); g.GiJobb(g.folk[1].id, Jobb::Fiske); while (g.DagerTilVinter() > 1 || !g.tikk) g.Tikk(); const auto den = g.farer; int varsler = Tell(g, "Rats are near") + Tell(g, "A snowstorm comes"), ventet = 0; g.hendelser.clear();
		for (int k = 0; k < SLAG; ++k) { kom[k] += den.f[k].fra > 0; ventet += den.f[k].fra > 0; } uten += !ventet;
		for (int t = 0; t < (g.Vinterdager() + 2) * DOGN; ++t)
		{
			if (t % 2777 == 0) { const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.farer == g.farer && k.Lagre() == s, "lagres ikke"); KREV((s.find("DEL VINTERFARE ") != std::string::npos) == !vinterfare::Tom(g.farer), "delen skrives bare når den trengs"); Bygd q = g; for (int n = 0; n < 200; ++n) { k.Tikk(); q.Tikk(); } KREV(k.Lagre() == q.Lagre(), "går annerledes etter lasting"); }
			g.Tikk(); varsler += Tell(g, "Rats are near") + Tell(g, "A snowstorm comes") + Tell(g, "Someone smells smoke"); g.hendelser.clear();
		}
		KREV(varsler == ventet, "ett varsel for hver: " + std::to_string(varsler) + " mot " + std::to_string(ventet)); KREV(vinterfare::Tom(g.farer), "borte når vinteren er over"); Regnskap(g);
	}
	printf("  75 vintre: rotter %d, storm %d, brann %d, og %d uten noe\n", kom[0], kom[1], kom[2], uten); for (int k = 0; k < SLAG; ++k) KREV(!REGLER[k].paa || kom[k] > 5, "skal komme noen vintre");
	Bygd g = Land(); g.tikk -= 4 * AARSDAGER * DOGN; Fram(g, 7 * DOGN); KREV(vinterfare::Tom(g.farer) && !Tell(g, "Rats") && !Tell(g, "A snow"), "det første året kommer ingen av dem");
}

int main()
{
	Modulen(); const int r0 = Rottene(0), r1 = Rottene(1); KREV(r1 * 2 < r0, "ett bud holder rottene unna i en liten bygd"); int m0, v0, m1, v1; Brannen(0, m0, v0); Brannen(1, m1, v1); KREV(m1 * 2 < m0 && v1 * 2 < v0, "en vakt slukker");
	printf("  hard: rottene tok %d mat uten hjelp og %d med, brannen %d mat og %d ved uten og %d og %d med\n", r0, r1, m0, v0, m1, v1); Stormen(); Samtidig(); Vintrene(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
