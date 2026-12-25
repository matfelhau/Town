// Prøver behovene: hvor fort de synker, hva som haster, hva stedene gir, hva det gjør med folk, og lagringen.
// g++ -std=c++20 -O2 Tester/behov_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/behov && /tmp/behov
#include "../Source/Gardsspill/Kjerne/Behov.h"
#include <cstdio>
#include <cstring>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::behov; using gard::person::Akse; using gard::person::Person;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static const Slag ALLE[] = {Slag::Sovn, Slag::Do, Slag::Vask, Slag::Prat, Slag::Moro};
static Person Med(Akse a, int side) { Person p; p.trekk[int(a)] = side; return p; }
static Behov Bare(Slag s, int prosent) { Behov b; b.tall[int(s)] = Prosent(prosent); return b; }
static int Tapt(Slag s, const Stund& st, const Person& p = {}, int tikk = 1000) { Behov b; for (int i = 0; i < tikk; ++i) { Tikk(b, p, st); if (s != Slag::Do) b.tall[int(Slag::Do)] = FULLT; } return FULLT - b.tall[int(s)]; }

static void Synker()
{
	for (Slag s : {Slag::Sovn, Slag::Vask, Slag::Prat, Slag::Moro}) { const int n = Tapt(s, {}, {}, NATT) / Prosent(1); KREV(std::abs(n - PER_DAG[int(s)]) <= 2, std::string(Navn(s)) + ": en rolig dag tar feil mengde, " + std::to_string(n)); }
	Stund tungt; tungt.arbeider = tungt.tungt = tungt.skittent = true; Stund langt; langt.hjemmefra = LANGT; Stund naer; naer.hjemmefra = LANGT - 1; Stund sammen; sammen.selskap = true;
	KREV(Tapt(Slag::Sovn, tungt) > Tapt(Slag::Sovn, {}), "tungt arbeid skal gjøre trøtt"); KREV(Tapt(Slag::Vask, tungt) > 2 * Tapt(Slag::Vask, {}), "skittent arbeid skal merkes");
	KREV(Tapt(Slag::Prat, langt) > Tapt(Slag::Prat, naer) && Tapt(Slag::Vask, langt) > Tapt(Slag::Vask, naer), "langt hjemmefra skal gjøre ensom og skitten"); KREV(Tapt(Slag::Prat, naer) == Tapt(Slag::Prat, {}), "nær hjemme er som hjemme");
	KREV(Tapt(Slag::Prat, sammen) < Tapt(Slag::Prat, {}), "selskap skal hjelpe mot ensomhet");
	KREV(Tapt(Slag::Prat, {}, Med(Akse::Selskap, 1)) > Tapt(Slag::Prat, {}) && Tapt(Slag::Prat, {}, Med(Akse::Selskap, -1)) < Tapt(Slag::Prat, {}), "den utadvendte trenger folk oftest, og den stille sjeldnest");
	Stund liker, misliker; liker.arbeider = misliker.arbeider = true; liker.smak = 1; misliker.smak = -1; KREV(Tapt(Slag::Moro, liker) < Tapt(Slag::Moro, {}) && Tapt(Slag::Moro, misliker) > Tapt(Slag::Moro, {}), "arbeid man liker, skal være mer moro");
}

static void Natten()
{
	int for1 = 1 << 30; for (Leie l : {Leie::Seng, Leie::Baal, Leie::Bakke})
	{
		Behov b = Bare(Slag::Sovn, 0); Stund s; s.leie = l; for (int i = 0; i < DOGN - NATT; ++i) KREV(Tikk(b, {}, s) == Skjedde::Ingenting, "noe skjedde i søvne");
		KREV(b.tall[int(Slag::Sovn)] < for1 && b.tall[int(Slag::Sovn)] > Prosent(45), "en seng skal være best, så bålet, så bakken"); for1 = b.tall[int(Slag::Sovn)]; KREV(b.tall[int(Slag::Prat)] == FULLT && b.tall[int(Slag::Vask)] == FULLT, "bare Do skal synke om natten");
	}
	Behov b = Bare(Slag::Do, 1); Stund s; s.leie = Leie::Bakke; for (int i = 0; i < DOGN; ++i) Tikk(b, {}, s); KREV(b.tall[int(Slag::Do)] > 0, "ingen skal ha uhell i søvne");
	// den som arbeider tungt og sover på bakken, blir trøttere for hver dag. Med seng går det rundt
	for (Leie l : {Leie::Seng, Leie::Bakke}) { Behov c; Stund dag; dag.arbeider = dag.tungt = true; Stund natt; natt.leie = l; for (int d = 0; d < 8; ++d) { for (int i = 0; i < NATT; ++i) Tikk(c, {}, dag); for (int i = 0; i < DOGN - NATT; ++i) Tikk(c, {}, natt); } KREV((c.tall[int(Slag::Sovn)] > Prosent(60)) == (l == Leie::Seng), "tungt arbeid skal kreve en seng i lengden"); }
}

