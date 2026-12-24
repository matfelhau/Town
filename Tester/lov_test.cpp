// Prøver lovene: hvem som mener hva og hvorfor, når en lov tas opp, hvem som avgjør, følgene, og en by som går i tretti år uten spiller.
// g++ -std=c++20 -O2 Tester/lov_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/lov && /tmp/lov
#include "../Source/Gardsspill/Kjerne/Lov.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::lov; using avgjorelse::Bestemmer; using avgjorelse::Utfall; using holdning::Slag; using person::Akse; using person::Person;
using Hukommelse = minner::Slag; using minner::Naer;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static uint32_t fro = 1; static uint32_t Slump(uint32_t n) { fro = fro * 1664525u + 1013904223u; return ((fro ^ (fro >> 13)) >> 4) % n; }
constexpr int BY = 3, VOKSEN = 24, GAMMEL = 84;

struct Bygda
{
	std::map<int, std::unique_ptr<Person>> p; std::vector<Borger> v; minner::Minnebok m; Lovbok b; Vedtakene lover; Sted s; Styret st; int neste = 1, dag = 1;
	explicit Bygda(int n, uint32_t f = 1) { fro = f * 7919u; s.byen = {8, 4, 0, 0}; for (int i = 0; i < n; ++i) Ny(36 + int(Slump(40))); }
	int Ny(int alder, int mor = -1, int far = -1)
	{
		const int id = neste++; auto q = std::make_unique<Person>(); q->saer = Slump(1u << 27) + 1; for (int k = 0; k < 2; ++k) q->trekk[Slump(person::AKSER)] = Slump(2) ? 1 : -1; if (Slump(8) == 0) q->saertrekk = person::Saer::Gavmild;
		Borger f; f.v.id = id; f.v.hvem = q.get(); f.alder = alder; f.mor = mor; f.far = far; f.v.gammel = alder >= GAMMEL; f.v.samme = Slump(20) == 0; p[id] = std::move(q); v.push_back(f); return id;
	}
	Borger& F(int id) { return *std::find_if(v.begin(), v.end(), [&](const Borger& f) { return f.v.id == id; }); }
	std::vector<int> Alle() const { std::vector<int> l; for (const Borger& f : v) l.push_back(f.v.id); return l; }
	int Hendt(Hukommelse slag, bool utenfra, const std::vector<int>& rammet, const std::vector<int>& familie = {}) { minner::Hendelse h; h.slag = slag; h.dag = dag; if (utenfra) h.av.by = BY; std::vector<minner::Vitne> l; for (int i : rammet) l.push_back({i, minner::Kilde::Rammet, Naer::Selv, false, false, {}, 100}); for (int i : familie) l.push_back({i, minner::Kilde::Hoerte, Naer::Familie, false, false, {}, 100}); return minner::Skjedde(m, h, l); }
	std::vector<lov::Hendelse> Morgen() { ++dag; minner::NyMorgen(m, Alle(), [](int, const minner::Hendelse&) { return Naer::Andre; }, dag); if (st.folket) st.hvem = Alle(); return NyMorgen(b, lover, v, m, s, st, dag); }
	void Fram(int n) { while (n--) Morgen(); }
	Utfall Om(Lov l) const { return Stemning(b, lover, v, m, s, l, dag); }
	void Syn(int id, Slag k, int tall) { b.syn[id].naa[int(k)] = b.syn[id].utgang[int(k)] = tall; }
	void AlleMener(Slag k, int tall) { for (const Borger& f : v) Syn(f.v.id, k, tall); }
};
static std::string Alt(const Bygda& g) { std::ostringstream o; Skriv(o, g.b); avgjorelse::Skriv(o, g.lover); return o.str(); }

