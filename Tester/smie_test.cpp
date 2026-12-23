// Prøver gruven og smien: at ingen varer forsvinner, at verktøy hjelper, slites, brekker, lappes og arves, og at en bygd klarer å holde seg med redskap.
#include "../Source/Gardsspill/Kjerne/Smie.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::smie;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
using B = Bestilling; using H = Hendelse;
static uint32_t Tall(uint32_t a, uint32_t b) { uint32_t x = a * 2654435761u + b * 40503u; x ^= x >> 15; x *= 0x85EBCA6Bu; return x ^ (x >> 13); }
template <class T> static std::string Tekstet(const T& t) { std::ostringstream o; Skriv(o, t); return o.str(); }
template <class T> static bool Likt(const T& t) { std::istringstream i(Tekstet(t) + " 77"); T n; int etter = 0; return Les(i, n) && n == t && i >> etter && etter == 77; }
static void Regnskap(const Smie& s, const std::string& hvor)
{
	int n = s.skrap + s.tapt; std::set<int> id; for (const Redskap& r : s.ting) { n += r.jern; KREV(id.insert(r.id).second && r.id < s.neste, hvor + ": to med samme nummer"); KREV(r.liv >= 0 && r.liv <= r.helt && r.sloev >= 0 && r.sloev <= SLOVT_ETTER && r.lapper <= LAPPER && r.jern > 0, hvor + ": umulig verktøy"); }
	KREV(n == s.inn && s.skrap >= 0, hvor + ": jernet stemmer ikke, " + std::to_string(n) + " mot " + std::to_string(s.inn));
}

static void Gruven()
{
	int typer[3] = {};
	for (uint32_t fro = 0; fro < 200; ++fro)
	{
		const std::string hvor = "gruve " + std::to_string(fro); Gruve g = NyGruve(fro); KREV(g == NyGruve(fro) && int(g.fjell.size()) == DYPEST, hvor + ": samme tall skal gi samme fjell"); ++typer[g.jern + 1];
		int foer[STOFFER] = {}, opp[STOFFER] = {}, ved = 0, hakk = 0, dypest = 0; for (const Nivaa& n : g.fjell) { KREV(n.Sum() == NIVAA_STOFF, hvor + ": feil mengde"); for (int i = 0; i < STOFFER; ++i) { KREV(n.igjen[i] >= 0, hvor + ": mindre enn ingenting"); foer[i] += n.igjen[i]; } }
		KREV(g.fjell[0].igjen[int(Stoff::Jern)] > 0 && !g.fjell[0].igjen[int(Stoff::Kull)] && !g.fjell[2].igjen[int(Stoff::Krystall)] && g.fjell[5].igjen[int(Stoff::Krystall)] > 0, hvor + ": feil dybde");
		for (uint32_t i = 0; i < 100000; ++i)
		{
			const Neste n = Nest(g); if (n.steg == Steg::Tom) break;
			if (n.ved) { const Gruve lik = g; const Funn f = Ferdig(g, n.ved - 1, i); KREV(!f.antall && !f.ved && !f.aapnet && g == lik, hvor + ": arbeidet uten ved"); }
			const int d = g.dybde; const Funn f = Ferdig(g, n.ved + 3, Tall(fro, i)); ved += f.ved; opp[int(f.stoff)] += f.antall; ++hakk; KREV(f.ved == n.ved && f.aapnet == (n.steg == Steg::Aapne) && g.dybde == d + f.aapnet && (f.aapnet ? !f.antall : f.antall > 0 && f.antall <= GIR_HAKK), hvor + ": feil funn");
			KREV(n.arbeid > 0 && g.dybde >= dypest, hvor + ": gikk oppover"); dypest = g.dybde; if (i % 50 == 0) KREV(Likt(g), hvor + ": lagres ikke likt");
		}
		KREV(Nest(g).steg == Steg::Tom && g.dybde == DYPEST, hvor + ": ble aldri tom"); for (int i = 0; i < STOFFER; ++i) KREV(opp[i] == foer[i], hvor + ": varer er borte");
		KREV(ved > 0 && ved < hakk, hvor + ": veden");
		KREV(!Ferdig(g, 1000, 1).ved, hvor + ": en tom gruve gir ingenting");
	}
	KREV(typer[0] && typer[1] && typer[2], "alle slags jern skal finnes");
	// et ønske gir mer av det, uten at det blir mer i fjellet
	int uten = 0, med = 0; for (uint32_t fro = 0; fro < 50; ++fro) for (int o : {-1, int(Stoff::Jern)}) { Gruve g = NyGruve(fro); g.onske = o; for (uint32_t i = 0; i < 60; ++i) { const Funn f = Ferdig(g, 100, Tall(fro, i)); if (f.stoff == Stoff::Jern) (o < 0 ? uten : med) += f.antall; } }
	KREV(med > uten * 3 / 2, "ønsket hjelper ikke"); Gruve g = NyGruve(3); KREV(Nest(g).steg == Steg::Aapne && Nest(g).ved == VED_BJELKER, "først må det lages en inngang");
	for (const char* t : {"", " 1", " 1 2 0 0 -1 4 1 1 1 1", " 6 0 0 5 -1 4", " 1 1 0 0 -1 4 1 1 -1 1", " 1 1 0 0 -1 9 1 1 1 1"}) { std::istringstream i(t); KREV(!Les(i, g), std::string("ødelagt gruve skal avvises:") + t); }
}

