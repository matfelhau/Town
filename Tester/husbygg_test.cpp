// Prøver husutbyggingen: alle måter å bygge ut et hus på, prisen, plassen på bakken, slitasje og reparasjon gjennom mange år, trivsel, råd og lagring.
// g++ -std=c++20 -O2 Tester/husbygg_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/husbygg && /tmp/husbygg
#include "../Source/Gardsspill/Kjerne/Husbygg.h"
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::husbygg;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
constexpr Del ALLE[] = {Del::RomHoyre, Del::RomVenstre, Del::Etasje, Del::Puss, Del::Stein, Del::Reparasjon};
static const char* const NAVN[] = {"tømmer", "puss", "stein"};
constexpr int DAGSVERK = 100 * NATT;

static std::string Tatt(const Hus& h) { std::ostringstream o; Skriv(o, h); return o.str(); }
static bool Lagres(const Hus& h) { std::istringstream i(Tatt(h)); Hus k; return Les(i, k) && k == h; }
static std::string Om(const Hus& h) { return "hus " + Tatt(h); }
static int Poeng(const std::vector<person::Grunn>& g) { int n = 0; for (auto& q : g) n += q.poeng; return n; }
static void Ferdig(Hus& h, Del d, int dag) { KREV(Start(h, d), Om(h) + ": fikk ikke bygge " + Tekst(d)); int n = 0; while (!Bygg(h, 100, dag) && n < 100000) ++n; KREV(h.bygger == Del::Ingen && !h.igjen && !h.fra, Om(h) + ": ble ikke ferdig"); }

// Alle hus det går an å få, begge veier. Hver del gir det den skal, og ingenting blir dårligere av å bygge
static void Veiene()
{
	std::set<std::string> sett; std::vector<Hus> ko{Nytt(0), Gammelt()}; KREV(Senger(ko[0]) == 2 && Senger(ko[1]) == tall::SENGER && VedPerNatt(ko[1]) == tall::VED_HUS, "et gammelt hus skal ha sengene og veden det hadde");
	for (size_t i = 0; i < ko.size(); ++i)
	{
		const Hus h = ko[i]; KREV(Lagres(h), Om(h) + ": ble ikke lagret"); if (!sett.insert(Tatt(h)).second) continue;
		KREV(Senger(h) >= 2 && Senger(h) <= 10 && VedPerNatt(h) > 0 && VedPerNatt(h) <= DOGN - NATT, Om(h) + ": umulige tall");
		for (Del d : ALLE)
		{
			Hus n = h; n.nytt = -NYTT_DAGER; n.siste = Del::Ingen; const Kost k = Koster(n, d); if (Hindring(n, d) != Feil::Ingen) { Hus q = n; KREV(!Start(q, d) && q == n && *Tekst(Hindring(n, d)), Om(h) + ": skulle ikke gå an"); continue; }
			KREV(k.ved > 0 && k.ved <= tall::ROM && k.stein <= tall::ROM && k.arbeid > 0 && k.arbeid <= 4 * DAGSVERK, Om(h) + ": urimelig pris for " + Tekst(d)); Hus q = n; Ferdig(q, d, 5);
			KREV(Senger(q) == Senger(h) + (d == Del::RomHoyre || d == Del::RomVenstre || d == Del::Etasje ? 2 : 0), Om(h) + ": feil antall senger"); KREV(q.siste == d && q.nytt == 5 && q.tak == h.tak && q.dor == h.dor && q.gammelt == h.gammelt, Om(h) + ": noe annet ble endret");
			if (d == Del::Puss || d == Del::Stein) KREV(VedPerNatt(q) < VedPerNatt(h) && Poeng(Trivsel(q, 2, 100)) > Poeng(Trivsel(h, 2, 100)), Om(h) + ": bedre vegger hjelper ikke");
			else if (Senger(q) > Senger(h)) KREV(VedPerNatt(q) >= VedPerNatt(h) && VedPerNatt(q) * Senger(h) < VedPerNatt(h) * Senger(q), Om(h) + ": et større hus skal bruke mindre ved for hver seng");
			q.nytt = -NYTT_DAGER; q.siste = Del::Ingen; ko.push_back(q);
		}
	}
	KREV(sett.size() == 2 * 2 * 2 * 2 * 3, "fant " + std::to_string(sett.size()) + " slags hus");
	// rekkefølgen har ikke noe å si for hva veggene koster i alt
	{ Hus a = Nytt(0), b = Nytt(0); int A = 0, B = 0; for (Del d : {Del::Stein, Del::RomHoyre, Del::Etasje}) { A += Koster(a, d).stein; Ferdig(a, d, 1); } for (Del d : {Del::Etasje, Del::RomHoyre, Del::Stein}) { B += Koster(b, d).stein; Ferdig(b, d, 1); } KREV(A == B, "det skal ikke lønne seg å bytte vegger først: " + std::to_string(A) + " og " + std::to_string(B)); }
	{ Hus a = Nytt(0); Ferdig(a, Del::Stein, 1); KREV(Hindring(a, Del::Puss) == Feil::Finnes, "stein skal ikke bli til puss"); }
}

