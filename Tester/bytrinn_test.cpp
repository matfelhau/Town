#include "../Source/Gardsspill/Kjerne/Bytrinn.h"
#include <iostream>
#include <sstream>
#include <string_view>
using namespace gard::bytrinn;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok) { ++feil; std::cerr << "Frø " << fro << " " << hva << "\n"; }
}

static Tilstand Last(const Tilstand& s)
{
	std::stringstream fil; Skriv(fil, s); Tilstand t;
	Krev(Les(fil, t) && t == s, "lagring mistet trinn, dager eller dato");
	return t;
}

static void Vekst()
{
	const By stor{100,100,25,5};
	Tilstand s;
	for (int dag = 1; dag <= 12; ++dag)
	{
		const bool opp = Morgen(s, stor, dag);
		Krev(opp == (dag == 3 || dag == 6 || dag == 9), "feil dag for opprykk");
		Krev(int(s.trinn) == (dag > 9 ? 3 : dag/3), "trinn hoppet over");
		const Tilstand foer = s;
		Krev(!Morgen(s, {}, dag) && !Morgen(s, stor, dag-1) && s == foer, "samme dag eller gammel dato telte om igjen");
		s = Last(s);
	}
	Krev(Neste(s.trinn, {}) == By{} && Mangler(Neste(s.trinn, {})).empty(), "storby har et trinn til");
	for (int dag = 13; dag <= 100; ++dag) Krev(!Morgen(s, {}, dag) && s.trinn == Trinn::Storby, "tap senket trinnet");
	Krev(Truet(s.trinn, {49}) && !Truet(s.trinn, {50}), "feil varsel på halvparten");
	Krev(!Truet(Trinn::Leir, {}) && Truet(Trinn::Landsby, {5}) && !Truet(Trinn::By, {20}), "feil grense for trinnet");
}

static void Brudd()
{
	const By landsby{12,12,3,3};
	for (int By::*felt : {&By::folk, &By::senger, &By::hus, &By::matdager})
	{
		Tilstand s; By lite = landsby; --(lite.*felt);
		Morgen(s, landsby, 1); Morgen(s, landsby, 2);
		Krev(!Morgen(s, lite, 3) && s.dager == 0, "brudd må nullstille rekken");
		Morgen(s, landsby, 4); Morgen(s, landsby, 6);
		Krev(s.dager == 1 && !Morgen(s, landsby, 7), "hopp i dato ble regnet som sammenhengende dager");
		auto t = Last(s);
		Krev(Morgen(s, landsby, 8) && Morgen(t, landsby, 8) && s == t && s.trinn == Trinn::Landsby, "lastet midt i rekken");
	}
}

static void SammeStart()
{
	for (int fro = 1; fro <= 32; ++fro)
	{
		Tilstand a, b;
		for (int dag = 1; dag <= 60; ++dag)
		{
			const By by{100,100,25,(dag + fro) % 8};
			if (dag % 2 == 0) b = Last(b);
			const bool opp = Morgen(a, by, dag);
			Krev(Morgen(b, by, dag) == opp && a == b, "ulik fortsettelse etter lasting", fro);
		}
	}
}

int main()
{
	Krev(Neste(Trinn::Leir, {}) == By{12,12,3,3}, "krav landsby");
	Krev(Neste(Trinn::Landsby, {}) == By{40,40,10,4}, "krav by");
	Krev(Neste(Trinn::By, {}) == By{100,100,25,5}, "krav storby");
	Krev(Mangler(Neste(Trinn::Leir, {4,16,5,8})) == "8 more people", "overskudd gir aldri minus");
	Krev(Mangler({1,2,1,1}) == "1 more person, 2 more beds, 1 more house, 1 more day of food", "entall og flertall");
	const char* navn[] = {"Camp","Village","Town","City"};
	for (int i = 0; i < int(Trinn::Antall); ++i) Krev(std::string_view(Navn(Trinn(i))) == navn[i], "navn");
	Vekst(); Brudd(); SammeStart();
	for (const char* tekst : {"", "2 1 0 12", "1 -1 0 12", "1 4 0 12", "1 0 3 12", "1 0 -1 12", "1 3 1 12", "1 2 0 5", "1 0 2 1", "1 0 0 -1", "1 0 0", "1 0 0 999999999999"})
	{
		std::istringstream fil(tekst); Tilstand s{Trinn::By, 2, 19}; const auto foer = s;
		Krev(!Les(fil, s) && s == foer, "ugyldig lagring skrev over byen");
	}
	std::cout << "Bytrinn: " << feil << " feil\n";
	return feil ? 1 : 0;
}
