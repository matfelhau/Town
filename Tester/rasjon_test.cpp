// Prøver matrasjonene: hvor lenge maten varer, at ingen dør av å spare, at barna går først, og når spilleren får råd. Spiser seg gjennom vintre tikk for tikk med tallene fra Tall.h.
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Livslop.h"
#include "../Source/Gardsspill/Kjerne/Rasjon.h"
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::rasjon;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
constexpr Porsjon ALLE[] = {Porsjon::Full, Porsjon::Halv, Porsjon::BarnaForst};

struct Spiser { bool barn = false; int sult = tall::START_METT, spist = 0, tom = 0, tregt = 0, totalt = 0; livslop::Liv liv; person::Person hvem; };
struct Vinter { int dager = 0, doedeV = 0, doedeB = 0, varslet = 0, spist = 0; double tregt = 0; }; // dager til maten er slutt, eller til tak
static Vinter Spis(Porsjon p, int voksne, int barn, int mat, int tak, std::vector<Spiser>* ut = nullptr)
{
	std::vector<Spiser> l(size_t(voksne + barn)); for (size_t i = 0; i < l.size(); ++i) l[i].barn = int(i) >= voksne; Rasjon r{p, 1}; Vinter v; const int start = mat; int tregt = 0; long long tikk = 0;
	for (int dag = 1; dag <= tak; ++dag)
	{
		for (int t = 0; t < DOGN; ++t) for (size_t i = 0; i < l.size(); ++i)
		{
			Spiser& s = l[i]; const bool natt = t >= NATT; s.sult = std::max(0, s.sult - (natt ? tall::SULT_NATT : tall::SULT_DAG) * (s.barn ? familie::BARN_PORSJON : 100) / 100); s.tom += !s.sult; tregt += s.sult < tall::SULT_SVAK; ++tikk;
			int V = 0, K = 0; if (!natt && s.sult < tall::SULT_SPISER && t % 20 == 0) { for (auto& x : l) (x.barn ? K : V)++; if (FaarSpise(r, {V, K, mat, dag, 0}, s.barn, int(i), s.spist, livslop::Trinn(s.liv, person::Dodsfall::Sult) >= livslop::KRITISK)) { --mat; ++s.spist; ++s.totalt; s.sult = std::min(tall::METT, s.sult + tall::MAALTID); } }
		}
		if (mat > 0) v.dager = dag;
		std::vector<livslop::En> e; for (size_t i = 0; i < l.size(); ++i) { e.push_back({int(i), &l[i].liv, &l[i].hvem, {l[i].barn, 20, l[i].spist, l[i].tom, 0}}); l[i].spist = l[i].tom = 0; }
		const auto m = livslop::NyMorgen(e, uint32_t(dag)); v.varslet += int(m.varsler.size()); if (m.dod >= 0) { ++(l[size_t(m.dod)].barn ? v.doedeB : v.doedeV); l.erase(l.begin() + m.dod); }
	}
	v.spist = start - mat; v.tregt = double(tregt) / double(tikk); if (ut) *ut = l; return v;
}

static void Varighet()
{
	KREV(DagerMat(Porsjon::Full, {4, 0, 24, 1, 0}) == 2 && DagerMat(Porsjon::Halv, {4, 0, 24, 1, 0}) == 4 && DagerMat(Porsjon::BarnaForst, {0, 0, 5, 1, 0}) > 1000 && !DagerMat(Porsjon::Full, {4, 0, 0, 1, 0}), "varighet: feil tall");
	for (auto [V, K] : {std::pair{6, 0}, {6, 4}, {14, 6}, {40, 20}})
	{
		int dager[3] = {}; for (Porsjon p : ALLE)
		{
			const int mat = 12 * (V * 6 + K * 3) / 2; const Vinter v = Spis(p, V, K, mat, 40); dager[int(p)] = v.dager; const int sagt = DagerMat(p, {V, K, mat, 1, 0}); const std::string hvor = std::string(Navn(p)) + " med " + std::to_string(V) + " voksne og " + std::to_string(K) + " barn";
			KREV(v.dager >= sagt - 1 && v.dager <= sagt + sagt / 6 + 2, hvor + ": panelet sier " + std::to_string(sagt) + " dager, men maten varte " + std::to_string(v.dager));
			const Vinter kort = Spis(p, V, K, mat, 12); KREV(!kort.varslet && !kort.doedeV && !kort.doedeB, hvor + ": ingen skal få varsel om sult så lenge det er mat"); if (V == 14) printf("%s: samme mat varer %d dager. Folk er trege av sult %.0f %% av tiden\n", hvor.c_str(), v.dager, 100 * kort.tregt);
			if (p == Porsjon::Full) KREV(kort.tregt < 0.02, hvor + ": ingen skal være trege"); else if (p == Porsjon::Halv) KREV(kort.tregt > 0.05, hvor + ": skal merkes på arbeidet");
		}
		KREV(dager[1] >= dager[0] * 3 / 2 && dager[2] > dager[0] && (K ? dager[1] >= dager[2] : dager[1] == dager[2]), "varighet: halv porsjon skal vare lengst");
	}
}