static void Meningene()
{
	{ // i en ny by er det som før, og ingen er enige om alt
		Bygda g(60); g.Fram(1); for (int k = 0; k < LOVER; ++k) KREV(Gjelder(g.lover, Lov(k)) == 0, "som før til noen bestemmer noe"); int ulike = 0; for (int k = 0; k < LOVER; ++k) { const Utfall u = g.Om(Lov(k)); ulike += *std::max_element(u.stemmer, u.stemmer + avgjorelse::VALG) < 57; KREV(int(u.svar.size()) == 60, "alle svarer"); } KREV(ulike == LOVER, "i hver lov er det noen som er uenige");
		const Utfall e = g.Om(Lov::Ekteskap); for (size_t i = 0; i < e.svar.size(); ++i) if (g.v[i].v.samme) KREV(e.svar[i].valg == GIFTE_ALLE && e.svar[i].grunn == Grunn::Kjaerlighet, "ingen stemmer mot sitt eget ekteskap");
	}
	{ // hver holdning trekker i sin lov, og grunnen kan vises
		Bygda g(40); g.Fram(1); g.AlleMener(Slag::Straff, 80); const int streng = g.Om(Lov::Drap).stemmer[DRAP_DOED]; g.AlleMener(Slag::Straff, -80); const Utfall mild = g.Om(Lov::Drap); KREV(streng > 30 && mild.stemmer[DRAP_HVER_SAK] == 40 && mild.svar[0].grunn == Grunn::Dommeren, "straff: " + std::to_string(streng));
		g.AlleMener(Slag::Straff, 30); KREV(g.Om(Lov::Drap).stemmer[DRAP_FORVIST] > 20, "straff: midt imellom"); g.AlleMener(Slag::Fremmede, -60); const Utfall aapen = g.Om(Lov::Krig); g.AlleMener(Slag::Fremmede, 90); KREV(aapen.stemmer[KRIG_FRIVILLIGE] == 40 && g.Om(Lov::Krig).stemmer[KRIG_ALLE] > 25, "krig");
		g.AlleMener(Slag::Skikk, -40); KREV(g.Om(Lov::Ekteskap).stemmer[0] == 40, "ekteskap: nye skikker"); g.AlleMener(Slag::Skikk, 70); KREV(g.Om(Lov::Ekteskap).stemmer[1] > 30, "ekteskap: gamle skikker"); g.AlleMener(Slag::Deling, 70); KREV(g.Om(Lov::Mat).stemmer[MAT_SOM_FOER] > 30, "mat: hver for seg"); g.AlleMener(Slag::Deling, -70); KREV(g.Om(Lov::Mat).stemmer[MAT_HALV] > 30, "mat: likt til alle");
		for (Borger& f : g.v) f.v.barn = true; g.AlleMener(Slag::Deling, 0); const Utfall u = g.Om(Lov::Mat); KREV(u.stemmer[MAT_BARNA] > 30, "mat: foreldre vil at barna spiser først");
	}
	{ // den som er nær noen det gjelder, stemmer etter det, uansett hva hen mente før
		Bygda g(20); g.Fram(1); g.AlleMener(Slag::Skikk, 55); g.AlleMener(Slag::Straff, 90); Borger& f = g.F(4); f.v.samme = false; f.v.naerSamme = true; f.v.naerDrapsmann = true; KREV(g.Om(Lov::Ekteskap).svar[3].valg == 0 && g.Om(Lov::Ekteskap).svar[3].grunn == Grunn::Naer_noen, "nær noen: ekteskap"); KREV(g.Om(Lov::Drap).svar[3].valg == DRAP_HVER_SAK, "nær noen: drap");
	}
	{ // den som er usikker, ser til en god venn som har bestemt seg
		Bygda g(2); g.Fram(1); const auto finn = [&] { for (int s = -90; s <= 90; s += 2) { g.Syn(1, Slag::Skikk, s); g.F(1).v.samme = g.F(2).v.samme = false; const auto q = g.Om(Lov::Ekteskap).svar[0]; if (q.valg == 0 && q.poeng < 5) return true;  } return false; }; g.Syn(2, Slag::Skikk, 95); g.F(1).v.samme = g.F(2).v.samme = false; KREV(finn(), "fant ingen usikker"); auto& k = g.p[1]->kjente[2]; k.nivaa = person::Forhold::NaerVenn; k.tall = 90;
		const auto q = g.Om(Lov::Ekteskap).svar[0]; KREV(q.valg == 1 && q.grunn == Grunn::En_venn, "usikker: følger vennen"); g.Syn(1, Slag::Skikk, -90); KREV(g.Om(Lov::Ekteskap).svar[0].valg == 0, "den som er sikker, gjør ikke det");
	}
}