static void Uhell()
{
	Behov b; int uhell = 0, sovnet = 0, forste = -1; for (int i = 0; i < 3 * NATT; ++i) { const Skjedde s = Tikk(b, {}, {}); if (s == Skjedde::Uhell) { ++uhell; if (forste < 0) forste = i; KREV(b.tall[int(Slag::Do)] == FULLT, "etter et uhell haster det ikke lenger"); } sovnet += s == Skjedde::Sovnet; }
	KREV(uhell >= 2 && uhell <= 4 && forste > NATT / 2, "uhell skal bare ramme den som ikke går på do"); KREV(sovnet == 1, "å sovne av utmattelse skal meldes én gang"); KREV(b.tall[int(Slag::Vask)] == 0, "uhell skal gjøre skitten");
}

static void Hast()
{
	KREV(Haster(Behov(), 50) == Slag::Antall, "ingenting haster når alt er fullt");
	for (Slag s : ALLE)
	{
		KREV(Haster(Bare(s, 5), 50) == s, std::string(Navn(s)) + ": skal haste når det er kritisk"); KREV(Haster(Bare(s, 5), 50, ~(1u << int(s))) == Slag::Antall, "det som ikke går an, skal ikke velges"); KREV(Haster(Bare(s, LAVT + 1), 50) == Slag::Antall, "midt på dagen skal ingen ta pause for tidlig");
		const bool kropp = s == Slag::Do || s == Slag::Sovn; KREV((Haster(Bare(s, 5), 50, ~0u, true) == s) == kropp, "den som er bedt om å holde ut, stopper bare for kroppen"); KREV((Haster(Bare(s, 50), KVELD) == s) == !kropp, "om kvelden tar folk seg tid til det hyggelige");
	}
	Behov alt; for (Slag s : ALLE) alt.tall[int(s)] = 0; KREV(Haster(alt, 50) == Slag::Do, "toalettet haster mest"); KREV(Haster(Bare(Slag::Sovn, 20), 50) == Slag::Antall, "den som er trøtt, venter til natten");
	KREV(Nivaaet(Behov(), Slag::Mat, 0) == Nivaa::Tomt && Nivaaet(Behov(), Slag::Mat, tall::METT) == Nivaa::Bra && Verdi(Behov(), Slag::Mat, tall::METT / 2) == 50, "mat skal følge bygdas eget tall");
	KREV(Nivaaet(Bare(Slag::Vask, 0), Slag::Vask, 0) == Nivaa::Tomt && Nivaaet(Bare(Slag::Vask, 9), Slag::Vask, 0) == Nivaa::Kritisk && Nivaaet(Bare(Slag::Vask, 29), Slag::Vask, 0) == Nivaa::Lavt && Nivaaet(Bare(Slag::Vask, 30), Slag::Vask, 0) == Nivaa::Bra, "feil nivå");
}

static void Steder()
{
	for (int s = 0; s < int(Sted::Antall); ++s) for (int k = 0; k < SLAG; ++k) for (bool v : {false, true})
	{
		const Dekning d = Dekker(Sted(s), Slag(k), v); if (!d.tikk) continue;
		KREV(d.slag == Slag(k) && d.gir > 0 && d.gir <= 100 && d.tikk <= (Sted(s) == Sted::Vertshus ? 300 : 200) /* på kroa blir man en hel kveld */, "stedet gir feil"); Behov b = Bare(Slag(k), 0); if (d.gir2 > 0) b.tall[int(d.ogsaa)] = 0; Behov c = b; for (int i = 0; i < d.tikk; ++i) Dekk(b, d, 1); Dekk(c, d, d.tikk);
		KREV(std::abs(b.tall[k] - Prosent(d.gir)) <= d.tikk && c.tall[k] == Prosent(d.gir), "å dekke litt om gangen skal bli det samme");
	}
	for (Slag s : {Slag::Do, Slag::Vask, Slag::Moro}) { bool uten = false; for (Sted t : {Sted::Skog, Sted::Elv, Sted::Baal}) uten |= Dekker(t, s, true).tikk > 0; KREV(uten, std::string(Navn(s)) + ": må kunne dekkes uten å bygge noe, også om vinteren"); }
	KREV(Dekker(Sted::Elv, Slag::Vask, true).gir < Dekker(Sted::Elv, Slag::Vask, false).gir, "elva er kald om vinteren"); KREV(Dekker(Sted::Utedo, Slag::Do, false).tikk < Dekker(Sted::Skog, Slag::Do, false).tikk && Dekker(Sted::Skog, Slag::Do, false).gir2 < 0, "en utedo skal være bedre enn skogen");
	Behov b; Spiste(b); KREV(b.tall[int(Slag::Do)] < FULLT, "mat må ut igjen"); b = Bare(Slag::Do, 1); Spiste(b); KREV(b.tall[int(Slag::Do)] > 0, "et måltid alene gir ikke uhell");
}

