// Prøver hvem som bestemmer hva: innstillingen, det folk ikke gjør når spilleren styrer behov og venner, og byer som styrer seg selv.
// g++ -std=c++20 -O2 Tester/selvstyre_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/selvstyre && /tmp/selvstyre
#include "storbygd.h"
#include "../Source/Gardsspill/Kjerne/Jobbvalg.h"
#include <cstdio>
#include <sstream>
using namespace gard; using behov::Ordre; using Trang = behov::Slag; using selvstyre::Omraade; using selvstyre::Valg;
using Trinnet = selvstyre::Nivaa;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static Valg Bare(Omraade spilleren, bool resten = true) { Valg v; v.fill(resten); v[size_t(spilleren)] = !resten; return v; }

static void Innstillingen()
{
	KREV(selvstyre::Vanlig() == (Valg{true, true, false, false, false, false, true, false}), "Normal er ikke slik spillet var før");
	int foer = -1; for (int n = 0; n < int(Trinnet::Eget); ++n)
	{
		const Valg v = selvstyre::Oppsett(Trinnet(n)); KREV(selvstyre::Nivaaet(v) == Trinnet(n), "nivået kjennes ikke igjen"); int folk = 0; for (const bool b : v) folk += b; KREV(folk > foer, "et høyere nivå skal gi folkene mer"); foer = folk;
		if (n) { const Valg u = selvstyre::Oppsett(Trinnet(n - 1)); for (int o = 0; o < selvstyre::OMRAADER; ++o) KREV(v[size_t(o)] || !u[size_t(o)], "et område går tilbake til spilleren på et høyere nivå"); }
	}
	KREV(foer == selvstyre::OMRAADER, "i Film bestemmer folkene alt"); KREV(selvstyre::Nivaaet(Bare(Omraade::Bygging)) == Trinnet::Eget, "en egen blanding heter Custom");
	for (int bit = 0; bit < 1 << selvstyre::OMRAADER; ++bit) { Valg v, u; for (int o = 0; o < selvstyre::OMRAADER; ++o) v[size_t(o)] = bit >> o & 1; std::stringstream s; selvstyre::Skriv(s, v); KREV(selvstyre::Les(s, u) && u == v, "valget ble endret av å lagres"); }
	{ Valg v; std::stringstream s("3 0 0 1"); KREV(selvstyre::Les(s, v) && !v[0] && !v[1] && v[2] && v[6] && !v[7], "nye områder skal være som i Normal i gamle lagringer"); }
	for (const char* q : {"", "9 1 1 1 1 1 1 1 1 1", "0", "8 1 1 2 0 0 0 0 0", "8 1 1"}) { Valg v; std::stringstream s(q); KREV(!selvstyre::Les(s, v), std::string("leste noe som er galt: ") + q); }
	KREV(selvstyre::Raad(selvstyre::Oppsett(Trinnet::Av), 12) && !selvstyre::Raad(selvstyre::Oppsett(Trinnet::Av), 11) && !selvstyre::Raad(selvstyre::Vanlig(), 50), "rådet om Low");
	Bygd g; g.NyDal(7); KREV(g.selvstyre == selvstyre::Vanlig() && g.Lagre().find("SELVSTYRE") == std::string::npos, "Normal skal ikke ta plass i lagringen");
	g.selvstyre = selvstyre::Oppsett(Trinnet::Film); Bygd h; KREV(h.Last(g.Lagre()) && h.selvstyre == g.selvstyre && h.Lagre() == g.Lagre(), "valget kom ikke med i lagringen"); g.selvstyre = selvstyre::Vanlig(); KREV(h.Last(g.Lagre()) && h.selvstyre == selvstyre::Vanlig(), "Normal skal komme tilbake når den lastes");
}

static Bygd Land()
{
	Bygd g; g.Start(40, 20); for (int x = 0; x < 40; ++x) g.vann[size_t(19) * 40 + x] = 1;
	g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 2, 8, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, 60); for (int i = 0; i < 12; ++i) g.NyTing(Slag::Tre, 32 + i % 4 * 2, 2 + i / 4 * 4); return g;
}

