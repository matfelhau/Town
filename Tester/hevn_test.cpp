// Prøver det krig gjør med dem som er igjen: hvem som blir sinte og hvor lenge, barn som husker, erkefienden, freden, hevnen og skammen.
#include "../Source/Gardsspill/Kjerne/Hevn.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::hevn; using person::Aarsak; using person::Forhold; using person::Minne;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
using H = Hendelse;
constexpr int BY = 4; static const Fremmed BJORN{77, 3}, ULF{77, 5};

// 1 og 2 er et par, 3 er barnet deres, 4 er søsteren til 1, 5 er nær venn av 1, 6 er venn av 1, og resten kjenner dem ikke
struct Bygda
{
	std::vector<Person> hvem; std::vector<En> alle; Hevner h; int dag = 1;
	explicit Bygda(int n = 10) : hvem(size_t(n))
	{
		for (int i = 0; i < n; ++i) { En e; e.id = i + 1; e.navn = "N" + std::to_string(i + 1); e.hvem = &hvem[size_t(i)]; alle.push_back(e); }
		E(1).partner = 2; E(2).partner = 1; E(1).barn = E(2).barn = {3}; E(3).foreldre = {1, 2}; E(3).voksen = false; E(1).familie = {4}; E(4).familie = {1};
		person::Endre(*E(5).hvem, 1, "N1", 90, Aarsak::Ingen, 1); person::Endre(*E(6).hvem, 1, "N1", 50, Aarsak::Ingen, 1);
	}
	En& E(int id) { return *std::find_if(alle.begin(), alle.end(), [&](const En& e) { return e.id == id; }); }
	std::vector<H> Drept(int offer, Fremmed av = BJORN, bool barn = false, bool gammel = false) { auto ut = EtterSlag(h, alle, {{offer, "N" + std::to_string(offer), barn, gammel, av, "Bjorn"}}, BY, dag); std::erase_if(alle, [&](const En& e) { return e.id == offer; }); Borte(h, offer); return ut; }
	std::vector<H> Dager(int n) { std::vector<H> ut; while (n--) { const auto m = NyMorgen(h, alle, ++dag); ut.insert(ut.end(), m.begin(), m.end()); } return ut; }
	bool Husker(int id, Minne::Slag s) { const auto& v = E(id).hvem->historie; return std::any_of(v.begin(), v.end(), [&](const Minne& m) { return m.slag == s; }); }
};
static int Antall(const std::vector<H>& v, H::Slag s) { return int(std::count_if(v.begin(), v.end(), [&](const H& h) { return h.slag == s; })); }

static void HvemBlirSinte()
{
	Bygda b; b.Drept(1); const auto n = [&](int id) { return MotBy(b.h, id, BY); };
	KREV(n(2) == NAERMEST && n(3) == NAERMEST && n(4) == FAMILIE && n(5) == NAER_VENN && n(6) == VENN && n(7) == BYGD && !n(1), "sinne: de som sto nærmest, skal bli sintest"); KREV(!MotBy(b.h, 2, BY + 1), "sinne: feil by");
	KREV(MotFiende(b.h, 2, BJORN) == NAERMEST && MotFiende(b.h, 5, BJORN) && !MotFiende(b.h, 6, BJORN) && !MotFiende(b.h, 7, BJORN) && !MotFiende(b.h, 2, ULF), "sinne: bare de nære husker hvem det var");
	Bygda c; c.Drept(3, BJORN, true); KREV(MotBy(c.h, 1, BY) == 100 && MotBy(c.h, 7, BY) == BYGD + BARN && Stemning(c.h, c.alle, BY) > Stemning(b.h, b.alle, BY), "barn: hele bygda skal bli sintere"); Bygda d; d.Drept(1, BJORN, false, true); KREV(MotBy(d.h, 7, BY) == BYGD + GAMMEL, "gammel: hele bygda skal bli sintere");
	Bygda e; for (Person& p : e.hvem) p.trekk[int(person::Akse::Flid)] = -1; e.Drept(1); KREV(MotBy(e.h, 2, BY) == NAERMEST * 3 / 4, "sinne: den bedagelige tar det roligere");
	Bygda f; f.Drept(1, {}); KREV(MotBy(f.h, 2, BY) == NAERMEST && f.h.folk[2].fiender.empty() && !Erkefienden(f.h).folk && !MotFiende(f.h, 3, {}), "ukjent: bare byen får skylden");
	Bygda g; const auto ut = EtterSlag(g.h, g.alle, {{1, "N1", false, false, BJORN, "Bjorn"}, {2, "N2", false, false, ULF, "Ulf"}}, BY, 1); KREV(!MotBy(g.h, 1, BY) && !MotBy(g.h, 2, BY) && MotFiende(g.h, 3, BJORN) && MotFiende(g.h, 3, ULF) && Antall(ut, H::Husker) == 2, "de døde føler ingenting, og barnet husker begge");
	Bygda i; i.Drept(1); i.Drept(3, BJORN, true); KREV(i.h.folk[2].fiender.size() == 1 && i.h.folk[2].fiender[0].offer == "N3" && MotFiende(i.h, 2, BJORN) == 100, "to ofre: den man savner mest");
}

