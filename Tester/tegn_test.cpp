// Prøver hvordan folk tolker tegnene fra byens ånd: at det bygger på minner og trekk, at to kan forstå det samme motsatt, at det aldri er en ordre, og lagringen.
// g++ -std=c++20 -O2 -pthread Tester/tegn_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/tegn && /tmp/tegn
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::tegn; using avgjorelse::Byen; using avgjorelse::Velger; using person::Akse; using person::Person;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
constexpr int BY = 3;

struct Bygda
{
	std::vector<Person> p; std::vector<Velger> v; std::vector<Ser> s; minner::Minnebok b; Tegnbok t;
	explicit Bygda(int n) : p(size_t(n)) { for (int i = 0; i < n; ++i) { p[size_t(i)].saer = uint32_t(i) * 7919u + 13u; Velger q; q.id = i; q.hvem = &p[size_t(i)]; v.push_back(q); s.push_back({i, q.hvem}); } }
	void Hendt(minner::Slag slag, int fra, int til) { minner::Hendelse h; h.slag = slag; h.dag = 1; h.av.by = BY; std::vector<minner::Vitne> l; for (int i = fra; i < til; ++i) { minner::Vitne w; w.id = i; w.kilde = minner::Kilde::Rammet; w.naer = minner::Naer::Selv; l.push_back(w); } minner::Skjedde(b, h, l); }
};
static Spm Om(avgjorelse::Slag s, int dag = 2, int by = BY) { Spm q; q.slag = s; q.gjelder.by = by; q.navn = "Oakford"; q.dag = dag; return q; }
static int Sjansen(const std::vector<Sjanse>& l, Tanke t) { for (const Sjanse& s : l) if (s.tanke == t) return s.prosent; return 0; }
static const Spm KRIG = Om(avgjorelse::Slag::Krig);

static void Tolkningen()
{
	Bygda g(400); std::set<int> tro; for (const Person& p : g.p) { tro.insert(Tro(p)); KREV(Tro(p) >= TRO_MIN && Tro(p) <= 100, "tro: utenfor"); } KREV(tro.size() > 50, "tro: alle tror like mye");
	for (int m = 0; m < int(Motiv::Antall); ++m)
	{ // det kortet lover, er det som skjer, og alle tegn kan forstås på minst to måter som drar hver sin vei i en eller annen sak
		int n[int(Tanke::Antall)] = {}, ventet[int(Tanke::Antall)] = {}; for (uint32_t k = 0; k < 50; ++k) { Tegnbok t; const auto l = Tolk(t, Motiv(m), KRIG, 5, g.s, g.b, k * 977u); KREV(l.size() == g.s.size() && t.l == l, "tolk: alle som så det, skal ha en tolkning"); for (const Tolkning& q : l) { ++n[int(q.tanke)]; KREV((q.tanke == Tanke::Ingenting) == (q.poeng == 0), "tolk: poeng"); } }
		for (const Ser& v : g.s) { int sum = 0; const auto l = Mulige(Motiv(m), KRIG, v, g.b); for (size_t i = 0; i < l.size(); ++i) { sum += l[i].prosent; ventet[int(l[i].tanke)] += l[i].prosent; KREV(!i || l[i].prosent <= l[i - 1].prosent + 6, "mulige: rekkefølgen"); } KREV(sum == 100 && l.size() >= 3 && l.size() <= 6, "mulige: " + std::to_string(sum) + " prosent"); }
		for (int i = 0; i < int(Tanke::Antall); ++i) { const int fikk = n[i] / 200, lovet = ventet[i] / 400; KREV(std::abs(fikk - lovet) <= 3, std::string(Navn(Motiv(m))) + ", " + Tekst(Tanke(i)) + ": lovet " + std::to_string(lovet) + ", ble " + std::to_string(fikk)); }
		bool uenige = false; for (int s = 0; s < int(avgjorelse::Slag::Antall); ++s) { std::set<int> vei; for (int i = 1; i < int(Tanke::Antall); ++i) if (n[i]) vei.insert(Peker(Tanke(i), avgjorelse::Slag(s))); uenige |= vei.size() > 1; } KREV(uenige, std::string(Navn(Motiv(m))) + ": alle er alltid enige");
	}
	{ // minnene og trekkene farger det man ser
		Bygda a(3); a.Hendt(minner::Slag::Brann, 0, 1); a.Hendt(minner::Slag::Reddet, 1, 2); const auto sint = Mulige(Motiv::DromGammelVenn, KRIG, a.s[0], a.b), glad = Mulige(Motiv::DromGammelVenn, KRIG, a.s[1], a.b), fremmed = Mulige(Motiv::DromGammelVenn, KRIG, a.s[2], a.b);
		KREV(Sjansen(sint, Tanke::Hevn) > Sjansen(fremmed, Tanke::Hevn) + 15 && Sjansen(glad, Tanke::Fred) > Sjansen(fremmed, Tanke::Fred), "minnene: skal farge tolkningen");
		Bygda c(1); c.p[0].trekk[int(Akse::Mot)] = 1; const auto modig = Mulige(Motiv::IldSverd, KRIG, c.s[0], c.b); c.p[0].trekk[int(Akse::Mot)] = -1; const auto redd = Mulige(Motiv::IldSverd, KRIG, c.s[0], c.b); KREV(modig[0].tanke == Tanke::Hevn && Sjansen(redd, Tanke::Uhell) > Sjansen(redd, Tanke::Hevn), "trekkene: skal farge tolkningen");
	}
	{ // den som tror mye på tegn, bryr seg oftere og mer
		const Ser* minst = &g.s[0]; const Ser* mest = minst; for (const Ser& v : g.s) { if (Tro(*v.hvem) < Tro(*minst->hvem)) minst = &v; if (Tro(*v.hvem) > Tro(*mest->hvem)) mest = &v; }
		KREV(Sjansen(Mulige(Motiv::HvitFugl, KRIG, *minst, g.b), Tanke::Ingenting) > 30 && Sjansen(Mulige(Motiv::HvitFugl, KRIG, *mest, g.b), Tanke::Ingenting) < 5, "tro: hvor ofte de bryr seg");
	}
	Tegnbok t; KREV(Tolk(t, Motiv::Antall, KRIG, 5, g.s, g.b, 1).empty() && Tolk(t, Motiv::IldUlv, KRIG, 0, g.s, g.b, 1).empty() && t.l.empty() && Mulige(Motiv(-1), KRIG, g.s[0], g.b).empty(), "ugyldig: skal ikke gjøre noe");
}

