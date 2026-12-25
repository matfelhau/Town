// Prøver lovene koblet til bygda: at de blir tatt opp og lagret, at mat, ekteskap og krig følger dem, og at de ikke gjelder der spilleren bestemmer.
// g++ -std=c++20 -O2 Tester/bylov_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/bylov && /tmp/bylov
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <cstdlib>
using namespace gard; using lov::Lov; using selvstyre::Omraade; using avgjorelse::Regel;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 30) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)

static Bygd Land()
{
	Bygd g; g.Start(40, 20); for (int x = 0; x < 40; ++x) g.vann[size_t(19) * 40 + x] = 1;
	g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 2, 8, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, 60); return g;
}
static int Ny(Bygd& g, const char* navn, int x, bool kvinne, familie::Legning l) { const int id = g.NyFolk(navn, x, 10); Folk& f = *g.Finn(id); f.kvinne = kvinne; f.gammel = false; f.alder = familie::ALDER_VOKSEN; for (f.utseende.fro = 1; Bygd::Legningen(f) != l;) ++f.utseende.fro; return id; }
static void Vedtatt(Bygd& g, Regel r, int valg) { avgjorelse::Vedta(g.vedtatt, r, valg, g.Dag()); }

static void Ekteskapet()
{
	using L = familie::Legning; for (const bool lov : {false, true}) for (const bool folkene : {false, true})
	{
		Bygd g = Land(); g.selvstyre[size_t(Omraade::Venner)] = folkene; if (lov) Vedtatt(g, Regel::Ekteskap, lov::GIFTE_MANN_OG_KVINNE);
		const int a = Ny(g, "Una", 10, true, L::Samme), b = Ny(g, "Ada", 11, true, L::Samme), c = Ny(g, "Eva", 13, true, L::Andre), d = Ny(g, "Bo", 14, false, L::Andre), stengt = lov && folkene;
		KREV(Juks::FinnPartner(g, a) == (stengt ? -1 : b) && (g.Finn(b)->partner == a) != stengt, "to kvinner og loven"); KREV(Juks::FinnPartner(g, c) == d, "mann og kvinne kan alltid gifte seg");
	}
	Bygd g = Land(); const int a = Ny(g, "Una", 10, true, L::Samme), b = Ny(g, "Ada", 11, true, L::Samme); Juks::FinnPartner(g, a); Vedtatt(g, Regel::Ekteskap, lov::GIFTE_MANN_OG_KVINNE);
	for (int i = 0; i < 3 * DOGN; ++i) g.Tikk(); KREV(g.Finn(a) && g.Finn(b) && g.Finn(a)->partner == b && g.Finn(b)->partner == a, "de som var sammen, er det fortsatt");
}

static void Krigen()
{
	using L = familie::Legning; Bygd g = Land(); const int hus = g.NyTing(Slag::Hus, 20, 5, 4, 3);
	const int a = Ny(g, "Una", 10, true, L::Andre), b = Ny(g, "Bo", 11, false, L::Andre), c = Ny(g, "Eva", 13, true, L::Andre), d = Ny(g, "Ola", 14, false, L::Andre), e = Ny(g, "Per", 15, false, L::Andre), k = g.NyFolk("Kim", 16, 10);
	Juks::FinnPartner(g, a); g.Finn(e)->gammel = true; Folk& barn = *g.Finn(k); barn.barn = true; barn.alder = 3; barn.mor = c; const auto med = [](const std::vector<int>& l, int id) { return std::find(l.begin(), l.end(), id) != l.end(); };
	using V = std::vector<int>; KREV(g.Innkalt({d, a}) == V({d, a}), "uten lov drar bare de som vil"); KREV(g.Innkalt({k, a, a, 999}) == V({a}), "barn og ukjente drar aldri, og ingen to ganger"); KREV(g.Innkalt({}).empty(), "vil ingen, drar ingen");
	Vedtatt(g, Regel::Krig, lov::KRIG_ALLE); V l = g.Innkalt({d}); KREV(l.size() == 3 && l[0] == d && med(l, a) && med(l, b), "alle voksne må, de villige først"); KREV(!med(l, c), "loven tar ikke moren til et barn uten andre"); KREV(!med(l, e) && med(g.Innkalt({e}), e), "den som er gammel, drar bare når hen vil"); KREV(med(g.Innkalt({c}), c), "moren kan velge det selv");
	barn.far = d; l = g.Innkalt({}); KREV(med(l, c) != med(l, d), "én av foreldrene blir hjemme"); l = g.Innkalt({d}); KREV(!med(l, c), "vil den ene, blir den andre hjemme"); barn.far = -1;
	Vedtatt(g, Regel::Krig, lov::KRIG_HJEM); l = g.Innkalt({}); KREV(g.Hjem(*g.Finn(a)) == hus && g.Hjem(*g.Finn(b)) == hus && med(l, a) + med(l, b) == 1, "én fra hvert hjem");
	g.selvstyre[size_t(Omraade::Forsvar)] = false; KREV(g.Innkalt({d}) == V({d}), "bestemmer spilleren over krigen, gjelder ikke loven");
}

