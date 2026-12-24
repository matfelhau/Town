// Prøver feberen: at den kommer noen høster, smitter der folk bor og jobber tett, varsler i god tid, og at hvile, lege og urter hjelper. Lar små bygder leve i mange år.
#include "../Source/Gardsspill/Kjerne/Sykdom.h"
#include <cstdio>
#include <map>
#include <sstream>
using namespace gard; using namespace gard::sykdom;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static uint32_t fro = 1; static uint32_t Slump() { fro = fro * 1664525u + 1013904223u; return fro ^ (fro >> 13); }

struct Oppsett { Valg valg = Valg::Hjemme; bool lege = false, urter = false, noed = false; int voksne = 14, barn = 6, gamle = 3, iHus = 4; };
struct Tall { int aar = 0, utbrudd = 0, syke = 0, dode = 0, dodeBarn = 0, dodeSpreke = 0, dagerSyk = 0, dagerTapt = 0, verste = 0; };
static Tall Lev(const Oppsett& o, int aar, uint32_t start)
{
	fro = start; Tall r; r.aar = aar; const int N = o.voksne + o.barn; std::vector<Syk> syk(static_cast<size_t>(N)); std::vector<person::Person> hvem; std::vector<bool> borte(size_t(N), false); std::map<int, int> meldt; // hvilke trinn som er meldt, én bit for hvert
	for (int i = 0; i < N; ++i) hvem.push_back(person::FraFigur("", "Navn" + std::to_string(i)));
	for (int dag = 1; dag <= aar * person::AAR; ++dag)
	{
		const int tid = (dag - 1) % person::AAR / tall::AARSDAGER; std::vector<En> alle;
		for (int i = 0; i < N; ++i) { if (borte[size_t(i)]) continue; const bool barn = i >= o.voksne; Dogn d; d.barn = barn; d.alder = i < o.gamle ? person::Skropelig(hvem[size_t(i)]) + 1 : 0; d.hus = i % ((N + o.iHus - 1) / o.iHus); d.plass = barn || !Arbeider(syk[size_t(i)], o.valg) ? -1 : i % 4; d.kald = d.sulten = o.noed && tid >= 2; hvem[size_t(i)].helse = 100; alle.push_back({i, &syk[size_t(i)], &hvem[size_t(i)], d}); }
		if (o.lege) for (int id : Pasienter(alle, 1)) for (En& e : alle) if (e.id == id && id != o.voksne - 1) { e.dogn.lege = true; e.dogn.plass = -1; e.dogn.urt = o.urter; }
		std::map<int, Syk> foer; int naa = 0; for (const En& e : alle) { foer[e.id] = *e.syk; naa += e.syk->tyngde > 0; r.dagerSyk += e.syk->tyngde > 0; r.dagerTapt += e.syk->tyngde > 0 && !e.dogn.barn && e.dogn.plass < 0; } r.verste = std::max(r.verste, naa);
		const Morgen m = NyMorgen(alle, {dag, tid == 2, tid == 3, o.lege ? o.voksne - 1 : -1, false}, Slump()); r.utbrudd += m.utbrudd;
		KREV(!m.utbrudd || (tid == 2 && dag > FRED && !naa), "utbrudd: bare om høsten, etter det første året, og når ingen er syke");
		for (const Nytt& n : m.nytt) { if (n.trinn == Trinn::Frisk) meldt[n.id] = 0; else meldt[n.id] |= 1 << int(n.trinn); r.syke += n.trinn == Trinn::Feber && !n.bedre; KREV(n.fra < 0 || foer[n.fra].tyngde > 0, "smitte: fra en som ikke var syk"); }
		for (const En& e : alle) { const int f = int(Trinnet(foer[e.id])), t = int(Trinnet(*e.syk)); KREV(t - f <= 1, "trinn: hoppet over"); KREV(!t || e.hvem->helse <= 65, "helse: skal vise at personen er syk"); }
		if (m.dod >= 0) { KREV(foer[m.dod].tyngde == FULL && meldt[m.dod] == 14, "død: feber, alvorlig og kritisk skal være meldt hver sin morgen før"); meldt[m.dod] = 0; ++r.dode; r.dodeBarn += m.dod >= o.voksne; r.dodeSpreke += m.dod < o.voksne && m.dod >= o.gamle; syk[size_t(m.dod)] = {}; } // en ny flytter inn, så bygda er like stor
	}
	return r;
}
static Tall Mange(const char* navn, const Oppsett& o)
{
	Tall s; for (uint32_t i = 1; i <= 40; ++i) { const Tall t = Lev(o, 40, i * 7919); s.aar += t.aar; s.utbrudd += t.utbrudd; s.syke += t.syke; s.dode += t.dode; s.dodeBarn += t.dodeBarn; s.dodeSpreke += t.dodeSpreke; s.dagerSyk += t.dagerSyk; s.dagerTapt += t.dagerTapt; s.verste = std::max(s.verste, t.verste); }
	const double u = std::max(1, s.utbrudd); printf("%-28s utbrudd per ti år %.1f, per utbrudd: %.1f syke, %.1f dager i seng for voksne, %.2f døde (%.2f barn, %.2f spreke voksne). Flest samtidig %d\n", navn, 10.0 * s.utbrudd / s.aar, s.syke / u, s.dagerTapt / u, s.dode / u, s.dodeBarn / u, s.dodeSpreke / u, s.verste); return s;
}

