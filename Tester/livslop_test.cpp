// Prøver når folk dør av alder, sult og kulde: hver regel for seg, tilfeldige bygder, og bygder over mange år.
#include "../Source/Gardsspill/Kjerne/Livslop.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::livslop;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static const Dogn GOD{false, 30, 2, 0, 0}, SULTEN{false, 30, 0, DOGN, 0}, KALD{false, 30, 2, 0, tall::KALD_NATT}, BEGGE{false, 30, 0, DOGN, tall::KALD_NATT}, LITT{false, 30, 1, DOGN / 2, 0};
static Dogn Barn(Dogn d) { d.barn = true; d.alder = 5; return d; }

// En liten bygd der alle har egne døgn
struct Gjeng
{
	std::vector<Liv> liv; std::vector<person::Person> hvem; std::vector<int> id;
	explicit Gjeng(int n) : liv(size_t(n)), hvem(size_t(n)) { for (int i = 0; i < n; ++i) id.push_back(i + 1); }
	Morgen Dag(const std::vector<Dogn>& d, uint32_t slump = 1)
	{
		std::vector<En> e; for (size_t i = 0; i < id.size(); ++i) e.push_back({id[i], &liv[i], &hvem[i], d[i]});
		const Morgen m = NyMorgen(e, slump); if (m.dod >= 0) { const size_t i = size_t(std::find(id.begin(), id.end(), m.dod) - id.begin()); id.erase(id.begin() + long(i)); liv.erase(liv.begin() + long(i)); hvem.erase(hvem.begin() + long(i)); }
		return m;
	}
};
static int Varslet(const Morgen& m, int id, Dodsfall av) { for (const Varsel& v : m.varsler) if (v.id == id && v.av == av) return v.trinn; return -1; }