static void Holdningene()
{
	Bygda g(60); g.Fram(2); const auto snitt = [&](Slag k) { int n = 0; for (const auto& [id, s] : g.b.syn) n += s.Mener(k); return n / int(g.b.syn.size()); }; const int foer = snitt(Slag::Fremmede), deling = snitt(Slag::Deling), eget = g.b.syn[5].Mener(Slag::Fremmede);
	g.Hendt(Hukommelse::Angrep, true, {5}); g.Fram(1); const int en = g.b.syn[5].Mener(Slag::Fremmede); g.Fram(2); KREV(snitt(Slag::Fremmede) > foer + 5, "et angrep gjør folk redde"); KREV(en - eget > snitt(Slag::Fremmede) - foer, "mest den det gikk ut over"); KREV(snitt(Slag::Deling) == deling, "og ingenting annet");
	const int topp = snitt(Slag::Fremmede); g.Fram(5 * person::AAR); KREV(snitt(Slag::Fremmede) < topp - 3 && snitt(Slag::Fremmede) > foer, "det blekner over noen år"); g.Hendt(Hukommelse::Sultevinter, false, g.Alle()); g.Fram(2); KREV(snitt(Slag::Deling) < deling - 15, "sult gjør at folk vil dele");
	{ // et angrep er ikke skylden til dem som bor her. Et drap fra en av våre gjør ingen redde for fremmede
		Bygda q(10); q.Fram(2); const int a = q.b.syn[3].Mener(Slag::Fremmede), b = q.b.syn[3].Mener(Slag::Straff); minner::Hendelse h; h.slag = Hukommelse::Drap; h.dag = q.dag; h.av.id = 7; minner::Skjedde(q.m, h, {}); q.Fram(3); KREV(q.b.syn[3].Mener(Slag::Fremmede) == a && q.b.syn[3].Mener(Slag::Straff) > b, "drap i byen"); 
		const int c = q.b.syn[3].Mener(Slag::Straff); q.Hendt(Hukommelse::Frikjent, false, {3}); q.Fram(3); KREV(q.b.syn[3].Mener(Slag::Straff) < c - 10, "en uskyldig dømt snur det");
	}
	{ // unge endrer seg lett, gamle sakte. Et barn arver litt og tar med seg barndommen
		Person p; p.saer = 77; const holdning::Syn s = holdning::Start(p, 1); minner::Hendelse h; h.slag = Hukommelse::Angrep; h.av.by = BY; minner::Minne m; m.styrke = 80; m.tror = h.av; const auto med = [&](int alder, bool gammel) { holdning::Syn q = s; holdning::Merk(q, h, m, alder, gammel); return q.Mener(Slag::Fremmede) - s.Mener(Slag::Fremmede); }; KREV(med(25, false) > med(70, false) && med(70, false) > med(90, true) && med(90, true) > 0, "alder");
		holdning::Syn mor, far; for (int k = 0; k < holdning::SLAG; ++k) mor.naa[k] = far.naa[k] = 90; int sum = 0, uten = 0; for (int i = 0; i < 400; ++i) { p.saer = uint32_t(i) * 7919u + 1; sum += holdning::Start(p, i, &mor, &far).naa[1]; uten += holdning::Start(p, i).naa[1]; } KREV(sum / 400 > 22 && sum / 400 < 38 && std::abs(uten / 400) < 6, "arv: " + std::to_string(sum / 400));
		int delt = 0, rik = 0; for (int k = 0; k < 30; ++k) for (const bool sult : {false, true}) { Bygda q(2, uint32_t(k + 1)); q.Fram(1); q.AlleMener(Slag::Deling, 70); if (sult) { minner::Hendelse n; n.slag = Hukommelse::Sultevinter; n.dag = q.dag; minner::Skjedde(q.m, n, {{q.neste, minner::Kilde::Rammet, Naer::Selv, true, false, {}, 100}}); } q.Fram(2); const int b = q.Ny(VOKSEN, 1, 2); q.Fram(1); (sult ? delt : rik) += q.b.syn[b].Mener(Slag::Deling); } KREV(delt / 30 < rik / 30 - 20, "et barn fra sulteårene vil dele");
	}
}