static void Bakken()
{
	for (int v = 0; v < 2; ++v) for (int r = 0; r < 2; ++r) for (Del d : {Del::RomHoyre, Del::RomVenstre})
	{
		Hus h = Nytt(1); h.venstre = v; h.hoyre = r; if (Hindring(h, d) != Feil::Ingen) continue;
		const Rute foer = Grunn(h, 20, 30), p = Plass(h, d, foer.x, foer.y); Ferdig(h, d, 1); const Rute etter = Grunn(h, 20, 30); int n = 0;
		for (int y = 25; y < 40; ++y) for (int x = 10; x < 40; ++x) { const auto i = [&](const Rute& q) { return x >= q.x && x < q.x + q.b && y >= q.y && y < q.y + q.h; }; n += i(p); KREV(!(i(foer) && i(p)) && i(etter) == (i(foer) || i(p)), "rommet skal ligge inntil huset, og ikke oppå det"); }
		KREV(n == ROM_B * HUS_H, "rommet har feil størrelse");
	}
	for (Del d : {Del::Etasje, Del::Puss, Del::Stein, Del::Reparasjon}) KREV(!Plass(Nytt(1), d, 5, 5).b, "bare rom trenger plass på bakken");
}

static void Arbeidet()
{
	int forrige = 0; for (int n = 1; n <= BYGGERE; ++n) { const int alle = n * Fart(n); KREV(alle > forrige && Fart(n) <= 100, "en bygger til skal hjelpe"); KREV(n < 2 || alle - forrige < 100, "og litt mindre enn den forrige"); forrige = alle; }
	Hus h = Nytt(2); KREV(!Bygg(h, 100, 1) && !Stans(h), "ingenting er i gang"); KREV(Start(h, Del::Etasje) && !Start(h, Del::RomHoyre) && Hindring(h, Del::Puss) == Feil::Opptatt, "bare én ting om gangen");
	KREV(Senger(h) == 2 && !Bygg(h, 1000, 1) && Senger(h) == 2 && Lagres(h), "etasjen skal ikke telle før den er ferdig"); KREV(!Bygg(h, 0, 1) && !Bygg(h, -50, 1) && h.igjen == Koster(h, Del::Etasje).arbeid - 1000, "arbeidet skal ikke gå bakover");
	const Hus midt = h; KREV(Stans(h) && h == Nytt(2), "å stanse skal ikke endre huset"); h = midt; KREV(Bygg(h, h.igjen, 1) && h.etasje, "etasjen ble ikke ferdig");
}