// Når spilleren har behovene, venter folk på beskjed. Barn klarer seg alltid
static void Behovene()
{
	Bygd g = Land(); g.selvstyre = selvstyre::Oppsett(Trinnet::Av); const int a = g.NyFolk("Bo", 12, 10), b = g.NyFolk("Ada", 14, 10), k = g.NyFolk("Kim", 13, 12); g.Finn(k)->barn = true; g.Finn(k)->alder = 2;
	for (int id : {a, b, k}) { Folk& f = *g.Finn(id); f.sult = tall::SULT_SPISER / 2; for (Trang s : {Trang::Vask, Trang::Moro}) f.behov.tall[int(s)] = behov::Prosent(20); }
	bool barnet = false; for (int i = 0; i < 1200; ++i) { g.Tikk(); barnet |= g.Finn(k)->plan.gjor == Gjor::Spis; for (int id : {a, b}) { const Folk& f = *g.Finn(id); KREV(f.plan.gjor != Gjor::Spis && f.plan.gjor != Gjor::Dekk && f.plan.gjor != Gjor::Sov, "en voksen tok seg av et behov uten å bli bedt"); } }
	KREV(barnet, "barnet skal spise selv"); const auto l = g.Trenger(); KREV(l.size() == 2 && l[0].ordre == Ordre::Spis && l[1].ordre == Ordre::Spis, "listen skal si at begge er sultne, og ikke ha med barnet");
	KREV(g.GiOrdre(std::vector<int>{a, b}, Ordre::Spis) == 2 && g.Trenger().empty(), "den som har fått beskjed, står ikke i listen"); const int foer = g.Finn(a)->sult; for (int i = 0; i < 1500; ++i) g.Tikk(); KREV(g.Finn(a)->sult > foer && g.Finn(b)->sult > foer, "ordren om å spise ble ikke fulgt");
	bool sov = false; while (!g.Natt()) g.Tikk(); for (int i = 0; i < 300; ++i) { g.Tikk(); sov |= g.Finn(a)->plan.gjor == Gjor::Sov; } KREV(!sov, "la seg uten å bli bedt"); KREV(g.GiOrdre(a, Ordre::Sov) && g.Finn(a)->plan.gjor == Gjor::Sov, "ordren om å sove ble ikke fulgt");
	Bygd h = Land(); const int c = h.NyFolk("Bo", 12, 10); h.Finn(c)->sult = 1; KREV(h.Trenger().empty(), "når folk klarer seg selv, er listen tom");
	Bygd m = Land(); m.selvstyre = selvstyre::Oppsett(Trinnet::Lite); const int d = m.NyFolk("Bo", 12, 10); m.Finn(d)->sult = tall::SULT_SPISER / 2; bool spiste = false; for (int i = 0; i < 600; ++i) { m.Tikk(); spiste |= m.Finn(d)->plan.gjor == Gjor::Spis; } KREV(spiste, "på Low spiser folk selv");
}

// Når spilleren har vennene, går ingen bort til hverandre av seg selv
static void Vennene()
{
	for (const bool selv : {true, false})
	{
		Bygd g = Land(); if (!selv) g.selvstyre = Bare(Omraade::Venner); const int a = g.NyFolk("Bo", 12, 10), b = g.NyFolk("Ada", 14, 10); bool prat = false;
		for (int i = 0; i < 3 * DOGN; ++i) { if (i % 500 == 0) for (int id : {a, b}) g.Finn(id)->behov.tall[int(Trang::Prat)] = behov::Prosent(20); g.Tikk(); for (int id : {a, b}) prat |= g.Finn(id)->fritid == Fritid::Prat || (g.Finn(id)->plan.gjor == Gjor::Dekk && g.Finn(id)->plan.behov == int(Trang::Prat)); }
		KREV(prat == selv, selv ? "to som er alene, pratet aldri" : "de pratet uten å bli bedt"); KREV(g.Finn(a)->person.kjente.empty() != selv, "hva de kjenner til hverandre");
		if (!selv) { while (g.Natt() || g.Finn(b)->plan.gjor == Gjor::Sov) g.Tikk(); KREV(g.GiOrdre(a, Ordre::Prat, b), "ordren om å prate ble ikke fulgt"); for (int i = 0; i < 800; ++i) g.Tikk(); KREV(!g.Finn(a)->person.kjente.empty(), "praten spilleren ba om, betydde ingenting"); }
	}
}

// Kroa er både moro og selskap: ingen går dit selv når spilleren styrer et av de to, men de går når de blir bedt om å slappe av
static void Kroa()
{
	for (int i = 0; i < 3; ++i)
	{
		Bygd g = Land(); g.NyTing(Slag::Kro, 14, 14, 5, 3); if (i) g.selvstyre = Bare(i == 1 ? Omraade::Behov : Omraade::Venner); std::vector<int> l; for (int k = 0; k < 6; ++k) l.push_back(g.NyFolk("Ada" + std::to_string(k), 8 + k, 10));
		const auto inne = [&] { int n = 0; for (const Folk& f : g.folk) n += g.PaaKroa(f); return n; }; const auto stell = [&] { for (Folk& f : g.folk) { f.sult = tall::METT; f.behov = behov::Behov(); } };
		int gikk = 0; for (int t = 0; t < 3 * DOGN; ++t) { if (t % 200 == 0) stell(); g.Tikk(); gikk += inne(); } KREV((gikk > 0) == !i, "kroa ble besøkt feil, " + std::to_string(i));
		if (i == 1) { while (!g.Kroaapen()) { if (g.tikk % 200 == 0) stell(); g.Tikk(); } KREV(g.GiOrdre(l, Ordre::Slapp) > 0, "ingen fikk slappe av"); gikk = 0; for (int t = 0; t < 600; ++t) { g.Tikk(); gikk += inne(); } KREV(gikk > 0, "ingen gikk på kroa da de ble bedt om å slappe av"); }
	}
}

