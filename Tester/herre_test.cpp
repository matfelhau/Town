#include "../Source/Gardsspill/Kjerne/Herre.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::herre;

static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Styre Last(const Styre& s)
{
	std::stringstream f; Skriv(f, s); Styre kopi; KREV(Les(f, kopi) && kopi == s); return kopi;
}

static long long Sum(const Telling& t, const Avgift& a)
{
	long long sum = 0;
	for (int v = 0; v < VARER; ++v)
	{
		KREV(a.brukt[v] >= 0 && a.brukt[v] <= t.lager[v]);
		if (v != FISK && v != BAER && v != KAAL) KREV(!a.brukt[v]);
		sum += a.brukt[v];
	}
	return sum;
}

static void Grenser()
{
	Styre s; Telling t; t.lager[VED] = INT_MAX; t.lager[FISK] = 2; t.lager[BAER] = 3; t.lager[KAAL] = 95;
	KREV(Krev(s, 1, t, 0) == Avgift{} && !Vern(s, 1, 10));
	KREV(Avtal(s, 1) && !Avtal(s, 1));
	const auto vanlig = Krev(s, 1, t, 0);
	KREV(Sum(t, vanlig) == 10 && vanlig.brukt[FISK] == 2 && vanlig.brukt[BAER] == 3 && vanlig.brukt[KAAL] == 5);
	KREV(Krev(s, 1, t, 0) == Avgift{} && Krev(s, 0, t, 0) == Avgift{});
	t.tale = 50; t.vinterbehov = 100;
	KREV(Krev(s, 2, t, 0) == vanlig);
	t.vinterbehov = 101; const auto lav = Krev(s, 3, t, 0);
	KREV(lav.lettet && Sum(t, lav) == 5);
	t.tale = 49; KREV(Krev(s, 4, t, 0) == vanlig);
	t.teller = 0; t.skjult = 30;
	const auto slapp = Krev(s, 5, t, 35), tatt = Krev(s, 6, t, 34);
	KREV(slapp.tatt == -1 && Sum(t, slapp) == 7 && !slapp.bot);
	KREV(tatt.tatt == 0 && tatt.bot == 30 && Sum(t, tatt) == 40);
	t.skjult = INT_MAX;
	const auto alt = Krev(s, 7, t, 0); KREV(Sum(t, alt) == 100 && alt.bot == 90);
	t.lager.fill(INT_MAX); KREV(Sum(t, Krev(s, 8, t, 0)) == 3LL * INT_MAX / 10 + INT_MAX);
	t.lager[BAER] = -1; KREV(Krev(s, 9, t, 0) == Avgift{} && s.sistAar == 8);
	KREV(!Vern(s, 1, 0) && Vern(s, 1, 20) == 4 && !Vern(s, 1, 20));
	s = Last(s); KREV(Dod(s, 1, 0) && !Dod(s, 1, 0) && !s.avtale && s.slag != VANLIG);
	s = Last(s); KREV(!Vern(s, 2, 1) && !Avtal(s, 1) && Avtal(s, 2));
	t.lager[BAER] = 10; KREV(!Vern(s, 1, 1) && Vern(s, 2, 1) == 1 && Krev(s, 8, t, 0) == Avgift{});
	for (const char* feil : {"2 1 1 0 0 0","1 0 0 0 0 0","1 1 -1 0 0 0","1 1 3 0 0 0","1 1 1 -1 0 0","1 1 1 0 -1 0","1 1 1 0 0 2","1 1 1 0 0"})
	{
		const auto foer = s; std::istringstream inn(feil); KREV(!Les(inn, s) && s == foer);
	}
}

static std::string Spill(bool last)
{
	Styre s; unsigned x = fro; std::ostringstream svar;
	const auto kast = [&]() { x = x * 1664525u + 1013904223u; return x >> 8; };
	for (int aar = 1; aar <= 100; ++aar)
	{
		if (aar % 7 == 0) KREV(Dod(s, s.herre, kast()));
		if (!s.avtale) KREV(Avtal(s, s.herre));
		Telling t; t.vinterbehov = 120; t.tale = int(kast() % 101); t.teller = 3; t.skjult = int(kast() % 200);
		for (Vare v : {FISK, BAER, KAAL}) t.lager[v] = int(kast() % 90);
		const auto a = Krev(s, aar, t, kast());
		const long long mat = t.lager[FISK] + t.lager[KAAL] + t.lager[BAER];
		const auto betalt = Sum(t, a);
		KREV(betalt <= mat && (!a.lettet || (mat < 120 && a.tatt < 0)));
		KREV(a.tatt < 0 ? betalt <= mat / 10 : betalt == mat / 10 + a.bot);
		const int vern = Vern(s, aar, 9); KREV(vern > 0);
		if (last && aar == 50) s = Last(s);
		KREV(!Vern(s, aar, 9) && Krev(s, aar, t, 0) == Avgift{});
		Skriv(svar, s); svar << betalt << ' ' << a.tatt << ' ' << vern << ' ';
	}
	return svar.str();
}

int main()
{
	Grenser();
	for (fro = 1; fro <= 100; ++fro) { const auto vanlig = Spill(false); KREV(vanlig == Spill(true) && vanlig == Spill(false)); }
	std::cout << "Herre: 100 frø i 100 år, mat, telling, vern og arvefølge OK\n";
}