// Tretti år med vær. Et hus som stelles, blir aldri lekk. Et som ikke stelles, blir verre, men faller aldri sammen
static void Slitasje()
{
	for (Vegg v : {Vegg::Tommer, Vegg::Puss, Vegg::Stein}) for (bool stelt : {true, false})
	{
		Hus h = Nytt(3); h.vegg = v; const Hus nytt = h; int varsler = 0, rep = 0, ved = 0, stein = 0; const std::string hvor = std::string(NAVN[int(v)]) + (stelt ? ", stelt" : ", ikke stelt");
		for (int dag = 1; dag <= 30 * person::AAR; ++dag)
		{
			const Stand foer = Standen(h); const int s = h.slitt; const bool sa = NyDag(h, dag % person::AAR >= person::AAR - tall::AARSDAGER, dag % 17 == 0, true); varsler += sa; KREV(sa == (Standen(h) != foer) && h.slitt >= s && h.slitt <= HELT && Lagres(h), hvor + ": dag " + std::to_string(dag));
			KREV(Senger(h) == Senger(nytt) && VedPerNatt(h) >= VedPerNatt(nytt), hvor + ": et slitt hus skal ha like mange senger, og ikke bruke mindre ved");
			if (stelt && Standen(h) != Stand::Helt) { const Kost k = Koster(h, Del::Reparasjon); ved += k.ved; stein += k.stein; Start(h, Del::Reparasjon); KREV(Koster(h, h.bygger) == k && Lagres(h), hvor + ": prisen endret seg da arbeidet ble bestilt"); NyDag(h, false, true, true); KREV(Koster(h, h.bygger) == k && Lagres(h), hvor + ": prisen endret seg mens de holdt på"); Bygg(h, h.igjen, dag); ++rep; KREV(Standen(h) == Stand::Helt && h.slitt > 0, hvor + ": det nye været skal ikke forsvinne"); }
			if (stelt) KREV(Standen(h) != Stand::Lekk, hvor + ": ble lekk");
		}
		if (stelt) { printf("  %s: repareres %.1f ganger i året, og bruker %.1f ved og %.1f stein\n", NAVN[int(v)], rep / 30.0, ved / 30.0, stein / 30.0); KREV(rep >= 15 && rep <= 60 && (stein > 0) == (v == Vegg::Stein), hvor + ": feil mengde arbeid"); }
		else KREV(varsler == 2 && Standen(h) == Stand::Lekk && VedPerNatt(h) > VedPerNatt(nytt) && Poeng(Trivsel(h, 2, 1000)) < Poeng(Trivsel(nytt, 2, 1000)), hvor + ": skal varsle to ganger, og merkes");
	}
	{ Hus a = Nytt(1), b = a; NyDag(a, false, false, true); NyDag(b, false, false, false); KREV(b.slitt > a.slitt, "et tomt hus skal slites fortere"); }
	{ Hus a = Nytt(1), b = a; a.slitt = SLITT; b.slitt = HELT; KREV(Koster(a, Del::Reparasjon).arbeid < Koster(b, Del::Reparasjon).arbeid && Koster(a, Del::Reparasjon).ved < Koster(b, Del::Reparasjon).ved, "mer slitasje skal koste mer"); }
}

static void Folkene()
{
	const auto har = [](const std::vector<person::Grunn>& g, const char* s) { for (auto& q : g) if (q.tekst == s) return true; return false; };
	Hus h = Nytt(0); KREV(Trivsel(h, 0, 1).empty() && Trivsel(h, 2, 100).empty(), "et par i et lite hus har det helt vanlig"); h.etasje = true; KREV(har(Trivsel(h, 4, 100), "Crowded at home") && har(Trivsel(h, 2, 100), "Plenty of room at home") && !har(Trivsel(h, 3, 100), "Crowded at home"), "trangt og romslig");
	h.nytt = 50; h.siste = Del::Etasje; KREV(har(Trivsel(h, 3, 50), "A whole new floor") && har(Trivsel(h, 3, 49 + NYTT_DAGER), "A whole new floor") && !har(Trivsel(h, 3, 50 + NYTT_DAGER), "A whole new floor") && !har(Trivsel(h, 3, 49), "A whole new floor"), "gleden over noe nytt skal vare en stund");
	Hus r = Nytt(0); KREV(Raad(r, 0, 0, true, true) == Del::Ingen && Raad(r, 2, 0, true, true) == Del::Ingen && Raad(r, 2, 1, true, true) == Del::RomHoyre && Raad(r, 2, 1, false, true) == Del::RomVenstre && Raad(r, 2, 1, false, false) == Del::Etasje, "råd når et barn er på vei");
	r.slitt = SLITT; KREV(Raad(r, 2, 1, true, true) == Del::Reparasjon, "reparasjon går først"); Start(r, Del::Reparasjon); KREV(Raad(r, 2, 1, true, true) == Del::Ingen, "ingen råd mens noe er i gang");
	Hus full = Nytt(0); full.hoyre = full.venstre = full.etasje = true; KREV(Raad(full, 8, 1, true, true) == Del::Ingen, "det er ikke mer å bygge");
	std::set<int> tak; for (uint32_t i = 0; i < 100; ++i) { const Hus n = Nytt(i * 7919u); tak.insert(int(n.tak)); KREV(Lagres(n) && !n.gammelt && Senger(n) == 2, "nytt hus"); } KREV(tak.size() == 5 && !tak.count(int(Tak::Lilla)) && !tak.count(int(Tak::Rosa)), "nye hus skal få fem takfarger");
}