static void Avstemning()
{
	{ // folket: flertallet må ville det noen dager, så tar den som er sikrest det opp, og det stemmes to dager etter
		Bygda g(21); g.Fram(1); g.AlleMener(Slag::Deling, -85); int tatt = 0, stemt = 0; lov::Hendelse opp, ja; for (int i = 0; i < 12; ++i) for (const auto& h : g.Morgen()) if (h.lov == Lov::Mat) { if (h.slag == lov::Hendelse::Tatt_opp) { tatt = g.dag; opp = h; KREV(Gjelder(g.lover, Lov::Mat) == 0, "ingenting er bestemt ennå"); } else if (h.slag == lov::Hendelse::Vedtatt) { stemt = g.dag; ja = h; } }
		KREV(tatt >= VENT && stemt == tatt + FRIST && ja.av == opp.av && opp.av > 0 && ja.valg == MAT_HALV && Gjelder(g.lover, Lov::Mat) == MAT_HALV && Porsjonen(g.lover) == rasjon::Porsjon::Halv, "loven ble ikke vedtatt"); KREV(ja.utfall.stemmer[MAT_HALV] * 2 > 21 && int(ja.utfall.svar.size()) == 21 && g.lover.regler.at(int(Regel::Porsjon)).med == ja.utfall.stemmer[MAT_HALV], "stemmene");
		KREV(Tekst(opp, "Una") == "Una wants a new law on food: Half portions for all" && Tekst(ja, "").rfind("New law, ", 0) == 0 && Tekst(g.lover, Lov::Mat) == "Half portions for all", Tekst(opp, "Una"));
		g.AlleMener(Slag::Deling, 95); const int fra = g.dag; int igjen = 0; while (!igjen && g.dag < fra + 40) for (const auto& h : g.Morgen()) if (h.lov == Lov::Mat && h.slag == lov::Hendelse::Tatt_opp) igjen = g.dag; KREV(igjen >= stemt + FRED, "en lov får stå i et år");
	}
	{ // det som stemmes over, er forslaget mot loven. Spilleren kan tape, og kan ikke prøve igjen før et år er gått
		Bygda g(15); g.Fram(1); g.AlleMener(Slag::Fremmede, -60); KREV(!KanForeslaa(g.b, g.lover, Lov::Krig, KRIG_FRIVILLIGE, g.s, g.dag) && !KanForeslaa(g.b, g.lover, Lov::Krig, 3, g.s, g.dag), "det som gjelder, og det som ikke finnes"); KREV(Foreslaa(g.b, g.lover, Lov::Krig, KRIG_ALLE, g.s, g.dag) && !Foreslaa(g.b, g.lover, Lov::Mat, MAT_HALV, g.s, g.dag), "én sak om gangen");
		std::vector<lov::Hendelse> l; g.Fram(FRIST - 1); const Utfall vist = Stem(g.b, g.lover, g.v, g.m, g.s, g.st, g.dag + 1); l = g.Morgen(); KREV(l.size() == 1 && l[0].slag == lov::Hendelse::Avslaatt && l[0].av == -1 && l[0].utfall.stemmer[KRIG_ALLE] == vist.stemmer[KRIG_ALLE] && Gjelder(g.lover, Lov::Krig) == 0, "spilleren skal kunne tape, og det som vises, er det som skjer"); KREV(!Foreslaa(g.b, g.lover, Lov::Krig, KRIG_ALLE, g.s, g.dag + FRED - 1) && Foreslaa(g.b, g.lover, Lov::Krig, KRIG_ALLE, g.s, g.dag + FRED), "et år");
	}
	{ // straffen for drap venter på dommeren
		Bygda g(15); g.Fram(1); g.AlleMener(Slag::Straff, 95); g.Fram(20); KREV(Gjelder(g.lover, Lov::Drap) == 0 && !Foreslaa(g.b, g.lover, Lov::Drap, DRAP_DOED, g.s, g.dag), "uten dommer"); for (const Misnoye& q : Misfornoyde(g.b, g.lover, g.v, g.m, g.s, g.dag)) KREV(q.lov != Lov::Drap || !q.tall, "og ingen er sinte for det"); g.s.dommer = true; g.Fram(10); KREV(Gjelder(g.lover, Lov::Drap) == DRAP_DOED && Drapsfare(g.lover) < 100, "med dommer");
	}
	{ // en konge bestemmer alene, også mot alle andre. Da vokser misnøyen i stedet
		Bygda g(20); g.Fram(1); g.AlleMener(Slag::Deling, -85); g.Syn(1, Slag::Deling, 90); g.v[0].v.barn = false; g.st = {Bestemmer::Alle, {1}, false}; g.Fram(40); KREV(Gjelder(g.lover, Lov::Mat) == 0 && g.b.saker.empty(), "folket får ikke stemme"); int sinte = 0; for (const Misnoye& q : Misfornoyde(g.b, g.lover, g.v, g.m, g.s, g.dag)) { sinte += q.tall > 0 && q.lov == Lov::Mat; KREV(q.tall >= 0 && q.tall <= 100, "misnøye"); if (q.id == 1) KREV(q.lov != Lov::Mat || !q.tall, "kongen er fornøyd med sin egen lov"); } KREV(sinte > 14, "misnøye: " + std::to_string(sinte));
		Bygda k(20); k.Fram(1); k.AlleMener(Slag::Deling, 80); k.Syn(1, Slag::Deling, -90); k.st = {Bestemmer::Alle, {1}, false}; int alene = 0; for (int i = 0; i < 10; ++i) for (const auto& h : k.Morgen()) alene += h.slag == lov::Hendelse::Bestemt && h.lov == Lov::Mat && h.av == 1; KREV(alene == 1 && Gjelder(k.lover, Lov::Mat) == MAT_HALV, "kongen endrer loven alene"); KREV(k.lover.regler.at(int(Regel::Porsjon)).med == 0, "og ingen stemte");
		k.st.hvem = {99}; k.Fram(30); KREV(Gjelder(k.lover, Lov::Mat) == MAT_HALV, "er lederen borte, blir loven stående");
	}
	{ // hviske: bare til én som er usikker, én gang for hver sak, og det kan vippe avstemningen
		int vippet = 0, hvisket = 0; for (uint32_t f = 1; f <= 60; ++f)
		{
			Bygda g(9, f); g.Fram(1); if (!Foreslaa(g.b, g.lover, Lov::Ekteskap, 1, g.s, g.dag)) { KREV(false, "forslag"); continue; } g.st.hvem = g.Alle(); const Utfall u = Stem(g.b, g.lover, g.v, g.m, g.s, g.st, g.dag); int usikker = -1, sikker = -1; for (const auto& a : u.svar) (Usikker(a) ? usikker : sikker) = a.id;
			if (sikker >= 0) KREV(!Hvisk(g.b, g.lover, g.v, g.m, g.s, g.st, sikker, 1, g.dag), "den som er sikker, hører ikke"); if (usikker < 0) continue; const int annet = std::find_if(u.svar.begin(), u.svar.end(), [&](const auto& a) { return a.id == usikker; })->valg ? 0 : 1; KREV(Hvisk(g.b, g.lover, g.v, g.m, g.s, g.st, usikker, annet, g.dag) && !Hvisk(g.b, g.lover, g.v, g.m, g.s, g.st, usikker, annet, g.dag), "én gang"); ++hvisket; const Utfall n = Stem(g.b, g.lover, g.v, g.m, g.s, g.st, g.dag); vippet += n.stemmer[annet] == u.stemmer[annet] + 1;
		}
		KREV(hvisket > 10 && vippet * 10 >= hvisket * 9, "hviske: " + std::to_string(vippet) + " av " + std::to_string(hvisket));
	}
	{ Bygda g(0); g.st.hvem.clear(); g.Fram(20); KREV(Foreslaa(g.b, g.lover, Lov::Mat, 1, g.s, g.dag), "tom by"); g.Fram(5); KREV(Gjelder(g.lover, Lov::Mat) == 0 && g.b.saker.empty(), "ingen å spørre"); }
}