static void SultOgKulde()
{
	for (auto [av, vondt] : {std::pair{Dodsfall::Sult, SULTEN}, {Dodsfall::Kulde, KALD}})
	{
		const std::string n = av == Dodsfall::Sult ? "sult" : "kulde"; const std::vector<Dogn> d = {vondt, GOD, GOD};
		{ Gjeng g(3); Morgen m = g.Dag(d); KREV(m.dod < 0 && Varslet(m, 1, av) == VARSLET && m.varsler.size() == 1, n + ": første varsel"); KREV(g.hvem[0].helse <= HELSE_VARSLET && g.hvem[1].helse == 100, n + ": helsen skal vise det"); m = g.Dag(d); KREV(m.dod < 0 && Varslet(m, 1, av) == KRITISK && g.hvem[0].helse <= HELSE_KRITISK, n + ": andre varsel"); m = g.Dag(d); KREV(m.dod == 1 && m.av == av && m.varsler.empty(), n + ": uten hjelp dør den syke den tredje morgenen"); KREV(g.id.size() == 2, n + ": bare én"); }
		for (int hjelp = 1; hjelp <= 2; ++hjelp) { Gjeng g(3); for (int i = 0; i < hjelp; ++i) g.Dag(d); Morgen m = g.Dag({GOD, GOD, GOD}); KREV(m.dod < 0 && Varslet(m, 1, av) == hjelp - 1, n + ": hjelp i tide skal redde i trinn " + std::to_string(hjelp)); for (int i = 0; i < 5; ++i) KREV(g.Dag({GOD, GOD, GOD}).dod < 0, n + ": reddet"); KREV(g.liv[0] == Liv(), n + ": skal bli helt bra"); }
	}
	{ Gjeng g(3); g.Dag({SULTEN, GOD, GOD}); g.Dag({SULTEN, GOD, GOD}); for (int i = 0; i < 30; ++i) KREV(g.Dag({LITT, GOD, GOD}).dod < 0, "sult: ett måltid om dagen skal holde noen i live"); KREV(Trinn(g.liv[0], Dodsfall::Sult) == KRITISK, "sult: men ikke gjøre dem friske"); }
	{ Gjeng g(4); for (int i = 0; i < 2; ++i) g.Dag({SULTEN, KALD, GOD, GOD}); const Morgen m = g.Dag({KALD, SULTEN, GOD, GOD}); KREV(m.dod < 0, "sult og kulde telles hver for seg"); }

	// alle sulter og fryser: høyst én om dagen, aldri de to siste voksne, og barna til slutt
	Gjeng g(8); int sist = -1, doede = 0; for (int dag = 1; dag <= 60; ++dag) { std::vector<Dogn> d; for (int i : g.id) d.push_back(i > 5 ? Barn(BEGGE) : BEGGE); const size_t for_ = g.id.size(); const Morgen m = g.Dag(d); KREV(for_ - g.id.size() <= 1, "høyst én om dagen"); if (m.dod >= 0) { ++doede; KREV(dag >= 3 && m.dod <= 5 && dag > sist, "feil person, eller for tidlig"); sist = dag; } }
	KREV(doede == 3 && g.id.size() == 5, "to voksne og alle barna skal overleve"); { std::vector<Dogn> d; for (int i : g.id) d.push_back(i > 5 ? Barn(GOD) : GOD); for (int i = 0; i < 4; ++i) KREV(g.Dag(d).dod < 0, "gode døgn"); for (const Liv& l : g.liv) KREV(l == Liv(), "ingen skal ha talt seg så langt opp at hjelp ikke virker"); }
	{ Gjeng b(4); int n = 0; for (int dag = 1; dag <= 9 && !n; ++dag) if (b.Dag({GOD, GOD, GOD, Barn(SULTEN)}).dod == 4) n = dag; KREV(n == 3 + BARN_EKSTRA, "et barn skal holde ut lenger"); }
	{ Gjeng b(4); for (int dag = 1; dag <= 9; ++dag) b.Dag({GOD, GOD, GOD, Barn(SULTEN)}, uint32_t(dag)); KREV(b.id.size() == 3, "et barn kan dø"); Gjeng c(3); for (int dag = 1; dag <= 30; ++dag) KREV(c.Dag({GOD, GOD, Barn(SULTEN)}).dod < 0, "med to voksne dør ingen"); }
	{ Gjeng b(5); Morgen m; for (int dag = 1; dag <= 4; ++dag) { m = b.Dag({GOD, GOD, GOD, dag > 2 ? SULTEN : GOD, Barn(SULTEN)}); KREV(m.dod < 0, "et barn skal ikke dø mens en voksen har det like ille"); } m = b.Dag({GOD, GOD, GOD, SULTEN, Barn(SULTEN)}); KREV(m.dod == 4, "den voksne går før barnet"); }
	{ Gjeng b(4); b.hvem[2].helse = 10; Morgen m; for (int i = 0; i < 3; ++i) m = b.Dag({GOD, SULTEN, SULTEN, GOD}); KREV(m.dod == 3, "den svakeste først"); m = b.Dag({GOD, SULTEN, GOD}); KREV(m.dod == 2, "så den neste"); }
	KREV(Forst(true, {}) > Forst(false, {5, 5, 0}) && Forst(false, {2, 0, 0}) > Forst(false, {1, 0, 0}) && Forst(false, {0, 1, 0}) > Forst(false, {}), "rekkefølgen: barn først, så de som har det verst");
}

