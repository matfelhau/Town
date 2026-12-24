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
	Morgen Dag(uint32_t slump, bool rolig = false, int vakter = 0, Sno sno = Sno::Ingen)
	{
		for (En& e : alle) person::NyDag(*e.hvem, dag);
		Morgen m = NyMorgen(f, alle, dag, Natt{rolig, vakter, sno}, slump); alt.insert(alt.end(), m.hendelser.begin(), m.hendelser.end());
		for (int id : {m.dod, m.forvist}) if (id >= 0) std::erase_if(alle, [&](const En& e) { return e.id == id; });
		++dag; return m;
	}
	int Naar(H::Slag s) const { for (size_t i = 0; i < alt.size(); ++i) if (alt[i].slag == s) return int(i); return -1; }
};
static bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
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
	{ Gjeng g(3); person::Endre(*g.E(1).hvem, 2, "N2", 90, Aarsak::Ingen, 1); g.E(1).aldri = {2}; for (uint32_t i = 0; i < 50; ++i) NyttPar(g.alle, 2, 3, 1, i); KREV(!g.hvem[0].kjente.count(3), "sjalusi: ikke på en hen aldri kunne blitt glad i"); }
}

// Det som øker faren: lite mat, nød, sinne, sorg, og de få som er født farlige. Uten noe av dette er alt som før
static void Pressene()
{
	KREV(Knapphet(0) == 100 && Knapphet(KNAPP_DAGER) == 0 && Knapphet(500) == 0, "knapphet: grensene"); for (int d = 0; d < 20; ++d) KREV(Knapphet(d) >= Knapphet(d + 1), "knapphet: mer mat skal ikke gjøre det verre");
	{
		Gjeng g(2); En& e = g.E(1); KREV(Press(e, 1, 0) == 0, "press: ingenting når alt er bra"); const auto mer = [&](auto endre, int knapp, const char* hva) { Person p = *e.hvem; En x = e; x.hvem = &p; endre(x); KREV(Press(x, 5, knapp) > 0 && Press(x, 5, knapp) < 60, std::string("press: ") + hva); };
		mer([](En& x) { x.sulten = true; }, 0, "sult"); mer([](En& x) { x.fryser = true; }, 0, "kulde"); mer([](En& x) { x.humor = 20; }, 0, "sinne"); mer([](En& x) { x.farlig = true; }, 0, "født farlig"); mer([](En& x) { x.hvem->tap = 50; x.hvem->tapDod = true; x.hvem->tapDag = 1; }, 0, "sorg"); mer([](En&) {}, 100, "tomt lager");
		En x = e; x.sulten = x.fryser = x.farlig = true; x.humor = 0; KREV(Press(x, 1, 100) == 100, "press: høyst 100");
	}
	{ int n = 0, ulike = 0; for (uint32_t dal = 1; dal <= 500; ++dal) for (int id = 1; id <= 100; ++id) { n += Farlig(dal, id); ulike += Farlig(dal, id) != Farlig(dal + 1, id); KREV(Farlig(dal, id) == Farlig(dal, id), "farlig: samme svar hver gang"); } printf("%.1f av 100 er født farlige\n", n / 500.0); KREV(n > 1000 && n < 2000 && ulike > 1500, "farlig: noen få, og ikke de samme i alle daler"); }
	const auto dag = [](Gjeng& g, uint32_t slump, int knapp) { for (En& e : g.alle) person::NyDag(*e.hvem, g.dag); Natt n; n.knapp = knapp; const Morgen m = NyMorgen(g.f, g.alle, g.dag, n, slump); g.alt.insert(g.alt.end(), m.hendelser.begin(), m.hendelser.end()); for (int id : {m.dod, m.forvist}) if (id >= 0) std::erase_if(g.alle, [&](const En& e) { return e.id == id; }); ++g.dag; return m; };
	// lite på lageret: bare de som alt misliker hverandre og er sammen, krangler om maten
	int krangler[2] = {}; for (uint32_t i = 0; i < 300; ++i) for (int tomt : {0, 1})
	{
		Gjeng g(6); person::Endre(*g.E(1).hvem, 2, "N2", -20, Aarsak::Ulike, 1); person::Endre(*g.E(3).hvem, 4, "N4", -20, Aarsak::Ulike, 1); g.E(1).naer = {2, 5}; g.E(5).naer = {1, 2}; for (int d = 0; d < 6; ++d) dag(g, Tall(i, d), tomt * 100);
		krangler[tomt] += g.hvem[0].kjente[2].aarsak == Aarsak::Mat; KREV(!g.hvem[4].kjente.count(1) && !g.hvem[0].kjente.count(5) && g.hvem[2].kjente[4].aarsak != Aarsak::Mat, "knapphet: bare de som misliker hverandre og er sammen");
	}
	KREV(!krangler[0] && krangler[1] > 50 && krangler[1] < 200, "knapphet: feil andel krangler, " + std::to_string(krangler[1]));
	// den som er født farlig, trenger ingen grunn. Varslene er de samme, og familien og barna er trygge
	int farlig = 0, uro = 0; for (uint32_t i = 0; i < 400; ++i)
	{
		Gjeng g(9); for (En& e : g.alle) { e.humor = 60; for (int k = 1; k <= 9; ++k) if (k != e.id) e.naer.push_back(k); } g.E(1).farlig = true; g.E(1).partner = 2; g.E(1).familie = {3}; g.E(9).voksen = false; int varsel[3] = {};
		for (int d = 0; d < 8 * person::AAR; ++d)
		{
			const Morgen m = dag(g, Tall(i + 900, d), 0); bool over = false;
			for (const H& h : m.hendelser) { if (h.slag <= H::Fare) { KREV(h.a == 1 && h.b > 3 && h.b < 9 && h.aarsak == Aarsak::Mork, "farlig: feil person eller grunn"); varsel[int(h.slag)] = g.dag; } uro += h.slag == H::Uro; KREV(h.slag != H::Uro || (h.a == 1 && (h.b < 0 || h.b > 3)), "farlig: folk merker noe ved feil person"); if (h.slag == H::Angrep || h.slag == H::Savnet || h.slag == H::Mord) { KREV(varsel[0] && varsel[1] > varsel[0] && varsel[2] > varsel[1] && g.dag >= varsel[2] + FARE_VENT, "farlig: skal varsles som alle andre"); over = true; } }
			if (over) { ++farlig; break; }
		}
	}
	printf("Av 400 som er født farlige og aldri blir stanset, angriper %d noen innen åtte år. Folk merket noe %d ganger\n", farlig, uro); KREV(farlig > 100 && farlig < 400 && uro > 400, "farlig: skal ofte, men ikke alltid, ende ille");
	{ Gjeng g(9); for (En& e : g.alle) { e.humor = 60; for (int k = 1; k <= 9; ++k) if (k != e.id) e.naer.push_back(k); } for (int d = 0; d < 20 * person::AAR; ++d) dag(g, Tall(3, d), 0); KREV(g.alt.empty(), "uten grunn: i en rolig bygd skjer ingenting"); }
	// jo mer press, jo flere av de samme feidene ender ille, også når venner prøver å snakke
	const auto ille = [&](auto endre, int knapp) { int n = 0; for (uint32_t i = 0; i < 600; ++i) { Gjeng g(7); g.Hat(1, 2); g.E(1).humor = 45; for (int v : {3, 4}) { person::Endre(*g.E(1).hvem, v, "V", 60, Aarsak::Ingen, 1); person::Endre(*g.E(v).hvem, 1, "N1", 60, Aarsak::Ingen, 1); } endre(g.E(1)); for (int d = 0; d < 40; ++d) if (dag(g, Tall(i + 40, d), knapp); g.Naar(H::Angrep) >= 0 || g.Naar(H::Mord) >= 0) { ++n; break; } } return n; };
	const int rolig = ille([](En&) {}, 0), tomt = ille([](En&) {}, 100), sulten = ille([](En& e) { e.sulten = true; }, 0), alt = ille([](En& e) { e.sulten = e.fryser = e.farlig = true; }, 0); printf("Av 600 like feider ender %d ille uten nød, %d med tomt lager, %d når hen sulter, og %d når alt er galt\n", rolig, tomt, sulten, alt); KREV(rolig < tomt && tomt < sulten && sulten <= alt, "press: mer nød skal gi flere som ender ille");
	// i en stor by når en venn man ikke møter, dårligere inn. I en liten ser alle hverandre
	const auto med = [&](int voksne, bool naer, int knapp) { int n = 0; for (uint32_t i = 0; i < 400; ++i) { Gjeng g(voksne); g.Hat(1, 2); g.E(1).humor = 45; for (int v : {3, 4}) { if (naer) g.E(1).naer.push_back(v); person::Endre(*g.E(1).hvem, v, "V", 60, Aarsak::Ingen, 1); person::Endre(*g.E(v).hvem, 1, "N1", 60, Aarsak::Ingen, 1); } for (int d = 0; d < 40; ++d) if (dag(g, Tall(i + 70, d), knapp); g.Naar(H::Angrep) >= 0 || g.Naar(H::Mord) >= 0) { ++n; break; } } return n; };
	const int liten = med(LITEN_BY, false, 0), stor = med(60, false, 0), storNaer = med(60, true, 0); printf("Av 400 feider der hen har to venner, ender %d ille i en liten by, %d i en stor der de ikke møtes, og %d i en stor der de er sammen\n", liten, stor, storNaer);
	KREV(liten == med(LITEN_BY, true, 0), "venner: i en liten by når alle inn"); KREV(stor > storNaer * 11 / 10, "venner: i en stor by må de møtes");
	KREV(Tekst({H::Uro, 1}, "Mira", "") == "People go quiet when Mira walks by" && Tekst({H::Uro, 1, 2}, "Mira", "Bo") == "Mira was seen standing outside Bo's door in the night", "uro: teksten");
}

