// Prøver uvennskap som kan ende i mord: forhistorien, varslene, de som griper inn, sporene og oppgjøret. Måler også hvor sjeldent det er.
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Feide.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::feide; using person::Aarsak; using person::Akse; using person::Forhold;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
using H = Hendelse;

// En liten bygd der alle er like, og 1 hater 2
struct Gjeng
{
	std::vector<Person> hvem; std::vector<En> alle; Feider f; int dag = 1; std::vector<H> alt;
	explicit Gjeng(int n) : hvem(size_t(n)) { for (int i = 0; i < n; ++i) { En e; e.id = i + 1; e.navn = "N" + std::to_string(i + 1); e.hvem = &hvem[size_t(i)]; alle.push_back(e); } }
	En& E(int id) { return *std::find_if(alle.begin(), alle.end(), [&](const En& e) { return e.id == id; }); }
	void Hat(int a, int b, Aarsak hvorfor = Aarsak::Sjalusi) { person::Endre(*E(a).hvem, b, E(b).navn, -95, hvorfor, dag); E(a).naer = {b}; E(a).humor = 10; }
	Morgen Dag(uint32_t slump, bool rolig = false, int vakter = 0)
	{
		for (En& e : alle) person::NyDag(*e.hvem, dag);
		Morgen m = NyMorgen(f, alle, dag, rolig, vakter, slump); alt.insert(alt.end(), m.hendelser.begin(), m.hendelser.end());
		for (int id : {m.dod, m.forvist}) if (id >= 0) std::erase_if(alle, [&](const En& e) { return e.id == id; });
		++dag; return m;
	}
	int Naar(H::Slag s) const { for (size_t i = 0; i < alt.size(); ++i) if (alt[i].slag == s) return int(i); return -1; }
};
static uint32_t Tall(uint32_t a, int b) { uint32_t x = a * 2654435761u + uint32_t(b) * 40503u; return x ^ (x >> 15); }