static void Folgene()
{
	Vedtakene v; const std::vector<Mann> l = {{1, 10, 5, false, false}, {2, 10, 9, false, false}, {3, 11, 1, false, true}, {4, 11, 9, false, false}, {5, 12, 9, true, false}, {6, -1, 1, false, false}, {7, 13, 1, true, true}};
	KREV(Innkalt(v, l) == (std::vector<int>{3, 7}), "bare de som vil"); avgjorelse::Vedta(v, Regel::Krig, KRIG_HJEM, 1); KREV(Innkalt(v, l) == (std::vector<int>{2, 3, 6, 7}), "én fra hvert hjem, og ingen gamle mot sin vilje"); avgjorelse::Vedta(v, Regel::Krig, KRIG_ALLE, 1); KREV(Innkalt(v, l) == (std::vector<int>{1, 2, 3, 4, 6, 7}), "alle voksne"); 
	KREV(KanGifte(v, true, true) && KanGifte(v, true, false), "to voksne"); avgjorelse::Vedta(v, Regel::Ekteskap, GIFTE_MANN_OG_KVINNE, 1); KREV(!KanGifte(v, true, true) && !KanGifte(v, false, false) && KanGifte(v, false, true), "bare mann og kvinne"); avgjorelse::Vedta(v, Regel::Ekteskap, 9, 1); KREV(Gjelder(v, Lov::Ekteskap) == 0, "et valg som ikke finnes");
	int sist = 101; for (int k = 0; k < 3; ++k) { avgjorelse::Vedta(v, Regel::Drap, k, 1); KREV(Drapsfare(v) < sist && Drapsfare(v) > 0, "strengere skremmer flere"); sist = Drapsfare(v); }
	for (int k = 0; k < LOVER; ++k) KREV(*Navn(Lov(k)) && !Tekst(Vedtakene(), Lov(k)).empty(), "tekst"); for (int k = 0; k < holdning::SLAG; ++k) KREV(*holdning::Navn(Slag(k), 60) && *holdning::Navn(Slag(k), -60) && !*holdning::Navn(Slag(k), 0), "tekst: holdning");
}

