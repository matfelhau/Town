// Markedsdagen: først reglene alene med tilfeldige boder, så koblet til bygda. Ingen ting skal forsvinne eller dobles, og lageret skal aldri røres.
//   g++ -std=c++20 -O2 -pthread Tester/marked_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/marked && /tmp/marked
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
using namespace gard; using namespace gard::marked;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static int Sum(const Tilstand& m, int t) { int n = 0; for (const auto& s : m.skap) n += s.second[size_t(t)]; return n; }
static bool Gyldig(const Tilstand& m) { for (int t = 0; t < TING; ++t) if (Avvik(m, Kram(t))) return false; for (const auto& s : m.skap) for (const int n : s.second) if (n < 0) return false; return true; }
static Tilstand Kopi(const Tilstand& m, bool& ok) { std::stringstream f; Skriv(f, m); Tilstand k; ok = Les(f, k); return k; }
static void Sett(Tilstand& m, int hus, int t, int n) { m.skap[hus][size_t(t)] += n; m.laget[size_t(t)] += n; }

/** Tilfeldige boder: summen er lik, ingen gir bort noe den trenger, og etterpå er det ingen bytter igjen. */
static void Tilfeldige()
{
	int bytter = 0;
	for (int fro = 1; fro <= 1000; ++fro)
	{
		std::mt19937 rng{unsigned(fro)}; Tilstand m; std::vector<Bod> boder; const int antall = int(rng() % 25), dag = int(rng() % 200); const std::string hvor = "frø " + std::to_string(fro);
		for (int i = 0; i < antall; ++i) { const int barn = int(rng() % 4); boder.push_back({10 + i * 3, i, 1 + barn + int(rng() % 3), barn}); for (int t = 0; t < TING; ++t) Sett(m, 10 + i * 3, t, int(rng() % 9)); }
		const Tilstand foer = m; const int n = Marked(m, boder, dag); bytter += n; Krev(Gyldig(m) && n == int(m.sist.size()) && m.dag == dag, hvor + ": regnskapet");
		for (int t = 0; t < TING; ++t) Krev(Sum(m, t) == Sum(foer, t), hvor + ": ting forsvant eller ble doblet"); Krev(m.laget == foer.laget && m.borte == foer.borte, hvor + ": markedet laget eller brukte noe");
		for (const Bod& b : boder) for (int t = 0; t < TING; ++t) { const int f = foer.skap.at(b.hus)[size_t(t)], e = m.skap.at(b.hus)[size_t(t)], k = Trenger(Kram(t), b); Krev(f >= k ? e >= k && e <= f : e >= f && e <= k, hvor + ": noen ga bort det de trenger, eller tok mer enn de trenger"); }
		Tilstand spilt = foer; for (const Bytte& b : m.sist) { --spilt.skap[b.hus][size_t(b.gir)]; ++spilt.skap[b.tilHus][size_t(b.gir)]; ++spilt.skap[b.hus][size_t(b.faar)]; --spilt.skap[b.tilHus][size_t(b.faar)]; Krev(b.hus != b.tilHus && Gyldig(spilt), hvor + ": listen har et bytte som ikke går an"); } Krev(spilt.skap == m.skap, hvor + ": listen stemmer ikke med det de fikk");
		bool ok = false; Krev(Kopi(m, ok) == m && ok, hvor + ": lagringen"); Tilstand a = Kopi(foer, ok); std::vector<Bod> snudd(boder.rbegin(), boder.rend()); Marked(a, snudd, dag); Krev(a == m, hvor + ": ulikt etter lasting eller med bodene i en annen rekkefølge");
		Krev(Marked(m, boder, dag + 1) == 0, hvor + ": markedet var ikke ferdig");
	}
	printf("  %d bytter på 1000 markeder\n", bytter); Krev(bytter > 5000, "nesten ingen byttet");
}

