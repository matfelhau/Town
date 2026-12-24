#include "../Source/Gardsspill/Kjerne/Beleiring.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gard::beleiring;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Beleiring: %s\n", hva); std::exit(1); }
}

static Ring Last(const Ring& r)
{
	std::stringstream s; Skriv(s, r); Ring ny;
	Krev(Les(s, ny) && ny == r, "ulik etter lasting");
	return ny;
}

static Ring Proev(int inne, int ute, bool bronn, bool vinter)
{
	Ring r;
	Krev(Start(r, {inne, 2}, {ute, 3}, bronn) && Stengt(r), "åpen vei");
	Krev(!Start(r, {999, 1}, {999, 1}, true), "ny forsyning mens veiene er stengt");
	int spist = 0, iTelt = 0;
	for (int dag = 0; dag < MAKS_DAGER && r.utfall == Utfall::Paagaar; ++dag)
	{
		const auto mat = Morgen(r, vinter, true); // hjelp uten bud skal ikke komme
		Krev(mat.bygd >= 0 && mat.bygd <= 2 && mat.leir >= 0 && mat.leir <= (vinter ? 6 : 3), "for mye spist");
		spist += mat.bygd; iTelt += mat.leir;
		Krev(r.bygd.mat == inne - spist && r.leir.mat == ute - iTelt && r.bygd.mat >= 0 && r.leir.mat >= 0, "mat kom inn eller forsvant");
	}
	Krev(r.utfall == Utfall::BygdaGaOpp || r.utfall == Utfall::LeirenDro, "beleiringen tok ikke slutt");
	Krev(Stengt(r) == (r.utfall == Utfall::LeirenDro), "ingen vakt etter oppbrudd");
	r = Last(r);
	Krev(Morgen(r, vinter, false) == Spist{} && !Stengt(r), "veien åpnet ikke");
	return r;
}

static void Utvei()
{
	Ring r;
	Krev(Start(r, {50, 1}, {50, 1}, false), "start");
	Morgen(r, false, false);
	Krev(!Snik(r, Tur::Elv, 99) && !Snik(r, Tur::Elv, 0), "flere forsøk samme dag");
	Morgen(r, false, false);
	Krev(Snik(r, Tur::Elv, 0) && !Snik(r, Tur::Hjelp, 0), "tur etter vann");
	Morgen(r, false, false);
	Krev(r.utfall == Utfall::Paagaar && r.bygd.mat == 47, "elveturen ga mat eller manglet vann");
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		Ring a = r, b = Last(r);
		const bool framme = Snik(a, Tur::Hjelp, fro);
		Krev(framme == (fro < FORBI_PROSENT) && framme == Snik(b, Tur::Hjelp, fro) && a == b, "ulik budferd");
		b = Last(b);
		Krev(!Snik(b, Tur::Hjelp, 0) && Morgen(a, true, true) == Morgen(b, true, true) && a == b, "ulik hjelp etter lasting");
		Krev(a.bygd.mat == 46 && Stengt(a) && a.utfall == (framme ? Utfall::HjelpKom : Utfall::Paagaar), "bud og hjelp");
		if (framme) Krev(Morgen(b, false, false) == Spist{} && !Stengt(b), "åpning etter hjelp");
	}
}

int main()
{
	for (int inne : {0, 1, 2, 8, 30, INT_MAX}) for (int ute : {0, 2, 3, 12, 50, INT_MAX}) for (bool vinter : {false, true})
	{
		const Ring uten = Proev(inne, ute, false, vinter), med = Proev(inne, ute, true, vinter);
		Krev(med.dager >= uten.dager, "brønnen skadet bygda");
	}
	Krev(Proev(100, 12, false, false).utfall == Utfall::BygdaGaOpp && Proev(100, 12, true, false).utfall == Utfall::LeirenDro, "brønnen hjalp ikke");
	Krev(Proev(100, 12, true, true).dager == 3 && Proev(100, 12, true, false).dager == 5, "vinter i telt");
	Krev(Matdager({12, 3}, true) == 2 && Matdager({12, 3}, false) == 4 && Matdager({INT_MAX, INT_MAX}, true) == 0, "dager med mat");
	Utvei();
	Ring r = Last({}); Krev(!Start(r, {-1, 2}, {}, true) && !Start(r, {}, {1, 0}, false), "ugyldig start");
	for (const char* s : {"2 0 0 1 0 1 0 0 0 0 0 0", "1 1 -1 1 2 1 0 2 1 0 0 0", "1 1 2 1 2 1 99 2 1 0 0 0",
		"1 1 2 1 2 1 1 3 0 0 0 0", "1 1 2 1 2 1 1 1 1 0 0 0", "1 9 2 1 2 1 1 2 1 0 0 0", "1 1"})
	{
		std::istringstream i(s); Krev(!Les(i, r) && r == Ring{}, "ødelagt lagring");
	}
	std::puts("Beleiring: mat, brønn, vinter, veier, bud og lagring OK.");
}
