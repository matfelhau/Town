// Prøver avlingene på jordene: hva folk sår, det spilleren velger, høsten, frosten, regnskapet og lagringen.
// g++ -std=c++20 -O2 Tester/aakeren_test.cpp Source/Gardsspill/Kjerne/*.cpp -lz -o /tmp/aakeren && /tmp/aakeren
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <set>
#include <string>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static const std::string NAVN(int s) { return avling::SLAG[s].navn; }

static Bygd Land(int mat = 300)
{
	Bygd g; g.Start(40, 20); g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 2, 8, 3, 2); g.GiVarer(l, KAAL, mat); g.GiVarer(l, VED, 60); return g;
}
static std::vector<int> Jorde(Bygd& g, int x0, int y0, int b, int h) { std::vector<int> l; for (int y = y0; y < y0 + h; ++y) for (int x = x0; x < x0 + b; ++x) l.push_back(g.Bygg(Slag::Aaker, x, y)); return l; }
static void Regnskapet(const Bygd& g)
{
	long long n[VARER] = {}; for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (const Folk& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], "regnskapet stemmer ikke for vare " + std::to_string(v));
}

// Hver avling fra såing til lageret, slik spilleren valgte den
static void Hver()
{
	for (const int s : avling::JORDENE)
	{
		Bygd g = Land(60); const auto l = Jorde(g, 14, 10, 3, 1); KREV(g.Velgavling(l[1], s) == 3, "valget gjelder ikke hele jordet"); g.GiJobb(g.NyFolk("Bo", 12, 10), Jobb::Dyrk);
		bool saadd = false; int hostet = 0, t = 0; const long long for_ = g.laget[KAAL];
		for (; t < 3 * AARSDAGER * DOGN && !hostet; ++t) { g.Tikk(); for (const int id : l) { const Ting& a = g.ting.at(id); if (a.saadd) { saadd = true; KREV(a.avling == s, "feil avling ble sådd: " + NAVN(a.avling)); KREV(a.mengde <= Bygd::Moden(a), "vokste for langt"); } else if (a.mengde == Bygd::STUBB) ++hostet; } }
		KREV(saadd && hostet, NAVN(s) + " ble aldri høstet"); KREV(g.laget[KAAL] - for_ >= avling::SLAG[s].gir * hostet, NAVN(s) + " ga for lite"); KREV(t >= avling::SLAG[s].vekst, NAVN(s) + " vokste for fort"); Regnskapet(g);
	}
}

// Vannet holder så lenge avlingen tåler det, og den som ikke får vann, står stille
static void Vann()
{
	for (const int s : avling::JORDENE)
	{
		Bygd g = Land(); const int id = Jorde(g, 14, 10, 1, 1)[0]; Ting& a = g.ting.at(id); a.saadd = 1; a.avling = s; for (int i = 0; i < 100; ++i) g.Tikk(); KREV(!a.mengde, "vokste uten vann");
		a.vaat = avling::SLAG[s].vann / DOGN; const int skal = std::min(avling::SLAG[s].vekst, avling::SLAG[s].vann - 101); while (a.vaat) g.Tikk(); KREV(a.mengde >= skal - 2 && a.mengde <= skal + 2, NAVN(s) + " vokste " + std::to_string(a.mengde) + " på én vanning, og ikke " + std::to_string(skal));
	}
}