static const Raad RIK{100, 100, 100, 0}; static const Smed NY{1, "Ned", 0}, STOE{1, "Ned", 6000}, MESTER{1, "Ned", 10000};
static int Lag(Smie& s, Slag slag, const Smed& hvem = STOE, const Raad& r = RIK, int til = -1, uint32_t slump = 5) { B b; b.slag = slag; b.til = til; s.ko.insert(s.ko.begin(), b); const Utfall u = Smi(s, hvem, 0, r, 1, slump); return u.redskap; }

static void Smiing()
{
	for (int i = 0; i < int(Slag::Antall); ++i) KREV(Lages(Slag(i)).slag == Slag(i) && Lages(Slag(i)).jern > 1, "oppskriftene står i feil rekkefølge");
	int sprakk = 0; double snitt[4] = {}; const int N = 2000;
	for (int n = 0; n < N; ++n)
	{
		Smie s; Bestill(s, {}); const Utfall u = Smi(s, NY, 0, RIK, 1, Tall(uint32_t(n), 9)); Regnskap(s, "smiing"); KREV(u.gjort && u.brukt.jern == 4 && u.brukt.kull == 1 && u.brukt.ved == 1, "feil pris");
		if (u.hendelse.slag == H::Sprakk) { ++sprakk; KREV(s.ting.empty() && s.skrap == 3 && s.tapt == 1 && s.ko.size() == 1, "det som sprakk"); const Utfall v = Smi(s, STOE, 0, RIK, 1, 4); KREV(v.brukt.skrap == 3 && v.brukt.jern == 1 && s.ting.size() == 1 && !s.skrap, "skrapet skal brukes først"); Regnskap(s, "skrap"); }
		const auto kvalitet = [&](const Smed& h, const Raad& r, bool vet) { Smie a; if (vet) a.vet = {1}; Lag(a, Slag::Oks, h, r, -1, Tall(uint32_t(n), 3)); KREV(a.ting.size() == 1, "de stø hendene"); return a.ting.empty() ? 0 : a.ting[0].kvalitet; };
		const int a = kvalitet(STOE, RIK, false), b = kvalitet(MESTER, RIK, false), c = kvalitet(MESTER, RIK, true), d = kvalitet(MESTER, {100, 0, 100, 1}, true); snitt[0] += a; snitt[1] += b; snitt[2] += c; snitt[3] += d; KREV(a > 0 && c <= 100 && d <= UTEN_KULL, "kvaliteten");
	}
	KREV(sprakk * 100 > N * (MISLYKKET - 4) && sprakk * 100 < N * (MISLYKKET + 4), "mislykket: " + std::to_string(sprakk)); KREV(snitt[0] < snitt[1] && snitt[1] < snitt[2] && snitt[3] < snitt[0], "flinkere smed skal gi bedre verktøy, og ved dårligere enn kull");
	printf("  Kvalitet i snitt: stø smed %.0f, mester %.0f, med hemmeligheten %.0f, uten kull %.0f\n", snitt[0] / N, snitt[1] / N, snitt[2] / N, snitt[3] / N);
	Smie s; KREV(Lag(s, Slag::Skjold, STOE, {100, 0, 100, 0}) < 0 && s.ko.size() == 1 && !s.inn, "et skjold trenger kull"); KREV(Velg(s, {100, 0, 100, 0}) == -1 && Velg(s, RIK) == 0, "køen"); Bestill(s, {}); KREV(Velg(s, {100, 0, 100, 0}) == 1, "smeden tar det det er nok til"); KREV(Velg(s, {3, 0, 100, 0}) == -1 && Velg(s, {4, 0, 2, 0}) == -1 && Velg(s, {4, 0, 3, 0}) == 1, "for lite");
	KREV(!Smi(s, STOE, 7, RIK, 1, 1).gjort && !Smi(s, STOE, -1, RIK, 1, 1).gjort, "feil nummer"); B t; t.til = 4; KREV(Bestill(s, t) && !Bestill(s, t), "samme bestilling to ganger"); KREV(!Bestill(s, {B::Lapp, Slag::Oks, -1, 99}), "ukjent verktøy");
}

