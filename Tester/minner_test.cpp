// Prøver det folk husker: hvem som så det, hvor lenge det varer, hva de mener om en by, og at 200 folk i 30 år får plass i en liten lagring.
// g++ -std=c++20 -O2 Tester/minner_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/minner && /tmp/minner
#include "../Source/Gardsspill/Kjerne/Minner.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <sstream>
using namespace gard; using namespace gard::minner;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static const Fremmed BJORN{77, 3}; constexpr int BY = 4, AAR = person::AAR;
static std::string Lagret(const Minnebok& b) { std::ostringstream o; Skriv(o, b); return o.str(); }
static bool Lastet(const std::string& s, Minnebok& b) { std::istringstream i(s); return Les(i, b); }
static Hendelse Ny(Slag s, int dag, Hvem av, Hvem mot = {}) { Hendelse h; h.slag = s; h.dag = dag; h.av = av; h.mot = mot; h.avNavn = "Bjorn den \"store\""; h.motNavn = "Ada"; return h; }
static Naer Fjern(int, const Hendelse&) { return Naer::Andre; }

static void Hvemsaa()
{
	// 9 drepte 1. 2 er partneren og så det, 3 så feil person, 4 så det uten å se hvem, og 5 var ikke der
	Minnebok b; Vitne a{2, Kilde::Saa, Naer::Familie}, feilt{3, Kilde::Saa}, ukjent{4, Kilde::Saa}; feilt.feil = true; feilt.tror.id = 8; feilt.tiltro = 60; ukjent.feil = true; Hendelse h = Ny(Slag::Drap, 10, {9, {}, -1}, {1, {}, -1}); h.skjult = true;
	const int nr = Skjedde(b, h, {{9, Kilde::Gjorde}, a, feilt, ukjent});
	KREV(nr == 1 && Vet(b, 2, nr)->tror.id == 9 && Vet(b, 3, nr)->tror.id == 8 && !Vet(b, 4, nr)->tror.Kjent() && !Vet(b, 5, nr), "vitner: feil person"); KREV(Sannhet(b, nr)->av.id == 9 && Hva(b, 3, nr) && !Hva(b, 5, nr), "vitner: sannheten");
	const auto v = HvemVet(b, nr, 10); KREV(v.size() == 4 && v.back().id == 3 && v.back().tiltro == 60, "vitner: hvem som vet det");
	NyMorgen(b, {2, 3, 4, 5, 9}, Fjern, 11); KREV(!Vet(b, 5, nr), "vitner: en skjult sak ble kjent av seg selv");
	b.folk[2][0].tier = true; KREV(!Fortell(b, 2, 5, nr, Naer::Andre, 12), "fortelle: den som tier, sier det likevel"); KREV(!Fortell(b, 6, 5, nr, Naer::Andre, 12), "fortelle: noe man ikke vet");
	KREV(Fortell(b, 3, 5, nr, Naer::Andre, 12) && Vet(b, 5, nr)->tror.id == 8 && Vet(b, 5, nr)->fra == 3 && Vet(b, 5, nr)->tiltro == 48 && Vet(b, 5, nr)->kilde == Kilde::Hoerte, "fortelle: sier det man tror");
	b.folk[2][0].tier = false; KREV(Fortell(b, 2, 5, nr, Naer::Andre, 13) && Vet(b, 5, nr)->tror.id == 9 && Vet(b, 5, nr)->tiltro == 80 && b.folk[5].size() == 1, "fortelle: den sikreste blir trodd"); KREV(Fortell(b, 2, 4, nr, Naer::Andre, 13) && Vet(b, 4, nr)->tror.id == 9, "fortelle: den som ikke så hvem det var, får vite det");
	KREV(Fortell(b, 5, 3, nr, Naer::Andre, 13) && Vet(b, 3, nr)->tror.id == 8, "fortelle: den som så det selv, holder på sitt"); Borte(b, 3); KREV(!Vet(b, 3, nr), "borte");
	// åpne hendelser når alle voksne neste morgen, og de tror det samme som den sikreste. Så ingen det, sier ingen noe om hvem
	Minnebok c; const int aapen = Skjedde(c, Ny(Slag::Angrep, 5, {-1, BJORN, BY}), {{2, Kilde::Rammet, Naer::Selv}}); NyMorgen(c, {2, 3, 4}, Fjern, 5); KREV(!Vet(c, 3, aapen), "morgen: for tidlig"); NyMorgen(c, {2, 3, 4}, Fjern, 6);
	KREV(Vet(c, 3, aapen) && Vet(c, 3, aapen)->tror.by == BY && Vet(c, 3, aapen)->fra == 2 && c.folk[2].size() == 1 && Vet(c, 3, aapen)->styrke == 30 && Vet(c, 2, aapen)->styrke == 90, "morgen: alle hører det");
	Hendelse t = Ny(Slag::Tyveri, 6, {2, {}, -1}); const int tyv = Skjedde(c, t, {{2, Kilde::Gjorde}}); NyMorgen(c, {2, 3}, Fjern, 7); KREV(!Vet(c, 3, tyv), "morgen: bare den som gjorde det, visste det");
}