static void SporOgOppgjor()
{
	int sett = 0, avslort = 0, uoppklart = 0, tilstod = 0, uskyldig = 0, dom[3] = {}, saker = 0, feilDom = 0, romte = 0; std::vector<int> dager;
	for (uint32_t i = 0; i < 1500; ++i)
	{
		Gjeng g(8); g.Hat(1, 2); person::Endre(*g.E(3).hvem, 2, "N2", -80, Aarsak::Krangel, 1); g.hvem[2].kjente[2].aarsak = Aarsak::Krangel; g.E(4).partner = 2; for (int v : {5, 6}) person::Endre(*g.E(v).hvem, 1, "N1", 50, Aarsak::Ingen, 1);
		int d = 0; Morgen m; for (; d < 80 && m.dod < 0; ++d) { g.hvem[0].kjente[2].tall = -100; m = g.Dag(Tall(i, d)); } if (m.dod < 0) continue;
		KREV(m.dod == 2, "sak: feil offer"); if (m.dod != 2) continue;
		++saker; const bool vet = m.hendelser.size() > 1 && std::any_of(m.hendelser.begin(), m.hendelser.end(), [](const H& h) { return h.slag == H::Avslort; }); sett += vet; const int start = g.dag; bool domt = false, feilt = false, romt = false;
		for (const H& h : m.hendelser) if (h.slag == H::Mord) KREV((h.a == 1) == vet && (h.a >= 0) == vet && (vet || h.aarsak == Aarsak::Ingen), "sak: beskjeden røper den skyldige");
		KREV(g.f.saker.size() == 1 && g.f.saker[0].sorg == std::vector<int>{4}, "sak: hvem som sørger");
		for (int k = 0; k < SAK_DAGER + 3 && !g.f.saker.empty(); ++k)
		{
			const bool for_ = g.f.saker[0].avslort; const int anklaget = g.f.saker[0].domt >= 0 ? g.f.saker[0].domt : 1; m = g.Dag(Tall(i + 77777, k)); KREV(m.dod < 0, "sak: nytt mord mens saken går");
			for (const H& h : m.hendelser)
			{
				if (h.slag == H::Mistanke && h.a != 1) { ++uskyldig; KREV(h.a == 3 || std::any_of(g.alt.begin(), g.alt.end(), [&](const H& x) { return x.slag == H::Redskap && x.a == h.a; }), "sak: mistenkte uten grunn"); } if (h.slag == H::Avslort) { KREV(h.a == 1, "sak: feil person avslørt"); dager.push_back(g.dag - start); }
				if ((h.slag == H::Vitne || h.slag == H::Funn)) KREV(h.a < 0, "sak: sporet røper noen"); tilstod += h.slag == H::Tilstod; uoppklart += h.slag == H::Uoppklart; feilt |= h.slag == H::Overbevist; if (h.slag == H::Overbevist) KREV(std::any_of(g.alt.begin(), g.alt.end(), [&](const H& x) { return x.slag == H::Mistanke && x.a == h.a; }), "sak: feil person skal ha vært mistenkt"); if (h.slag == H::Romte) { romt = true; KREV(h.a == 1 && m.forvist == 1 && g.f.romt.size() == 1 && g.f.romt[0].id == 1, "rømming: den skyldige er borte"); }
				if (h.slag == H::Dommen) { domt = true; ++dom[int(h.dom)]; KREV(for_ && h.a == anklaget && m.stemmer.size() == 6, "oppgjør: alle voksne unntatt den skyldige skal mene noe, og dagen etter"); int n[3] = {}; for (const Stemme& s : m.stemmer) { ++n[int(s.dom)]; KREV(!s.grunn.empty() && s.id != anklaget && s.id != 2, "oppgjør: mangler grunn"); } KREV(n[int(h.dom)] == *std::max_element(n, n + 3), "oppgjør: flertallet avgjør"); KREV((m.forvist == anklaget) == (h.dom == Dom::Forvist), "oppgjør: forvist"); if (h.dom == Dom::Soner) KREV(Soner(g.f, anklaget, g.dag) && !Soner(g.f, anklaget, g.dag + SONING), "oppgjør: soning tar slutt"); }
			}
			if (!g.f.saker.empty()) for (auto [id, n] : g.f.saker[0].mistanke) KREV(id == 1 || n <= UTEN_BEVIS, "sak: bevis mot en uskyldig");
		}
		KREV(g.f.saker.empty() && domt == ((g.Naar(H::Avslort) >= 0 && !romt) || feilt) && g.f.gamle.size() == size_t(feilt || g.Naar(H::Uoppklart) >= 0), "sak: skal ende"); avslort += (domt || romt) && !feilt; feilDom += feilt; romte += romt;
	}
	std::sort(dager.begin(), dager.end());
	printf("Av %d mord ble %d sett med en gang, %d oppklart til slutt (%d med tilståelse) og %d aldri. %d ganger ble en uskyldig mistenkt, og %d ganger dømt. %d rømte. Dommer: %d tilgitt, %d soner, %d forvist\n", saker, sett, avslort, tilstod, uoppklart, uskyldig, feilDom, romte, dom[0], dom[1], dom[2]);
	KREV(saker > 500 && avslort + uoppklart + feilDom == saker && avslort * 100 > saker * 60 && uoppklart * 100 > saker * 3, "sak: for lett eller vanskelig å oppklare"); KREV(uskyldig > 20, "sak: uskyldige skal kunne mistenkes"); KREV(feilDom > 5 && feilDom * 100 < saker * 10, "sak: feil person skal dømmes en sjelden gang"); KREV(romte > 10 && romte * 100 < saker * 25, "sak: noen skal rømme");

	// hvem folk er, avgjør
	const auto doms = [](auto endre, int voksne = 6) { Gjeng g(voksne); Sak s; s.offer = 99; s.skyldig = 1; s.navn = "Bo"; s.avslort = true; s.dag = s.avslortDag = 1; s.aarsak = Aarsak::Sjalusi; endre(g, s); g.f.saker.push_back(s); g.dag = 2; for (const H& h : g.Dag(1).hendelser) if (h.slag == H::Dommen) return h.dom; return Dom::Antall; };
	KREV(doms([](Gjeng&, Sak&) {}) == Dom::Soner, "oppgjør: vanlig"); KREV(doms([](Gjeng& g, Sak& s) { s.sorg = {2, 3, 4}; for (int v : s.sorg) person::Endre(*g.E(v).hvem, 1, "N1", -60, Aarsak::Svik, 1); }) == Dom::Forvist, "oppgjør: de som sørger, er strenge");
	KREV(doms([](Gjeng& g, Sak&) { for (int v : {2, 3, 4}) person::Endre(*g.E(v).hvem, 1, "N1", 60, Aarsak::Ingen, 1); }) == Dom::Tilgitt, "oppgjør: venner er milde"); KREV(doms([](Gjeng&, Sak& s) { s.aarsak = Aarsak::Mat; }) == Dom::Tilgitt, "oppgjør: sult forstår de"); KREV(doms([](Gjeng& g, Sak& s) { s.aarsak = Aarsak::Mat; g.f.straffer.push_back({1, Dom::Tilgitt, 0}); }) == Dom::Forvist, "oppgjør: andre gang"); KREV(doms([](Gjeng& g, Sak&) { g.f.straffer.push_back({1, Dom::Tilgitt, 0}); }, 2) == Dom::Soner, "oppgjør: ingen forvises når bare to er igjen");
	{ Gjeng g(6); Sak s; s.offer = 99; s.skyldig = 77; s.dag = 1; g.f.saker.push_back(s); g.Dag(1); KREV(g.f.saker.empty() && g.Naar(H::Uoppklart) >= 0, "sak: den skyldige er borte"); }
	{ Feider f; Sak s; s.skyldig = 1; s.mistanke = {{1, 55}, {2, 70}, {3, 20}}; f.saker.push_back(s); KREV((Mistenkte(f) == std::vector<int>{2, 1}), "mistenkte: feil liste"); }
}