static void Regnskapet(const Bygd& g)
{
	long long n[VARER] = {}; for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (const Folk& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], "regnskapet stemmer ikke for vare " + std::to_string(v));
}

// Ingen gjør noe for byen, og den skal likevel klare seg
static void Byen(uint32_t fro, Vanskelighet v)
{
	Bygd g; g.NyVerden(fro * 7919u, 41); g.vanskelighet = v; g.selvstyre = selvstyre::Oppsett(Trinnet::Film); Bygd h; std::string valgt; bool jobber = false; const std::string hvem = "by " + std::to_string(fro) + ": ";
	for (int i = 0; i < 26 * DOGN; ++i)
	{
		if (i == 13 * DOGN + 1234) KREV(h.Last(g.Lagre()), hvem + "lastet ikke"); g.Tikk(); if (i >= 13 * DOGN + 1234) { h.Tikk(); h.hendelser.clear(); }
		for (const Hendelse& e : g.hendelser) if (e.slag == Hendelse::Nytt && e.tekst.find("The folk") == 0) valgt += e.tekst + "\n"; g.hendelser.clear(); if (g.tikk % DOGN == 0) Regnskapet(g);
	}
	KREV(g.Lagre() == h.Lagre(), hvem + "gikk annerledes etter å ha vært lagret"); KREV(g.folk.size() >= 10 && !g.dode[int(person::Dodsfall::Sult)] && !g.dode[int(person::Dodsfall::Kulde)], hvem + "klarte seg ikke, " + std::to_string(g.folk.size()) + " folk"); KREV(g.Alle(Slag::Hus).size() >= 2 && g.Alle(Slag::Aaker).size() >= 12, hvem + "bygget for lite");
	for (const Folk& f : g.folk) jobber |= !f.barn && f.jobb != Jobb::Ingen; KREV(jobber && valgt.find("house") != std::string::npos && valgt.find("fields") != std::string::npos, hvem + "sa ikke fra om det de valgte");
}

// Hvert område for seg: det spilleren har beholdt, skal ingen røre
static void Hverandre()
{
	{ Bygd g; g.NyVerden(7919u, 41); g.selvstyre = Bare(Omraade::Jobber); for (int i = 0; i < 4 * DOGN; ++i) { g.Tikk(); for (const Folk& f : g.folk) KREV(f.barn || f.jobb == Jobb::Ingen, "noen tok en jobb spilleren skulle gitt"); } }
	{ Bygd g; g.NyVerden(7919u, 41); g.selvstyre = Bare(Omraade::Bygging); const size_t lager = g.Alle(Slag::Lager).size(); for (int i = 0; i < 5 * DOGN; ++i) g.Tikk(); KREV(g.Alle(Slag::Tomt).empty() && g.Alle(Slag::Hus).empty() && g.Alle(Slag::Lager).size() == lager && !g.Alle(Slag::Aaker).empty(), "folkene bygget selv om spilleren skulle bestemme, eller laget ingen jorder"); }
	{ Bygd g; g.NyVerden(7919u, 41); g.selvstyre = Bare(Omraade::Mat); for (int i = 0; i < 5 * DOGN; ++i) g.Tikk(); KREV(g.Alle(Slag::Aaker).empty() && g.porsjon.valg == rasjon::Porsjon::Full && !g.Alle(Slag::Hus).empty(), "folkene styrte maten selv om spilleren skulle bestemme"); }
	{ Bygd g; g.NyVerden(7919u, 41); const std::string a = g.Lagre(); Bygd h; KREV(h.Last(a), "lastet ikke"); g.selvstyre[size_t(Omraade::Handel)] = true; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); h.Tikk(); } g.selvstyre = h.selvstyre; KREV(g.styret.valg == h.styret.valg && g.styret.ledere == h.styret.ledere, "lederne ble andre av hvem som bestemmer"); g.styret = h.styret; /* folk kan være uenige med lederen bare om det folkene bestemmer */ KREV(g.Lagre() == h.Lagre(), "handel på «Folk» endret noe uten at det var noen å handle med"); }
}

int main()
{
	Innstillingen(); Behovene(); Vennene(); Kroa(); Hverandre(); for (uint32_t fro : {1u, 2u}) Byen(fro, Vanskelighet::Vanlig); Byen(3, Vanskelighet::Hard);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