static void Hvorlenge()
{
	Minnebok b; std::vector<int> alle; for (int i = 1; i <= 6; ++i) alle.push_back(i); // 1 mistet broren, 2 en venn, 3 så det
	const Hvem fiende{-1, BJORN, BY}; const int nr = Skjedde(b, Ny(Slag::Drap, 1, fiende, {99, {}, -1}), {{1, Kilde::Hoerte, Naer::Familie}, {2, Kilde::Hoerte, Naer::Venn}, {3, Kilde::Saa}}); Hvem by; by.by = BY; Hvem han; han.fremmed = BJORN;
	int foer = 101; for (int dag = 1; dag < 40 * AAR; ++dag) { NyMorgen(b, alle, Fjern, dag); KREV(Mener(b, 1, by, dag).tall == -100, "drap på familie: hatet blekner"); const int n = Vet(b, 2, nr) ? Styrke(*Vet(b, 2, nr), dag) : 0; KREV(n <= foer, "en venn: minnet ble sterkere"); foer = n; if (dag == 3 * AAR) KREV(n > 10, "en venn: glemte for fort"); if (dag == 2 * AAR + 3) KREV(!Vet(b, 3, nr), "en som så det: husker for lenge"); if (dag == 4 * AAR + 2) KREV(!Vet(b, 2, nr), "en venn: husker for lenge"); }
	KREV(Mener(b, 1, han, 400).nr == nr && Mener(b, 1, han, 400).slag == Slag::Drap && Mener(b, 5, by, 400).tall == 0, "mening: grunnen");
	Minnebok c; Skjedde(c, Ny(Slag::Sultevinter, 1, {}), {{1, Kilde::Rammet, Naer::Selv, true}, {2, Kilde::Rammet, Naer::Selv}}); KREV(Styrke(c.folk[1][0], 4 * AAR) > 0 && Styrke(c.folk[2][0], 4 * AAR) == 0, "sultevinter: barn husker dobbelt så lenge");
}