// De godkjente idéene om mord og etterforskning. Id-en i idébanken står ved hver
static void Etterforskning()
{
	const auto sak = [](Gjeng& g, auto endre) { Sak s; s.offer = 99; s.navn = "Bo"; s.skyldig = 1; s.skyldigNavn = "N1"; s.dag = 1; s.aarsak = Aarsak::Sjalusi; endre(s); g.f.saker.push_back(s); g.dag = 2; };
	const auto teller = [&](H::Slag slag, int dager, auto endre, Sno sno = Sno::Ingen, int voksne = 8) { int n = 0; for (uint32_t i = 0; i < 1000; ++i) { Gjeng g(voksne); sak(g, endre); for (int d = 0; d < dager; ++d) g.Dag(Tall(i, d), false, 0, sno); n += g.Naar(slag) >= 0; } return n; }; const auto ingen = [](Sak&) {};
	// r7-001
	const int spor = teller(H::Snospor, 8, ingen, Sno::Ligger); KREV(spor > 650 && !teller(H::Snospor, 8, ingen, Sno::Faller) && !teller(H::Snospor, 8, ingen) && !teller(H::Snospor, 8, [](Sak& s) { s.dag = -5; }, Sno::Ligger), "snø: spor finnes de første dagene, hvis det ikke snør igjen");
	// r7-002
	const auto vitne = [](Sak& s) { s.vitne = 4; }; const int taus = teller(H::Snakker, 5, vitne), glad = teller(H::Snakker, 5, [](Sak& s) { s.vitne = 4; s.sorg = {4}; }); KREV(taus > 100 && taus < 500 && glad > taus * 3 / 2 && !teller(H::Snakker, 5, ingen), "vitne: tier en stund, men ikke så lenge når det var glad i den døde");
	// r7-003
	KREV(teller(H::Redskap, 10, [](Sak& s) { s.redskap = 1; }) > 300 && !teller(H::Redskap, 10, ingen), "redskap: skal kunne avsløre noen");
	// r7-004: feil person dømmes, og sannheten kommer senere
	int feilt = 0, angret = 0; for (uint32_t i = 0; i < 400; ++i)
	{
		Gjeng g(8); sak(g, [](Sak& s) { s.mistanke = {{3, UTEN_BEVIS}}; s.sorg = {4}; }); person::Endre(g.hvem[4], 3, "N3", 100, Aarsak::Ingen, 1); // 5 er glad i 3, og tilgir
	 for (int d = 0; d < SAK_DAGER + 3; ++d) g.Dag(Tall(i, d)); if (g.f.gamle.empty() || g.f.gamle[0].domt < 0) continue;
		++feilt; const Sak s = g.f.gamle[0]; KREV(s.domt == 3 && !s.dommere.empty() && !Har(s.dommere, 3) && g.f.straffer.size() == 1 && g.f.straffer[0].id == 3 && person::Til(g.hvem[3], 3) <= Forhold::Bekjent, "feil mann: skal dømmes som en skyldig"); const size_t til = g.alt.size(); KREV(Tynget(g.f, 1, g.dag), "feil mann: den skyldige bærer på det");
		for (int d = 0; d < 20 * person::AAR && !g.f.gamle.empty(); ++d) g.Dag(Tall(i + 999, d)); if (!g.f.gamle.empty()) continue;
		++angret; for (int d = 0; d < 3; ++d) g.Dag(Tall(i + 55, d)); int angrer = 0, domt = 0; for (size_t k = til; k < g.alt.size(); ++k) { angrer += g.alt[k].slag == H::Angrer && g.alt[k].a == 3; domt += g.alt[k].slag == H::Dommen && g.alt[k].a == 1; } KREV(angrer == 1 && domt == 1 && g.f.saker.empty(), "feil mann: den rette dømmes til slutt");
		KREV(std::none_of(g.f.straffer.begin(), g.f.straffer.end(), [](const Straff& x) { return x.id == 3; }), "feil mann: straffen strykes"); KREV(!Har(s.dommere, 5) && std::none_of(g.hvem[4].historie.begin(), g.hvem[4].historie.end(), [](const person::Minne& x) { return x.slag == person::Minne::Angret; }), "feil mann: den som tilga, har ingenting å angre"); for (int v : s.dommere) KREV(std::any_of(g.hvem[size_t(v - 1)].historie.begin(), g.hvem[size_t(v - 1)].historie.end(), [](const person::Minne& x) { return x.slag == person::Minne::Angret && x.navn == "N3"; }) == (v != 1), "feil mann: de som dømte, må leve med det");
	}
	printf("Av 400 saker der en uskyldig var mest mistenkt, ble %d dømt. %d av dem fikk navnet sitt renvasket innen tjue år\n", feilt, angret); KREV(feilt > 100 && angret > feilt / 2, "feil mann: for sjelden");
	// r7-005
	{ Gjeng g(6); sak(g, [](Sak& s) { s.sorg = {4}; }); KREV(Tynget(g.f, 1, 2) && Tynget(g.f, 4, 2) && !Tynget(g.f, 5, 2) && Humor(g.f, 1, 2) .size() == Humor(g.f, 4, 2).size(), "skyld: synes, men røper ikke hvem"); int foer = 0, etter = 0; for (uint32_t i = 0; i < 4000; ++i) for (bool sent : {false, true}) { Gjeng k(6); sak(k, ingen); k.dag = sent ? SAK_DAGER : 2; k.Dag(Tall(i, 3)); (sent ? etter : foer) += k.Naar(H::Tilstod) >= 0; } KREV(etter > foer * 2, "skyld: blir tyngre med tiden"); }
	// r7-007
	{ Gjeng a(6), b(6); for (Gjeng* g : {&a, &b}) { sak(*g, [&](Sak& s) { s.aarsak = Aarsak::Krangel; s.sinne = g == &a; s.avslort = true; s.avslortDag = 1; }); g->Dag(1); } const auto mild = [](const Gjeng& g) { return g.f.straffer[0].dom; }; KREV(mild(a) == Dom::Tilgitt && mild(b) == Dom::Soner, "sinne: dømmes mildere"); }
	// r7-008
	{ const auto lyver = [](Sak& s) { s.logner = 4; s.alibi = {1}; }; KREV(teller(H::Lognen, 10, lyver) > 300 && !teller(H::Lognen, 10, ingen), "alibi: løgnen skal kunne sprekke"); int med = 0, uten = 0; for (uint32_t i = 0; i < 1000; ++i) for (bool a : {false, true}) { Gjeng g(8); sak(g, [&](Sak& s) { if (a) s.alibi = {1}; }); for (int d = 0; d < 8; ++d) g.Dag(Tall(i, d)); (a ? med : uten) += g.Naar(H::Avslort) >= 0; } KREV(med * 5 < uten * 4, "alibi: skal hjelpe"); }
	// r7-009
	{ int savnet = 0; for (uint32_t i = 0; i < 300; ++i) { Gjeng g(6); g.Hat(1, 2); g.E(2).ute = true; Morgen m; int d = 0; for (; d < 60 && m.dod < 0; ++d) m = g.Dag(Tall(i, d)); if (m.dod < 0) continue; ++savnet; KREV(m.savnet && g.Naar(H::Mord) < 0 && g.Naar(H::Savnet) >= 0 && Mistenkte(g.f).empty() && !Utrygg(g.f, g.dag), "savnet: ingen vet at det var et mord"); int k = 0; for (; k < 9 && g.Naar(H::Funnet) < 0; ++k) { KREV(g.f.saker.size() == 1 && g.f.saker[0].skjult && g.Naar(H::Avslort) < 0, "savnet: ingen leter ennå"); g.Dag(Tall(i, 100 + k)); } KREV(k >= 1 && k <= FUNNET_SENT + 1 && Utrygg(g.f, g.dag - 1), "savnet: skal bli funnet"); } KREV(savnet > 100, "savnet: for sjelden"); }
	// r7-010
	{ Gjeng g(6); sak(g, ingen); KREV(Utrygg(g.f, 1) && Utrygg(g.f, UTRYGG) && !Utrygg(g.f, 1 + UTRYGG) && Humor(g.f, 5, 2).size() == 1, "utrygg: en stund etterpå"); }
	// r7-011
	KREV(teller(H::Romte, 6, [](Sak& s) { s.mistanke[1] = ROMMER; }) > 100 && !teller(H::Romte, 6, [](Sak& s) { s.mistanke[1] = ROMMER; }, Sno::Ingen, tall::MINST_FOLK), "rømming: bare når bygda tåler det");
	// r7-012
	{ int svar = 0; for (uint32_t i = 0; i < 200; ++i) { Gjeng g(6); Sak s; s.offer = 99; s.navn = "Bo"; s.skyldig = 77; s.skyldigNavn = "Gone"; s.dag = 1; g.f.gamle.push_back(s); KREV(Historier(g.f, 5).empty() && Historier(g.f, 1 + person::AAR).size() == 1, "gammel sak: blir en historie"); for (int d = 0; d < 20 * person::AAR; ++d) g.Dag(Tall(i, d)); const int n = g.Naar(H::Gammelt); svar += n >= 0; if (n >= 0) KREV(Tekst(g.alt[size_t(n)], "", "").find("Gone killed Bo") != std::string::npos && g.f.gamle.empty() && g.f.saker.empty(), "gammel sak: svaret nevner navnene"); } printf("Etter tjue år har %d av 200 gamle saker fått svar\n", svar); KREV(svar > 80 && svar < 170, "gammel sak: feil sjanse"); }
}

