// Prøver allierte som ber oss om hjelp, se Bistand.h: hvem som spør, at folk her avgjør, at et nei koster, at de som går slåss og kommer hjem, og at det blir fortalt. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Bistand.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
using namespace gard; using bistand::Bok; using bistand::Svaret; using bistand::Nytt; using nabo::Aerend; using nabo::Nyhet; using nabo::Verden;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// 0 er alliert, 1 er naboen de er redd for, 2 er en fredelig nabo
static Verden Tre()
{
	Verden v; v.fro = 7; v.byer.resize(3); v.vet.resize(3); const char* navn[] = {"Oakrest", "Dunby", "Larkfield"};
	for (int i = 0; i < 3; ++i) { nabo::By& b = v.byer[size_t(i)]; b.navn = navn[i]; b.lever = b.kjenner = true; b.tillit = 60; b.hus = 6; b.x = 150 + i * 400; for (int j = 0; j < 20; ++j) b.folk.push_back({uint32_t(i + 1), j + 1, 30, Biom::Skog}); for (int j = 0; j < 3; ++j) if (j != i) b.naboer.push_back(j); v.vet[size_t(i)].dag = 1; v.vet[size_t(i)].lever = true; }
	v.Venn(0, 1) = -50; v.Venn(0, 2) = 50; return v;
}
static nabo::Bygda Vi(int dag) { nabo::Bygda vi; vi.dag = dag; vi.voksne = 8; vi.folk = 10; vi.kart = true; return vi; }

static void Reglene()
{
	const auto spor = [&](auto endre, auto endreVi, bool alliert = true) { Verden v = Tre(); allianse::Allianser a; if (alliert) allianse::Inngaa(a, v, 0, 1); endre(v); Bok b; for (int d = 20; d < 80; ++d) { nabo::Bygda vi = Vi(d); endreVi(vi); if (const auto l = bistand::NyMorgen(b, a, v, vi); !l.empty()) return l[0].b; } return bistand::Bonn{}; };
	const auto uten = [](auto&) {}; { const auto q = spor(uten, uten); KREV(q.by == 0 && q.mot == 1 && q.frist == q.dag + bistand::VENTER && q.angrep > q.frist + 1, "den allierte spør, og det er tid til å gå"); }
	KREV(spor(uten, uten, false).by < 0, "ingen allianse, ingen bønn"); KREV(spor([](Verden& v) { v.Venn(0, 1) = 60; }, uten).by < 0, "ingen fiende, ingen bønn"); KREV(spor([](Verden& v) { v.vet[1].dag = -1; }, uten).by < 0, "bygda har aldri hørt om fienden");
	KREV(spor([](Verden& v) { v.byer[1].folk.resize(7); }, uten).by < 0, "fienden er for svak"); KREV(spor(uten, [](nabo::Bygda& vi) { vi.voksne = bistand::MINST - 1; }).by < 0, "vi er for få"); KREV(spor(uten, [](nabo::Bygda& vi) { vi.tid = 3; }).by < 0, "ikke om vinteren"); KREV(spor([](Verden& v) { v.krav.by = 2; }, uten).by < 0, "ikke når vi er truet selv");
	KREV(spor([](Verden& v) { v.byer[0].x = 5000; v.byer[1].x = 5400; }, uten).by < 0, "for langt å gå");

	// nei: det koster, og det andre er slutten
	{
		Verden v = Tre(); allianse::Allianser a; allianse::Inngaa(a, v, 0, 1); Bok b; int nei = 0, spurt = 0, sist = -100; bool slutt = false;
		for (int d = 20; d < 120 && !slutt; ++d)
		{
			v.flokker.clear(); v.vet[0].dag = d; v.byer[1].ute = 0; v.byer[1].tillit = 0; while (v.byer[1].Voksne() < 20) v.byer[1].folk.push_back({2u, v.byer[1].nesteNr++ + 100, 30, Biom::Skog}); for (const auto& n : bistand::NyMorgen(b, a, v, Vi(d))) if (n.slag == Nytt::Spor) { ++spurt; KREV(d - sist >= bistand::HVILER, "de spør ikke for ofte"); sist = d; }
			if (const auto* q = bistand::Ventende(std::as_const(b)); q && d > q->frist) { const int foer = v.byer[0].tillit; const auto l = bistand::Sviktet(b, a, v, d, Svaret::Nei); ++nei; KREV(v.byer[0].tillit <= foer - bistand::SKUFFET && v.vet[0].tillit == v.byer[0].tillit, "et nei koster tillit, og bygda vet det"); KREV(l.empty() == (nei < bistand::NEI), "alliansen ryker ved det siste"); if (!l.empty()) { slutt = true; const std::string t = Tekst(v, l[0]); printf("  %s\n", t.c_str()); KREV(t == "Our alliance with Oakrest is over. We said no when they needed us", t); KREV(!allianse::Gjelder(a, 0) && !allianse::Tror(a, 0) && !v.byer[0].alliert, "ingen er alliert lenger"); } }
			std::ostringstream o; bistand::Skriv(o, b); std::istringstream i(o.str()); Bok c; KREV(bistand::Les(i, c, 3) && c == b, "lagringen"); { std::istringstream j(o.str()); Bok e; if (!b.l.empty()) KREV(!bistand::Les(j, e, 1), "en by som ikke finnes"); }
		}
		KREV(slutt && nei == bistand::NEI && spurt == nei, "de spurte to ganger");
	}
	{ // truet selv: det forstår de
		Verden v = Tre(); allianse::Allianser a; allianse::Inngaa(a, v, 0, 1); Bok b; int d = 20; while (!bistand::Ventende(std::as_const(b)) && d < 80) bistand::NyMorgen(b, a, v, Vi(d++)); const int foer = v.byer[0].tillit; KREV(bistand::Sviktet(b, a, v, d, Svaret::Truet).empty() && v.byer[0].tillit == foer && b.nei.empty(), "det koster ingenting når vi er truet selv");
	}
}