/** Slik er det tenkt: én med for mange krukker møter én med for mange lys. */
static void Eksempelet()
{
	Tilstand m; const Bod a{1, 7, 2, 0}, b{2, 8, 2, 0}, c{3, 9, 2, 0}; Sett(m, 1, int(Kram::Krukke), 4); Sett(m, 2, int(Kram::Lys), 3);
	Krev(Marked(m, {a, b, c}, 0) == 1 && m.sist[0] == Bytte{1, 7, 2, 8, Kram::Krukke, Kram::Lys} && m.skap.at(1)[size_t(Kram::Lys)] == 1 && !m.skap.count(3), "krukker mot lys"); // det tredje huset har ingenting å bytte med
	Krev(!Marked(m, {}, 5) && m.sist.empty() && !Marked(m, {a}, 6), "ingen å bytte med"); Mist(m, 1); Mist(m, 1); Krev(Gyldig(m) && !m.skap.count(1) && m.borte[size_t(Kram::Krukke)] == 3, "huset som ble borte"); Slit(m); Krev(Gyldig(m) && m.borte[size_t(Kram::Krukke)] == 4, "slitasjen");
	std::set<Kram> fag; for (int i = 0; i < 40; ++i) fag.insert(Fag(i)); Krev(int(fag.size()) == TING, "noe lages aldri"); for (int i = 0; i < 100; ++i) Lag(m, c, 1); Krev(Gyldig(m) && m.skap.at(3)[size_t(Fag(1))] == Trenger(Fag(1), c) + MER, "ingen grense for hvor mye de lager");
	for (int t = 0; t < TING; ++t) Krev(*Navn(Kram(t)) && Navn(Kram(t), true) != std::string(Navn(Kram(t))), "navnene");
	std::stringstream f; Skriv(f, m); const std::string s = f.str(); const Tilstand foer = m;
	for (const std::string& q : {std::string(), std::string("2 6 0 0"), std::string("1 7 0 0"), s.substr(0, s.size() / 2), "1 6 0 1 5 -1" + s, "1 6 0 1 5 1 0 0 0 0 0 " + std::string("0 0 0 0 0 0 0 0 0 0 0 0 0 ")}) { std::istringstream i(q); Krev(!Les(i, m) && m == foer, "en skadd lagring ble lest: " + q.substr(0, 20)); }
}

/** To år i en bygd med mange familier. Tingene følger regnskapet, og ved, stein og mat er som om markedet ikke fantes. */
static void Bygda()
{
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 16; ++i) g.NyFolk("F" + std::to_string(i), x, y);
	for (int k = 3; k < 40 && int(g.Alle(Slag::Hus).size()) < 10; ++k) for (int s = -k; s <= k && int(g.Alle(Slag::Hus).size()) < 10; s += 4) for (const int o : {-k, k}) if (g.KanBygge(Slag::Hus, x + s, y + o)) Juks::Sett(g, Slag::Hus, x + s, y + o);
	for (auto& [id, h] : g.hus) h.etasje = true; // fire senger, så familien ikke mister hjemmet og tingene når noen får barn
	std::vector<int> voksne; for (const Folk& f : g.folk) if (!f.barn) voksne.push_back(f.id); for (const int id : voksne) if (g.Finn(id)->partner < 0) Juks::FinnPartner(g, id);
	int markeder = 0, bytter = 0, meldt = 0, sist = 0, brukt = 0, byttet = 0; std::map<int, std::pair<int, int>> bod; // hvem som sto der sist
	for (int dag = 0; dag < 2 * person::AAR; ++dag)
	{
		Juks::Mat(g, 20); Juks::Ved(g, 5); const int d = g.Dag(); long long foer = 0; for (const long long n : g.marked.borte) foer += n;
		while (g.Dag() == d) { g.Tikk(); for (const auto& h : g.hendelser) meldt += h.slag == Hendelse::Nytt && h.tekst.rfind("Market day: ", 0) == 0; g.hendelser.clear(); }
		const std::string hvor = "dag " + std::to_string(g.Dag()); Krev(Gyldig(g.marked), hvor + ": regnskapet for tingene"); for (int v = 0; v < VARER; ++v) Krev(!Juks::Avvik(g, Vare(v)), hvor + ": regnskapet for varene");
		if (g.Markedsdag()) { ++markeder; bytter += int(g.marked.sist.size()); Krev(g.Tid() != Aarstid::Vinter && (!sist || g.Dag() - sist >= AARSDAGER) && g.marked.dag == g.Dag(), hvor + ": feil dag"); sist = g.Dag();
			for (const Bytte& b : g.marked.sist) for (const auto& [hus, hvem] : {std::pair(b.hus, b.hvem), std::pair(b.tilHus, b.tilHvem)}) { const auto f = bod.find(hus); if (const Folk* q = f == bod.end() || f->second.first != g.Markedsnr() - 1 ? nullptr : g.Finn(f->second.second); q && q->partner >= 0) { Krev(hvem != q->id, hvor + ": samme person i boden to ganger på rad, enda paret er to"); ++byttet; } }
			for (const Bytte& b : g.marked.sist) { bod[b.hus] = {g.Markedsnr(), b.hvem}; bod[b.tilHus] = {g.Markedsnr(), b.tilHvem}; } }
		long long etter = 0; for (const long long n : g.marked.borte) etter += n; brukt += etter > foer;
		Bygd k; const std::string s = g.Lagre(); Krev(k.Last(s) && k.Lagre() == s && k.marked == g.marked, hvor + ": lagringen"); if (dag % 5 == 0) g = k;
	}
	printf("  %d markeder med %d bytter, %d beskjeder, %d hus med ting\n", markeder, bytter, meldt, int(g.marked.skap.size())); Krev(markeder == 6 && bytter > 0 && meldt >= 4 && brukt == 2 && byttet > 0, "markedet kom ikke i gang, eller tingene slites ikke");
	const int hus = g.marked.skap.begin()->first; const auto t = g.ting.at(hus); Juks::Rydd(g, t.x, t.y); Krev(!g.marked.skap.count(hus) && Gyldig(g.marked), "et hus som er borte, har fortsatt ting");
	std::string s = g.Lagre(); Krev(s.find("DEL MARKED ") != std::string::npos, "mangler delen"); Bygd ny; ny.NyVerden(7919u); Krev(ny.Lagre().find("DEL MARKED ") == std::string::npos, "en ny bygd har noe å lagre");
}