static void Lagring()
{
	Bygda g(30); g.Fram(3); g.Hendt(Hukommelse::Angrep, true, {1, 2}); g.Fram(3); Foreslaa(g.b, g.lover, Lov::Krig, KRIG_HJEM, g.s, g.dag); std::ostringstream o; Skriv(o, g.b); std::istringstream i(o.str()); Lovbok k; KREV(Les(i, k) && k == g.b, "lagres likt"); const std::string s = o.str(); int godtatt = 0;
	for (size_t n = 0; n + 2 < s.size(); n += 7) { std::istringstream q(s.substr(0, n)); Lovbok u; godtatt += Les(q, u); } KREV(!godtatt, "en halv lagring godtas ikke"); for (int n = 0; n < 2000; ++n) { std::string x = s; x[Slump(uint32_t(x.size()))] = "0123456789 -"[Slump(12)]; std::istringstream q(x); Lovbok u; if (Les(q, u)) { std::ostringstream p; Skriv(p, u); ++godtatt; } } KREV(godtatt > 0, "ødelagt");
	Bygda h(30); h.Fram(3); h.Hendt(Hukommelse::Angrep, true, {1, 2}); h.Fram(3); Foreslaa(h.b, h.lover, Lov::Krig, KRIG_HJEM, h.s, h.dag); h.b = k; g.Fram(30); h.Fram(30); KREV(Alt(g) == Alt(h), "det går likt videre etter lasting");
}