// Slaget hos dem, mange ganger: hjelpen skal bety noe, og alle skal være gjort rede for
static void Slagene()
{
	int holdt[2] = {}, falt = 0, saaret = 0, gikk = 0; constexpr int N = 400, ANTALL = 4;
	for (int k = 0; k < N; ++k) for (const bool med : {false, true})
	{
		Verden v = Tre(); v.rng = uint32_t(k * 977 + 5); allianse::Allianser a; allianse::Inngaa(a, v, 0, 1); int dag = 20, flokk = -1; if (med) { flokk = nabo::SendBistand(v, Vi(dag), 0, ANTALL); KREV(flokk >= 0, "de går"); }
		const int vei = nabo::Reise(v, nabo::VI, 0, Vi(dag)); KREV(nabo::SendMot(v, Vi(dag + vei), 1, 0) >= 0, "angriperne går"); bool slaatt = false, hjemme = false; const int tillit = v.byer[0].tillit;
		for (; dag < 40 && !hjemme; ++dag) for (const Nyhet& n : nabo::NyMorgen(v, Vi(dag + 1)))
		{
			if (n.slag == Nyhet::Hosdem && n.by == 1 && n.annen == 0 && !slaatt) { slaatt = true; holdt[med] += !n.vant; KREV((n.flokk == flokk) && (med || (!n.doede && !n.skadde)) && n.doede <= ANTALL / 2 && n.doede + n.skadde <= ANTALL, "våre i slaget"); if (med) { falt += n.doede; saaret += n.skadde; gikk += ANTALL; KREV(v.byer[0].tillit >= std::min(100, tillit + nabo::VERNET - 3), "de er takknemlige"); } }
			if (n.slag == Nyhet::Hjem && n.flokk == flokk) { hjemme = true; KREV(slaatt && n.tall + n.doede == ANTALL, "alle er gjort rede for"); }
		}
		KREV(slaatt && hjemme == med, "de slåss, og går hjem etterpå");
	}
	printf("  de holder byen: %d av %d alene, %d med fire herfra. %d av %d av våre falt, og %d ble såret\n", holdt[0], N, holdt[1], falt, gikk, saaret);
	KREV(holdt[1] > holdt[0] + N / 20 && falt > 0 && falt * 6 < gikk, "hjelpen skal bety noe, og de fleste kommer hjem");
	{ // ingen angriper: de blir i noen dager, og går hjem
		Verden v = Tre(); v.byer[1].lever = v.byer[2].lever = false; const int flokk = nabo::SendBistand(v, Vi(20), 0, 2); const int vei = nabo::Reise(v, nabo::VI, 0, Vi(20)); int hjem = 0; bool der = false; for (int d = 21; d < 40; ++d) { for (const Nyhet& n : nabo::NyMorgen(v, Vi(d))) if (n.slag == Nyhet::Hjem && n.flokk == flokk) { hjem = d; KREV(n.tall == 2, "begge er med hjem"); } for (const auto& f : v.flokker) if (f.id == flokk && f.vist && !f.hjem) { der = true; KREV(nabo::Gaatt(f, Vi(d), 0.5) == 1, "de står i byen"); } } KREV(der && hjem == 20 + vei * 2 + nabo::BLIR, "de går hjem når ingen kommer");
	}
}