static void Meninger()
{
	Minnebok b; Hvem by; by.by = BY; Skjedde(b, Ny(Slag::Tyveri, 1, by), {{1}}); const int vondt = Mener(b, 1, by, 1).tall; Skjedde(b, Ny(Slag::Mat, 2, by), {{1, Kilde::Rammet, Naer::Selv}, {2, Kilde::Rammet, Naer::Selv}}); const Mening m = Mener(b, 1, by, 2);
	KREV(vondt < 0 && m.tall > vondt && m.tall > 0 && m.slag == Slag::Mat && m.dag == 2, "mening: godt og vondt veies"); const Stemning s = Folkets(b, {1, 2, 3}, by, 2); KREV(s.godt == 2 && s.vondt == 0 && s.snitt > 0, "stemning");
	// en av våre drepte en fiende: det er ingen grunn til å mislike ham. Drepte han et barn, er det det
	Hvem bo{7, {}, -1}, dem{-1, BJORN, BY}; Skjedde(b, Ny(Slag::Drap, 3, bo, dem), {{3}}); KREV(Mener(b, 3, bo, 3).tall == 0, "mening: fienden vår"); Skjedde(b, Ny(Slag::Forsvarslos, 3, bo, dem), {{3}}); KREV(Mener(b, 3, bo, 3).tall < -50, "mening: forsvarsløse");
	Sok q; q.slag = int(Slag::Mat); KREV(Om(b, 1, q, 3).size() == 1 && Om(b, 1, {}, 3).size() == 2 && Styrke(*Om(b, 1, {}, 3)[0], 3) >= Styrke(*Om(b, 1, {}, 3)[1], 3) && Om(b, 9, {}, 3).empty(), "søk"); q.slag = -1; q.siden = 2; KREV(Om(b, 1, q, 3).size() == 1, "søk: siden");
	// fullt: det svakeste går ut, og drapet på en i familien blir
	const int drap = Skjedde(b, Ny(Slag::Drap, 3, dem, {99, {}, -1}), {{1, Kilde::Hoerte, Naer::Familie}}); for (int i = 0; i < 40; ++i) Skjedde(b, Ny(Slag::Angrep, 4, dem), {{1, Kilde::Rammet, Naer::Selv}}); KREV(int(b.folk[1].size()) == PLASS && Vet(b, 1, drap), "fullt: det viktigste ble borte");
}

// Sinnet fra en gammel lagring skal være omtrent det samme etterpå, hver dag framover
static void Gammelt()
{
	std::mt19937 t(5); for (int gang = 0; gang < 200; ++gang)
	{
		std::vector<person::Person> p(6); std::vector<hevn::En> alle; for (int i = 0; i < 6; ++i) { hevn::En e; e.id = i + 1; e.navn = "N"; e.hvem = &p[size_t(i)]; alle.push_back(e); } alle[2].voksen = false; alle[2].foreldre = {9}; alle[0].partner = 9; alle[1].familie = {9};
		hevn::Hevner h; const int byen = int(t() % 3); std::vector<hevn::Tap> tap(1 + t() % 3); for (size_t i = 0; i < tap.size(); ++i) { tap[i].offer = 9 + int(i); tap[i].navn = "Offer"; tap[i].av = {77, int(1 + t() % 2)}; tap[i].avNavn = "Ulf"; }
		hevn::EtterSlag(h, alle, tap, byen, 1); for (int d = 2; d < int(2 + t() % 60); ++d) hevn::NyMorgen(h, alle, d);
		const int dag = 60; Minnebok b; FraHevn(b, h, dag); Hvem by; by.by = byen;
		for (int d = dag; d < dag + 80; ++d) { for (int id = 1; id <= 6; ++id) { const int nytt = std::max(0, -Mener(b, id, by, d).tall), gammelt = std::max(hevn::MotBy(h, id, byen), std::max(hevn::MotFiende(h, id, {77, 1}), hevn::MotFiende(h, id, {77, 2}))); if (d == dag) KREV(std::abs(nytt - gammelt) <= 30 || nytt == 100, "gammelt sinne: " + std::to_string(gammelt) + " ble " + std::to_string(nytt)); KREV(nytt >= gammelt - 8, "gammelt sinne: gikk over for fort, " + std::to_string(gammelt) + " mot " + std::to_string(nytt)); } NyMorgen(b, {1, 2, 3, 4, 5, 6}, Fjern, d); hevn::NyMorgen(h, alle, d); }
		Minnebok k; KREV(Lastet(Lagret(b), k) && k == b, "gammelt sinne: lagringen");
	}
}