static void Bruke()
{
	Smie s; KREV(Fart(s, 7, Fag::Hogg) == 100 && Styrke(s, 7) == 100 && !Med(s, 7, Fag::Hogg) && !Bruk(s, 7, Fag::Hogg, 1), "uten verktøy");
	const int a = Lag(s, Slag::Oks), b = Lag(s, Slag::Oks, STOE, RIK, 7); Lag(s, Slag::Spyd); KREV(Gi(s, a, 7, "Ida") && Fart(s, 7, Fag::Hogg) > 100 && Fart(s, 7, Fag::Skogvokt) > 100 && Fart(s, 7, Fag::Gruve) == 100 && Fart(s, 8, Fag::Hogg) == 100 && Fart(s, -1, Fag::Hogg) == 100, "en øks hjelper bare den som har den, og bare mot trær");
	const int f = Fart(s, 7, Fag::Hogg); s.Finn(b)->kvalitet = s.Finn(a)->kvalitet; KREV(Gi(s, b, 7, "Ida") && Fart(s, 7, Fag::Hogg) == f + PASSER && s.Finn(a)->eier == -1, "den som er laget til en, er bedre, og den gamle legges fra seg"); Gi(s, b, 8, "Bo"); KREV(Fart(s, 8, Fag::Hogg) == f - PASSER, "og dårligere for andre");
	KREV(s.Finn(b)->eiere == std::vector<std::string>({"Ida", "Bo"}), "eierne huskes"); KREV(Om(*s.Finn(b)) == "Made by Ned. Once used by Ida", Om(*s.Finn(b))); KREV(!Gi(s, 99, 7, "Ida"), "ukjent verktøy");
	// slitasje, sløvt, slipt, brukket, lappet, smeltet om
	for (int kvalitet : {1, 50, 100}) for (uint32_t fro = 0; fro < 60; ++fro)
	{
		Smie v; const int id = Lag(v, Slag::Hakke); Redskap& r = *v.Finn(id); r.kvalitet = kvalitet; r.helt = r.liv = SLIT * (LIV + LIV_KVALITET * kvalitet); Gi(v, id, 3, "Bo"); const int ny = Fart(v, 3, Fag::Gruve); KREV(ny >= 100 + FART_LITE && ny <= 100 + FART_MYE, "farten");
		int n = 0, sist = 0; std::string hvor = "slitasje"; for (int runde = 0; runde <= LAPPER; ++runde)
		{
			for (n = 0; !v.Finn(id)->Brukket() && n < 10000; ++n) { Bruk(v, 3, Fag::Gruve, Tall(fro, uint32_t(n + runde * 9999))); if (n == SLOVT_ETTER && !runde) { const int sl = Fart(v, 3, Fag::Gruve); KREV(sl > 100 && sl < ny, "sløvt skal være tregere"); KREV(Bestill(v, {B::Slip, Slag::Hakke, -1, id}) && Koster(v, v.ko[0], {}).nok, "sliping koster ingenting"); Smi(v, STOE, 0, {}, 1, 1); KREV(Fart(v, 3, Fag::Gruve) == ny && !Bestill(v, {B::Slip, Slag::Hakke, -1, id}), "slipt"); } }
			const int hel = LIV + LIV_KVALITET * kvalitet, ventet = runde ? hel * (LAPP_FORSTE - LAPP_TAP * (runde - 1)) / 100 : hel; KREV(n <= ventet && n >= ventet - hel * GAMMELT / 100 - 1 && (!runde || n < sist + hel * GAMMELT / 100), hvor + ": varte " + std::to_string(n)); sist = n;
			KREV(Fart(v, 3, Fag::Gruve) == 100 && !Med(v, 3, Fag::Gruve) && !Bruk(v, 3, Fag::Gruve, 1), "et brukket verktøy hjelper ikke");
			const bool kan = Bestill(v, {B::Lapp, Slag::Hakke, -1, id}); KREV(kan == (runde < LAPPER), "lapping"); if (kan) { KREV(Smi(v, STOE, 0, RIK, 1, 1).gjort, "lappet"); Regnskap(v, "lappet"); }
		}
		const int jern = v.Finn(id)->jern; KREV(jern == 4 + LAPPER * LAPP_JERN && Bestill(v, {B::Smelt, Slag::Hakke, -1, id}) && Smi(v, STOE, 0, RIK, 1, 1).gjort && v.ting.empty() && v.skrap == jern, "smeltet"); Regnskap(v, "smeltet");
	}
	// et friskt verktøy kan ikke lappes, og en sliping av noe som brakk, blir borte
	{ Smie v; const int id = Lag(v, Slag::Oks); KREV(!Bestill(v, {B::Lapp, Slag::Oks, -1, id}), "et nytt verktøy trenger ingen lapp"); v.Finn(id)->sloev = 200; Bestill(v, {B::Slip, Slag::Oks, -1, id}); v.Finn(id)->liv = 0; int j = 0; NyDag(v, {}, {}, j, 2, 1); KREV(v.ko.empty() && Bestill(v, {B::Lapp, Slag::Oks, -1, id}), "bestillingen skal ikke stå i veien"); }
	// kamp
	Smie k; const int spyd = Lag(k, Slag::Spyd), skjold = Lag(k, Slag::Skjold); Gi(k, spyd, 5, "Ada"); const int en = Styrke(k, 5); Gi(k, skjold, 5, "Ada"); const int to = Styrke(k, 5); KREV(en > 110 && to > en && to <= 100 + SPYD_STYRKE + SKJOLD_STYRKE && Utstyr(k, {5, 6}) == (to - 100) / 2 && !Utstyr(k, {}), "våpen gir styrke");
	for (int i = 0; i < 5000; ++i) Kjempet(k, 5);
	KREV(Styrke(k, 5) > 100 && Styrke(k, 5) < to, "våpnene slites, men brekker ikke midt i kampen"); KREV(Mist(k, spyd) && !Mist(k, spyd) && k.tapt == 5, "stjålet"); Regnskap(k, "stjålet");
}