static void LagringOgTekst()
{
	Feider f; f.sistMord = 31; f.feider = {{1, 2, Trussel::Hat, 4, {0, 3, 7, 0}}, {5, 6, Trussel::Fare, 1, {0, 1, 2, 3}}}; Sak s; s.offer = 9; s.skyldig = 1; s.dag = 31; s.navn = "Bo"; s.aarsak = Aarsak::Mat; s.avslort = s.tilstod = true; s.avslortDag = 33; s.mistanke = {{1, 100}, {4, 55}}; s.sorg = {3, 4}; s.sinne = s.skjult = s.snoBorte = true; s.vitne = 5; s.redskap = 6; s.logner = 7; s.domt = 8; s.domtNavn = "Ida the Old"; s.skyldigNavn = "Per"; s.alibi = {4, 5}; s.dommere = {9}; f.saker = {s}; f.gamle = {s, s}; f.romt = {{3, "Kai", "Bo", 44}}; s.navn = ""; s.sorg.clear(); f.saker.push_back(s); f.straffer = {{8, Dom::Forvist, 5}, {7, Dom::Tilgitt, 6}};
	std::ostringstream o; Skriv(o, f); Feider g; std::istringstream i(o.str() + "slutt"); std::string rest; KREV(Les(i, g) && g == f && (i >> rest) && rest == "slutt", "lagring: noe ble borte"); const std::string t = o.str(); for (size_t n = 0; n + 1 < t.size(); ++n) if (t[n] == ' ') { std::istringstream x(t.substr(0, n)); Feider h; KREV(!Les(x, h), "lagring: en avkuttet fil skal avvises"); }
	std::set<std::string> ulike; for (int k = 0; k < H::Antall; ++k) { H h; h.slag = H::Slag(k); h.a = 1; h.b = 2; h.aarsak = Aarsak::Sjalusi; const std::string x = Tekst(h, "Mira", "Bo", "Ned"); KREV(!x.empty() && x.size() < 80, "tekst: tom eller for lang: " + x); ulike.insert(x); } KREV(ulike.size() == H::Antall, "tekst: like");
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
			En n; n.id = x.id; n.navn = "N" + std::to_string(x.id); n.hvem = &x.p; n.humor = person::Humor(person::Grunner(x.p, t)); n.sulten = noed && x.id % 2; n.fryser = noed && x.id % 4 == 1; n.mett = !n.sulten; n.partner = x.partner; for (const Folk& y : l) if (y.id != x.id && y.lag == x.lag && !skilt.count(x.id) && !skilt.count(y.id)) n.naer.push_back(y.id); e.push_back(n);
		}
		for (int k = 0; k < 9; ++k) { const size_t a = size_t(slump(int(l.size()))), b = size_t(slump(int(l.size()))); if (a == b) continue; person::Prat(l[a].p, l[a].id, e[a].navn, e[a].humor, l[b].p, l[b].id, e[b].navn, e[b].humor, dag, kast()); if (l[a].partner < 0 && l[b].partner < 0 && slump(6) == 0 && person::KanForelske(l[a].p, l[a].id, l[b].p, l[b].id, dag)) { l[a].partner = l[b].id; l[b].partner = l[a].id; NyttPar(e, l[a].id, l[b].id, dag, kast()); } }
		const int gaar = dag % 10 == 0 ? l[size_t(slump(int(l.size())))].id : -1; // noen dør av alder eller flytter, så det alltid kommer nye
		const Morgen m = NyMorgen(f, e, dag, Natt{gaar >= 0, 0, !vinter ? Sno::Ingen : slump(4) ? Sno::Ligger : Sno::Faller}, kast()); KREV(m.dod < 0 || int(l.size()) >= MINST_VOKSNE, "år: mord i en for liten bygd");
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
	// Grensene er satt etter det spilleren rekker å oppleve, for ett år er nesten to timer. I selve spillet, med rundt 30 folk, er målet et angrep eller drap omtrent hvert 15. til 20. år i en god bygd og hvert 10. i en vanlig, og med ti folk i en hard bygd hvert 3. til 4.
	// Bygdene her er strengere enn spillet: ingen får flere hus, halvparten sulter hver eneste vinter, og ingen gjør noe med det. Derfor ligger grensen for harde år høyere enn målet
	KREV(mord[0] > 0 && mord[0] * 10 <= N * AARENE / 10 * 4, "år: skal sjelden skje i gode år"); KREV(mord[3] * 4 >= N * AARENE && mord[3] * 3 <= N * AARENE * 2, "år: når halve bygda sulter hver vinter, skal det være omtrent ett på halvannet til fire år"); KREV(mord[3] > 3 * mord[0] && mord[4] * 4 < mord[3], "år: livet folk har, og det spilleren gjør, skal ha noe å si");
	const Aar a = Bygda(5, 20, false, true, false), b = Bygda(5, 20, false, true, false); KREV(a.mord == b.mord && a.hat == b.hat && a.nag == b.nag, "samme start skal gi samme bygd");
}