static void Forhistorien()
{
	int mord = 0, angrep = 0; std::vector<int> foerst;
	for (uint32_t i = 0; i < 600; ++i)
	{
		Gjeng g(6); g.Hat(1, 2); int nag = 0, hat = 0, fare = 0;
		for (int d = 0; d < 60; ++d)
		{
			const Morgen m = g.Dag(Tall(i, d));
			for (const H& h : m.hendelser) { if (h.slag == H::Nag && !nag) nag = g.dag; if (h.slag == H::Hat && !hat) hat = g.dag; if (h.slag == H::Fare && !fare) fare = g.dag; if (h.slag == H::Mord || h.slag == H::Angrep) { KREV(h.b == 2 && nag && hat >= nag + 2 && fare >= hat + 2 && g.dag >= fare + FARE_VENT, "mord: skal komme etter tre varsler med dager imellom"); if (!foerst.size() || foerst.size() < i + 1) foerst.push_back(g.dag - nag); } }
			if (m.dod >= 0) { ++mord; KREV(m.dod == 2, "mord: feil offer"); break; } if (g.Naar(H::Angrep) >= 0) { ++angrep; KREV(person::Til(g.hvem[0], 2) != Forhold::Fiende || person::Trusselen(g.hvem[0], 2, 10) != Trussel::Fare, "angrep: sinnet skal falle etterpå"); break; }
		}
	}
	std::sort(foerst.begin(), foerst.end()); printf("Når ingen gjør noe: %d mord og %d angrep av 600. Fra første varsel tar det minst %d dager, og %d i midten\n", mord, angrep, foerst[0], foerst[foerst.size() / 2]);
	KREV(mord > 200 && angrep > 100 && foerst[0] >= person::FARE_DAGER, "mord: skal kunne skje når ingen griper inn");

	const auto antall = [](auto endre, int voksne = 6, bool rolig = false, int vakter = 0) { int n = 0; for (uint32_t i = 0; i < 300; ++i) { Gjeng g(voksne); g.Hat(1, 2); for (int d = 0; d < 60; ++d) { endre(g, d); if (g.Dag(Tall(i + 5000, d), rolig, vakter).dod >= 0) { ++n; break; } } } return n; };
	const int vanlig = antall([](Gjeng&, int) {});
	KREV(antall([](Gjeng& g, int d) { if (d == 6) g.E(1).naer.clear(); }) == 0, "gripe inn: å skille dem etter det andre varselet skal avverge det");
	KREV(antall([](Gjeng& g, int d) { if (d == 6) g.E(1).humor = person::FARE_HUMOR + person::FARE_GAMMEL; }) == 0, "gripe inn: et bedre liv skal avverge det");
	KREV(antall([](Gjeng&, int) {}, 6, true) == 0, "mord: aldri samme natt som et annet dødsfall"); KREV(antall([](Gjeng&, int) {}, MINST_VOKSNE - 1) == 0, "mord: aldri i en for liten bygd");
	KREV(antall([](Gjeng&, int) {}, 6, false, 2) < vanlig * 4 / 5, "gripe inn: vakter hjelper");
	const int med = antall([](Gjeng& g, int d) { if (!d) for (int v : {3, 4}) { person::Endre(*g.E(1).hvem, v, "V", 60, Aarsak::Ingen, 1); person::Endre(*g.E(v).hvem, 1, "N1", 60, Aarsak::Ingen, 1); } }); printf("%d mord av 300 uten venner, %d med to venner\n", vanlig, med); KREV(med < vanlig / 2, "gripe inn: venner skal roe de fleste");
	KREV(antall([](Gjeng& g, int d) { if (!d) { g.E(3).partner = 2; g.E(2).naer = {3}; } }) < vanlig * 9 / 10, "gripe inn: den som er glad i offeret, kan stoppe det");
	for (int barn : {1, 2}) KREV(antall([&](Gjeng& g, int) { g.E(barn).voksen = false; }, 7) == 0, "barn: aldri offer eller skyldig");
	// krangler alene stopper på bunnen sin. Det blir først farlig når feiden er gammel og de fortsatt er nær hverandre
	const auto krangel = [&](int hoyst, bool naer) { return antall([=](Gjeng& g, int d) { auto& k = g.hvem[0].kjente[2]; k.aarsak = Aarsak::Krangel; if (!d) k.tall = person::KRANGEL_BUNN; k.hat = std::min(k.hat, hoyst); if (!naer) g.E(1).naer.clear(); }); };
	KREV(krangel(GAMMEL_FEIDE - 2, true) == 0, "mord: en ny krangel er ikke nok"); KREV(krangel(1000, true) > 100, "mord: en gammel krangel skal kunne ende ille"); KREV(krangel(1000, false) == 0, "mord: en gammel krangel går over når de er hver for seg");
	{ Gjeng g(6); g.Hat(1, 2); for (int d = 0; d < 3; ++d) g.Dag(1); g.E(1).naer.clear(); g.E(1).humor = 60; for (int d = 0; d < 60; ++d) g.Dag(Tall(9, d)); KREV(g.Naar(H::Rolig) >= 0 && g.f.feider.empty(), "feide: skal gå over, og spilleren skal få vite det"); }
	{ Gjeng g(6); g.Hat(1, 2); g.hvem[0].kjente[2].hat = 50; for (auto [slag, trinn] : {std::pair{H::Nag, Trussel::Nag}, {H::Hat, Trussel::Hat}, {H::Fare, Trussel::Fare}}) { const Morgen m = g.Dag(1); KREV(m.hendelser.size() == 1 && m.hendelser[0].slag == slag && g.f.feider.size() == 1 && g.f.feider[0].trinn == trinn, "feide: ett varsel om dagen, også for et gammelt hat"); } }
	{ Gjeng g(6); g.Hat(1, 2); g.f.sistMord = 0; for (int d = 0; d < FRED - 1; ++d) KREV(g.Dag(Tall(3, d)).dod < 0, "mord: for tett på det forrige"); }
}