static Tolkning Lag(int id, Tanke k, int poeng, int dag, Motiv m = Motiv::DromBrann, avgjorelse::Slag sak = avgjorelse::Slag::Krig, int by = BY) { Tolkning t; t.folk = id; t.motiv = m; t.tanke = k; t.poeng = poeng; t.dag = dag; t.sak = sak; t.gjelder.by = by; return t; }

static void Raadene()
{
	const Byen godt{8, 4, 0};
	{ // bare for den som så det, bare i den saken, og det blekner
		Tegnbok t; t.l.push_back(Lag(0, Tanke::Hevn, 40, 2)); const Raad r = Raadet(t, 0, KRIG); KREV(r.valg == 1 && r.poeng == 40, "råd: feil"); KREV(Raadet(t, 1, KRIG).valg == -1 && Raadet(t, 0, Om(avgjorelse::Slag::Fred)).valg == -1 && Raadet(t, 0, Om(avgjorelse::Slag::Krig, 2, BY + 1)).valg == -1, "råd: gjelder bare én person og én sak");
		int foer = 41; for (int d = 0; d < BLEKNER; ++d) { const int n = Raadet(t, 0, Om(avgjorelse::Slag::Krig, 2 + d)).poeng; KREV(n > 0 && n < foer, "råd: skal blekne"); foer = n; } KREV(Raadet(t, 0, Om(avgjorelse::Slag::Krig, 2 + BLEKNER)).valg == -1, "råd: skal være borte"); NyMorgen(t, 1 + BLEKNER); KREV(t.l.size() == 1, "morgen: for tidlig"); NyMorgen(t, 2 + BLEKNER); KREV(t.l.empty(), "morgen: skal ryddes");
	}
	{ // to tegn opphever hverandre, mange blir ikke mer enn MEST, og den som er borte, tar dem med seg
		Tegnbok t; t.l = {Lag(0, Tanke::Hevn, 30, 2), Lag(0, Tanke::Uhell, 30, 2, Motiv::SvartFugl), Lag(1, Tanke::Fare, 40, 2), Lag(1, Tanke::Hevn, 40, 2), Lag(2, Tanke::Ingenting, 0, 2)}; KREV(Raadet(t, 0, KRIG).valg == -1 && !Tyngst(t, 0, KRIG), "to tegn: opphever hverandre"); KREV(Raadet(t, 1, KRIG).poeng == MEST, "mange tegn: for mye"); KREV(Raadet(t, 2, KRIG).valg == -1, "ingenting: skal ikke telle"); Borte(t, 1); KREV(t.l.size() == 3, "borte: skal ryddes");
	}
	{ // et tegn kan vippe den som er i tvil, og grunnen sier hvilket tegn. Det er aldri nok mot den som har mistet noe
		Bygda g(10); for (Person& p : g.p) p.trekk[int(Akse::Mot)] = 0; const auto foer = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt); KREV(foer.valg == 0 && foer.svar.size() == 10, "uten tegn"); { const auto vanlig = avgjorelse::Avgjor(KRIG, g.v, g.b, godt); for (size_t i = 0; i < 10; ++i) KREV(vanlig.svar[i].valg == foer.svar[i].valg && vanlig.svar[i].poeng == foer.svar[i].poeng, "uten tegn: skal bli som ellers"); }
		for (int i = 0; i < 10; ++i) g.t.l.push_back(Lag(i, Tanke::Fare, MEST, 2)); const auto u = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt); KREV(u.valg == 1 && Hvorfor(g.t, u.svar[0], KRIG) == "Dreamt of a fire: They will come for us", "tegn: skal kunne vippe dem, og si hvorfor"); KREV(Hvorfor(g.t, foer.svar[0], KRIG) == avgjorelse::Hvorfor(foer.svar[0].grunn), "hvorfor: uten tegn");
		g.t.l.clear(); for (int i = 0; i < 10; ++i) g.t.l.push_back(Lag(i, Tanke::Fred, MEST, 2)); g.Hendt(minner::Slag::Angrep, 0, 10); g.Hendt(minner::Slag::Brann, 0, 10); KREV(tegn::Avgjor(g.t, KRIG, g.v, g.b, godt).valg == 1, "tegn: skal ikke være en ordre");
	}
	{ // rådet alle får, og tegnet den ene så, legges sammen
		Bygda g(1); g.p[0].trekk[int(Akse::Mot)] = 0; g.t.l = {Lag(0, Tanke::Uhell, 20, 2)}; const auto uten = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt), mot = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt, {1, 5}), med = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt, {0, 5}); KREV(uten.svar[0].poeng - mot.svar[0].poeng == 5 && med.svar[0].poeng - uten.svar[0].poeng == 5, "to råd: legges feil sammen");
	}
	{ // hele veien: et tegn for fred kan også gi en stemme for krig
		Bygda g(200); g.Hendt(minner::Slag::Slagsmaal, 0, 100); const auto foer = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt); Tolk(g.t, Motiv::DromGammelVenn, KRIG, 15, g.s, g.b, 5); const auto etter = tegn::Avgjor(g.t, KRIG, g.v, g.b, godt); int til = 0, fra = 0; for (size_t i = 0; i < 200; ++i) { til += etter.svar[i].valg > foer.svar[i].valg; fra += etter.svar[i].valg < foer.svar[i].valg; } printf("en gammel venn: %d gikk til krig, %d gikk fra\n", til, fra); KREV(til > 0 && fra > 0, "samme tegn skal kunne dra folk hver sin vei");
	}
}

