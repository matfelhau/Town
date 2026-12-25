// Prøver tvistene om arv og handel: hvem som krangler, at de fleste ordner opp, at noen få blir fiender, og at bygda melder og lagrer riktig. Se Tvist.h
//   g++ -std=c++20 -O2 -pthread Tester/tvist_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/tvist && /tmp/tvist
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::tvist; using person::Aarsak; using person::Forhold;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static uint32_t Tall(int a, int b) { const uint32_t x = uint32_t(a) * 2654435761u + uint32_t(b) * 40503u; return x ^ (x >> 15); }

struct Gjeng
{
	std::vector<person::Person> hvem; std::vector<tvist::En> alle; tvist::Tilstand t;
	explicit Gjeng(int n) : hvem(size_t(n)) { for (int i = 0; i < n; ++i) { tvist::En e; e.id = i; e.navn = "N" + std::to_string(i); e.hvem = &hvem[size_t(i)]; alle.push_back(e); } }
	int Tallet(int a, int b) const { const auto i = hvem[size_t(a)].kjente.find(b); return i == hvem[size_t(a)].kjente.end() ? 0 : i->second.tall; }
	void Naer() { for (auto& e : alle) { e.naer.clear(); for (const auto& o : alle) if (o.id != e.id) e.naer.push_back(o.id); } }
};

static void Arven()
{
	Krev(Overflod(0) == 0 && Overflod(1000) == 100, "overflod"); Krev(!Overflod(2) && Overflod(4) > 0 && Overflod(8) == 100, "overflod: en vanlig bygd har mat til tre til ni dager, og da skal folk også krangle om eiendom"); for (int d = 0; d < 60; ++d) Krev(Overflod(d) <= Overflod(d + 1), "mer mat gir mindre krangling");
	int n = 0; for (int i = 0; i < 1000; ++i)
	{
		Gjeng g(3); g.alle[1].bor = true; const auto h = Arvet(g.t, g.alle, 40, 5, 100, Tall(i, 1)); n += !h.empty(); Krev(h.size() == g.t.size() && h.size() <= 1, "arv: høyst én tvist");
		if (!h.empty()) { const Tvist& x = g.t[0]; Krev(x.slag == tvist::Slag::Arv && x.mot == 1 && x.fra != 1 && x.hva == 40 && x.dag == 5 && g.Tallet(x.fra, 1) < g.Tallet(1, x.fra) && g.Tallet(1, x.fra) < 0 && g.hvem[size_t(x.fra)].kjente.at(1).aarsak == Aarsak::Arv, "arv: den som ikke fikk huset, skal være sintest på den som bor der"); }
		{ Gjeng k(3); Krev(Arvet(k.t, k.alle, 40, 5, 0, Tall(i, 1)).empty() && !k.Tallet(0, 1), "arv: ingen krangler når det så vidt er mat"); } { Gjeng k(1); Krev(Arvet(k.t, k.alle, 40, 5, 100, Tall(i, 1)).empty(), "arv: én arving har ingen å krangle med"); }
		{ Gjeng k(3); person::Endre(k.hvem[2], 0, "N0", -30, Aarsak::Krangel, 1); if (!Arvet(k.t, k.alle, 40, 5, 100, Tall(i, 1)).empty()) Krev(k.t[0].fra == 2 && k.t[0].mot == 0, "arv: bor ingen av dem der, er det de som er dårligst venner"); }
	}
	printf("  %d av 1000 arveoppgjør endte med krangel\n", n); Krev(n > 200 && n < 900, "arv: feil andel");
}

static void Handelen()
{
	const auto lurt = [](int foer) { int n = 0; for (int i = 0; i < 4000; ++i) { Gjeng g(3); if (foer) for (int a : {0, 1}) person::Endre(g.hvem[size_t(a)], 1 - a, "N", foer, Aarsak::Ingen, 1); const int var0 = g.Tallet(0, 1), var1 = g.Tallet(1, 0); const auto h = Handlet(g.t, g.alle, {{0, 1, 2, 3}}, 9, 100, Tall(i, 2)); n += !h.empty(); if (h.empty()) { Krev(g.t.empty() && g.Tallet(0, 1) == var0, "handel: noe endret seg uten tvist"); continue; } const Tvist& x = g.t[0]; Krev(x.slag == tvist::Slag::Handel && x.hva == (x.fra == 0 ? 3 : 2) && (x.fra == 0 ? g.Tallet(0, 1) < var0 && g.Tallet(1, 0) == var1 : g.Tallet(1, 0) < var1 && g.Tallet(0, 1) == var0), "handel: bare den som føler seg lurt, blir sint, og det gjelder tingen hen fikk"); } return n; };
	const int venner = lurt(60), vanlig = lurt(0), uvenner = lurt(-50); printf("  Av 4000 bytter føler noen seg lurt i %d mellom venner, %d mellom bekjente og %d mellom uvenner\n", venner, vanlig, uvenner); Krev(venner > 0 && venner < vanlig && vanlig < uvenner && uvenner < 2000, "handel: man tror det verste om den man ikke liker");
	Gjeng g(8); std::vector<tvist::Bytte> mange; for (int i = 0; i < 200; ++i) mange.push_back({i % 8, (i + 1 + i / 8 % 6) % 8, 0, 1}); for (int d = 0; d < 50; ++d) { Krev(Handlet(g.t, g.alle, mange, d, 100, Tall(d, 3)).size() <= 1, "handel: høyst én på hver markedsdag"); Krev(g.t.size() <= 3, "for mange tvister på en gang"); }
	Krev(Handlet(g.t, g.alle, mange, 60, 0, 5).empty(), "handel: ingen krangler når det så vidt er mat");
}