static void Aarsakene()
{
	{ Gjeng g(5); g.E(1).sulten = true; for (int i : {2, 3}) g.E(i).mett = true; person::Endre(*g.E(1).hvem, 2, "N2", 50, Aarsak::Hjelp, 1); person::Endre(*g.E(1).hvem, 3, "N3", -20, Aarsak::Ingen, 1); for (int d = 0; d < 3; ++d) g.Dag(1); KREV(g.hvem[0].kjente[3].tall < -30 && g.hvem[0].kjente[3].aarsak == Aarsak::Mat && g.hvem[0].kjente[2].tall == 50 && !g.hvem[0].kjente.count(4), "sult: den som sulter, legger det på en som er mett, men aldri på en venn"); }
	int sjalu = 0; for (uint32_t i = 0; i < 2000; ++i)
	{
		Gjeng g(5); person::Endre(*g.E(1).hvem, 2, "N2", 90, Aarsak::Ingen, 1); person::Endre(*g.E(4).hvem, 2, "N2", 30, Aarsak::Ingen, 1); person::Endre(*g.E(5).hvem, 2, "N2", 90, Aarsak::Ingen, 1); g.E(5).partner = 4; NyttPar(g.alle, 2, 3, 1, i);
		sjalu += person::Til(g.hvem[0], 3) <= Forhold::Uvenn; KREV(!g.hvem[3].kjente.count(3) && !g.hvem[4].kjente.count(3) && person::Til(g.hvem[0], 2) == Forhold::NaerVenn, "sjalusi: bare en enslig venn, og bare mot den andre");
	}
	KREV(sjalu > 1400 && sjalu < 1600, "sjalusi: feil sjanse, " + std::to_string(sjalu));
	{ Gjeng g(3); person::Endre(*g.E(1).hvem, 2, "N2", 90, Aarsak::Ingen, 1); g.E(1).familie = {2}; for (uint32_t i = 0; i < 50; ++i) NyttPar(g.alle, 2, 3, 1, i); KREV(!g.hvem[0].kjente.count(3), "sjalusi: ikke familie"); }
}