static void Lagringen()
{
	Bygda g(30); g.Hendt(minner::Slag::Tyveri, 0, 9); for (int m = 0; m < int(Motiv::Antall); ++m) Tolk(g.t, Motiv(m), Om(avgjorelse::Slag(m % int(avgjorelse::Slag::Antall)), 2 + m), 5 + m, g.s, g.b, uint32_t(m)); std::ostringstream o; Skriv(o, g.t); std::istringstream i(o.str() + "7"); Tegnbok k; int neste = 0; KREV(Les(i, k) && k == g.t && (i >> neste) && neste == 7, "lagring: ulik");
	{ std::istringstream tom("1 0 "); Tegnbok q = g.t; KREV(Les(tom, q) && q.l.empty(), "lagring: tom"); }
	for (const char* x : {"", "2 0 ", "1 -1 ", "1 1 0 0 1 0 -1 0 0 3 2 ", "1 1 0 9 1 0 -1 0 0 3 2 5 ", "1 1 0 0 7 0 -1 0 0 3 2 5 ", "1 1 0 0 1 0 -1 0 0 3 2 46 ", "1 1 0 0 0 0 -1 0 0 3 2 5 ", "1 1 -1 0 1 0 -1 0 0 3 2 5 "}) { std::istringstream d(x); Tegnbok q = g.t; KREV(!Les(d, q) && q == g.t, std::string("lagring: ble godtatt: ") + x); }
}