static void Alder()
{
	const int S = person::Skropelig(person::Person()); std::vector<int> levde; int varsel = 0;
	for (uint32_t i = 0; i < 4000; ++i)
	{
		Gjeng g(3); int d = 0; bool varslet = false;
		for (; d < 100 * person::AAR; ++d) { Dogn gammel = GOD; gammel.alder = S + d; const Morgen m = g.Dag({gammel, GOD, GOD}, i * 7919u + uint32_t(d) * 104729u); if (!d) varslet = Varslet(m, 1, Dodsfall::Alder) == VARSLET; else KREV(m.varsler.empty(), "alder: ett varsel"); if (m.dod >= 0) { KREV(m.dod == 1 && m.av == Dodsfall::Alder, "alder: feil person"); break; } }
		varsel += varslet; KREV(d >= ALDER_FRED, "alder: for kort tid etter varselet"); levde.push_back(d);
	}
	KREV(varsel == 4000, "alder: skal varsles den første dagen"); std::sort(levde.begin(), levde.end()); double snitt = 0; for (int x : levde) snitt += x; snitt /= 4000;
	printf("Som skrøpelig lever folk %.0f dager til i snitt, fra %d til %d. Et år er %d\n", snitt, levde[40], levde[3960], person::AAR); KREV(snitt > ALDER_FRED + ALDER_SNITT * 0.8 && snitt < ALDER_FRED + ALDER_SNITT * 1.3, "alder: feil snitt"); KREV(levde.back() < 6 * person::AAR, "alder: noen lever for lenge");
	{ Gjeng g(2); for (int d = 0; d < 500; ++d) { Dogn x = GOD; x.alder = S + d; KREV(g.Dag({x, x}, uint32_t(d)).dod < 0, "alder: de to siste skal ikke dø"); } }
	// en gammel lagring der noen er eldgamle: ingen dør med det samme
	for (uint32_t i = 0; i < 200; ++i) { Gjeng g(5); Dogn x = GOD; x.alder = 5000; for (int d = 0; d < ALDER_FRED; ++d) KREV(g.Dag({x, x, x, x, x}, i * 31 + uint32_t(d)).dod < 0, "gammel lagring: noen døde med det samme"); }
	for (const char* n : {"Ada", "Edda"}) { const auto* v = familie::FinnVoksen(n); const int aar = (person::Skropelig(person::FraFigur(v->figur, n)) + ALDER_FRED - familie::ALDER_GAMMEL) / person::AAR; KREV(aar >= 3, std::string(n) + ": skal få noen år i bygda"); }
}

static familie::Person Ny(int id, bool barn = false, int mor = -1, int far = -1) { familie::Person p; p.id = id; p.navn = "N" + std::to_string(id); p.figur = "bo"; p.barn = barn; p.alder = barn ? 3 : 40; p.mor = mor; p.far = far; return p; }
static void Igjen()
{
	// 1 og 2 er foreldre til 3 (død) og 4. 3 og 5 (død) er foreldre til 6 (voksen) og 7 (barn). 8 og 9 er fremmede
	const familie::Folkeliste doede = {Ny(3, false, 1, 2), Ny(5)}; familie::Folkeliste l = {Ny(9), Ny(8), Ny(7, true, 3, 5), Ny(6, false, 3, 5), Ny(4, false, 1, 2), Ny(2)}; const auto bort = [&](int id) { std::erase_if(l, [&](const auto& p) { return p.id == id; }); };
	{ familie::Folkeliste m = l; m.push_back(Ny(5)); KREV(Verge(m, {}, {}, 7) == 5, "verge: en forelder først"); }
	KREV(Verge(l, doede, {}, 7) == 2, "verge: besteforelder"); bort(2); KREV(Verge(l, doede, {}, 7, 8) == 6, "verge: familie går foran den som er verge nå"); bort(6); KREV(Verge(l, doede, {}, 7) == 4, "verge: onkel"); bort(4); KREV(Verge(l, doede, {}, 7) == 8 && Verge(l, doede, {8}, 7) == 9, "verge: den som har færrest barn"); KREV(Verge(l, doede, {8, 8}, 7, 8) == 8, "verge: skal ikke bytte uten grunn"); l[1].gammel = true; KREV(Verge(l, doede, {}, 7) == 9, "verge: helst en som ikke er gammel"); bort(8); bort(9); KREV(Verge(l, doede, {}, 7) == -1 && Verge(l, doede, {}, 99) == -1, "verge: ingen voksne");
	KREV(NyeOmVaaren(2) == 2 && NyeOmVaaren(3) == 1 && NyeOmVaaren(4) == 0 && NyeOmVaaren(40) == 0 && NyeOmVaaren(0) == 2, "våren: feil antall");
	familie::Folkeliste her, borte; for (int i = 0; i < 24; ++i) { const auto* v = livslop::NyInnflytter(her, borte, uint32_t(i)); KREV(v, "innflytter: mangler"); if (!v) return; for (const auto& p : borte) KREV(p.navn != v->navn, "innflytter: navnet til en død"); familie::Person p = Ny(i); p.navn = v->navn; p.figur = v->figur; (i % 2 ? borte : her).push_back(p); }
	const auto* v = livslop::NyInnflytter(her, borte, 3); KREV(v && std::any_of(borte.begin(), borte.end(), [&](const auto& p) { return p.navn == v->navn; }), "innflytter: når navnene går tomme, brukes de om igjen");
}