static void SporOgOppgjor()
{
	int sett = 0, avslort = 0, uoppklart = 0, tilstod = 0, uskyldig = 0, dom[3] = {}, saker = 0; std::vector<int> dager;
	for (uint32_t i = 0; i < 1500; ++i)
	{
		Gjeng g(8); g.Hat(1, 2); person::Endre(*g.E(3).hvem, 2, "N2", -80, Aarsak::Krangel, 1); g.hvem[2].kjente[2].aarsak = Aarsak::Krangel; g.E(4).partner = 2; for (int v : {5, 6}) person::Endre(*g.E(v).hvem, 1, "N1", 50, Aarsak::Ingen, 1);
		int d = 0; Morgen m; for (; d < 80 && m.dod < 0; ++d) { g.hvem[0].kjente[2].tall = -100; m = g.Dag(Tall(i, d)); } if (m.dod < 0) continue;
		KREV(m.dod == 2, "sak: feil offer"); if (m.dod != 2) continue;
		++saker; const bool vet = m.hendelser.size() > 1 && std::any_of(m.hendelser.begin(), m.hendelser.end(), [](const H& h) { return h.slag == H::Avslort; }); sett += vet; const int start = g.dag; bool domt = false;
		for (const H& h : m.hendelser) if (h.slag == H::Mord) KREV((h.a == 1) == vet && (h.a >= 0) == vet && (vet || h.aarsak == Aarsak::Ingen), "sak: beskjeden røper den skyldige");
		KREV(g.f.saker.size() == 1 && g.f.saker[0].sorg == std::vector<int>{4}, "sak: hvem som sørger");
		for (int k = 0; k < SAK_DAGER + 3 && !g.f.saker.empty(); ++k)
		{
			const bool for_ = g.f.saker[0].avslort; m = g.Dag(Tall(i + 77777, k)); KREV(m.dod < 0, "sak: nytt mord mens saken går");
			for (const H& h : m.hendelser)
			{
				if (h.slag == H::Mistanke && h.a != 1) { ++uskyldig; KREV(h.a == 3, "sak: mistenkte uten grunn"); } if (h.slag == H::Avslort) { KREV(h.a == 1, "sak: feil person avslørt"); dager.push_back(g.dag - start); }
				if ((h.slag == H::Vitne || h.slag == H::Funn)) KREV(h.a < 0, "sak: sporet røper noen"); tilstod += h.slag == H::Tilstod; uoppklart += h.slag == H::Uoppklart;
				if (h.slag == H::Dommen) { domt = true; ++dom[int(h.dom)]; KREV(for_ && h.a == 1 && m.stemmer.size() == 6, "oppgjør: alle voksne unntatt den skyldige skal mene noe, og dagen etter"); int n[3] = {}; for (const Stemme& s : m.stemmer) { ++n[int(s.dom)]; KREV(!s.grunn.empty() && s.id != 1 && s.id != 2, "oppgjør: mangler grunn"); } KREV(n[int(h.dom)] == *std::max_element(n, n + 3), "oppgjør: flertallet avgjør"); KREV((m.forvist == 1) == (h.dom == Dom::Forvist), "oppgjør: forvist"); if (h.dom == Dom::Soner) KREV(Soner(g.f, 1, g.dag) && !Soner(g.f, 1, g.dag + SONING), "oppgjør: soning tar slutt"); }
			}
			if (!g.f.saker.empty()) for (auto [id, n] : g.f.saker[0].mistanke) KREV(id == 1 || n <= UTEN_BEVIS, "sak: bevis mot en uskyldig");
		}
		KREV(g.f.saker.empty() && domt == (g.Naar(H::Avslort) >= 0), "sak: skal ende"); avslort += domt;
	}
	std::sort(dager.begin(), dager.end());
	printf("Av %d mord ble %d sett med en gang, %d oppklart til slutt (%d med tilståelse) og %d aldri. %d ganger ble en uskyldig mistenkt. Dommer: %d tilgitt, %d soner, %d forvist\n", saker, sett, avslort, tilstod, uoppklart, uskyldig, dom[0], dom[1], dom[2]);
	KREV(saker > 500 && avslort + uoppklart == saker && avslort * 100 > saker * 60 && uoppklart * 100 > saker * 3, "sak: for lett eller vanskelig å oppklare"); KREV(uskyldig > 20, "sak: uskyldige skal kunne mistenkes");

	// hvem folk er, avgjør
	const auto doms = [](auto endre, int voksne = 6) { Gjeng g(voksne); Sak s; s.offer = 99; s.skyldig = 1; s.navn = "Bo"; s.avslort = true; s.dag = s.avslortDag = 1; s.aarsak = Aarsak::Sjalusi; endre(g, s); g.f.saker.push_back(s); g.dag = 2; for (const H& h : g.Dag(1).hendelser) if (h.slag == H::Dommen) return h.dom; return Dom::Antall; };
	KREV(doms([](Gjeng&, Sak&) {}) == Dom::Soner, "oppgjør: vanlig"); KREV(doms([](Gjeng& g, Sak& s) { s.sorg = {2, 3, 4}; for (int v : s.sorg) person::Endre(*g.E(v).hvem, 1, "N1", -60, Aarsak::Svik, 1); }) == Dom::Forvist, "oppgjør: de som sørger, er strenge");
	KREV(doms([](Gjeng& g, Sak&) { for (int v : {2, 3, 4}) person::Endre(*g.E(v).hvem, 1, "N1", 60, Aarsak::Ingen, 1); }) == Dom::Tilgitt, "oppgjør: venner er milde"); KREV(doms([](Gjeng&, Sak& s) { s.aarsak = Aarsak::Mat; }) == Dom::Tilgitt, "oppgjør: sult forstår de"); KREV(doms([](Gjeng& g, Sak& s) { s.aarsak = Aarsak::Mat; g.f.straffer.push_back({1, Dom::Tilgitt, 0}); }) == Dom::Forvist, "oppgjør: andre gang"); KREV(doms([](Gjeng& g, Sak&) { g.f.straffer.push_back({1, Dom::Tilgitt, 0}); }, 2) == Dom::Soner, "oppgjør: ingen forvises når bare to er igjen");
	{ Gjeng g(6); Sak s; s.offer = 99; s.skyldig = 77; s.dag = 1; g.f.saker.push_back(s); g.Dag(1); KREV(g.f.saker.empty() && g.Naar(H::Uoppklart) >= 0, "sak: den skyldige er borte"); }
	{ Feider f; Sak s; s.skyldig = 1; s.mistanke = {{1, 55}, {2, 70}, {3, 20}}; f.saker.push_back(s); KREV((Mistenkte(f) == std::vector<int>{2, 1}), "mistenkte: feil liste"); }
}

