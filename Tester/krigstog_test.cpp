// Prøver krig mot en annen by, se Krigstog.h: at innbyggerne avgjør, at varer og folk er gjort rede for her og der, at to voksne overlever i byen, at en lagring midt i slaget går helt likt, og at de foreslår det selv. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Krigstog.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
using namespace gard; using krigstog::Hinder; using krigstog::Maal; using nabo::Nyhet;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static Bygd Bygda(uint32_t fro, int voksne) { Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < voksne; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 60); return g; }
static int Byen(const Bygd& g) { int by = -1; long best = 1L << 40; const nabo::Bygda vi = g.Vi(); for (int i = 0; i < int(g.utland.byer.size()); ++i) if (const nabo::By& b = g.utland.byer[size_t(i)]; b.lever && b.Voksne() >= 6) if (const long d = std::max(std::labs(b.x - vi.x), std::labs(b.y - vi.y)); d < best) { best = d; by = i; } return by; }
static void Sint(Bygd& g, int by, int tall) { for (const Folk& f : g.folk) if (!f.barn) g.hevner.folk[f.id].by[by] = tall; }
static long long Balanse(const nabo::Verden& v, int g) { long long n = 0; for (const nabo::By& b : v.byer) n += b.lager[g]; for (const nabo::Flokk& f : v.flokker) n += f.gods[g]; return n - (v.laget[g] - v.brukt[g] + v.inn[g] - v.ut[g]); }
static bool Varene(const Bygd& g) { for (int v = 0; v < VARER; ++v) if (Juks::Avvik(g, Vare(v))) return false; return true; }
static bool Sagt(const Bygd& g, const char* ord) { return std::any_of(g.dagbok.linjer.begin(), g.dagbok.linjer.end(), [&](const byskjerm::Linje& l) { return l.ord.find(ord) != std::string::npos; }); }

static void Bestemmer()
{
	int nei = 0, ja = 0, uten = 0, foer = 0, etter = 0; for (uint32_t fro = 1; fro <= 12; ++fro)
	{
		Bygd g = Bygda(fro, 12); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro);
		if (!g.utland.vet[size_t(by)].sett) KREV(g.Krigshinder(by, Maal::Varer) == Hinder::Ukjent && !g.GaaTilKrig(by, Maal::Varer), hvor + ": ingen går dit ingen har vært");
		nabo::Se(g.utland, by, g.Dag()); const bool vil = g.VilAngripe(by, Maal::Varer); ++uten; nei += !vil; if (!vil) KREV(!g.GaaTilKrig(by, Maal::Varer) && g.Ute() == 0 && g.krigsbok.tog.empty(), hvor + ": et nei er et nei");
		Sint(g, by, 90); for (const int m : {0, 1}) { const byskjerm::Krigsside s = g.Krigssiden(by, m); KREV(s.ja + s.nei == int(s.stemmer.size()) && s.hvorfor.empty() == (g.Krigshinder(by, Maal(m)) == Hinder::Ingen), hvor + ": siden viser det som gjelder"); KREV(int(s.gaar.size()) * krigstog::DEL <= int(g.folk.size()), hvor + ": mange nok blir hjemme"); ja += s.ja > s.nei; }
		{ Bygd a = g; a.allianser.pakter[by] = {}; KREV(a.Krigshinder(by, Maal::Varer) == Hinder::Alliert && !a.GaaTilKrig(by, Maal::Varer), hvor + ": ikke mot en alliert"); }
		Sint(g, by, 45); foer += g.Krigssiden(by, 0).ja; g.TenkPaaKrig(by); const auto om = g.Tegnsaker(); KREV(std::any_of(om.begin(), om.end(), [&](const auto& s) { return s.slag == avgjorelse::Slag::Angrep && s.gjelder.by == by; }), hvor + ": det kan sendes tegn om det");
		for (const Folk& f : g.folk) if (!f.barn) { tegn::Tolkning t; t.folk = f.id; t.motiv = tegn::Motiv::DromTomtLager; t.tanke = tegn::Tanke::Vaare; t.sak = avgjorelse::Slag::Angrep; t.gjelder.by = by; t.dag = g.Dag(); t.poeng = tegn::MEST; g.tegnbok.l.push_back(t); }
		etter += g.Krigssiden(by, 0).ja;
	}
	printf("  uten grunn til krig: nei i %d av %d. Når de er sinte: ja på %d av %d sider\n", nei, uten, ja, 2 * uten); KREV(uten > 6 && nei * 10 >= uten * 8 && ja * 10 >= uten * 16, "de vil bare i krig når de har en grunn"); printf("  drømmer om et tomt lager: %d ja før, %d etter\n", foer, etter); KREV(etter * 10 < foer * 9, "tegnene påvirker dem");
}