static void LagringOgTekst()
{
	Grav g; g.hvem = Ny(7, true, 3, 5); g.hvem.kvinne = true; g.hvem.partner = 4; g.av = Dodsfall::Kulde; g.dag = 44; g.aar = 4; g.x = 9; g.y = 12; person::Person p; person::Husk(p, person::Minne::Fodt, 40); person::Avslutt(p, g.av, 44); g.historie = p.historie;
	std::ostringstream o; Skriv(o, g); Skriv(o, Liv{1, 2, 3}); const std::string s = o.str(); std::istringstream i(s); Grav h; Liv l; KREV(Les(i, h) && Les(i, l) && l == Liv({1, 2, 3}), "lagring: kan ikke leses"); std::ostringstream q; Skriv(q, h); Skriv(q, l); KREV(q.str() == s, "lagring: noe ble borte");
	KREV(h.hvem.id == 7 && h.hvem.navn == "N7" && h.hvem.kvinne && h.hvem.barn && h.hvem.mor == 3 && h.hvem.far == 5 && h.hvem.partner == 4 && h.hvem.alder == 3 && h.av == g.av && h.dag == 44 && h.aar == 4 && h.x == 9 && h.y == 12 && h.historie == g.historie, "lagring: feil innhold");
	for (size_t n = 0; n + 1 < s.size() - 6; ++n) if (s[n] == ' ') { std::istringstream x(s.substr(0, n)); Grav r; KREV(!Les(x, r), "lagring: en avkuttet grav skal avvises"); }
	KREV(Tekst(g) == "N7 died of the cold in year 4", "tekst: grav"); std::set<std::string> ulike; for (Dodsfall av : {Dodsfall::Sult, Dodsfall::Kulde}) for (int t = 0; t <= KRITISK; ++t) ulike.insert(Tekst("Bo", {1, av, t})); ulike.insert(Tekst("Bo", {1, Dodsfall::Alder, 1})); KREV(ulike.size() == 7, "tekst: varslene skal være ulike"); for (const auto& t : ulike) KREV(t.rfind("Bo ", 0) == 0 && t.size() < 60, "tekst: hvem det gjelder");
}