static void LagringOgTekst()
{
	Feider f; f.sistMord = 31; f.feider = {{1, 2, Trussel::Hat, 4, {0, 3, 7, 0}}, {5, 6, Trussel::Fare, 1, {0, 1, 2, 3}}}; Sak s; s.offer = 9; s.skyldig = 1; s.dag = 31; s.navn = "Bo"; s.aarsak = Aarsak::Mat; s.avslort = s.tilstod = true; s.avslortDag = 33; s.mistanke = {{1, 100}, {4, 55}}; s.sorg = {3, 4}; f.saker = {s}; s.navn = ""; s.sorg.clear(); f.saker.push_back(s); f.straffer = {{8, Dom::Forvist, 5}, {7, Dom::Tilgitt, 6}};
	std::ostringstream o; Skriv(o, f); Feider g; std::istringstream i(o.str() + "slutt"); std::string rest; KREV(Les(i, g) && g == f && (i >> rest) && rest == "slutt", "lagring: noe ble borte"); const std::string t = o.str(); for (size_t n = 0; n + 1 < t.size(); ++n) if (t[n] == ' ') { std::istringstream x(t.substr(0, n)); Feider h; KREV(!Les(x, h), "lagring: en avkuttet fil skal avvises"); }
	std::set<std::string> ulike; for (int k = 0; k < H::Antall; ++k) { H h; h.slag = H::Slag(k); h.a = 1; h.b = 2; h.aarsak = Aarsak::Sjalusi; const std::string x = Tekst(h, "Mira", "Bo"); KREV(!x.empty() && x.size() < 70, "tekst: tom eller for lang: " + x); ulike.insert(x); } KREV(ulike.size() == H::Antall, "tekst: like");
	H h; h.slag = H::Mord; h.b = 2; KREV(Tekst(h, "Mira", "Bo").find("Mira") == std::string::npos, "tekst: røper den skyldige"); for (int d = 0; d < 3; ++d) { person::Minne m; m.slag = person::Minne::Dom; m.tall = d; m.navn = "Bo"; KREV(!person::Tekst(m).empty(), "tekst: dom"); }
}

// Hele bygder i mange år, med prat, par, sult og arbeidslag. Slik ser vi hvor sjeldent det er
struct Aar { int mord = 0, angrep = 0, nag = 0, hat = 0, fare = 0, megling = 0, minst = 99, dom[3] = {}; };
static Aar Bygda(uint32_t fro, int aar, bool god, bool sulter, bool griperInn)
{
	uint32_t r = fro * 7919u + 3; const auto kast = [&] { r = r * 1664525u + 1013904223u; return r ^ (r >> 15); }; const auto slump = [&](int n) { return int((kast() >> 4) % uint32_t(n)); };
	struct Folk { int id; Person p; int partner = -1, lag = 0; }; std::vector<Folk> l; int neste = 1; Aar ut; Feider f; std::set<int> skilt;
	const auto kom = [&] { const auto& v = familie::Voksne()[size_t(slump(24))]; Folk x{neste++, {}}; x.p = person::FraFigur(v.figur, v.navn + std::to_string(x.id)); x.lag = slump(4); l.push_back(x); }; for (int i = 0; i < 14; ++i) kom();
	for (int dag = 1; dag <= aar * person::AAR; ++dag)
	{
		const bool vinter = dag % person::AAR >= person::AAR * 3 / 4, noed = sulter && vinter; std::vector<En> e;
		for (Folk& x : l)
		{
			person::NyDag(x.p, dag); person::Tilstand t; t.mett = noed && x.id % 2 ? 0 : 7000; t.kald = noed; t.vinter = vinter; t.seng = god; t.eget = god && x.partner >= 0; t.partner = x.partner >= 0; t.fag = person::Fag(1 + x.id % 6); t.dag = dag;
			En n; n.id = x.id; n.navn = "N" + std::to_string(x.id); n.hvem = &x.p; n.humor = person::Humor(person::Grunner(x.p, t)); n.sulten = noed && x.id % 2; n.mett = !n.sulten; n.partner = x.partner; for (const Folk& y : l) if (y.id != x.id && y.lag == x.lag && !skilt.count(x.id) && !skilt.count(y.id)) n.naer.push_back(y.id); e.push_back(n);
		}
		for (int k = 0; k < 9; ++k) { const size_t a = size_t(slump(int(l.size()))), b = size_t(slump(int(l.size()))); if (a == b) continue; person::Prat(l[a].p, l[a].id, e[a].navn, e[a].humor, l[b].p, l[b].id, e[b].navn, e[b].humor, dag, kast()); if (l[a].partner < 0 && l[b].partner < 0 && slump(6) == 0 && person::KanForelske(l[a].p, l[a].id, l[b].p, l[b].id, dag)) { l[a].partner = l[b].id; l[b].partner = l[a].id; NyttPar(e, l[a].id, l[b].id, dag, kast()); } }
		const int gaar = dag % 10 == 0 ? l[size_t(slump(int(l.size())))].id : -1; // noen dør av alder eller flytter, så det alltid kommer nye
		const Morgen m = NyMorgen(f, e, dag, gaar >= 0, 0, kast()); KREV(m.dod < 0 || int(l.size()) >= MINST_VOKSNE, "år: mord i en for liten bygd");
		for (const H& h : m.hendelser) { ut.nag += h.slag == H::Nag; ut.hat += h.slag == H::Hat; ut.fare += h.slag == H::Fare; ut.angrep += h.slag == H::Angrep; ut.megling += h.slag == H::Megling; if (h.slag == H::Dommen) ++ut.dom[int(h.dom)]; if (griperInn && h.slag == H::Hat) skilt.insert(h.a); if (h.slag == H::Rolig) skilt.erase(h.a); }
		for (int id : {m.dod, m.forvist, gaar}) if (id >= 0) { for (Folk& x : l) if (x.id != id) { const std::string navn = "N" + std::to_string(id); const auto b = x.partner == id ? person::Baand::Partner : person::Baand::Ingen; if (id == m.dod) person::Dode(x.p, id, navn, b, person::Dodsfall::Drap, dag); else person::Dro(x.p, id, navn, b, dag); if (x.partner == id) x.partner = -1; } std::erase_if(l, [&](const Folk& x) { return x.id == id; }); }
		ut.mord += m.dod >= 0; ut.minst = std::min(ut.minst, int(l.size())); if (int(l.size()) < 14 && dag % 6 == 0) kom();
		if (dag % (4 * person::AAR) == 0) for (Folk& x : l) x.lag = slump(4);
	}
	return ut;
}