// Det folk velger: etter årstiden, bare det som rekker å bli modent, én avling i hver rad, og kål eller gulrot når det er lite mat
static void Folkene()
{
	Bygd g = Land(); g.NyFolk("Bo", 12, 10); const auto l = Jorde(g, 14, 4, 4, 4); std::set<int> rader; const auto saa = [&](int id) { Ting& t = g.ting.at(id); t.avling = g.Saavalg(t); t.saadd = 1; return t.avling; };
	for (int y = 0; y < 4; ++y) { int s = -1; for (int x = 0; x < 4; ++x) { const int v = saa(l[size_t(y * 4 + x)]); KREV(s < 0 || v == s, "to avlinger i samme rad"); s = v; } rader.insert(s); } KREV(rader.size() == 4, "fire rader om våren skal ha fire avlinger");
	for (const int id : l) g.ting.at(id).saadd = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { g.brukt[KAAL] += t.varer[KAAL] - 2; t.varer[KAAL] = 2; } for (const int id : l) { const int s = saa(id); KREV(avling::SLAG[s].vekst <= tall::MODEN, "sådde " + NAVN(s) + " uten mat å vente på"); }
	for (int dag = 0; dag < 4 * AARSDAGER; ++dag)
	{
		Bygd h = Land(); h.tikk = dag * DOGN + 100; for (const int s : avling::JORDENE) { const bool r = h.Rekker(s); KREV(!r || avling::KanSaa(s, int(h.Tid())), NAVN(s) + " utenom såtiden"); if (h.Tid() == Aarstid::Vinter) KREV(!r, "sådd om vinteren"); int til = 0; while (h.Tid(h.Dag() + til) != Aarstid::Vinter) ++til; if (r) KREV(til * DOGN >= avling::SLAG[s].vekst, NAVN(s) + " rekker ikke fram"); }
		const int id = Jorde(h, 14, 10, 1, 1)[0]; h.ting.at(id).onske = avling::RUG; const int v = h.Saavalg(h.ting.at(id)); KREV((v == avling::RUG) == h.Rekker(avling::RUG), "ønsket om rug ble ikke fulgt riktig");
	}
	KREV(!g.Velgavling(l[0], 5) && !g.Velgavling(l[0], -2) && !g.Velgavling(g.Alle(Slag::Lager)[0], avling::RUG), "et ugyldig valg ble godtatt"); KREV(g.Velgavling(l[0], avling::RUG) == 16 && g.ting.at(g.Bygg(Slag::Aaker, 18, 4)).onske == avling::RUG, "et jorde som blir større, fikk ikke det samme");
	const int langt = g.Bygg(Slag::Aaker, 30, 15); KREV(g.ting.at(langt).onske == -1 && g.Jordet(langt).size() == 1 && g.Velgavling(l[0], -1) == 17 && g.HarAvlinger(), "et annet jorde ble med på valget");
}

// En hel bygd i to år: den bruker alt, frosten tar det umodne, og den går likt etter lasting
static void Byen(uint32_t fro)
{
	Bygd g, h; g.NyVerden(fro * 7919u, 41); Provespiller a, b; std::set<int> brukt; for (int t = 0; t < 26 * DOGN; ++t)
	{
		if (t == 14 * DOGN + 777) { const std::string s = g.Lagre(); KREV(h.Last(s) && h.Lagre() == s, "lagringen kom ikke lik tilbake"); b = a; } a.Tikk(g, 50); g.Tikk(); g.hendelser.clear(); if (t >= 14 * DOGN + 777) { b.Tikk(h, 50); h.Tikk(); h.hendelser.clear(); }
		if (t % 500 == 0) { Regnskapet(g); for (const int id : g.Alle(Slag::Aaker)) { const Ting& q = g.ting.at(id); if (q.saadd) brukt.insert(q.avling); if (g.Tid() == Aarstid::Vinter) KREV(!q.saadd || q.mengde >= Bygd::Moden(q), "noe umodent står om vinteren"); } }
	}
	KREV(g.Lagre() == h.Lagre(), "gikk annerledes etter lasting"); KREV(brukt.size() >= 3, "bare " + std::to_string(brukt.size()) + " avlinger på to år"); KREV(!g.dode[int(person::Dodsfall::Sult)], "noen sultet");
}

// En lagring fra før avlingene er kål der folk velger, og en ødelagt del blir avvist
static void Gamle()
{
	Bygd g = Land(); const auto l = Jorde(g, 14, 10, 2, 1); for (const int id : l) g.ting.at(id).saadd = 1; KREV(g.Lagre().find("DEL AVLING") == std::string::npos, "vanlig kål skal ikke skrive en del"); Bygd h; KREV(h.Last(g.Lagre()) && h.ting.at(l[0]).avling == avling::KAAL && h.ting.at(l[0]).onske == -1, "gamle jorder er ikke kål");
	g.ting.at(l[0]).avling = avling::RUG; const std::string s = g.Lagre(); const size_t p = s.find("DEL AVLING"); KREV(p != std::string::npos, "rugen ble ikke lagret"); const std::string inn = std::to_string(l[0]) + " 8 -1 "; const size_t q = s.find(inn, p); KREV(q != std::string::npos, "fant ikke rugen i lagringen");
	for (const char* galt : {"5", "9"}) { std::string f = s; f.replace(q + inn.size() - 5, 1, galt); KREV(!h.Last(f), std::string("avling ") + galt + " ble godtatt"); }
}

int main() { Hver(); Vann(); Folkene(); Gamle(); for (const uint32_t f : {1u, 2u}) Byen(f); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