// Tretti år uten spiller, med fødsler, dødsfall, angrep, sult, drap og gode år. Meningene skal flytte seg etter det som skjer, uten å hoppe hvert år og uten at alle ender likt
static void Aarene()
{
	int endret = 0, tatt = 0, tilbake = 0, enige = 0, maalt = 0, utslag = 0, angrep = 0, aar = 0; int valgt[LOVER][3] = {}; const int BYER = 24;
	for (uint32_t f = 1; f <= BYER; ++f)
	{
		Bygda g(24, f); g.s.dommer = true; int sist[LOVER], naar[LOVER]; std::fill(sist, sist + LOVER, -1); std::fill(naar, naar + LOVER, 0);
		const auto redde = [&] { int n = 0; for (const Borger& q : g.v) if (const auto i = g.b.syn.find(q.v.id); i != g.b.syn.end()) n += i->second.Mener(Slag::Fremmede); return n / std::max(1, int(g.v.size())); };
		for (int a = 0; a < 30; ++a)
		{
			++aar; const auto noen = [&] { return g.v[Slump(uint32_t(g.v.size()))].v.id; }; const int foer = redde(); const bool slag = a % 9 == int(f % 9);
			if (slag) { ++angrep; g.Hendt(Hukommelse::Angrep, true, {noen(), noen(), noen()}, {noen(), noen()}); } if (Slump(9) == 0) g.Hendt(Hukommelse::Sultevinter, false, g.Alle()); if (Slump(12) == 0) { g.Hendt(Hukommelse::Drap, false, {}, {noen(), noen()}); if (Slump(4) == 0) g.Hendt(Hukommelse::Frikjent, false, {noen()}); } if (Slump(3) == 0) g.Hendt(Hukommelse::Gave, true, {noen()}); if (Slump(6) == 0) g.Hendt(Hukommelse::Reddet, true, {noen()});
			g.s.byen.matdager = 2 + int(Slump(14)); for (int d = 0; d < person::AAR; ++d)
			{
				for (const auto& h : g.Morgen()) { const int k = int(h.lov); if (h.slag == lov::Hendelse::Tatt_opp) { ++tatt; naar[k] = Gjelder(g.lover, h.lov); } else if (h.slag == lov::Hendelse::Vedtatt) { ++endret; tilbake += h.valg == sist[k]; sist[k] = naar[k]; } } for (Borger& q : g.v) { ++q.alder; q.v.gammel = q.alder >= GAMMEL; }
			}
			if (slag && redde() > foer + 4) ++utslag; for (int n = 0; n < 2; ++n) { size_t eldst = 0; for (size_t i = 0; i < g.v.size(); ++i) if (g.v[i].alder > g.v[eldst].alder) eldst = i; if (g.v[eldst].alder > 100) { const int id = g.v[eldst].v.id; g.v.erase(g.v.begin() + long(eldst)); Borte(g.b, id); minner::Borte(g.m, id); } }
			if (g.v.size() < 40) for (int n = 0; n < 2; ++n) { const int m = noen(), p = noen(); g.Ny(VOKSEN, m, p); g.F(m).v.barn = g.F(p).v.barn = true; }
		}
		g.Fram(1); for (int k = 0; k < LOVER; ++k) { const Utfall u = g.Om(Lov(k)); ++maalt; enige += *std::max_element(u.stemmer, u.stemmer + avgjorelse::VALG) == int(u.svar.size()); ++valgt[k][Gjelder(g.lover, Lov(k))]; } KREV(g.b.syn.size() == g.v.size(), "bare de som bor her, har et syn");
	}
	printf("  %d byer i 30 år: %.1f nye lover per by, %d av %d som ble tatt opp, %d tilbake til det forrige. Etter %d av %d angrep ble folk reddere. Alle enige om %d av %d\n", BYER, double(endret) / BYER, endret, tatt, tilbake, utslag, angrep, enige, maalt);
	for (int k = 0; k < LOVER; ++k) printf("  %-9s %d %d %d\n", Navn(Lov(k)), valgt[k][0], valgt[k][1], valgt[k][2]);
	KREV(endret >= 2 * BYER && endret <= 10 * BYER, "lovene skal endre seg, men ikke hele tiden"); KREV(utslag * 10 >= angrep * 9, "et angrep skal merkes"); KREV(enige * 8 <= maalt, "alle skal ikke mene det samme"); for (int k = 0; k < LOVER; ++k) KREV(*std::max_element(valgt[k], valgt[k] + 3) < BYER, std::string(Navn(Lov(k))) + ": alle byene ender likt"); KREV(valgt[int(Lov::Ekteskap)][0] > valgt[int(Lov::Ekteskap)][1], "de fleste byene lar folk gifte seg");
}

static void Fart()
{
	Bygda g(200); g.s.dommer = true; g.Fram(2); for (int i = 0; i < 16; ++i) g.Hendt(i % 3 ? Hukommelse::Tyveri : Hukommelse::Angrep, true, {1}); g.Fram(2); const auto a = std::chrono::steady_clock::now(); int n = 0; for (int i = 0; i < 50; ++i) for (int k = 0; k < LOVER; ++k) n += g.Om(Lov(k)).valg; const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 50; printf("  200 folk med fulle minner: %.2f ms om morgenen\n", ms); KREV(ms < 5.0 && n >= 0, "for tregt");
}

int main() { Meningene(); Holdningene(); Avstemning(); Folgene(); Lagring(); Aarene(); Fart(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
