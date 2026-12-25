// Folk samler seg når noe har skjedd: først reglene alene, så begravelser og markedsdager i en bygd.
//   g++ -std=c++20 -O2 -pthread Tester/samling_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/samling && /tmp/samling
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <set>
#include <sstream>
#include <string>
using namespace gard; using samling::Samling; using samling::Tilstand;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static bool Likt(const Bygd& g) { Bygd k; const std::string s = g.Lagre(); return k.Last(s) && k.Lagre() == s && k.samlinger == g.samlinger; }

static void Reglene()
{
	Tilstand t; t.sett = 2; t.liste = {{samling::Slag::Begravelse, 10, 12, {3}, {1, 5, 9}, true}, {samling::Slag::Marked, 20, 20, {}, {1, 2}, false}};
	for (int k = 0; k <= 100; ++k) { int paa = 0, alle = 0; for (int s = 0; s < int(samling::Slag::Antall); ++s) { const bool naa = samling::Naa(samling::Slag(s), k); alle += naa; paa += naa && std::any_of(t.liste.begin(), t.liste.end(), [&](const Samling& q) { return int(q.slag) == s; }); } Krev(alle <= 1, "to samlinger på samme tid"); const Samling* a = samling::Finn(t, 1, k); Krev((a != nullptr) == (paa == 1) && !samling::Finn(t, 4, k), "feil person på samlingen"); }
	const Samling& s = t.liste[0]; Krev(!samling::Inne(s, 10, 12) && samling::Inne(s, 11, 12) && samling::Inne(s, 14, 8) && !samling::Inne(s, 15, 12), "hvor man står");
	std::stringstream f; samling::Skriv(f, t); const std::string alt = f.str(); Tilstand n; Krev(samling::Les(f, n) && n == t, "lagringen");
	{ std::istringstream i("1 2 1 0 1 1 0 1 3 2 5 6 1 0 "); Tilstand m; Krev(samling::Les(i, m) && m.liste.size() == 1, "en hel begravelse ble avvist"); }
	for (const std::string& q : {std::string(), std::string("2 0 0 "), std::string("1 2 3 "), alt.substr(0, alt.size() / 2), std::string("1 2 1 7 1 1 0 0 0 "), std::string("1 2 1 0 1 1 0 1 3 2 5 5 "), std::string("1 2 2 0 1 1 0 1 3 0 0 1 1 0 1 3 0 "), std::string("1 2 1 0 1 1 0 0 1 5 ") /* en begravelse uten den døde */}) { std::istringstream i(q); Krev(!samling::Les(i, n) && n == t, "en skadd lagring ble lest: " + q); }
}

static int Hus(Bygd& g, int n)
{
	const int x = g.folk[0].x, y = g.folk[0].y; int satt = 0;
	for (int k = 3; k < 40 && satt < n; ++k) for (int s = -k; s <= k && satt < n; s += 4) for (const int o : {-k, k}) if (satt < n && g.KanBygge(Slag::Hus, x + s, y + o)) { Juks::Sett(g, Slag::Hus, x + s, y + o); ++satt; }
	return satt;
}

/** Spiller en dag og teller hvem som var på hver samling. */
struct Dagen { std::set<int> farvel, marked; int meldt = 0, prater = 0, klokker = 0, handler = 0; bool stille = false; std::string tekst; };
static Dagen Spill(Bygd& g, bool mat, const std::string& hvor)
{
	klang::Lytter l; std::vector<klang::Lytter::Hendelse> h2; double kx = g.folk[0].x, ky = g.folk[0].y, tid = 0;
	Dagen ut; const int d = g.Dag(); std::map<std::pair<int, int>, int> trangt; if (mat) { Juks::Mat(g, 20); Juks::Ved(g, 5); }
	while (g.Dag() == d)
	{
		g.Tikk(); std::set<std::pair<int, int>> ruter; h2.clear(); for (const Samling& s : g.samlinger.liste) if (s.slag == samling::Slag::Begravelse) { kx = s.x; ky = s.y; } /* kameraet står ved graven, som kan ligge et stykke fra bålet */ l.Folg(g, kx, ky, 0.1, tid += 0.1, h2); for (const auto& e : h2) { ut.klokker += e.lyd == klang::Effekt::Sorgklokke; ut.handler += e.lyd == klang::Effekt::Handel; Krev(e.styrke > 0 && e.styrke <= 1.5f, "rar styrke på en lyd"); } ut.stille |= l.Avskjed() > 0.3f;
		for (const Folk& f : g.folk) if (const Samling* s = g.Samlingen(f))
		{
			const bool farvel = s->slag == samling::Slag::Begravelse; (farvel ? ut.farvel : ut.marked).insert(f.id); ut.prater += f.fritid == Fritid::Prat;
			Krev(!g.Natt() && (g.Gjoremaal(f) == (farvel ? "Saying goodbye" : "At the market")), hvor + ": feil tekst eller tid"); if (!f.steg && !ruter.insert({f.tx, f.ty}).second) Krev(++trangt[{f.tx, f.ty}] <= 10, hvor + ": to blir stående på samme rute"); /* den som kom sist, flytter seg neste gang hen velger */ if (farvel) for (const auto& gr : g.graver) Krev(gr.x != f.tx || gr.y != f.ty, hvor + ": noen står på graven");
		}
		for (const auto& h : g.hendelser) if (h.slag == Hendelse::Nytt && h.tekst.rfind("People gather", 0) == 0) { ++ut.meldt; ut.tekst = h.tekst; } g.hendelser.clear();
		if (g.tikk % 1500 == 700) Krev(Likt(g), hvor + ": lagringen");
	}
	return ut;
}