static void Arv()
{
	Smie s; const int a = Lag(s, Slag::Oks, MESTER), b = Lag(s, Slag::Oks), c = Lag(s, Slag::Hammer), d = Lag(s, Slag::Hakke); s.Finn(a)->kvalitet = 90; s.Finn(b)->kvalitet = 40; Gi(s, a, 1, "Ned"); Gi(s, c, 1, "Ned"); Gi(s, b, 2, "Ida"); Gi(s, d, 1, "Ned"); B t; t.til = 1; Bestill(s, t);
	auto h = Borte(s, 1, 2, "Ida"); KREV(h.size() == 3 && s.Finn(a)->eier == 2 && s.Finn(b)->eier == -1 && s.Finn(c)->eier == 2 && s.Finn(a)->arv && s.ko.empty(), "arven"); KREV(Tekst(h[0], s, "Ida", "Ned") == "Ida now carries Ned's axe", Tekst(h[0], s, "Ida", "Ned"));
	const int foer = s.Finn(a)->liv; Bruk(s, 2, Fag::Hogg, 1); KREV(foer - s.Finn(a)->liv == SLIT_ARV, "arvet verktøy får bedre stell");
	const int daarlig = Lag(s, Slag::Oks); s.Finn(daarlig)->kvalitet = 10; Gi(s, daarlig, 3, "Bo"); Borte(s, 3, 2, "Ida"); KREV(s.Finn(a)->eier == 2 && s.Finn(daarlig)->eier == -1, "man bytter ikke til noe dårligere"); Borte(s, 2, -1, ""); for (const Redskap& r : s.ting) KREV(r.eier == -1, "uten arving går alt til smien"); Regnskap(s, "arv"); KREV(Likt(s), "arv: lagres ikke likt");
}