// En som er på reise, er ikke hjemme om morgenen, men kommer igjen. Saken og feiden venter så lenge
static void Reiser()
{
	const auto dag = [](Gjeng& g, uint32_t slump, std::vector<int> borte) { Natt n; n.borte = std::move(borte); const Morgen m = NyMorgen(g.f, g.alle, g.dag, n, slump); g.alt.insert(g.alt.end(), m.hendelser.begin(), m.hendelser.end()); ++g.dag; return m; };
	const auto ut = [](Gjeng& g, int id) { const En e = g.E(id); std::erase_if(g.alle, [&](const En& x) { return x.id == id; }); return e; };
	int avslort = 0, hjemme = 0; for (uint32_t i = 0; i < 300; ++i)
	{
		Gjeng g(8); Sak s; s.offer = 99; s.navn = "Bo"; s.skyldig = 1; s.skyldigNavn = "N1"; s.dag = 1; s.aarsak = Aarsak::Sjalusi; g.f.saker.push_back(s); g.dag = 2; const En reisende = ut(g, 1);
		for (int d = 0; d < 4; ++d) { dag(g, Tall(i, d), {1}); KREV(g.f.saker.size() == 1 && g.f.gamle.empty() && g.alt.empty(), "reise: saken skal vente på den skyldige, og ingenting skal røpe hvem det er"); }
		g.alle.push_back(reisende); for (int d = 0; d < 6; ++d) dag(g, Tall(i + 77, d), {}); avslort += g.Naar(H::Avslort) >= 0;
		{ Gjeng k(8); k.f.saker.push_back(s); k.dag = 2; for (int d = 0; d < 6; ++d) dag(k, Tall(i + 77, d), {}); hjemme += k.Naar(H::Avslort) >= 0; }
		{ Gjeng k(8); k.f.saker.push_back(s); k.dag = 2; ut(k, 1); dag(k, i, {}); KREV(k.f.saker.empty() && k.f.gamle.size() == 1 && k.Naar(H::Uoppklart) >= 0, "reise: den som er borte for godt, blir aldri funnet"); }
		{ Gjeng k(8); k.f.saker.push_back(s); k.dag = 1 + SAK_DAGER; ut(k, 1); dag(k, i, {1}); KREV(k.f.saker.empty() && k.Naar(H::Uoppklart) >= 0, "reise: en lang reise holder ikke saken åpen for alltid"); }
	}
	KREV(hjemme > 40 && avslort >= hjemme * 3 / 4, "reise: den skyldige skal avsløres omtrent like ofte som en som aldri dro, " + std::to_string(avslort) + " mot " + std::to_string(hjemme));
	for (const int hvem : {1, 3}) // den skyldige, og en uskyldig bygda er sikker på
	{
		Gjeng g(8); Sak s; s.offer = 99; s.navn = "Bo"; s.skyldig = 1; s.skyldigNavn = "N1"; s.dag = 1; s.avslort = true; s.avslortDag = 1; if (hvem == 3) { s.domt = 3; s.domtNavn = "N3"; } g.f.saker.push_back(s); g.dag = 2; const En reisende = ut(g, hvem);
		dag(g, 1, {hvem}); dag(g, 2, {hvem}); KREV(g.f.saker.size() == 1 && g.f.straffer.empty() && g.f.gamle.empty(), "reise: ingen dømmes før de er hjemme"); g.alle.push_back(reisende); dag(g, 3, {}); KREV(g.f.saker.empty() && g.f.straffer.size() == 1 && g.f.straffer[0].id == hvem && g.Naar(H::Dommen) >= 0, "reise: dommen skal falle når hen er hjemme");
	}
	{ Gjeng g(6); Sak s; s.offer = 99; s.navn = "Bo"; s.skyldig = 1; s.skyldigNavn = "N1"; s.dag = 1; g.f.gamle.push_back(s); g.dag = 1000; ut(g, 1); for (int d = 0; d < 40 * person::AAR; ++d) dag(g, Tall(9, d), {1}); KREV(g.f.gamle.size() == 1, "reise: et gammelt spor skal ikke la den skyldige slippe unna"); }
	for (const int hvem : {1, 2}) // den som hater, og den som er hatet
	{
		Gjeng g(6); g.f.feider = {{1, 2, Trussel::Hat, 4, {0, 3, 7, 0}}, {4, 5, Trussel::Nag, 1, {0, 1, 0, 0}}}; person::Endre(*g.E(1).hvem, 2, "N2", -95, Aarsak::Sjalusi, 1); g.dag = 20; ut(g, hvem);
		for (int d = 0; d < 5; ++d) dag(g, Tall(3, d), {hvem}); const auto x = std::find_if(g.f.feider.begin(), g.f.feider.end(), [](const Feiden& y) { return y.fra == 1 && y.mot == 2; });
		KREV(x != g.f.feider.end() && x->trinn == Trussel::Hat && x->dager == 0 && x->varslet[2] == 7 && std::none_of(g.alt.begin(), g.alt.end(), [](const H& h) { return h.a == 1; }) && std::count_if(g.f.feider.begin(), g.f.feider.end(), [](const Feiden& y) { return y.fra == 1; }) == 1, "reise: fiendskapet skal ikke glemmes"); dag(g, 5, {}); KREV(std::none_of(g.f.feider.begin(), g.f.feider.end(), [](const Feiden& y) { return y.fra == 1; }), "reise: den som ikke kommer igjen, har ingen feide");
	}
}

int main()
{
	Forhistorien(); Reiser(); Aarsakene(); Pressene(); SporOgOppgjor(); Etterforskning(); LagringOgTekst(); MangeAar();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