static Bygd Bygda(uint32_t fro) { Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 90); return g; }
static void Dagen(Bygd& g) { do { g.Tikk(); } while (g.tikk % DOGN); for (const Vare w : {VED, KAAL, FISK}) Juks::Gi(g, w, 20); }

int main(int argc, char**)
{
	Reglene(); Slagene(); if (argc > 1) { printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
	int spurt = 0, gikk = 0, ingen = 0, slaatt = 0, dode = 0, hort = 0; bool vist[6] = {};
	for (uint32_t fro = 1; fro <= 14; ++fro) for (const int raad : {0, 1}) // 1: alle får det sterkeste tegnet mot å gå
	{
		const std::string hvor = "bygd " + std::to_string(fro) + (raad ? " med tegn" : ""); Bygd g = Bygda(fro); Verden& v = g.utland; int by = -1, mot = -1;
		for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever && v.byer[size_t(i)].Voksne() >= 8 && nabo::Reise(v, nabo::VI, i, g.Vi()) <= 2) for (const int j : v.byer[size_t(i)].naboer) if (by < 0 && v.byer[size_t(j)].lever && v.byer[size_t(j)].Voksne() >= 8) { by = i; mot = j; }
		if (by < 0) continue;
		const auto stell = [&] { for (nabo::By& b : v.byer) { b.syk = b.sult = 0; b.tillit = std::max(b.tillit, 60); b.lager[nabo::Mat] = std::max(b.lager[nabo::Mat], 500); } while (v.byer[size_t(mot)].Voksne() < v.byer[size_t(by)].Voksne() + 2) v.byer[size_t(mot)].folk.push_back({v.byer[size_t(mot)].fro, v.byer[size_t(mot)].nesteNr++, 20, v.byer[size_t(mot)].biom}); v.Venn(by, mot) = -60; v.sistTrussel = g.Dag() + 1; }; // ingen er ute etter oss
		stell(); nabo::Se(v, by, g.Dag()); nabo::Se(v, mot, g.Dag()); allianse::Inngaa(g.allianser, v, by, g.Dag());
		int dager = 0; while (!bistand::Ventende(std::as_const(g.bistandsbok)) && ++dager < 60) { stell(); Dagen(g); } const auto* q = bistand::Ventende(std::as_const(g.bistandsbok)); if (!q || q->by != by) { continue; } ++spurt; if (fro % 2) g.minnebok = {}; // annenhver bygd har ingenting å takke dem for
		const auto side = g.Hjelpen(by); KREV(side.venter && !side.mot.empty() && side.ja + side.nei == int(side.stemmer.size()) && int(side.gaar.size()) <= std::min(side.ja, bistand::MEST), hvor + ": siden"); const auto sak = g.Bistandssak(); KREV(sak.by == by && sak.vil == int(side.gaar.size()), hvor + ": lappen"); { Bygd h = g; h.styret.form = styre::Form::Hovding; for (const Folk& f : h.folk) if (!f.barn) { h.styret.ledere = {f.id}; break; } const auto under = h.Hjelpen(by); KREV(under.stemmer.size() == side.stemmer.size() && under.gaar == side.gaar, hvor + ": hver svarer for seg selv, også under en høvding"); } KREV(!saker::Venter(v, g.Vi(), -1, 0, nullptr, {}, sak).empty(), hvor + ": lappen vises");
		const auto om = g.Tegnsaker(); KREV(std::any_of(om.begin(), om.end(), [&](const auto& s) { return s.slag == avgjorelse::Slag::Bistand && s.gjelder.by == by; }), hvor + ": det kan sendes tegn om det");
		if (raad) { const int ja = side.ja; for (const Folk& f : g.folk) if (!f.barn) { tegn::Tolkning t; t.folk = f.id; t.motiv = tegn::Motiv::DromTomtLager; t.tanke = tegn::Tanke::Vaare; t.sak = avgjorelse::Slag::Bistand; t.gjelder.by = by; t.dag = g.Dag(); t.poeng = tegn::MEST; g.tegnbok.l.push_back(t); } KREV(g.Hjelpen(by).ja < std::max(1, ja), hvor + ": tegnene påvirker dem"); }
		const size_t folk = g.folk.size() + size_t(g.Ute()), dode0 = g.graver.size(); const int frist = q->frist, tillit0 = v.byer[size_t(by)].tillit; Bygd to; bool har = false, dro = false, nei = false; g.bynytt.clear();
		for (int d = 0; d < 14; ++d)
		{
			if (d == 1 || (dro && !har)) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l, hvor + ": lagringen mens det pågår"); }
			const bool ventet = bistand::Ventende(std::as_const(g.bistandsbok)) != nullptr; v.sistTrussel = g.Dag() + 1; if (har) to.utland.sistTrussel = v.sistTrussel;
			Dagen(g); if (har) { Dagen(to); KREV(to.Lagre() == g.Lagre(), hvor + ": en lagret bygd går ikke likt videre"); }
			if (ventet && !bistand::Ventende(std::as_const(g.bistandsbok))) { KREV(g.Dag() > frist, hvor + ": de ventet til fristen"); for (const auto& f : v.flokker) dro |= f.fra == nabo::VI && f.til == by && f.aerend == Aerend::Vern; nei = !dro; if (nei) KREV(v.byer[size_t(by)].tillit < tillit0, hvor + ": et nei koster"); }
			int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn; KREV(voksne >= 2, hvor + ": to voksne hjemme");
		}
		gikk += dro; ingen += nei; dode += int(g.graver.size() - dode0); KREV(dro || nei, hvor + ": noe skjedde"); KREV(g.folk.size() + size_t(g.Ute()) + g.graver.size() - dode0 >= folk, hvor + ": noen forsvant"); if (dro) KREV(std::none_of(v.flokker.begin(), v.flokker.end(), [&](const auto& f) { return f.fra == nabo::VI && f.til == by && f.aerend == Aerend::Vern; }), hvor + ": de er hjemme igjen");
		for (const auto& l : g.dagbok.linjer) { const auto har1 = [&](const char* s) { return l.ord.find(s) != std::string::npos; }; const int nr = har1("asks us to come and help") ? 0 : har1("left to help") ? 1 : har1("No one here wanted") ? 2 : har1("Our people are back") ? 3 : har1("without our help") || har1("No one from here was there") ? 4 : -1; slaatt += nr == 3 && !har1("never came"); hort += nr == 4; if (nr >= 0 && !vist[nr]) { vist[nr] = true; printf("  %s\n", l.ord.c_str()); } }
		for (int w = 0; w < VARER; ++w) KREV(Juks::Avvik(g, Vare(w)) == 0, hvor + ": en vare forsvant eller ble doblet");
	}
	printf("  %d ble spurt: %d ganger gikk noen, %d ganger ingen. %d slag sammen, %d fikk vi høre om etterpå, %d døde\n", spurt, gikk, ingen, slaatt, hort, dode);
	KREV(spurt >= 10 && gikk >= 5 && ingen >= 3 && slaatt >= 3, "alt skal ha skjedd"); for (const int i : {0, 1, 2, 3}) KREV(vist[i], "beskjed " + std::to_string(i));
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