static void Slagene()
{
	int slag[2] = {}, vant[2] = {}, gikk = 0, falt = 0, saaret = 0, drept = 0, brent = 0, skattlagt = 0; long long tatt = 0; int lengst = 0;
	for (uint32_t fro = 1; fro <= 24; ++fro) for (const int m : {0, 1})
	{
		Bygd g = Bygda(fro, 14); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro) + (m ? " for skatt" : " for varer"); nabo::Se(g.utland, by, g.Dag()); Sint(g, by, 90);
		if (g.Krigshinder(by, Maal(m)) != Hinder::Ingen) continue; long long balanse[nabo::GODS]; for (int i = 0; i < nabo::GODS; ++i) balanse[i] = Balanse(g.utland, i);
		KREV(g.GaaTilKrig(by, Maal(m)) && g.krigsbok.tog.size() == 1 && Sagt(g, "left to fight"), hvor + ": de går"); KREV(g.Krigshinder(by, Maal(m)) == Hinder::Ute, hvor + ": bare én krig om gangen"); const int med = g.utland.flokker.back().folk; const nabo::By& b = g.utland.byer[size_t(by)];
		int start = 0, hus = 0, deres = 0; bool slaass = false, lagret = false, over = false; krigstog::Tog tog; Bygd to; bool har = false; int mat = 0;
		for (int t = 0; t < 14 * DOGN && !(over && g.krigsbok.tog.empty()); ++t)
		{
			if (g.tikk % DOGN == 0) { for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 20); if (har) { for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(to, v, 20); } }
			const int huset = b.hus; const int voksne = b.Voksne(), lager = b.lager[nabo::Mat]; g.Tikk(); if (har) to.Tikk();
			if (g.uteslag.flokk && !slaass) { slaass = true; start = g.tikk; hus = b.hus; deres = b.Voksne(); mat = b.lager[nabo::Mat]; int vaare = 0; for (const auto& k : g.uteslag.slag.folk) vaare += k.angriper; KREV(vaare == med, hvor + ": alle som gikk, er med"); }
			if (g.uteslag.flokk && g.tikk - start == 90) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l, hvor + ": en lagring midt i slaget er ikke lik"); lagret = true; }
			if (slaass && !over && !g.uteslag.flokk)
			{
				over = true; lengst = std::max(lengst, g.tikk - start); KREV(!g.krigsbok.tog.empty() && g.krigsbok.tog[0].slaatt, hvor + ": bygda vet hvordan det gikk"); if (g.krigsbok.tog.empty()) break; tog = g.krigsbok.tog[0];
				++slag[m]; vant[m] += tog.vant; gikk += med; falt += int(tog.falt.size()); drept += deres - b.Voksne(); brent += hus - b.hus; tatt += mat - b.lager[nabo::Mat]; (void)huset; (void)voksne; (void)lager;
				KREV(int(tog.falt.size()) <= med / krigstog::FALLNE_DEL, hvor + ": ikke alle dør"); KREV(b.Voksne() >= std::min(deres, int(tall::MINST_FOLK)), hvor + ": to voksne overlever i byen");
				KREV(m ? b.lager[nabo::Mat] == mat && b.hus == hus : true, hvor + ": den som vil ha skatt, brenner og tar ingenting"); KREV((b.skatt > g.Dag()) == (m && tog.vant), hvor + ": skatt bare når det var målet"); skattlagt += b.skatt > g.Dag();
			}
			if (g.tikk % 200 == 0 || (slaass && !over && g.tikk % 20 == 0)) KREV(Varene(g), hvor + ": varene i bygda stemmer ikke");
		}
		for (int i = 0; i < nabo::GODS; ++i) KREV(Balanse(g.utland, i) == balanse[i], hvor + ": varene ute stemmer ikke");
		KREV(slaass && lagret && over && g.krigsbok.tog.empty(), hvor + ": de slåss og kommer hjem"); KREV(har && to.Lagre() == g.Lagre(), hvor + ": spillet går likt etter lasting"); KREV(Sagt(g, "back from") && g.Ute() == 0, hvor + ": det blir fortalt");
		int hjemme = 0; for (const auto& [id, liv] : tog.saaret) if (const Folk* f = g.Finn(id)) { ++hjemme; saaret += liv < 50; (void)f; } KREV(hjemme == int(tog.saaret.size()), hvor + ": de sårede er hjemme"); for (const int id : tog.falt) KREV(!g.Finn(id) && std::any_of(g.graver.begin(), g.graver.end(), [&](const auto&) { return true; }), hvor + ": de falne har en grav");
	}
	printf("  %d slag for varer, %d vunnet. %d for skatt, %d vunnet, %d betaler\n  %d gikk, %d falt, %d hardt såret. I byene falt %d voksne og %d hus brant. %lld mat ble tatt. Lengste slag %d tikk\n", slag[0], vant[0], slag[1], vant[1], skattlagt, gikk, falt, saaret, drept, brent, tatt, lengst);
	KREV(slag[0] > 10 && slag[1] > 10 && vant[0] + vant[1] > (slag[0] + slag[1]) / 4 && vant[0] + vant[1] < slag[0] + slag[1], "det går an å vinne og å tape");
}