static void Mestere()
{
	const Smed lærling{2, "Ida", 5000}, andre{3, "Bo", 9500}; int fant = 0, dager = 0;
	for (uint32_t fro = 0; fro < 40; ++fro)
	{
		Smie s; int laert = 0, glemt = 0, verk = 0, jern = 3; bool to = false; const std::string hvor = "mester " + std::to_string(fro);
		for (int dag = 1; dag <= 100; ++dag)
		{
			for (const H& h : NyDag(s, {MESTER, lærling, andre}, dag > 30 ? std::vector<int>{1, 2} : std::vector<int>{}, jern, dag, Tall(fro, uint32_t(dag)))) { if (h.slag == H::Hemmelighet) { ++fant; dager += dag; KREV(h.a == 1 || h.a == 3, hvor + ": bare en mester"); } if (h.slag == H::Laerte) { ++laert; KREV(h.b != h.a, hvor + ": seg selv"); } if (h.slag == H::Mester) { ++verk; KREV(h.a == 1 && s.Finn(h.redskap)->mester && Navn(*s.Finn(h.redskap)).rfind("Ned's masterpiece", 0) == 0, hvor + ": mesterstykket"); } }
			KREV(s.vet.size() <= 2 && jern >= 0, hvor + ": for mange vet det"); to |= s.vet.size() == 2; Regnskap(s, hvor); if (dag == 60) { KREV(!verk, hvor + ": uten jern blir det ikke noe mesterstykke"); jern = 35; } if (dag % 20 == 0) KREV(Likt(s), hvor + ": lagres ikke likt");
		}
		KREV(verk == 1 && jern == 35 - MESTER_JERN, hvor + ": ett mesterstykke i livet"); if (to) { KREV(laert == 1, hvor + ": bare én lærling"); const std::vector<int> v = s.vet; for (int id : v) for (const H& h : Borte(s, id, -1, "")) glemt += h.slag == H::Glemt; KREV(glemt == 1, hvor + ": hemmeligheten dør med den siste"); int j = 0; for (int dag = 101; dag < 200; ++dag) NyDag(s, {MESTER}, {}, j, dag, Tall(fro, uint32_t(dag))); KREV(s.vet.empty(), hvor + ": det som er glemt, kommer ikke igjen"); }
	}
	KREV(fant >= 36, "hemmeligheten blir nesten aldri funnet"); printf("  Hemmeligheten ble funnet etter %d dager i snitt\n", dager / std::max(1, fant));
	Smie s; int j = 0; for (int dag = 1; dag < 200; ++dag) NyDag(s, {STOE, lærling}, {1, 2}, j, dag, uint32_t(dag)); KREV(s.vet.empty() && s.ting.empty(), "det krever en mester");
}