// Når det er lite mat: loven avgjør, ellers det som rekker lengst, og spilleren der hen bestemmer
static void Maten()
{
	for (int lov = 0; lov < 3; ++lov) for (const bool folkene : {false, true}) for (const bool barn : {false, true})
	{
		Bygd g = Land(); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); g.selvstyre[size_t(Omraade::Mat)] = folkene; for (int i = 0; i < 6; ++i) Ny(g, ("N" + std::to_string(i)).c_str(), 10 + i, i % 2, familie::Legning::Andre); if (barn) { Folk& f = *g.Finn(g.NyFolk("Kim", 18, 10)); f.barn = true; f.alder = 3; }
		for (int i = 0; i < 3 * DOGN; ++i) g.Tikk(); if (lov) Vedtatt(g, Regel::Porsjon, lov); for (auto& [id, t] : g.ting) for (const Vare v : {FISK, KAAL, BAER}) if (t.varer[v]) { g.brukt[v] += t.varer[v]; t.varer[v] = 0; } g.GiVarer(g.Alle(Slag::Lager)[0], KAAL, 9);
		const std::string hva = "lov " + std::to_string(lov) + (folkene ? ", folkene" : ", spilleren") + (barn ? ", med barn" : ""); const rasjon::Porsjon beste = rasjon::Forslag(g.Matbod()); KREV(g.porsjon.valg == rasjon::Porsjon::Full, hva + ": alle fikk ikke nok fra før");
		for (int i = 0; i < DOGN && g.porsjon.valg == rasjon::Porsjon::Full; ++i) g.Tikk();
		const rasjon::Porsjon venter = !folkene ? rasjon::Porsjon::Full : lov ? barn ? rasjon::Porsjon(lov) : rasjon::Porsjon::Halv : beste; KREV(g.porsjon.valg == venter, hva + ": fikk " + rasjon::Navn(g.porsjon.valg));
	}
}

static void Lagret()
{
	Bygd g = Land(), h; KREV(g.Lagre().find("LOVER") == std::string::npos, "uten lover skal det ikke ta plass"); KREV(h.Last(g.Lagre()) && !h.Loven(Lov::Mat) && !h.Loven(Lov::Krig) && !h.Loven(Lov::Ekteskap), "en gammel lagring åpnes med det som gjaldt før");
	for (int l = 0; l < lov::LOVER; ++l) { Bygd q = Land(); for (bool& b : q.selvstyre) b = false; const lov::Sted s = q.Lovsted(); KREV(!lov::Aapen(Lov(l), s), "spilleren bestemmer, og ingen tar opp loven"); }
	g = Land(); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); Ny(g, "Una", 10, true, familie::Legning::Andre); KREV(lov::Foreslaa(g.lovbok, g.vedtatt, Lov::Mat, 1, g.Lovsted(), g.Dag()), "spilleren kan foreslå"); g.selvstyre[size_t(Omraade::Mat)] = false; for (int i = 0; i < DOGN; ++i) g.Tikk(); KREV(g.lovbok.saker.empty(), "tar spilleren over, faller saken");
}