static void Folgene()
{
	KREV(Fart(Behov()) == 100, "den som har det bra, arbeider som før"); for (Slag s : ALLE) KREV(Fart(Bare(s, 5)) <= 100 && Fart(Bare(s, 5)) >= 60, "feil fart"); KREV(Fart(Bare(Slag::Sovn, 5)) < Fart(Bare(Slag::Sovn, 15)), "utmattet skal være verre enn trøtt");
	Behov alt; for (Slag s : ALLE) alt.tall[int(s)] = 0; KREV(Fart(alt) == 60, "ingen blir helt ubrukelige"); KREV(Grunner(alt).size() == 5, "alle behov skal gi en grunn");
	KREV(Grunner(Behov()).size() == 1 && Grunner(Behov())[0].poeng > 0, "den som har det bra, skal være glad"); for (Slag s : ALLE) for (const auto& g : Grunner(Bare(s, 5))) KREV(g.poeng < 0 && !g.tekst.empty(), "et udekket behov skal gjøre humøret dårligere");
	KREV(Smittefare(Bare(Slag::Vask, 5)) > Smittefare(Bare(Slag::Vask, 20)) && Smittefare(Bare(Slag::Vask, 20)) > 100 && Smittefare(Behov()) < 100, "de skitne skal lettest bli syke"); KREV(Hyggelig(Bare(Slag::Vask, 5)) < Hyggelig(Behov()), "det er hyggeligere å prate med en som er ren");
	Person p; KREV(Lyst(p, 2) == 0, "en fremmed er helt vanlig"); person::Endre(p, 2, "Bo", 90, person::Aarsak::Hjelp, 1); person::Endre(p, 3, "Ada", 50, person::Aarsak::Hjelp, 1); person::Endre(p, 4, "Ned", -60, person::Aarsak::Krangel, 1);
	KREV(Lyst(p, 2) > Lyst(p, 3) && Lyst(p, 3) > 0 && Lyst(p, 4) == NEI, "folk skal gå til vennene sine og unngå uvennene");
}

static void Tekst()
{
	std::set<std::string> navn; for (int s = 0; s < SLAG; ++s) { KREV(navn.insert(Navn(Slag(s))).second && std::strlen(Hjelp(Slag(s))) && std::strlen(Gjor(Slag(s))), "et behov mangler tekst"); }
	for (int o = 1; o < int(Ordre::Antall); ++o) KREV(std::strlen(Navn(Ordre(o))) > 0, "en ordre mangler tekst"); std::set<int> gjelder; for (Ordre o : {Ordre::Spis, Ordre::Sov, Ordre::Do, Ordre::Vask, Ordre::Prat, Ordre::Slapp}) gjelder.insert(int(Gjelder(o))); KREV(int(gjelder.size()) == SLAG && !gjelder.count(SLAG), "hvert behov skal ha sin ordre"); KREV(Gjelder(Ordre::Arbeid) == Slag::Antall && Gjelder(Ordre::Gaa) == Slag::Antall, "de andre ordrene gjelder ikke noe behov");
}

static void Lagring()
{
	std::set<std::string> ulike; for (uint32_t i = 0; i < 200; ++i) { const Behov a = Start(i); for (Slag s : ALLE) KREV(a.tall[int(s)] >= Prosent(60) && a.tall[int(s)] <= Prosent(95), "rar start"); std::ostringstream o; Skriv(o, a); std::istringstream n(o.str()); Behov b; KREV(Les(n, b) && a == b, "lagringen endret noe"); ulike.insert(o.str()); }
	KREV(ulike.size() > 190, "alle starter likt"); Behov b; std::istringstream kort("2 500 600"), tull("5 1 2"), mye("5 1 2 3 4 1000001"), minus("1 -1"), mange("9 1 1 1 1 1 1 1 1 1"); KREV(Les(kort, b) && b.tall[1] == 500 && b.tall[3] == FULLT, "eldre lagringer med færre behov skal kunne leses"); KREV(!Les(tull, b) && !Les(mye, b) && !Les(minus, b) && !Les(mange, b), "ødelagte tall skal avvises");
}

int main()
{
	{ std::ostringstream o; const Behov a = Start(1), b = Start(2); Skriv(o, a); Skriv(o, b); std::istringstream i(o.str()); Behov c, d; KREV(Les(i, c) && Les(i, d) && c == a && d == b, "to rett etter hverandre kan ikke leses"); }
	Synker(); Natten(); Uhell(); Hast(); Steder(); Folgene(); Tekst(); Lagring(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