// En bygd i fem år med to i gruven og én smed. Tolv andre arbeider, og smeden følger forslagene
static void Bygd(uint32_t fro, bool skriv)
{
	const std::string hvor = "bygd " + std::to_string(fro); Gruve g = NyGruve(fro); Smie s; int lager[STOFFER] = {}, ved = 40, vedbruk = 0, hent[STOFFER] = {}, laget = 0, lappet = 0, sprakk = 0, brakk = 0, ferdighet = 0; uint32_t k = fro * 7919u; long long fart = 0, maalt = 0; double igjen[2] = {}, smi = 0;
	std::vector<Arbeider> folk; const Fag fag[] = {Fag::Hogg, Fag::Hogg, Fag::Skogvokt, Fag::Bygg, Fag::Bygg, Fag::Dyrk, Fag::Dyrk, Fag::Dyrk, Fag::Dyrk, Fag::Gruve, Fag::Gruve, Fag::Vakt}; for (int i = 0; i < 12; ++i) folk.push_back({10 + i, fag[i]});
	for (int dag = 1; dag <= 5 * person::AAR; ++dag)
	{
		ved = 40; for (int i = 0; i < 2; ++i) { igjen[i] += 3800.0 * Fart(s, 19 + i, Fag::Gruve); for (;;) { const Neste n = Nest(g); if (n.steg == Steg::Tom || igjen[i] < n.arbeid || ved < n.ved) break; igjen[i] -= n.arbeid; const Funn f = Ferdig(g, ved, Tall(++k, fro)); ved -= f.ved; vedbruk += f.ved; lager[int(f.stoff)] += f.antall; hent[int(f.stoff)] += f.antall; } }
		smi += 3800.0 * (100 + ferdighet / 100); const Smed smed{1, "Ned", ferdighet};
		for (const B& b : Forslag(s, folk)) if (b.hva != B::Slip || Slipedag(dag)) Bestill(s, b);
		for (;;) { const Raad r{lager[int(Stoff::Jern)], lager[int(Stoff::Kull)], ved, g.jern}; const int nr = Velg(s, r); if (nr < 0) { smi = std::min(smi, 100000.0); break; } if (smi < Arbeid(s.ko[size_t(nr)])) break; smi -= Arbeid(s.ko[size_t(nr)]); const Utfall u = Smi(s, smed, nr, r, dag, Tall(++k, fro)); KREV(u.gjort, hvor + ": kunne ikke smi"); lager[int(Stoff::Jern)] -= u.brukt.jern; lager[int(Stoff::Kull)] -= u.brukt.kull; ved -= u.brukt.ved; vedbruk += u.brukt.ved; KREV(lager[1] >= 0 && lager[2] >= 0 && ved >= 0, hvor + ": brukte mer enn det var"); laget += u.hendelse.slag == H::Laget; lappet += u.hendelse.slag == H::Lappet; sprakk += u.hendelse.slag == H::Sprakk; if (u.hendelse.slag == H::Laget && u.hendelse.b >= 0) Gi(s, u.redskap, u.hendelse.b, "N" + std::to_string(u.hendelse.b)); }
		ferdighet = std::min(10000, ferdighet + 200 - ferdighet / 60); NyDag(s, {smed}, {}, lager[int(Stoff::Jern)], dag, Tall(++k, fro));
		for (const Arbeider& a : folk) for (int i = 0; i < 95; ++i) { if (dag > person::AAR) { fart += Fart(s, a.id, a.fag); ++maalt; } brakk += Bruk(s, a.id, a.fag, Tall(++k, fro)); }
		Regnskap(s, hvor); if (dag % 10 == 0) KREV(Likt(s) && Likt(g), hvor + ": lagres ikke likt");
		if (dag == 20) { std::set<int> har; for (const Redskap& r : s.ting) if (r.eier >= 0) har.insert(r.eier); KREV(har.size() >= 9, hvor + ": etter 20 dager har bare " + std::to_string(har.size()) + " verktøy"); }
	}
	KREV(fart > maalt * 110, hvor + ": verktøyene hjelper for lite"); KREV(s.ting.size() < 60, hvor + ": gammelt verktøy hoper seg opp");
	if (skriv) printf("  %s: %d nivåer på fem år, %d stein %d jern %d kull %d krystaller, %d ved. %d laget, %d lappet, %d sprakk, %d brakk. Farten er %.0f prosent etter det første året, og %d jern ligger ubrukt\n", hvor.c_str(), g.dybde, hent[0], hent[1], hent[2], hent[3], vedbruk, laget, lappet, sprakk, brakk, double(fart) / double(maalt), lager[1]);
}

static void Tekster()
{
	Smie s; const int id = Lag(s, Slag::Oks); for (int i = 0; i < int(H::Antall); ++i) { const std::string t = Tekst({H::Slag(i), 1, 2, id}, s, "Ned", "Ida"); KREV(t.size() > 10 && t.size() < 70, "tekst " + std::to_string(i)); } KREV(Tekst({H::Laget, 1, 2, id}, s, "Ned", "Ida") == "Ned made an axe for Ida", Tekst({H::Laget, 1, 2, id}, s, "Ned", "Ida"));
	s.Finn(id)->eiere = {"A", "B", "C", "D"}; s.Finn(id)->lapper = 2; KREV(Om(*s.Finn(id)) == "Made by Ned, mended 2 times. Once used by A, B and C", Om(*s.Finn(id))); s.Finn(id)->smed = "Ola Nordmann den eldre"; KREV(Likt(s), "navn med mellomrom");
	// en lagring som er endret for hånd, skal avvises og aldri få spillet til å stoppe
	const std::string hel = Tekstet(s); for (size_t n = 0; n + 1 < hel.size(); ++n) { std::istringstream i(hel.substr(0, n)); Smie v; Les(i, v); std::string rar = hel; rar[n] = '9'; std::istringstream j(rar); Les(j, v); rar[n] = '-'; std::istringstream l(rar); Les(l, v); ++sjekker; }
	{ Smie v = s; v.skrap = 5; std::istringstream i(Tekstet(v)); Smie n; KREV(!Les(i, n), "jern som ikke stemmer, skal avvises"); }
}

int main()
{
	Gruven(); Smiing(); Bruke(); Arv(); Mestere(); Tekster(); for (uint32_t fro = 1; fro <= 40; ++fro) Bygd(fro, fro <= 3);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