static void Tiden()
{
	Bygda b; b.Drept(1); int venn = 0, by = 0, fiende = 0; for (int d = 1; d < 400; ++d) { b.Dager(1); if (MotBy(b.h, 6, BY)) venn = d; if (MotBy(b.h, 2, BY) >= HEVN) by = d; if (MotFiende(b.h, 2, BJORN)) fiende = d; KREV(MotBy(b.h, 2, BY) >= MotFiende(b.h, 2, BJORN) / 2, "tid: man er ikke venn med byen så lenge man hater noen der"); }
	printf("Etter et drap er en venn sint på byen i %d dager. Partneren vil ha hevn i %d dager, og glemmer drapsmannen etter %d. Et år er %d\n", venn, by, fiende, person::AAR); KREV(venn < 3 * person::AAR && fiende > 10 * person::AAR, "tid: feil lengde");
	KREV(MotFiende(b.h, 3, BJORN) >= LOFTE && b.h.folk.size() == 1, "tid: bare barnet husker for alltid");
}

static void BarnaHusker()
{
	Bygda b; KREV(Antall(b.Drept(1), H::Husker) == 1, "barn: skal huske"); KREV(!Antall(b.Dager(300), H::Sverget) && MotFiende(b.h, 3, BJORN) == LOFTE, "barn: sverger ikke som barn, og glemmer aldri");
	b.E(3).voksen = true; const auto ut = b.Dager(1); KREV(ut.size() == 1 && ut[0].slag == H::Sverget && ut[0].a == 3 && ut[0].offer == "N1" && ut[0].fiende == BJORN && MotFiende(b.h, 3, BJORN) == SVERGET && b.Husker(3, Minne::Sverget), "barn: skal sverge hevn som voksen"); KREV(!Antall(b.Dager(100), H::Sverget), "barn: sverger bare én gang");
	Bygda c; KREV(Antall(c.Drept(1, {}), H::Husker) == 1, "barn: husker byen når ingen vet hvem det var"); c.E(3).voksen = true; const auto s = c.Dager(1); KREV(s.size() == 1 && Tekst(s[0], "N3", "Ravnby").find("N1") != std::string::npos && Tekst({H::Husker, 3, BY, {}, "N1", ""}, "N3", "Ravnby").find("the people of Ravnby") != std::string::npos, "barn: tekst uten navn");
	Bygda d; d.E(3).voksen = true; KREV(!Antall(d.Drept(1), H::Husker) && !Antall(d.Dager(5), H::Sverget), "barn: gjelder ikke voksne barn");
}

static void Erkefiender()
{
	Bygda b; const auto ut = b.Drept(1); KREV(Antall(ut, H::Erkefiende) == 1 && b.h.erkefiende == BJORN, "erkefiende: når mange hater den samme"); const Rival r = Erkefienden(b.h); KREV(r.hvem == BJORN && r.navn == "Bjorn" && r.by == BY && r.folk == 4 && r.sinne == 2 * NAERMEST + FAMILIE + NAER_VENN, "erkefiende: feil tall");
	KREV(!Antall(b.Drept(6), H::Erkefiende), "erkefiende: samme beskjed to ganger"); Bygda c; KREV(!Antall(c.Drept(9), H::Erkefiende) && !Erkefienden(c.h).folk, "erkefiende: ikke når få bryr seg"); b.Dager(500); KREV(!Erkefienden(b.h).folk && b.h.erkefiende == Fremmed{}, "erkefiende: glemmes til slutt");
	Bygda d; d.Drept(1); KREV(Mot(d.h, 2, BY, {ULF, BJORN}) > Mot(d.h, 2, BY, {ULF}) && Mot(d.h, 2, BY, {ULF}) > Mot(d.h, 7, BY, {BJORN}) && !Mot(d.h, 2, BY + 1, {ULF}) && Mot(d.h, 2, BY, {BJORN}) <= MOT_BY + MOT_FIENDE, "mot: størst når man møter den man hater");
	KREV(Humor(d.h, 2).poeng < 0 && Humor(d.h, 2).tekst == "Wants to avenge N1" && !Humor(d.h, 7).poeng, "humør: den som vil ha hevn");
}