static void Bygdene()
{
	Oppsett o; const Tall hjemme = Mange("Hjemme, ingen lege", o); o.valg = Valg::Arbeid; const Tall jobb = Mange("Arbeider, ingen lege", o);
	o = {}; o.lege = true; const Tall lege = Mange("Hjemme, lege", o); o.urter = true; const Tall urt = Mange("Hjemme, lege og urter", o); o = {}; o.iHus = 10; const Tall trangt = Mange("Hjemme, ti i hvert hus", o); o = {}; o.noed = true; const Tall noed = Mange("Hjemme, kaldt og sultent", o);
	const auto per = [](const Tall& t, int n) { return double(n) / std::max(1, t.utbrudd); };
	KREV(hjemme.utbrudd * 10 > hjemme.aar * 3 && hjemme.utbrudd * 10 < hjemme.aar * 7, "utbrudd: omtrent annenhver høst"); KREV(!hjemme.dodeSpreke && !hjemme.dodeBarn, "hvile: spreke og barn skal klare seg uten lege");
	KREV(per(jobb, jobb.syke) > per(hjemme, hjemme.syke) && per(jobb, jobb.dode) > per(hjemme, hjemme.dode), "arbeid: flere syke og døde enn når de hviler"); KREV(per(lege, lege.dode) < per(hjemme, hjemme.dode) && per(urt, urt.dode) <= per(lege, lege.dode) && per(urt, urt.dagerSyk) < per(lege, lege.dagerSyk), "lege og urter skal hjelpe");
	KREV(per(trangt, trangt.syke) > per(hjemme, hjemme.syke) * 1.2, "trange hus: flere syke"); KREV(per(noed, noed.syke) > per(hjemme, hjemme.syke) && per(noed, noed.dode) > per(hjemme, hjemme.dode), "kalde og sultne: flere syke og døde");
}

static void Hjelpen()
{
	const person::Person p = person::FraFigur("", "Ada"); const int gammel = person::Skropelig(p) + 1;
	for (int t = 1; t <= FULL; ++t) for (int dager : {0, 1, 5}) for (int alder : {0, gammel}) for (bool barn : {false, true}) for (bool kald : {false, true}) for (bool sulten : {false, true})
	{
		const Syk s{t, dager, 0, 0}; Dogn d; d.barn = barn; d.alder = alder; d.kald = kald; d.sulten = sulten; Dogn l = d; l.lege = l.urt = true; KREV(Endring(s, l, p) < 0, "lege og urt: skal alltid gjøre den som hviler bedre");
		Dogn a = d; a.plass = 1; KREV(Endring(s, a, p) > Endring(s, d, p), "arbeid: skal være verre enn hvile"); if (dager && !kald && !sulten) KREV((Endring(s, d, p) < 0) != Svak(d, p), "hvile: nok for alle unntatt de skrøpelige");
	}
	// siste sjanse: full tyngde i natt, hjelp i dag
	for (bool hjelp : {false, true}) { person::Person q[4] = {p, p, p, p}; Syk s[4]; s[0] = {FULL, 5, 1, 0}; std::vector<En> e; for (int i = 0; i < 4; ++i) e.push_back({i, &s[i], &q[i], {}}); e[0].dogn.alder = gammel; e[0].dogn.lege = e[0].dogn.urt = hjelp; KREV(NyMorgen(e, {30, false, false, 1, false}, 5).dod == (hjelp ? -1 : 0), "siste sjanse: hjelp samme dag skal redde"); }
	for (int hva = 0; hva < 3; ++hva) { person::Person q[4] = {p, p, p, p}; Syk s[4]; std::vector<En> e; for (int i = 0; i < 4; ++i) { s[i] = {FULL, 5, 3, 0}; e.push_back({i, &s[i], &q[i], {}}); e[size_t(i)].dogn.plass = 1; } if (hva == 0) e[2].dogn.barn = e[3].dogn.barn = true; if (hva == 1) e[0].dogn.barn = true; const int dod = NyMorgen(e, {30, false, false, -1, hva == 2}, 5).dod; KREV(dod == (hva == 1 ? 1 : -1), "vern: to voksne igjen, voksne før barn, og høyst én om dagen"); }
	{ person::Person q[4] = {p, p, p, p}; Syk s[4]; std::vector<En> e; for (int i = 0; i < 4; ++i) e.push_back({i, &s[i], &q[i], {}}); s[0] = {FULL, 5, 4, 0}; s[1] = {FULL, 5, 0, 0}; e[0].dogn.barn = true; e[0].dogn.plass = e[1].dogn.plass = 1; KREV(NyMorgen(e, {30}, 5).dod == -1, "vern: et barn dør ikke mens en voksen har det like ille"); s[1] = {}; KREV(NyMorgen(e, {31}, 5).dod == 0, "vern: ellers kan også et barn dø"); }
	{ person::Person q = p; Syk s{70, 2, 0, 0}; std::vector<En> e{{0, &s, &q, {}}}; e[0].dogn.plass = 1; NyMorgen(e, {30}, 5); KREV(Trinnet(s) == Trinn::Kritisk, "sengen: skal bli kritisk"); e[0].dogn.plass = -1; for (int d = 31; s.tyngde; ++d) { KREV(!Arbeider(s, Valg::Arbeid) && d < 50, "sengen: den som har vært kritisk, ligger til feberen er over"); if (d >= 50) break; NyMorgen(e, {d}, 5); } KREV(Arbeider(s, Valg::Arbeid) && !s.ligger, "sengen: frisk igjen"); }
}