/** Hvordan det går videre når de møtes hver dag: de fleste ordner opp, og noen få blir fiender. */
static void Videre()
{
	int ordnet[2] = {}, fiender[2] = {}, lengst = 0; const int N = 2000;
	for (int slag = 0; slag < 2; ++slag) for (int i = 0; i < N; ++i)
	{
		Gjeng g(2); g.Naer(); g.t.push_back({tvist::Slag(slag), 0, 1, 1, 1, 0}); const Aarsak a = slag ? Aarsak::Handel : Aarsak::Arv; person::Endre(g.hvem[0], 1, "N1", -40, a, 1); int d = 2; bool ferdig = false;
		for (; !g.t.empty() && d < 200; ++d) for (const auto& h : Morgen(g.t, g.alle, d, Tall(i + slag * N, d))) { Krev(h.slag == tvist::Hendelse::Ordnet && g.t.empty(), "videre: bare den som ordner seg, meldes"); ferdig = true; }
		lengst = std::max(lengst, d); Krev(g.t.empty(), "videre: tvisten tar aldri slutt"); ordnet[slag] += ferdig; const bool fiende = person::Til(g.hvem[0], 1) == Forhold::Fiende || person::Til(g.hvem[1], 0) == Forhold::Fiende; fiender[slag] += fiende; if (ferdig) Krev(!fiende && g.Tallet(0, 1) > -person::VENN && g.hvem[0].kjente.at(1).nivaa >= Forhold::Bekjent, "videre: de som har ordnet opp, er ikke uvenner lenger");
	}
	for (int s = 0; s < 2; ++s) { printf("  %s: %d av %d ordnet opp, og %d ble fiender\n", s ? "handel" : "arv", ordnet[s], N, fiender[s]); Krev(ordnet[s] > N * 6 / 10 && fiender[s] > 0 && fiender[s] < N * 4 / 10, "videre: de fleste skal ordne opp selv"); } Krev(lengst <= 2 * person::AAR + 3, "videre: varer for lenge");
	int glemt = 0; for (int i = 0; i < 500; ++i) { Gjeng g(2); g.t.push_back({tvist::Slag::Arv, 0, 1, 1, 1, 0}); for (int d = 2; d < 40; ++d) Krev(Morgen(g.t, g.alle, d, Tall(i, d)).empty() && !g.Tallet(0, 1), "de som ikke møtes, skal verken krangle eller ordne opp"); glemt += g.t.empty(); } Krev(glemt == 500, "de som ikke møtes, skal glemme det");
	{ Gjeng g(2); g.Naer(); g.t.push_back({tvist::Slag::Arv, 0, 1, 1, 1, 0}); person::Endre(g.hvem[0], 1, "N1", -95, Aarsak::Arv, 1); Krev(Morgen(g.t, g.alle, 2, 7).empty() && g.t.empty() && g.Tallet(0, 1) == -95, "er de fiender, tar feiden over"); }
	{ Gjeng g(2); g.t.push_back({tvist::Slag::Arv, 0, 7, 1, 1, 0}); Morgen(g.t, g.alle, 2, 7); Krev(g.t.size() == 1, "er den ene på reise, venter tvisten"); Borte(g.t, 3); Krev(g.t.size() == 1, "feil tvist ble borte"); Borte(g.t, 7); Krev(g.t.empty(), "den som er borte for godt, krangler ikke"); }
}