struct Maalt { int folk = 0, sult = 0, drap = 0, dode = 0, dratt = 0, opptatt = 0, vedtatt[lov::LOVER] = {}, stemt = 0, endte[lov::LOVER] = {}, oppror = 0; };
static void Byen(uint32_t fro, int aar, bool lover, bool pa_nytt, Maalt& m, int matlov = 0, Vanskelighet v = Vanskelighet::Vanlig)
{
	Bygd g, h; g.NyVerden(fro * 7919u, 41); g.vanskelighet = v; if (matlov) Vedtatt(g, Regel::Porsjon, matlov); g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); std::set<int> kjent; const std::string hvem = "by " + std::to_string(fro) + ": "; const int halvt = aar * person::AAR * DOGN / 2 + 777;
	for (int i = 0; i < aar * person::AAR * DOGN; ++i)
	{
		if (pa_nytt && i == halvt) KREV(h.Last(g.Lagre()), hvem + "lastet ikke"); if (!lover && i % DOGN == 0) { g.lovbok = {}; g.vedtatt = {}; }
		const auto foer = g.vedtatt; g.Tikk(); if (pa_nytt && i >= halvt) { h.Tikk(); h.hendelser.clear(); }
		for (int l = 0; l < lov::LOVER; ++l) m.vedtatt[l] += lover && lov::Gjelder(foer, Lov(l)) != lov::Gjelder(g.vedtatt, Lov(l)); for (const Hendelse& e : g.hendelser) { m.dratt += e.slag == Hendelse::Dro; m.stemt += e.tekst.find("law") != std::string::npos; m.oppror += e.tekst.find("evolt") != std::string::npos || e.tekst.find("uprising") != std::string::npos; } g.hendelser.clear();
	}
	if (pa_nytt) KREV(g.Lagre() == h.Lagre(), hvem + "gikk annerledes etter å ha vært lagret"); for (int v = 0; v < VARER; ++v) if (pa_nytt) KREV(g.laget[v] - g.brukt[v] >= 0, hvem + "regnskapet");
	KREV(!g.Loven(Lov::Drap), hvem + "straffen for drap skal være stengt"); for (const auto& [id, s] : g.lovbok.syn) KREV(g.Finn(id) || g.Borte(id), hvem + "husker synet til en som er borte");
	m.folk += int(g.folk.size()); m.sult += int(g.dode[int(person::Dodsfall::Sult)]); m.drap += int(g.dode[int(person::Dodsfall::Drap)]); for (const long long n : g.dode) m.dode += int(n); for (int l = 0; l < lov::LOVER; ++l) m.endte[l] += lov::Gjelder(g.vedtatt, Lov(l)) != 0;
}

int main(int antall, char** ord)
{
	if (antall > 4) // måling av matloven alene: første frø, siste frø, år, 1. Hver matlov står fast på vanskelig
	{
		for (int l = 0; l < 3; ++l) { Maalt m; for (int f = atoi(ord[1]); f <= atoi(ord[2]); ++f) Byen(uint32_t(f), atoi(ord[3]), true, false, m, l, Vanskelighet::Hard); printf("matlov %d folk %d dode %d sult %d drap %d dratt %d byttet %d\n", l, m.folk, m.dode, m.sult, m.drap, m.dratt, m.vedtatt[0]); }
		return 0;
	}
	if (antall > 3) // måling: første frø, siste frø, år. Med og uten lover
	{
		for (const bool lover : {true, false}) { Maalt m; for (int f = atoi(ord[1]); f <= atoi(ord[2]); ++f) Byen(uint32_t(f), atoi(ord[3]), lover, false, m); printf("%s folk %d dode %d sult %d drap %d dratt %d oppror %d linjer %d endret %d %d %d %d endte %d %d %d\n", lover ? "med" : "uten", m.folk, m.dode, m.sult, m.drap, m.dratt, m.oppror, m.stemt, m.vedtatt[0], m.vedtatt[1], m.vedtatt[2], m.vedtatt[3], m.endte[0], m.endte[1], m.endte[2]); }
		return 0;
	}
	Ekteskapet(); Krigen(); Maten(); Lagret(); Maalt m; for (uint32_t f = 1; f <= 4; ++f) Byen(f, 2, true, true, m); KREV(m.stemt > 0, "ingen lover ble tatt opp i fire byer på to år");
	printf("bylov_test: %d sjekker, %d feil. %d folk i fire byer, %d linjer om lover\n", sjekker, feil, m.folk, m.stemt); return feil != 0;
}