static void Barna()
{
	std::vector<Spiser> l; Spis(Porsjon::BarnaForst, 6, 4, 400, 10, &l); std::vector<Spiser> f; Spis(Porsjon::Full, 6, 4, 400, 10, &f); int b = 0, bf = 0, v = 0, vf = 0; for (size_t i = 0; i < l.size(); ++i) { (l[i].barn ? b : v) += l[i].totalt; (f[i].barn ? bf : vf) += f[i].totalt; } KREV(b == bf && v * 3 < vf * 2, "barna først: barna spiser som før, og de voksne mindre");
	const Rasjon r{Porsjon::BarnaForst, 1}; const Bygda lite{6, 4, 6, 2, 3}; KREV(FaarSpise(r, lite, true, 1, 0, false) && !FaarSpise(r, lite, false, 1, 0, false) && FaarSpise(r, lite, false, 1, 0, true) && !FaarSpise(r, lite, false, 1, 1, true) && FaarSpise(r, {6, 4, 7, 2, 3}, false, 1, 0, false), "barna først: det barna trenger, blir liggende, men ingen skal dø av det");
	// Sparing kjøper tid, den lager ikke mat: færre er døde underveis, men kommer det aldri ny mat, dør like mange til slutt
	const auto dode = [](Porsjon p, int mat, int tak) { const Vinter v = Spis(p, 6, 4, mat, tak); return v.doedeV + v.doedeB; };
	for (int mat : {40, 60, 90, 120}) for (Porsjon p : {Porsjon::Halv, Porsjon::BarnaForst}) { bool faerre = false; for (int tak = 1; tak <= 20; ++tak) { const int a = dode(p, mat, tak), b = dode(Porsjon::Full, mat, tak); KREV(a <= b, "knapp vinter: flere døde av å spare"); faerre |= a < b; } KREV(faerre, "knapp vinter: å spare skal utsette dødsfall"); KREV(dode(p, mat, 20) == dode(Porsjon::Full, mat, 20), "knapp vinter: uten ny mat skal det ende likt"); }
	for (Porsjon p : ALLE) for (bool barn : {false, true}) { int sum = 0; for (int d = 1; d <= 20; ++d) { const int n = Maaltider(p, barn, 3, d); KREV(n >= 1, "måltider: minst ett om dagen"); sum += n; } if (p == Porsjon::Halv) KREV(sum == 10 * Behov(p, barn), "måltider: feil i snitt"); } KREV(!FaarSpise({}, {6, 4, 0, 1, 0}, true, 1, 0, true), "ingen mat, ikke noe måltid");
}

