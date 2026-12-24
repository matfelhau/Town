#include "../Source/Gardsspill/Kjerne/Mesterstykke.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gard::mesterstykke;
constexpr Utoever SMED{1, Fag::Smi, gard::person::MESTER};

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Mesterstykke: %s\n", hva); std::exit(1); }
}

static Bok Last(const Bok& b)
{
	std::stringstream s; Skriv(s, b); Bok ny;
	Krev(Les(s, ny) && ny == b, "ulik bok etter lasting");
	return ny;
}

static void Sjelden()
{
	Bok b, lik;
	for (unsigned fro = 0; fro < 10000; ++fro)
	{
		if (fro == 5000) lik = Last(lik);
		Krev(!Lag(b, {2, Fag::Smi, SMED.ferdighet - 1}, 1, fro), "laget av en som ikke er mester");
		const int nr = Lag(b, SMED, 2, fro);
		Krev(nr == Lag(lik, SMED, 2, fro), "ulikt nummer");
		if (nr) Krev(Eier(b, nr) == SMED.id && *NAVN[b.verk[nr - 1].navn], "mangler eier eller navn");
	}
	Krev(b == lik && b.verk.size() == 10 * PER_TUSEN && b.verk.size() < 100, "for mange mesterstykker");
}

static void Arv()
{
	Bok b;
	const int nr = Lag(b, SMED, 3, 0);
	Krev(nr && !Overta(b, 0, 0, 1, 3) && !Overta(b, nr, 1, 0, 3) && !Overta(b, nr, 1, 2, 2), "ugyldig skifte");
	for (int eier = 1; eier <= 4; ++eier)
	{
		const int neste = eier == 4 ? LAGER : eier + 1;
		Krev(Overta(b, nr, eier, neste, 10 * eier) && Eier(b, nr) == neste, "feil arving");
		Krev(!Overta(b, nr, eier, 20, 10 * eier) && Eier(b, nr) == neste, "tidligere eier ga det bort igjen");
		b = Last(b);
	}
	Krev(Eier(b, nr) == LAGER && Overta(b, nr, LAGER, 9, 42) && Eier(b, nr) == 9, "hentet fra lager");
	const auto& v = b.verk.front();
	Krev(v.mester == 1 && v.dag == 3 && v.historie == std::vector<Skifte>{{3, 1}, {10, 2}, {20, 3}, {30, 4}, {40, LAGER}, {42, 9}}, "mistet historien");
}

static void RivalerIFaget()
{
	Bok b; const Utoever annen{2, Fag::Smi, gard::person::TAK - 1};
	Krev(Maal(b, SMED, SMED, 1, 0) == Dyst{} && Maal(b, SMED, {2, Fag::Dyrk, 200}, 1, 0) == Dyst{} && b.par.empty(), "feil rivaler");
	Krev(Maal(b, SMED, annen, 1, 99) == Dyst{} && b.par.empty(), "alle ble rivaler");
	Krev(Maal(b, SMED, annen, 2, 5000) == Dyst{OEVING, 1, false}, "begge skal lære innenfor taket");
	Bok lik = Last(b);
	Krev(Maal(lik, annen, SMED, 2, 0) == Dyst{} && lik == b, "to dyster på samme dag");
	Krev(Maal(b, SMED, annen, 3, 99).bitre && Maal(lik, annen, SMED, 3, 99).bitre && lik == b && b.par.size() == 1, "bitre rivaler");
	Last(b);
}

static void Grenser()
{
	Bok b;
	Krev(!Lag(b, {0, Fag::Smi, SMED.ferdighet}, 1, 0) && !Lag(b, SMED, 0, 0), "mangler person eller dag");
	for (Fag fag : {Fag::Ingen, Fag::Antall})
		Krev(!Lag(b, {1, fag, SMED.ferdighet}, 1, 0), "utenfor faglista");
	const int nr = Lag(b, {1, Fag::Smi, gard::person::TAK}, 1, 0);
	Krev(nr && Overta(b, nr, 1, 2, 1), "gave samme dag");
	Last(b);
	const Utoever ny{3, Fag::Smi, 0};
	Krev(Maal(b, SMED, ny, 0, 0) == Dyst{}, "dyst før første dag");
	Krev(Maal(b, SMED, ny, 1, RIVAL_PROSENT) == Dyst{}, "akkurat utenfor rivalsjansen");
	Krev(Maal(b, SMED, ny, 1, BITTER_PROSENT * 100) == Dyst{OEVING, OEVING, false}, "nedre grense for vennlig dyst");
	const auto foer = b;
	for (const auto& feil : {std::string("1 0 1 0 1 1 1 0"), std::string("1 0 1 1 2 1 0 0"), std::string("1 1 1 0 0 1 1 0 1 0"),
		"1 1 1 1 " + std::to_string(std::size(NAVN)) + " 1 1 1 1 0"})
	{
		std::istringstream i(feil); Krev(!Les(i, b) && b == foer, "ugyldig grenseverdi i boka");
	}
}

int main()
{
	Grenser();
	Sjelden(); Arv(); RivalerIFaget();
	Bok b; Lag(b, SMED, 1, 0); const Bok foer = b;
	for (const char* feil : {"2 0 0", "1 -1 0", "1 1 1 1 0 1 0 0", "1 1 1 1 0 1 1 1 2 0", "1 1 1 1 0 1 2 1 1 2 0 0",
		"1 1 1 1 0 1 2 1 1 2 1 0", "1 1 1 1 999 1 1 1 1 0", "1 0 1 1 1 1 1 0", "1 0 1 1 2 999 1 0", "1 1"})
	{
		std::istringstream i(feil); Krev(!Les(i, b) && b == foer, "ødelagt lagring");
	}
	std::puts("Mesterstykke: sjeldenhet, eierskap, arv, rivaler og lagring OK.");
}