// En enkel bygd over mange år, med reglene for par og barn. Hver vinter er verst mulig når nod er på
struct Resultat { int slutt, minst; std::map<Dodsfall, int> doede; int kom = 0, fodt = 0; };
static Resultat Aarene(uint32_t fro, int aar, int vinter, bool nod)
{
	uint32_t r = fro * 7919u + 3; const auto kast = [&] { r = r * 1664525u + 1013904223u; return r ^ (r >> 15); }; const auto slump = [&](int n) { return int((kast() >> 4) % uint32_t(n)); };
	familie::Folkeliste l, borte; std::map<int, Liv> liv; std::map<int, person::Person> hvem; std::map<int, int> trinn; int neste = 1; Resultat ut{0, 99, {}};
	const auto kom = [&] { const auto* v = livslop::NyInnflytter(l, borte, kast()); if (!v) return; familie::Person p = Ny(neste++); p.navn = v->navn; p.figur = v->figur; p.kvinne = v->kvinne; p.gammel = v->gammel; p.alder = v->gammel ? familie::ALDER_GAMMEL : familie::ALDER_VOKSEN; hvem[p.id] = person::FraFigur(p.figur, p.navn); liv[p.id] = {}; l.push_back(p); ++ut.kom; };
	for (int i = 0; i < 4; ++i) kom();
	const int senger = 24;
	for (int dag = 0; dag < aar * person::AAR; ++dag)
	{
		const int iAar = dag % person::AAR; const bool v = iAar >= person::AAR - vinter; std::vector<En> e;
		for (auto& p : l) { ++p.alder; if (familie::BlirVoksen(p)) p.barn = false; Dogn d = v && nod ? BEGGE : GOD; d.barn = p.barn; d.alder = p.alder; e.push_back({p.id, &liv[p.id], &hvem[p.id], d}); }
		const Morgen m = NyMorgen(e, kast());
		if (m.dod >= 0)
		{
			KREV(trinn[m.dod * 8 + int(m.av)] == (m.av == Dodsfall::Alder ? VARSLET : KRITISK), "år: noen døde uten varsel dagen før"); ++ut.doede[m.av]; const auto i = std::find_if(l.begin(), l.end(), [&](const auto& p) { return p.id == m.dod; }); borte.push_back(*i); l.erase(i); for (auto& p : l) if (p.partner == m.dod) p.partner = -1;
			for (const auto& p : l) if (p.barn) { const int g = Verge(l, borte, {}, p.id); KREV(g >= 0 && g != p.id, "år: et barn uten noen voksen"); }
		}
		for (const auto& p : l) for (Dodsfall av : {Dodsfall::Alder, Dodsfall::Sult, Dodsfall::Kulde}) trinn[p.id * 8 + int(av)] = Trinn(liv[p.id], av);
		int voksne = 0; for (const auto& p : l) voksne += !p.barn; KREV(voksne >= tall::MINST_FOLK, "år: færre enn to voksne"); ut.minst = std::min(ut.minst, voksne);
		if (iAar == 0) for (int n = NyeOmVaaren(voksne); n > 0; --n) kom();
		if (v) continue;
		if (dag % 6 == 0) { const int a = slump(int(l.size())), b = slump(int(l.size())); if (familie::KanBliPar(l, l[size_t(a)].id, l[size_t(b)].id)) { l[size_t(a)].partner = l[size_t(b)].id; l[size_t(b)].partner = l[size_t(a)].id; } }
		if (dag % 8 == 0 && int(l.size()) < senger - 4) kom();
		for (size_t i = 0, n = l.size(); i < n; ++i) { const int a = l[i].id, b = l[i].partner; if (b < a || !familie::FaarBarn(l, a, b, senger - int(l.size()), 9999, false, kast())) continue; familie::Person k = familie::NyttBarn(l, a, b, kast()); k.id = neste++; hvem[k.id] = person::NyttBarn(hvem[a], hvem[b], k.navn, kast()); liv[k.id] = {}; l.push_back(k); ++ut.fodt; }
	}
	ut.slutt = int(l.size()); return ut;
}

static void MangeAar()
{
	for (auto [navn, vinter, nod] : {std::tuple{"gode år", person::AAR / 4, false}, {"nød hver vinter", person::AAR / 4, true}, {"lange vintre med nød", person::AAR * 3 / 4, true}})
	{
		int slutt = 0, lav = 99, minst = 99, alder = 0, annet = 0, fodt = 0; const int N = 100, AARENE = 40;
		for (int i = 0; i < N; ++i) { Resultat r = Aarene(uint32_t(i + 1), AARENE, vinter, nod); slutt += r.slutt; lav = std::min(lav, r.slutt); minst = std::min(minst, r.minst); alder += r.doede[Dodsfall::Alder]; annet += r.doede[Dodsfall::Sult] + r.doede[Dodsfall::Kulde]; fodt += r.fodt; }
		printf("%s, %d bygder i %d år: %.1f folk til slutt (minst %d), aldri under %d voksne. Per bygd: %.1f døde av alder, %.1f av sult og kulde, %.1f ble født\n", navn, N, AARENE, double(slutt) / N, lav, minst, double(alder) / N, double(annet) / N, double(fodt) / N);
		if (nod) KREV(annet > 0, "år: nød skal merkes"); else KREV(annet == 0 && alder > 0 && lav >= 12, "år: bygda skal holde seg når de gamle dør");
	}
	Resultat a = Aarene(5, 20, 3, true), b = Aarene(5, 20, 3, true); KREV(a.slutt == b.slutt && a.doede == b.doede, "samme start skal gi samme bygd");
}

int main()
{
	{ Grav g, h; g.hvem.navn = "Ada Berg"; person::Minne m; m.navn = "Bo av Nes"; g.historie.push_back(m); std::ostringstream o; Skriv(o, g); std::istringstream i(o.str()); KREV(Les(i, h) && h.hvem.navn == g.hvem.navn && h.historie.size() == 1 && h.historie[0].navn == m.navn, "lagring: navn med mellomrom"); }
	SultOgKulde(); Alder(); Igjen(); LagringOgTekst(); MangeAar();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