/** Ett marked hver vår, sommer og høst, uansett hvor lang vinteren er. Numrene følger på hverandre, så alle voksne i et hus får sin tur i boden. */
static void Dagene()
{
	for (int v = 0; v < 3; ++v)
	{
		Bygd g; g.NyVerden(7919u); g.vanskelighet = Vanskelighet(v); std::vector<int> naar; int nr = 0;
		for (int d = 1; d <= 8 * person::AAR; ++d) { g.tikk = (d - 1) * DOGN; if (!g.Markedsdag()) continue; Krev(g.Markedsnr() == nr && int(g.Tid()) == nr % 3 && g.Aar() == nr / 3 + 1, "marked nummer " + std::to_string(nr) + " er på feil dag, vanskelighet " + std::to_string(v)); ++nr; naar.push_back(d); }
		Krev(nr == 24, "ikke tre markeder i året, vanskelighet " + std::to_string(v)); Krev(naar.size() > 2 && naar[0] == 2 && naar[1] == 5 && naar[2] == (v == 2 ? 7 : 8), "feil markedsdager det første året, vanskelighet " + std::to_string(v));
	}
}

/** Markedet gjør at folk blir kjent, og ingenting annet: uten bytter går spillet helt likt. */
static void Balansen()
{
	Bygd a, b; a.NyVerden(15838u); b.NyVerden(15838u); Provespiller p, q; int likt = 0;
	for (int t = 0; t < person::AAR * DOGN; ++t) { p.Tikk(a, 100); q.Tikk(b, 100); a.Tikk(); b.Tikk(); a.hendelser.clear(); b.hendelser.clear(); b.marked = {}; if (!a.marked.sist.empty()) break; if (t % DOGN == 700) { Bygd c; Krev(c.Last(a.Lagre()), "kan ikke lastes"); c.marked = {}; Krev(c.Lagre() == b.Lagre(), "å lage ting endret noe annet"); ++likt; } }
	Krev(likt > 0, "ingen dager ble sammenlignet");
}

int main() { Tilfeldige(); Eksempelet(); Dagene(); Bygda(); Balansen(); printf("MARKED: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