static void LagringOgTekst()
{
	Tilstand t = {{tvist::Slag::Arv, 3, 9, 41, 12, 2}, {tvist::Slag::Handel, 5, 1, 3, 14, 0}}, n; std::stringstream f; Skriv(f, t); const std::string alt = f.str(); Krev(Les(f, n) && n == t, "lagringen");
	for (const char* q : {"", "1 0 3", "1 2 3 9 1 1 0 ", "1 0 3 3 1 1 0 ", "1 1 3 9 99 1 0 ", "1 0 -1 9 1 1 0 ", "1 0 3 9 1 1 -2 ", "9999999 "}) { std::istringstream i(q); Krev(!Les(i, n) && n == t, std::string("en skadd lagring ble lest: ") + q); }
	{ std::istringstream i("4 1 3 9 1 1 0 1 3 9 1 1 0 1 9 3 1 1 0 0 4 5 1 1 0 "); Krev(Les(i, n) && n == Tilstand{{tvist::Slag::Handel, 3, 9, 1, 1, 0}, {tvist::Slag::Arv, 4, 5, 1, 1, 0}}, "samme par to ganger skal bare telle én gang, begge veier"); }
	{ std::istringstream i("5 0 1 2 1 1 0 0 3 4 1 1 0 0 5 6 1 1 0 0 7 8 1 1 0 0 9 10 1 1 0 "); Krev(Les(i, n) && n.size() == 3 && n[2].fra == 5, "for mange tvister skal kuttes, og bygda skal åpnes"); n = t; }
	std::set<std::string> ulike; for (int k = 0; k < marked::TING; ++k) { tvist::Hendelse h{tvist::Hendelse::Lurt, {tvist::Slag::Handel, 1, 2, k, 1, 0}, "Mira", "Bo"}; const std::string x = Tekst(h); Krev(x.rfind("Mira feels cheated by Bo", 0) == 0 && ulike.insert(x).second, "teksten: " + x); }
	Krev(Tekst({tvist::Hendelse::Arv, t[0], "Mira", "Bo"}) == "Mira and Bo are quarrelling over the house they inherited" && Tekst({tvist::Hendelse::Ordnet, t[0], "Mira", "Bo"}) == "Mira and Bo have agreed about the house" && Tekst({tvist::Hendelse::Ordnet, t[1], "Mira", "Bo"}) == "Mira and Bo have settled the bad trade", "teksten");
}

/** I bygda: den siste av foreldrene dør, og to voksne barn arver huset. */
static void IBygda()
{
	int krangel = 0, uten = 0, reist = 0; for (int fro = 1; fro <= 24; ++fro) for (const bool mat : {true, false})
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u); const std::string hvor = "verden " + std::to_string(fro); const int x = g.folk[0].x, y = g.folk[0].y; int hus = -1; for (int k = 3; k < 40 && hus < 0; ++k) for (const int o : {-k, k}) if (hus < 0 && g.KanBygge(gard::Slag::Hus, x + o, y)) hus = Juks::Sett(g, gard::Slag::Hus, x + o, y);
		if (hus < 0) { Krev(false, hvor + ": fikk ikke satt ned et hus"); continue; } const int gammel = g.folk[0].id, a = g.NyFolk("Aa", x, y), b = g.NyFolk("Bb", x, y); for (const int id : {a, b}) g.Finn(id)->mor = gammel; g.eiere[hus] = {hus, {gammel}, 0};
		for (const auto& [id, t] : g.ting) if (t.slag == gard::Slag::Lager) { if (mat) for (const Vare v : {KAAL, FISK, BAER}) g.GiVarer(id, v, 110); else { const int n = t.varer[KAAL]; g.brukt[KAAL] += n; g.ting.at(id).varer[KAAL] = 0; } break; }
		g.hendelser.clear(); Krev(Juks::Do(g, gammel, person::Dodsfall::Alder) && g.eiere.at(hus).eiere == std::vector<int>{std::min(a, b), std::max(a, b)}, hvor + ": barna skulle arvet huset"); const int meldt = int(std::count_if(g.hendelser.begin(), g.hendelser.end(), [](const gard::Hendelse& h) { return h.tekst.find("quarrelling over the house") != std::string::npos; }));
		Krev(meldt == int(g.tvister.size()), hvor + ": meldingen"); (mat ? krangel : uten) += meldt; if (g.tvister.empty()) { Krev(g.Lagre().find("DEL TVIST") == std::string::npos, hvor + ": en bygd uten tvister lagres som før"); continue; }
		{ Bygd k; const std::string l = g.Lagre(); Krev(l.find("DEL TVIST") != std::string::npos && k.Last(l) && k.Lagre() == l && k.tvister == g.tvister, hvor + ": lagringen"); for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); k.Tikk(); } Krev(g.Lagre() == k.Lagre(), hvor + ": går annerledes etter lasting"); }
		if (!g.tvister.empty() && Juks::Do(g, a, person::Dodsfall::Alder)) { ++reist; Krev(g.tvister.empty(), hvor + ": en død krangler"); }
	}
	printf("  I bygda: %d av 24 kranglet om huset når det var mye mat, og %d når det var tomt\n", krangel, uten); Krev(krangel >= 6 && !uten && reist > 0, "i bygda: feil andel");
}

int main() { Arven(); Handelen(); Videre(); LagringOgTekst(); IBygda(); printf("TVIST: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