static void FredOgHevn()
{
	Bygda b; b.Drept(1); const auto ut = Fred(b.h, b.alle, BY); KREV(MotBy(b.h, 2, BY) == NAERMEST && MotBy(b.h, 5, BY) == NAER_VENN / 2 && MotBy(b.h, 7, BY) == BYGD / 2, "fred: de fleste roer seg"); KREV(Antall(ut, H::Uforsonlig) == 2 && std::none_of(ut.begin(), ut.end(), [](const H& h) { return h.a == 3; }), "fred: de voksne som ikke kan tilgi, sier det"); Bygda f; f.Drept(1); KREV(Fred(f.h, f.alle, BY + 1).empty() && MotBy(f.h, 5, BY) == NAER_VENN, "fred: med en annen by");
	const auto hevn = FiendeDod(b.h, b.alle, BJORN, 7, 5); KREV(hevn.size() == 1 && hevn[0].a == 7 && hevn[0].offer == "N1" && hevn[0].by == BY, "hevn: skal meldes én gang"); KREV(!MotFiende(b.h, 2, BJORN) && MotBy(b.h, 2, BY) == NAERMEST / 2 && b.Husker(2, Minne::Hevnet) && !b.Husker(8, Minne::Hevnet) && b.hvem[1].kjente[7].tall == 25 && !b.hvem[7].kjente.count(7) && b.h.erkefiende == Fremmed{}, "hevn: gir ro, og takk til den som gjorde det");
	b.E(3).voksen = true; KREV(!Antall(b.Dager(3), H::Sverget), "hevn: barnet trenger ikke å sverge"); KREV(FiendeDod(b.h, b.alle, ULF, 7, 5).empty() && FiendeDod(b.h, b.alle, {}, 7, 5).empty(), "hevn: en ingen kjenner"); Bygda c; c.Drept(1); KREV(FiendeDod(c.h, c.alle, BJORN, -1, 5)[0].a == -1, "hevn: noen andre gjorde det");
}

static void Skammen()
{
	Bygda b; b.E(8).partner = 7; const auto ut = Skam(b.h, b.alle, {{7, true}}, BY, 1); KREV(ut.size() == 1 && ut[0].slag == H::Mistillit && ut[0].a == 7 && b.Husker(7, Minne::Skam), "skam: skal merkes"); KREV(b.hvem[8].kjente[7].tall == -SKAM_BARN && b.hvem[8].kjente[7].aarsak == Aarsak::Krig && b.hvem[7].kjente[7].tall == -SKAM_BARN / 2 && !b.hvem[2].kjente.count(7) && !b.hvem[6].kjente.count(7), "skam: de som er glad i en, er mildere, og barn holdes utenfor");
	Bygda c; Skam(c.h, c.alle, {{7, false}}, BY, 1); KREV(c.hvem[8].kjente[7].tall == -SKAM_GAMMEL, "skam: en gammel"); Bygda d; Skam(d.h, d.alle, {{7, true}, {7, true}, {7, true}, {7, true}}, BY, 1); KREV(d.hvem[8].kjente[7].tall == -SKAM_MAKS && person::Til(d.hvem[8], 7) == Forhold::Uvenn, "skam: gjør noen til uvenner, men ikke til fiender på ett slag");
	Bygda e; e.Drept(1); Skam(e.h, e.alle, {{7, true}}, BY, 2); KREV(!e.hvem[1].kjente.count(7) && e.hvem[8].kjente[7].tall < 0, "skam: den som vil ha hevn, synes de fikk som fortjent"); KREV(Skam(e.h, e.alle, {{99, true}}, BY, 2).empty(), "skam: en som ikke finnes");
}

static void LagringOgTekst()
{
	Bygda b; b.Drept(1); b.Drept(6, ULF, false, true); b.h.folk[2].fiender[0].navn = "Bjorn the Red"; b.h.folk[2].fiender[0].sverget = true; b.h.folk[3].by[9] = 12;
	std::ostringstream o; Skriv(o, b.h); Hevner g; std::istringstream i(o.str() + "slutt"); std::string rest; KREV(Les(i, g) && g == b.h && (i >> rest) && rest == "slutt", "lagring: noe ble borte"); const std::string t = o.str(); for (size_t n = 0; n + 1 < t.size(); ++n) if (t[n] == ' ') { std::istringstream x(t.substr(0, n)); Hevner h; KREV(!Les(x, h), "lagring: en avkuttet fil skal avvises"); }
	std::set<std::string> ulike; for (int k = 0; k < H::Antall; ++k) { const H h{H::Slag(k), 1, BY, BJORN, "Mira", "Bjorn"}; const std::string x = Tekst(h, "Astrid", "Ravnby"); KREV(!x.empty() && x.size() < 80, "tekst: tom eller for lang: " + x); ulike.insert(x); } KREV(ulike.size() == H::Antall, "tekst: like"); KREV(Tekst({H::Hevnet, -1, BY, BJORN, "Mira", "Bjorn"}, "", "Ravnby") == "Bjorn of Ravnby is dead. Mira is avenged", "tekst: hevn av andre");
}

int main()
{
	HvemBlirSinte(); Tiden(); BarnaHusker(); Erkefiender(); FredOgHevn(); Skammen(); LagringOgTekst();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
