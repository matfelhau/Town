// clang++ -std=c++20 Tester/soning_test.cpp Source/Gardsspill/Kjerne/Soning.cpp -o /tmp/soning && /tmp/soning
#include "../Source/Gardsspill/Kjerne/Soning.h"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <sstream>
#include <string>
using namespace gard::soning;
static int feil = 0, sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x) && ++feil <= 8) std::printf("Feil på linje %d: %s\n", __LINE__, #x); } while (0)
static std::string Lagre(const Sak& s) { std::ostringstream o; Skriv(o, s); return o.str(); }
static Sak Last(const Sak& s)
{
	const std::string tekst = Lagre(s); std::istringstream i(tekst); Sak t; KREV(Les(i, t) && t == s && Lagre(t) == tekst); return t;
}

static void Oppgjor()
{
	Sak s; KREV(Last(s) == s); KREV(!Start(s, {1, 1, 2, 0, 5, 1}) && !Start(s, {1, 2, 3, 0, 1, 0}));
	const Dom dom{1, 2, 3, 7, 12, 15}; KREV(Start(s, dom) && !Start(s, dom) && Last(s) == s);
	Lager a{6, 7, 1}, b{1, 0, 0}; Dagen d{true, false, true, 9, {5, 6, 0}, {}};
	KREV(Morgen(s, 6, d, a, b) == Svar{} && s.sist == -1);
	const Svar n = Morgen(s, 7, d, a, b); KREV(n.medfolelse > 0 && n.dommertillit < 0 && Igjen(s) == 15 && s.arbeid == 0);
	d.eierHer = true; KREV(Morgen(s, 7, d, a, b) == Svar{}); d.her = false; KREV(Morgen(s, 8, d, a, b) == Svar{});
	d.her = true; const auto r = Morgen(s, 9, d, a, b);
	KREV(r.arbeid == 4 && !r.medfolelse && !r.dommertillit && r.flyttet == Lager{} && Igjen(s) == 11);
	d.vedSkaden = false; Sak t = Last(s); Lager c = a, e = b;
	const auto q = Morgen(s, 10, d, a, b); KREV(q == Morgen(t, 10, d, c, e) && t == s && c == a && e == b);
	const Lager betalt{1, 1, 1}, mottatt{2, 1, 1}; KREV(q.ferdig && q.flyttet == betalt && b == mottatt && a == d.trenger && s.ferdig == 10 && !Igjen(s));
	d.naboer = {{9, 44, true}, {6, 64, false}, {1, 100, true}}; KREV(Morgen(s, 11, d, a, b) == Svar{});
	d.naboer = {{8, 45, true}, {5, 45, true}, {4, 65, false}}; const auto ny = Morgen(s, 12, d, a, b);
	KREV(ny.venn == 4 && ny.jobbHos == 5 && !ny.ferdig);
	std::reverse(d.naboer.begin(), d.naboer.end()); KREV(Morgen(t, 12, d, c, e) == ny && t == s);
	KREV(Morgen(s, 13, d, a, b) == Svar{} && a == c && b == e); KREV(Last(s) == s);
	const std::string tekst = Lagre(s);
	for (size_t l = 0; l + 1 < tekst.size(); ++l) { std::istringstream i(tekst.substr(0, l)); Sak u = s; KREV(!Les(i, u) && u == s); }
	for (const auto& str : {"2 1 2 3 7 12 15 13 4 1 1 1 10 5 4", "1 1 2 3 7 12 15 13 4 1 1 -1 10 5 4"})
	{
		Sak u = s; std::istringstream i(str); KREV(!Les(i, u) && u == s);
	}
	for (int j = 0; j < 9; ++j)
	{
		Sak u = s;
		switch (j)
		{
		case 0: u.ferdig = -1; break;
		case 1: u.arbeid = 5; break;
		case 2: u.ferdig = 7; break;
		case 3: u.betalt[2] = std::numeric_limits<int>::max(); break;
		case 4: u.venn = 1; break;
		case 5: u.sist = 10; break;
		case 6: u.dom.hvem = u.dom.dommer; break;
		case 7: u.arbeid = -1; break;
		case 8: u.ferdig = 14; break;
		}
		std::istringstream i(Lagre(u)); u = s; KREV(!Les(i, u) && u == s);
	}
}

int main()
{
	Oppgjor();
	Sak s; KREV(Start(s, {0, 1, 2, 0, 1, 1})); Dagen d; d.her = d.eierHer = true;
	Lager a{2, 2, 1}, b{std::numeric_limits<int>::max(), 0, 0};
	KREV(Morgen(s, 0, d, a, a) == Svar{} && Igjen(s) == 1);
	KREV(Morgen(s, 1, d, a, b) == Svar{} && Igjen(s) == 1); // ingen overbetaling, ikke plass til kornet
	for (int krav = 1; krav <= 100; ++krav)
	{
		Sak u; KREV(Start(u, {1, 2, 3, 0, krav, krav})); Lager egne{3, 5, 4}, hos{}, foer = egne;
		for (int dag = 0; dag < 105 && Igjen(u); ++dag)
		{
			d.vedSkaden = dag > 0; d.tid = 1; const auto r = Morgen(u, dag, d, egne, hos);
			KREV(!r.medfolelse && !r.dommertillit && r.arbeid == int(dag > 0));
			for (int j = 0; j < VARER; ++j) KREV(egne[j] + hos[j] == foer[j] && egne[j] >= 0 && hos[j] == u.betalt[j]);
			KREV(Igjen(u) == krav - u.arbeid - hos[0] - 2 * hos[1] - 8 * hos[2] && Last(u) == u);
		}
		KREV(u.ferdig >= 0 && Igjen(u) == 0);
	}
	std::printf("SONING: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