// Hele veien i bygda: tegnet koster, de som ser det, tolker det, det følger med i lagringen, og den som er borte, er borte
static void Bygden()
{
	for (int fro = 1; fro <= 6; ++fro) for (int m = 0; m < int(Motiv::Antall); ++m)
	{
		gard::Bygd g; g.NyDal(uint32_t(fro) * 31u); const std::string hvor = "dal " + std::to_string(fro) + ", " + Navn(Motiv(m)); for (int i = 0; i < 6; ++i) g.NyFolk("F" + std::to_string(i), g.folk[0].x, g.folk[0].y); g.aand.konto.poeng = 20; const Spm s = Om(avgjorelse::Slag(m % int(avgjorelse::Slag::Antall))); const auto t = aand::Tegn(int(Slaget(Motiv(m))));
		for (int i = 0; i < DOGN && aand::Hindring(g, t, innflytelse::Sak::Krig) != aand::Nei::Ingen; ++i) g.Tikk(); { const int id = g.folk[0].id; int sum = 0; const std::string foer = g.Lagre(); for (const Sjanse& q : g.Tankene(Motiv(m), s, id)) sum += q.prosent; KREV(sum == 100 && g.Lagre() == foer && g.Tankene(Motiv(m), s, 99999).empty(), hvor + ": Tankene"); }
		gard::Bygd k; KREV(k.Last(g.Lagre()), hvor + ": kan ikke lastes"); const int poeng = g.aand.konto.poeng; const auto u = g.SendTegn(Motiv(m), s), w = k.SendTegn(Motiv(m), s); KREV(u.svar.nei == aand::Nei::Ingen && g.aand.konto.poeng < poeng, hvor + ": ble ikke sendt"); KREV(!u.tanker.empty() && u.tanker.size() == u.svar.saa.size() && g.tegnbok.l == u.tanker && u.tanker == w.tanker, hvor + ": tolkningen");
		for (const Tolkning& q : u.tanker) KREV(q.dag == g.Dag() && q.gjelder == s.gjelder && q.sak == s.slag, hvor + ": saken"); KREV(k.Last(g.Lagre()) && k.tegnbok == g.tegnbok && k.Lagre() == g.Lagre(), hvor + ": lagringen");
		const int id = u.tanker[0].folk; KREV(m % 2 ? gard::Juks::Fjern(g, id) : gard::Juks::Do(g, id, person::Dodsfall::Alder), hvor + ": kunne ikke bort"); for (const Tolkning& q : g.tegnbok.l) KREV(q.folk != id, hvor + ": en som er borte, mener fortsatt noe");
		g.aand.konto.poeng = 0; const auto n = g.SendTegn(Motiv(m), s); KREV(n.svar.nei != aand::Nei::Ingen && n.tanker.empty(), hvor + ": sendt uten innflytelse"); if (fro == 1) { for (int i = 0; i < (BLEKNER + 1) * DOGN; ++i) g.Tikk(); KREV(g.tegnbok.l.empty(), hvor + ": blekner ikke i bygda"); }
	}
	gard::Bygd g; g.NyDal(3); g.aand.konto.poeng = 20; KREV(g.SendTegn(Motiv::Antall, KRIG).svar.nei == aand::Nei::Ugyldig && g.aand.konto.poeng == 20, "ugyldig motiv skal ikke koste noe");
}

int main()
{
	Tolkningen(); Raadene(); Lagringen(); Bygden();
	std::set<std::string> l; for (int m = 0; m < int(Motiv::Antall); ++m) { KREV(int(Slaget(Motiv(m))) < int(tegn::Slag::Antall) && l.insert(Navn(Motiv(m))).second, "tekst: motiv"); } for (int k = 0; k < int(Tanke::Antall); ++k) KREV(*Tekst(Tanke(k)) && l.insert(Tekst(Tanke(k))).second, "tekst: tanke"); KREV(Tekst(Lag(0, Tanke::Uhell, 9, 1, Motiv::IldSverd)) == "Saw a sword in the fire: It will end badly", "tekst: bålet");
	printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