// Ødelagte lagringer skal avvises, og huset skal være som før
static void Lagring()
{
	Hus h = Nytt(5); h.slitt = 500; h.pynt = BLOMSTER | LYKT; Start(h, Del::Reparasjon); Bygg(h, 5000, 1); KREV(Lagres(h), "midt i en reparasjon"); const std::string s = Tatt(h); std::vector<std::string> felt; { std::istringstream i(s); for (std::string q; i >> q;) felt.push_back(q); } KREV(felt.size() == 15, "femten felt");
	const auto avvist = [&](size_t nr, const std::string& ny) { std::string t; for (size_t i = 0; i < felt.size(); ++i) t += (i == nr ? ny : felt[i]) + ' '; std::istringstream i(t); Hus k = Gammelt(); return !Les(i, k) && k == Gammelt(); };
	for (size_t nr = 0; nr < felt.size(); ++nr) KREV(avvist(nr, "x") && avvist(nr, "-100") && (nr == 13 || avvist(nr, "99999999")), "felt " + std::to_string(nr) + " tok imot noe umulig");
	KREV(avvist(10, "0") && avvist(10, "3") && avvist(11, "0") && avvist(12, "399") && avvist(12, "501"), "arbeid som ikke går opp");
	for (size_t n = 0; n < s.size() - 2; ++n) if (s[n] == ' ') { std::istringstream i(s.substr(0, n)); Hus k = Gammelt(); KREV(!Les(i, k) && k == Gammelt(), "en avkortet lagring"); }
	// 0.7 hadde mer arbeid i rom og etasjer. Det som var i gang, åpnes, og like stor del er gjort
	for (const auto& [d, da] : {std::pair(Del::RomHoyre, ARBEID_ROM_07 - ARBEID_ROM), std::pair(Del::RomVenstre, ARBEID_ROM_07 - ARBEID_ROM), std::pair(Del::Etasje, ARBEID_ETASJE_07 - ARBEID_ETASJE)}) for (const int del : {1, 2, 4})
	{
		Hus q = Nytt(5); Start(q, d); const int naa = q.igjen; q.igjen = (naa + da) / del; const std::string t = Tatt(q); Hus k = Gammelt(); std::istringstream i(t), j(t); KREV(del == 4 || !Les(j, k), "for mye arbeid fra en ny lagring");
		KREV(Les(i, k, true) && k.bygger == d && std::abs(k.igjen - naa / del) <= 1, "arbeid som var i gang i 0.7"); q.igjen = naa + da + 1; std::istringstream m(Tatt(q)); KREV(!Les(m, k, true), "mer arbeid enn det var i 0.7");
	}
	{ Hus q = Nytt(5); q.etasje = true; std::string t = Tatt(q); t.replace(t.find(" 0 0 0 " + std::to_string(-NYTT_DAGER)), 6, " 3 5 0"); std::istringstream i(t); Hus k; KREV(!Les(i, k), "en etasje som alt er der, kan ikke bygges"); }
}

int main() { Veiene(); Bakken(); Arbeidet(); Slitasje(); Folkene(); Lagring(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
