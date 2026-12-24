#include "../Source/Gardsspill/Kjerne/Garn.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::garn;

static void Krev(bool ok, const char* hva, uint32_t fro = 0)
{
	if (!ok) { std::cerr << "Garn, fro " << fro << ": " << hva << '\n'; std::exit(1); }
}

static Bank Last(const Bank& b, uint32_t fro)
{
	std::stringstream s; Skriv(s, b); Bank kopi;
	Krev(Les(s, kopi) && b == kopi, "ulik etter lasting", fro);
	return kopi;
}

static void Steiner()
{
	Bank b{7, true};
	Krev(!Bot(b) && !Trekk(b) && Fang(b, 0) == Fangst{}, "tomt garn paa land");
	Krev(Sett(b, 1, false, false), "en fisker");
	Bank hel = b;
	const auto skade = Fang(b, RIFT - 1), uten = Fang(hel, RIFT);
	Krev(skade.rift && !uten.rift && b.revet && !hel.revet && !Bot(b), "rift ved grensen");
	Krev(skade.fanget < uten.fanget && Trekk(b) < Trekk(hel), "revet garn ga like mye");
	Krev(Sett(b, 1, false, false) && Fang(b, RIFT).fanget == REVET, "skaden ble borte");
	Krev(Trekk(b) == REVET && Bot(b) && !Bot(b), "bot bare paa land");
	b.fisk = HELT;
	Krev(Sett(b, 1, false, false) && Fang(b, RIFT).fanget == HELT && Trekk(b) == HELT, "bot ga ikke full kapasitet");
}

static void Natt()
{
	Bank b{SEL_FRA}, uten = b;
	Krev(!Sett(b, 0, true, false) && !Sett(b, 1, true, true) && !Sett(b, 2, false, true) && b == uten, "fakkel uten hjelp eller i dagslys");
	Krev(Sett(b, 2, true, true) && Sett(uten, 1, true, false), "nattfiske");
	Krev(!Sett(b, 2, true, false) && !Trekk(b) && b.lys, "dobbelt satt eller for tidlig trukket");
	Krev(Fang(b, 0).fanget == Fang(uten, 0).fanget + LYS, "lys lokker fisk");
	Krev(Trekk(b) == Trekk(uten) + LYS && !b.lys, "lys hang igjen");
}

static void Regnskap()
{
	for (int fisk = 0; fisk <= SEL_FRA + HELT + LYS; ++fisk)
		for (uint32_t fro = 0; fro < 300; ++fro)
		{
			Bank b{fisk, true};
			Krev(Sel(b) == (fisk >= SEL_FRA), "sel ved feil bestand", fro);
			Krev(Sett(b, 2, true, fro % 2 != 0), "sett", fro);
			Bank kopi = Last(b, fro);
			const auto f = Fang(b, fro);
			Krev(f == Fang(kopi, fro) && b == kopi, "ulikt kast", fro);
			Krev(f.fanget >= 0 && b.fisk >= 0 && b.fisk == fisk - f.fanget, "feil uttak", fro);
			Krev(f.tattAvSel >= 0 && f.tattAvSel <= f.fanget && f.tattAvSel <= SEL_TAR, "sel tok for mye", fro);
			Krev((f.tattAvSel > 0) == (fisk >= SEL_FRA), "sel ved tom bank eller ingen tyv", fro);
			kopi = Last(b, fro);
			Krev(Fang(b, fro) == Fangst{} && !Sett(b, 1, false, false) && b == kopi, "dobbelt fangst", fro);
			const int mat = Trekk(b);
			Krev(mat == Trekk(kopi) && b == kopi && Trekk(b) == 0 && fisk == b.fisk + mat + f.tattAvSel, "fisken stemmer ikke", fro);
		}
}

int main()
{
	Steiner(); Natt(); Regnskap();
	Bank b{12, true}; const Bank foer = b;
	for (const char* s : {"2 1 0 0 0 0 0", "1 -1 0 0 0 0 0", "1 1 2 0 0 0 0", "1 0 0 3 0 0 0", "1 0 0 0 0 1 0",
		"1 0 0 1 0 0 1", "1 0 1 2 1 0 3", "1 0 0 2 0 1 7", "1 0 0 2 0 1 -1", "1 0 0"})
	{
		std::istringstream i(s); Krev(!Les(i, b) && b == foer, "godtok feil lagring eller endret banken");
	}
	std::cout << "Garn OK, fro 0 til 299\n";
}