static void Stort()
{
	std::mt19937 t(1); Minnebok b; std::vector<int> alle; for (int i = 0; i < 200; ++i) alle.push_back(i); double morgen = 0, verst = 0; int neste = 200; const auto naa = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
	const auto naer = [](int id, const Hendelse& h) { return h.mot.id >= 0 && (id ^ h.mot.id) < 4 ? Naer::Familie : (id * 7 + h.mot.id) % 11 == 0 ? Naer::Venn : Naer::Andre; };
	for (int dag = 1; dag <= 30 * AAR; ++dag)
	{
		for (int n = int(t() % 3); n--;) { Hendelse h = Ny(Slag(t() % int(Slag::Gammelt)), dag, {-1, {77, int(t() % 30 + 1)}, int(t() % 6)}, {alle[t() % alle.size()], {}, -1}); h.x = int(t() % 400); h.y = int(t() % 300); h.skjult = t() % 4 == 0; std::vector<Vitne> v; for (int k = 0; k < 6; ++k) { Vitne w; w.id = alle[t() % alle.size()]; w.naer = naer(w.id, h); w.feil = t() % 5 == 0; v.push_back(w); } Skjedde(b, h, v); }
		if (dag % 6 == 0) { int& ut = alle[t() % alle.size()]; Borte(b, ut); ut = neste++; } // noen dør, og noen kommer til
		const double a = naa(); NyMorgen(b, alle, naer, dag); const double brukt = naa() - a; morgen += brukt; verst = std::max(verst, brukt);
		for (const auto& [id, l] : b.folk) { KREV(int(l.size()) <= PLASS && !l.empty(), "stort: for mange minner"); for (const Minne& m : l) KREV(Sannhet(b, m.nr), "stort: husker noe som er slettet"); }
	}
	const std::string s = Lagret(b); size_t n = 0; for (const auto& [id, l] : b.folk) n += l.size(); double a = naa(); long long sum = 0; for (int g = 0; g < 50; ++g) for (int id : alle) { Hvem h; h.by = g % 6; sum += Mener(b, id, h, 30 * AAR).tall; } const double spor = (naa() - a) / 50;
	Minnebok k; KREV(Lastet(s, k) && k == b && Lagret(k) == s, "stort: lagringen"); KREV(s.size() < 100000, "stort: lagringen er " + std::to_string(s.size()) + " tegn"); KREV(int(b.hendt.size()) <= STORE + 400, "stort: for mange hendelser");
	printf("200 folk, 30 år: %zu minner, %zu hendelser, %zu kB lagret. En morgen %.3f ms i snitt og %.3f på det verste. Hva alle mener om en by: %.3f ms (%lld)\n", n, b.hendt.size(), s.size() / 1000, morgen / (30 * AAR), verst, spor, sum); KREV(morgen / (30 * AAR) < 1.0, "stort: en morgen tar for lang tid");
	// ødelagte filer skal avvises eller leses, aldri krasje
	for (int g = 0; g < 1500; ++g) { std::string x = s.substr(0, 4000 + t() % 2000); for (int q = 0; q < 3; ++q) x[t() % x.size()] = "0123456789 -\"x"[t() % 14]; Minnebok u; KREV(!Lastet(x, u) && u == Minnebok(), "ødelagt: en halv fil ble lest"); } KREV(!Lastet("2 1 0 0 ", k) && !Lastet("", k) && Lastet(Lagret({}), k) && k == Minnebok(), "versjon og tom");
	for (int g = 0; g < 200; ++g) { std::string x = s; for (int q = 0; q < 3; ++q) x[t() % x.size()] = "0123456789 -\"x"[t() % 14]; Minnebok u; if (Lastet(x, u)) { NyMorgen(u, alle, naer, 30 * AAR + 1); for (int id : alle) Om(u, id, {}, 30 * AAR); } }
}

int main() { Hvemsaa(); Hvorlenge(); Meninger(); Gammelt(); Stort(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
