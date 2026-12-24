#include "../Source/Gardsspill/Kjerne/Utpost.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gard;
using namespace gard::utpost;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Utpost: %s\n", hva); std::exit(1); }
}

static Post Last(const Post& p)
{
	std::stringstream s; Skriv(s, p); Post ny;
	Krev(Les(s, ny) && ny == p, "ulik utpost etter lasting");
	return ny;
}

static void Frakt()
{
	for (Vare v : MAT) for (int n : {0, 1, 2, 13, INT_MAX}) for (unsigned fro = 0; fro < 100; ++fro)
	{
		Post p; Krev(Start(p, {1}), "start"); Post lik = p;
		const auto s = SendMat(p, v, n, fro);
		Krev(s.sendt == n && s.framme + s.tapt == n && s.framme == p.varer[v], "matregnskap");
		Krev(s.tapt == (fro < TAP_PROSENT ? n - n / TAP_DELER : 0), "feil tap");
		Krev(SendMat(lik, v, n, fro) == s && lik == p, "ulikt ved samme frø");
		Krev(SendMat(p, v, INT_MAX, 99).sendt == INT_MAX - s.framme && p.varer[v] == INT_MAX, "fullt lager");
	}
}

static void Skift()
{
	Post p; Krev(Start(p, {1, 2}) && !Start(p, {5}), "start to ganger");
	Krev(SendMat(p, FISK, 4, 99).framme == 4 && SendMat(p, BAER, 56, 99).framme == 56, "mat til to skift");
	Krev(Lever(p, JERN, 8) == 8 && SendHjem(p, JERN, 3) == 3, "send jern");
	Post lik = p;
	for (int dag = 1; dag <= BYTTE; ++dag)
	{
		const Lag neste{3, 4};
		if (dag == 3) lik = Last(lik);
		Krev(p.dager + 1 < UTSLITT, "folk ble utslitt");
		const auto r = Morgen(p, dag == 2, neste);
		Krev(r == Morgen(lik, dag == 2, neste) && lik == p, "ulik fortsettelse");
		Krev(r.fremmede == (dag == 2) && r.spist[FISK] + r.spist[BAER] == 6, "melding og måltider");
		if (dag < BYTTE) Krev(r.hjem.empty() && p.folk == Lag{1, 2}, "for tidlig avløsing");
		else Krev(r.hjem == Lag{1, 2} && p.folk == neste && !p.dager, "manglende avløsing");
	}
	Krev(p.varer[BAER] == 30 && SendHjem(p, JERN, INT_MAX) == 5 && !SendHjem(p, JERN, 1), "lager ved bytte");
	Post samme = p; Lever(samme, KAAL, 20);
	for (int dag = 1; dag <= BYTTE; ++dag)
	{
		const auto r = Morgen(samme, false, {4, 5});
		if (dag == BYTTE) Krev(samme == Post{} && r.medHjem[KAAL] + r.medHjem[BAER] == 20, "samme person fikk dobbelt skift");
	}
	Krev(SendHjem(p, BAER, 24) == 24, "mat igjen");
	const auto tom = Morgen(p, false, {5, 6});
	Krev(tom.hjem == Lag{3, 4} && p == Post{} && tom.spist[BAER] == 6, "ingen mat igjen etter måltid");
}

static void Grenser()
{
	Post p;
	const Lag fullt{1, 2, 3, 4};
	Krev(Start(p, fullt) && Last(p) == p, "fullt lag skal kunne reise og lastes");
	Krev(Lever(p, VED, 2) == 2 && SendHjem(p, VED, 1) == 1 && p.varer[VED] == 1, "første vare begge veier");
	const auto foer = p;
	for (Vare v : {Vare(-1), VARER})
		Krev(!Lever(p, v, 1) && !SendHjem(p, v, 1) && p == foer, "ugyldig varenummer");
	for (int n : {-1, 0})
		Krev(!Lever(p, VED, n) && !SendHjem(p, VED, n) && p == foer, "tom sending");
	for (int rest : {MAALTIDER-1, MAALTIDER})
	{
		Post q;
		Krev(Start(q, {7}), "første skift");
		const int mat = BYTTE*MAALTIDER+rest;
		Krev(SendMat(q, KAAL, mat, 99).framme == mat, "mat til skiftet");
		for (int dag = 1; dag < BYTTE; ++dag) Krev(Morgen(q, false, {8}).hjem.empty(), "for tidlig bytte");
		q = Last(q);
		const auto r = Morgen(q, false, {8});
		Krev(r.hjem == Lag{7}, "første skift dro ikke");
		if (rest == MAALTIDER) Krev(q.folk == Lag{8} && !q.dager && q.varer[KAAL] == rest, "nøyaktig nok til avløser");
		else Krev(q == Post{} && r.medHjem[KAAL] == rest, "for lite til avløser");
	}
	// En komplett fil der bare dagtallet er feil. Avkorting skal ikke skjule feilen.
	Post forSent = p; forSent.dager = BYTTE;
	std::stringstream s; Skriv(s, forSent);
	Krev(!Les(s, p) && p == foer, "ferdig skift godtatt ved lasting");
}

int main()
{
	Grenser();
	Frakt(); Skift();
	Post p = Last({});
	Krev(!Start(p, {}) && !Start(p, {0}) && !Start(p, {1, 1}) && !Start(p, {1, 2, 3, 4, 5}), "ugyldig lag");
	Krev(Start(p, {7}) && SendMat(p, VED, 9, 99) == Sending{} && !Lever(p, VARER, 1), "ugyldig vare");
	auto r = Morgen(p, true, {8});
	Krev(r.hjem == Lag{7} && p == Post{} && r.fremmede && Morgen(p, true, {}) == Rapport{}, "uten mat skal alle hjem");
	Krev(Start(p, {9}) && Lever(p, STEIN, 7) == 7 && SendMat(p, KAAL, 1, 99).framme == 1, "lite mat");
	r = Morgen(p, false, {});
	Krev(r.medHjem[STEIN] == 7 && r.medHjem[KAAL] == 1 && r.spist == Lager{} && p == Post{}, "restlageret ble borte");
	for (const char* feil : {"2 0 0 0 0 0 0 0 0 0 0", "1 -1 0", "1 5 0", "1 0 99", "1 0 2 1 1 0 0 0 0 0 0 0 0",
		"1 0 1 4 0 0 0 -1 0 0 0 0", "1 0 0 0 0 0 0 1 0 0 0", "1 0 1 4"})
	{
		std::istringstream i(feil); Krev(!Les(i, p) && p == Post{}, "ødelagt lagring");
	}
	std::puts("Utpost: mat, skift, varer, fremmede, hjemreise og lagring OK.");
}