static void Smitten()
{
	const person::Person p = person::FraFigur("", "Ada"); person::Person q[3] = {p, p, p}; Syk s[3]; s[0].tyngde = 30; std::vector<En> e; for (int i = 0; i < 3; ++i) e.push_back({i, &s[i], &q[i], {}}); const auto fare = [&](Bygda b = {30}) { return Smittefare(e[1], e, b); };
	KREV(!fare(), "smitte: ingen kontakt"); e[0].dogn.hus = e[1].dogn.hus = 2; const int hus = fare(); e[0].dogn.plass = e[1].dogn.plass = 1; const int begge = fare(); KREV(hus > 0 && begge > hus, "smitte: hus og arbeid"); KREV(fare({30, false, true}) > begge, "smitte: mer om vinteren"); e[1].dogn.kald = true; KREV(fare() > begge, "smitte: mer hos kalde"); e[1].dogn.kald = false; e[1].dogn.fare = 200; KREV(fare() > begge, "smitte: fare utenfra"); e[1].dogn.fare = 100;
	e[0].dogn.lege = true; KREV(fare() > 0, "smitte: familien er utsatt den første natten"); s[0].dager = 1; KREV(!fare() && fare({30, false, false, 1}) > 0, "smitte: hos legen er det bare legen som er utsatt"); e[0].dogn.lege = false; s[1].immun = 30; KREV(!fare() && fare({31}) > 0, "smitte: immun til og med dagen");
	Syk a[6]; std::vector<En> l; person::Person r[6] = {p, p, p, p, p, p}; for (int i = 0; i < 6; ++i) { a[i].tyngde = 10 * i; l.push_back({i, &a[i], &r[i], {}}); } l[1].dogn.barn = true; a[5].tyngde = 80; KREV((Pasienter(l, 1) == std::vector<int>{5, 1, 4, 3}) && Pasienter(l, 0).empty() && Pasienter(l, 2).size() == 5, "legen: de verste først, og så barna");
	KREV(Arbeider({}, Valg::Hjemme) && !Arbeider({30}, Valg::Hjemme) && Arbeider({30}, Valg::Arbeid) && !Arbeider({80}, Valg::Arbeid) && !Arbeider({30, 5, 0, 0, true}, Valg::Arbeid) && Fart({30}) < 100, "valg: hvem som arbeider");
}

static void Resten()
{
	const Syk s{60, 3, 0, 40, true}; std::ostringstream o; Skriv(o, s); Syk r; std::istringstream i(o.str() + "slutt"); std::string rest; KREV(Les(i, r) && r == s && (i >> rest) && rest == "slutt", "lagring"); for (const char* t : {"", "1 2", "5 1 0 0", "101 0 0 0 0", "-1 0 0 0 0", "5 -1 0 0 0", "5 1 0 0 2"}) { std::istringstream x(t); KREV(!Les(x, r) && r == s, "lagring: skal avvises"); }
	KREV(Tekst("Ada", {1, Trinn::Feber, false, 2}, "Sam") == "Ada caught the fever from Sam" && Tekst("Ada", {1, Trinn::Verre, true}) == "Ada is getting better" && Tekst("Ada", {1, Trinn::Frisk, true}) == "Ada is well again", "tekst"); KREV(Humor({}, "").poeng == 0 && Humor({}, "Sam").poeng < 0 && Humor({80}, "").poeng < Humor({30}, "").poeng, "humør");
	KREV(Lev({}, 30, 5).syke == Lev({}, 30, 5).syke, "samme start gir samme bygd");
}

int main() { Bygdene(); Hjelpen(); Smitten(); Resten(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
