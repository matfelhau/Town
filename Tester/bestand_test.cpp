#include "../Source/Gardsspill/Kjerne/Bestand.h"
#include "../Source/Gardsspill/Kjerne/Tall.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <sstream>

using namespace gard::bestand;
static void Krev(bool ok, const char* hva) { if (!ok) { std::cerr << hva << '\n'; std::exit(1); } }
static int Sum(const Bestand& b) { return std::accumulate(b.antall.begin(), b.antall.end(), 0); }
static Bestand Last(const Bestand& b)
{
	std::stringstream fil; Skriv(fil, b); Bestand ny;
	Krev(Les(fil, ny) && ny == b, "ulik etter lasting"); return ny;
}

static void Proev(int slag)
{
	const Slag& s = SLAG[slag]; const std::vector<Nabo> kart{{0, 1}, {1, 2}};
	Bestand b{slag, {s.tak, s.tak, s.tak}}; const Bestand full = b;
	for (int d = 0; d < 100 * 4 * gard::tall::AARSDAGER; ++d) { Morgen(b, kart); Krev(b == full, "ustabil uten uttak"); }
	Krev(!Ta(b, 0, -1) && !Ta(b, 0, 0) && !Ta(b, -1, 1) && !Ta(b, 3, 1) && b == full, "ugyldig uttak");

	int tatt = 0, vekst = 0, dager = 0;
	while (b.antall[0] && dager < s.tak)
	{
		const int forrige = b.antall[0], n = Ta(b, 0, s.vekst + 2);
		Krev(n == std::min(forrige, s.vekst + 2) && forrige - b.antall[0] == n, "feil uttak");
		tatt += n; ++dager;
		if (b.antall[0]) { Morgen(b, kart); vekst += s.vekst; }
	}
	Krev(!b.antall[0] && !Ta(b, 0, 1) && tatt == s.tak + vekst, "hardt uttak tømte ikke området");
	Krev(b.antall[1] == s.tak && b.antall[2] == s.tak, "tok fra naboen");

	Bestand alene = b; Morgen(alene, {}); Krev(alene == b, "tomt område vokste uten nabo");
	Bestand kopi = Last(b); int tilbake = 0;
	while (b != full && tilbake < s.tak)
	{
		Morgen(b, kart); Morgen(kopi, kart); ++tilbake;
		if (tilbake == 1)
		{
			Krev(b.antall[0] == 1 && b.antall[1] == s.tak - 1 && Sum(b) == 2 * s.tak, "flytting endret totaltallet");
			kopi = Last(kopi);
		}
		Krev(kopi == b, "ulik fortsettelse");
	}
	Krev(b == full, "kom aldri tilbake");
	std::cout << "Slag " << slag << " tomt etter " << dager << " dager og " << tatt << " uttak, fullt etter " << tilbake << " morgener\n";

	Bestand a{slag, {s.tak, 0, 0, s.tak}}, c = a;
	Morgen(a, {{0, 1}, {3, 1}, {1, 2}});
	Morgen(c, {{2, 1}, {1, 3}, {1, 0}, {1, 0}, {1, 1}, {-1, 2}, {4, 2}});
	Krev(a == c && a.antall[1] == 1 && !a.antall[2] && Sum(a) == 2 * s.tak, "rekkefølge, dublett eller flytting i to ledd");
	Bestand knapp{slag, {s.reserve - s.vekst + 1, 0, 0}};
	Morgen(knapp, {{0, 1}, {0, 2}});
	Krev(knapp.antall[0] == s.reserve && Sum(knapp) == s.reserve + 1, "tok av reserven");
}
static void Grenser()
{
	for (int slag = 0; slag < int(std::size(SLAG)); ++slag)
	{
		const auto s = SLAG[slag];
		const int lik = s.reserve - s.vekst;
		Bestand a{slag, {lik, 0, lik + 1, 0}};
		Morgen(a, {{0,1}, {2,3}});
		Krev(a.antall == std::vector<int>({s.reserve,0,s.reserve,1}), "reserven etter vekst");
		// Rikeste nabo avgir først. Ved likhet beholder laveste nummer plikten.
		for (int ekstra : {-1, 0, 1})
		{
			Bestand b{slag, {lik + 2, 0, lik + 2 + ekstra}};
			auto c = b;
			Morgen(b, {{0,1}, {2,1}}); Morgen(c, {{2,1}, {0,1}});
			Krev(b == c && b.antall[0] == s.reserve + 2 - (ekstra <= 0) && b.antall[1] == 1 &&
				b.antall[2] == s.reserve + 2 + ekstra - (ekstra > 0), "valg av kilde");
		}
		Bestand feil{slag, {-1, s.tak + 1}};
		Krev(!Ta(feil, 0, 1) && !Ta(feil, 1, 1), "ugyldig bestand");
		Morgen(feil, {});
		Krev(feil.antall == std::vector<int>({-1,s.tak + 1}), "vekst utenfor gyldig omraade");
	}
	Krev(Last({VILT,{}}).antall.empty(), "tomt kart");
	Krev(Last({VILT, std::vector<int>(1000000)}).antall.size() == 1000000, "maksimalt kart");
	for (int slag : {-1, int(std::size(SLAG))})
	{
		std::istringstream inn("1 " + std::to_string(slag) + " 0"); Bestand b;
		Krev(!Les(inn, b), "ugyldig slag med tomt kart");
	}
}

int main()
{
	Grenser();
	for (int slag = 0; slag < int(std::size(SLAG)); ++slag) Proev(slag);
	const Bestand foer{FISK, {1, 2}}; Bestand b = foer;
	for (const char* s : {"2 0 1 1", "1 -1 0", "1 999 0", "1 0 -1", "1 0 99999999", "1 0 1 -1", "1 0 1 999", "1 0 2 1"})
	{
		std::istringstream inn(s); Krev(!Les(inn, b) && b == foer, "godtok ugyldig lagring eller endret bestand");
	}
	std::cout << "Bestand OK\n";
}