/** Partneren, barnet og vennen kommer. Bekjente og en uvenn blir hjemme, og neste dag er alt som før. */
static void Begravelsen()
{
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 5; ++i) g.NyFolk("F" + std::to_string(i), x, y); Hus(g, 4); Spill(g, true, "før");
	std::vector<int> v; int a = -1, b = -1; for (const Folk& f : g.folk) if (!f.barn) v.push_back(f.id); for (const int id : v) { a = id; if ((b = Juks::FinnPartner(g, a)) >= 0) break; } Krev(b >= 0, "ingen ble et par"); const int barn = Juks::NyttBarn(g, a, x, y);
	std::vector<int> andre; for (const int id : v) if (id != a && id != b) andre.push_back(id); Krev(andre.size() >= 3, "for få folk"); const std::string navn = g.Finn(a)->navn;
	for (Folk& f : g.folk) { f.person.kjente.erase(a); if (f.id == andre[0]) { f.person.kjente[a].nivaa = person::Forhold::Venn; f.person.kjente[a].tall = 60; } if (f.id == andre[1]) { f.person.kjente[a].nivaa = person::Forhold::Uvenn; f.person.kjente[a].tall = -60; } }
	Krev(Juks::Do(g, a, person::Dodsfall::Alder), "døde ikke"); const Dagen naa = Spill(g, true, "dødsdagen"); Krev(naa.farvel.empty() && !naa.meldt, "begravelse før neste dag"); // de som dør om dagen, begraves dagen etter
	Krev(g.samlinger.liste.size() >= 1 && g.samlinger.liste[0].hvem == std::vector<int>{a} && g.samlinger.sett == 1, "ingen begravelse"); std::vector<int> skal{b, barn, andre[0]}; std::sort(skal.begin(), skal.end()); Krev(g.samlinger.liste[0].kommer == skal, "feil folk skal komme");
	const Dagen d = Spill(g, true, "begravelsen"); Krev(d.farvel == std::set<int>(skal.begin(), skal.end()), "ikke alle kom: " + std::to_string(d.farvel.size())); Krev(d.klokker == 1 && d.stille && !d.handler, "klokken og musikken ved graven"); Krev(d.meldt == 1 && d.tekst == "People gather at the grave to say goodbye to " + navn, "beskjeden: " + d.tekst);
	const Dagen e = Spill(g, true, "dagen etter"); Krev(e.farvel.empty() && !e.meldt && !e.klokker && !e.stille, "begravelsen varte for lenge");
	// i en eldre lagring er delen borte, og gamle graver får ingen begravelse
	g.samlinger = {}; Krev(g.Lagre().find("DEL SAMLING ") == std::string::npos, "lagrer noe den ikke har"); Spill(g, true, "eldre"); Krev(g.samlinger.sett == 1 && (g.samlinger.liste.empty() || g.samlinger.liste[0].slag == samling::Slag::Marked), "en gammel grav fikk en begravelse");
	// er det nesten tomt for mat, går de som skaffer den, på arbeid
	Folk f; f.jobb = Jobb::Fiske; Bygd t; t.NyVerden(7919u); Juks::Mat(t, 20); Krev(!t.Haster(f), "haster med full bod"); for (auto& [id, q] : t.ting) for (const Vare m : {FISK, KAAL, BAER}) { t.brukt[m] += q.varer[m]; q.varer[m] = 0; } Krev(t.Haster(f), "tom bod haster ikke"); f.jobb = Jobb::Bygg; Krev(!t.Haster(f), "en byggmester skaffer ikke mat");
}