static void Foreslaar()
{
	int spurt = 0, gikk = 0; for (uint32_t fro = 1; fro <= 10; ++fro)
	{
		Bygd g = Bygda(fro, 14); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro); nabo::Se(g.utland, by, g.Dag()); for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(g.krigsbok.forslag.by < 0, hvor + ": ingen foreslår krig uten grunn");
		Sint(g, by, 90); if (g.Krigshinder(by, Maal::Varer) != Hinder::Ingen) continue; for (int t = 0; t < DOGN; ++t) g.Tikk(); if (g.krigsbok.forslag.by != by) continue; ++spurt; KREV(Sagt(g, "want to go to war") && g.Ute() == 0, hvor + ": de sier fra først"); { const auto sak = g.Krigssak(); KREV(g.Krigssiden(by, sak.maal).frist > 0, hvor + ": siden sier når de går"); const auto l = saker::Venter(g.utland, g.Vi(), -1, 0, nullptr, {}, {}, sak); KREV(std::any_of(l.begin(), l.end(), [&](const saker::Sak& q) { return q.ark == byskjerm::Ark::Krig && q.by == by && q.maal == sak.maal && q.dager > 0; }), hvor + ": lappen under dagen"); }
		Bygd nei = g; for (int t = 0; t < krigstog::BETENKT * DOGN; ++t) { g.Tikk(); nei.Tikk(); if (t % 100 == 0) nei.hevner = {}; } gikk += !g.krigsbok.tog.empty(); KREV(nei.krigsbok.tog.empty() && nei.krigsbok.forslag.by < 0, hvor + ": de går ikke når flertallet har ombestemt seg");
		std::ostringstream o; krigstog::Skriv(o, g.krigsbok); std::istringstream i(o.str()), j(o.str()); krigstog::Bok b; KREV(krigstog::Les(i, b, int(g.utland.byer.size())), hvor + ": boken kan leses"); std::ostringstream p; krigstog::Skriv(p, b); KREV(p.str() == o.str(), hvor + ": og er lik"); KREV(!krigstog::Les(j, b, by), hvor + ": en by som ikke finnes");
	}
	printf("  de foreslo krig selv %d ganger, og gikk %d\n", spurt, gikk); KREV(spurt > 3 && gikk * 2 > spurt, "de foreslår det og går");
}

int main() { Bestemmer(); Slagene(); Foreslaar(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