static void Raadene()
{
	const Bygda rik{6, 2, 200, 28, 3}, knapp{6, 2, 40, 28, 3}, tom{6, 2, 10, 28, 3}, sommer{6, 2, 70, 5, 0}; const Rasjon full, halv{Porsjon::Halv, 27};
	KREV(Raadet(full, rik) == Raad::Ingen && Raadet(full, knapp) == Raad::Spar && Raadet(halv, knapp) == Raad::Ingen && Raadet(halv, rik) == Raad::Nok && Raadet(full, sommer) == Raad::Ingen && Raadet(full, {}) == Raad::Ingen, "råd: feil");
	KREV(Forslag(rik) == Porsjon::Full && Forslag(knapp) == Porsjon::BarnaForst && Forslag(tom) == Porsjon::Halv && Forslag({6, 0, 40, 28, 3}) == Porsjon::Halv, "forslag: den mildeste som holder");
	// Vintermeldingen: bare når maten ikke rekker til våren, også når det er mindre enn LITE dager mat, og én gang til det blir nok igjen
	for (int mat = 0; mat < 300; ++mat) { const Bygda b{6, 2, mat, 28, 3}; bool m = false; const bool ny = NyVintermangel(full, b, m); KREV(ny == (DagerMat(Porsjon::Full, b) < 3) && m == ny && !NyVintermangel(full, b, m), "vintermangel: feil ved " + std::to_string(mat)); }
	{ bool m = false; KREV(!NyVintermangel(full, {6, 2, 0, 28, 0}, m) && NyVintermangel(full, {6, 2, 0, 28, 3}, m) && !NyVintermangel(full, {6, 2, 299, 28, 3}, m) && NyVintermangel(full, {6, 2, 0, 28, 3}, m), "vintermangel: skal komme igjen når det først har vært nok"); }
	for (int mat = 0; mat < 300; ++mat) { const Bygda b{6, 2, mat, 28, 3}; KREV(Raadet(full, b) != Raad::Spar || Raadet(halv, b) != Raad::Nok, "råd: skifter fram og tilbake"); }
	// Tilbake av seg selv: først etter en hel dag med nok, ikke når det var lite en stund, og ikke like før en vinter maten ikke rekker gjennom
	const auto etter = [](Porsjon p, Bygda b, int lite) { Rasjon r{p, 5}; for (int n = 1; n <= 60; ++n) { b.dag = 5 + n / TRYGT; Bygda x = b; if (n == lite) x.mat = 0; if (SeEtter(r, x)) return r == Rasjon{Porsjon::Full, b.dag} ? n : -1; } return 0; };
	for (Porsjon p : {Porsjon::Halv, Porsjon::BarnaForst}) KREV(etter(p, rik, 0) == TRYGT && etter(p, rik, 5) == 5 + TRYGT && !etter(p, knapp, 0) && etter(p, {6, 2, 100, 5, 0}, 0) == TRYGT && !etter(p, {6, 2, 100, 5, 0, 5}, 0) && etter(p, {6, 2, 200, 5, 0, 5}, 0) == TRYGT, "tilbake av seg selv: feil tid"); KREV(!etter(Porsjon::Full, rik, 0), "tilbake av seg selv: ingenting å endre");
	{ Rasjon r{Porsjon::Halv, 5}; for (int n = 0; n < 30; ++n) KREV(!SeEtter(r, {6, 2, 200, 5, 3}), "tilbake av seg selv: ikke samme dag som det ble valgt"); KREV(SeEtter(r, {6, 2, 200, 6, 3}), "tilbake av seg selv: neste dag"); }
	Rasjon r; KREV(Velg(r, Porsjon::Halv, 5) && !Velg(r, Porsjon::Halv, 9) && !Velg(r, Porsjon::Full, 5) && Velg(r, Porsjon::Full, 5 + SAMME) && r.valg == Porsjon::Full && !Velg(r, Porsjon::Antall, 30), "valg: ett om dagen");
}

static void FolkOgLagring()
{
	const Rasjon h{Porsjon::Halv, 10}, b{Porsjon::BarnaForst, 10}; KREV(!Humor({}, false, false, 50).poeng && Humor(h, false, false, 10).poeng < 0 && Humor(h, false, false, 14).poeng < Humor(h, false, false, 10).poeng && Humor(h, true, false, 14).poeng < 0 && Humor(h, false, false, 14).poeng == Humor(h, false, false, 400).poeng, "humør: tyngre for hver dag, men bare til et punkt"); KREV(!Humor(b, true, false, 14).poeng && Humor(b, false, true, 14).poeng > Humor(b, false, false, 14).poeng, "humør: foreldre tåler det bedre"); KREV(Smitte({}, false, 9) == 100 && Smitte(h, false, 14) > 100 && Smitte(b, true, 14) == 100, "sykdom: lettere syk");
	std::ostringstream o; Skriv(o, b); Rasjon r; std::istringstream i(o.str() + "slutt"); std::string rest; KREV(Les(i, r) && r == b && (i >> rest) && rest == "slutt", "lagring"); { const Rasjon n{Porsjon::Halv, 4, TRYGT - 2}; std::ostringstream p; Skriv(p, n); std::istringstream q(p.str()); Rasjon x; KREV(Les(q, x) && x == n, "lagring: midt i en dag med nok"); } for (const char* s : {"", "31 1", "1", "9 1", "-1 1", "1 -4"}) { std::istringstream x(s); KREV(!Les(x, r) && r == b, "lagring: skal avvises"); }
	std::set<std::string> ulike; for (Porsjon p : ALLE) { ulike.insert(Navn(p)); KREV(*Hjelp(p), "tekst: hjelp"); } KREV(ulike.size() == 3, "tekst: navn"); KREV(Varer({}, {4, 0, 12, 1, 2}) == "Food for 1 day, 2 days until spring" && Varer({}, {4, 0, 0, 1, 0}) == "No food left" && Varer({}, {4, 0, 5, 1, 0}) == "Food for less than a day", "tekst: varighet");
}

int main() { Varighet(); Barna(); Raadene(); FolkOgLagring(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