/** Et skjult drap: familien tar avskjed når graven er funnet, ikke når det skjedde. */
static void Funnet()
{
	for (int fro = 1; fro <= 3; ++fro)
	{
		Bygd g; g.NyVerden(7919u * uint32_t(fro)); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 8; ++i) g.NyFolk("F" + std::to_string(i), x, y); Hus(g, 4); Spill(g, true, "før");
		std::vector<int> v; for (const Folk& f : g.folk) if (!f.barn) v.push_back(f.id); int a = -1, b = -1; for (const int id : v) { a = id; if ((b = Juks::FinnPartner(g, a)) >= 0) break; } int c = -1; for (const int id : v) if (id != a && id != b) c = id;
		const std::string hvor = "skjult drap " + std::to_string(fro); Krev(b >= 0 && c >= 0 && Juks::Drep(g, c, a, Juks::Drap::Skjult) && !g.Finn(a) && g.graver.empty(), hvor + ": drapet"); int funnet = 0, tok = 0;
		for (int i = 0; i < 40 && !funnet; ++i) { const Dagen d = Spill(g, true, hvor); if (g.graver.empty()) Krev(d.farvel.empty() && !d.meldt, hvor + ": begravelse før noen vet det"); else { funnet = g.Dag(); Krev(g.graver[0].dag < funnet, hvor + ": graven har feil dag"); } }
		Krev(funnet > 0, hvor + ": aldri funnet"); for (int i = 0; i < 2; ++i) { const Dagen d = Spill(g, true, hvor); tok += d.meldt; if (d.meldt) Krev(d.farvel.count(b) && d.klokker == 1, hvor + ": partneren kom ikke"); } Krev(tok == 1, hvor + ": " + std::to_string(tok) + " begravelser");
	}
}

/** Husstandene som bytter, møtes ved bålet på markedsdagen og snakker sammen. */
static void Markedet()
{
	{ // bodene står der det er ledig, bare mens markedet varer, og den som selger, står bak sitt eget bord
		Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 16; ++i) g.NyFolk("F" + std::to_string(i), x, y); Hus(g, 10); std::vector<int> v; for (const Folk& f : g.folk) if (!f.barn) v.push_back(f.id); for (const int id : v) if (g.Finn(id)->partner < 0) Juks::FinnPartner(g, id);
		int markeder = 0, selger = 0; for (int i = 0; i < person::AAR * DOGN; ++i)
		{
			g.Tikk(); if (i % DOGN == 0) Juks::Mat(g, 20); if (i % 20) continue; const auto b = g.Boder(); const int kl = g.Klokke(); Krev(b.empty() || (g.Markedsdag() && kl >= 18 && kl < 50 && b.size() <= g.Selgere().size()), "boder på feil tid"); if (kl == 35 && !b.empty()) ++markeder;
			for (const auto& u : b) { for (int d = -1; d <= 1; ++d) Krev(g.Fri(u.x + d, u.y) && !g.Paa(u.x + d, u.y), "en bod står oppå noe"); if (kl >= 35 && kl < 45) for (const Folk& f : g.folk) { if (f.id == u.hvem && f.tx == u.x && f.ty == u.y - 1) ++selger; if (g.Samlingen(f)) Krev(!(f.ty == u.y && std::abs(f.tx - u.x) <= 1), "noen står i en bod"); } }
			if (!b.empty() && kl == 35) { Bygd k; Krev(k.Last(g.Lagre()) && k.Boder().size() == b.size() && k.Boder()[0].x == b[0].x && k.Boder()[0].en == b[0].en, "bodene er ikke de samme etter lasting"); }
		}
		printf("  bodene ble sett %d ganger, og noen solgte %d ganger\n", markeder, selger); Krev(markeder > 0 && selger > 0, "ingen boder, eller ingen som selger");
	}
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 16; ++i) g.NyFolk("F" + std::to_string(i), x, y); Hus(g, 10);
	std::vector<int> v; for (const Folk& f : g.folk) if (!f.barn) v.push_back(f.id); for (const int id : v) if (g.Finn(id)->partner < 0) Juks::FinnPartner(g, id);
	int dager = 0, kom = 0, skulle = 0, prater = 0, handler = 0;
	for (int dag = 0; dag < person::AAR + 3; ++dag) { const Tilstand t = g.samlinger; const Dagen d = Spill(g, true, "marked, dag " + std::to_string(g.Dag())); prater += d.prater; const Samling* s = nullptr; int farvel = 0; for (const auto& q : t.liste) { if (q.slag == samling::Slag::Marked) s = &q; farvel += q.slag == samling::Slag::Begravelse; } Krev(s || d.marked.empty(), "marked på feil dag"); handler += d.handler; Krev((d.handler > 0) == !d.marked.empty() && d.klokker == farvel, "lydene på markedet"); /* dør noen av alder i løpet av året, skal klokken slå én gang den dagen, og ellers aldri */ if (s) { ++dager; skulle += int(s->kommer.size()); kom += int(d.marked.size()); } }
	printf("  %d markedsdager: %d av %d kom, de pratet i %d tikk, og %d lyder av varer\n", dager, kom, skulle, prater, handler); Krev(dager >= 2 && kom * 4 >= skulle * 3 && prater > 0, "for få kom til markedet");
}

int main() { Reglene(); Begravelsen(); Funnet(); Markedet(); printf("SAMLING: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