static void MangeAar()
{
	int mord[5] = {}, k = 0; const int N = 60, AARENE = 40;
	for (auto [navn, god, sulter, inn] : {std::tuple{"gode år", true, false, false}, {"dårlige hus", false, false, false}, {"sult hver vinter", true, true, false}, {"dårlige hus og sult hver vinter", false, true, false}, {"det samme, men spilleren skiller dem", false, true, true}})
	{
		Aar s; s.minst = 99; for (int i = 0; i < N; ++i) { const Aar a = Bygda(uint32_t(i + 1), AARENE, god, sulter, inn); s.mord += a.mord; s.angrep += a.angrep; s.nag += a.nag; s.hat += a.hat; s.fare += a.fare; s.megling += a.megling; for (int x = 0; x < 3; ++x) s.dom[x] += a.dom[x]; s.minst = std::min(s.minst, a.minst); }
		const double t = double(N * AARENE) / 10; printf("%s, per ti år i en bygd med 14 voksne: %.1f nag, %.1f hat, %.1f farlige, %.2f angrep og %.2f mord. Venner roet noen %.1f ganger. Dommer i alt: %d tilgitt, %d soner, %d forvist\n", navn, s.nag / t, s.hat / t, s.fare / t, s.angrep / t, s.mord / t, s.megling / t, s.dom[0], s.dom[1], s.dom[2]); mord[k++] = s.mord; KREV(s.minst >= tall::MINST_FOLK, "år: bygda døde ut");
	}
	KREV(mord[0] > 0 && mord[0] * 10 <= N * AARENE / 10 * 2, "år: skal nesten aldri skje i gode år"); KREV(mord[3] * 8 >= N * AARENE && mord[3] * 5 <= N * AARENE, "år: i harde år skal det være omtrent ett på fem til åtte år"); KREV(mord[3] > 3 * mord[0] && mord[4] * 4 < mord[3], "år: livet folk har, og det spilleren gjør, skal ha noe å si");
	const Aar a = Bygda(5, 20, false, true, false), b = Bygda(5, 20, false, true, false); KREV(a.mord == b.mord && a.hat == b.hat && a.nag == b.nag, "samme start skal gi samme bygd");
}

int main()
{
	Forhistorien(); Aarsakene(); SporOgOppgjor(); LagringOgTekst(); MangeAar();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
