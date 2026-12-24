#include "../Source/Gardsspill/Kjerne/Innflytelse.h"
#include <climits>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard::innflytelse;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok && ++feil <= 10) std::cerr << "Frø " << fro << ": " << hva << "\n";
}

static void Opptjening()
{
	Konto k;
	for (int n = 0; n <= 6; ++n)
	{
		Dag d{6, n, 0, 0, n + 1};
		Krev(Morgen(k, d) == n / 2, "opptjening ved hver tredel");
		const Konto etter = k;
		Krev(Morgen(k, d) == 0 && k == etter, "samme morgen to ganger");
	}
	Krev(Morgen(k, {6,6,1,0,8}) == 0 && k.dag == 8, "sult");
	Krev(Morgen(k, {6,6,0,0,8}) == 0, "sult teller selv om noen spiser senere");
	Krev(Morgen(k, {6,6,0,1,9}) == 0, "dødsfall");
	Krev(Morgen(k, {0,0,0,0,10}) == 0, "ingen voksne");
	k = {29,10};
	Krev(Morgen(k, {6,6,0,0,11}) == 1 && k.poeng == 30, "tak");
	Krev(Morgen(k, {6,6,0,0,12}) == 0 && k.dag == 12, "full konto");
	Gi(k, Sak::Fred, 3, 0);
	Krev(Morgen(k, {6,6,0,0,12}) == 0 && Morgen(k, {6,6,0,0,1}) == 0 && k.poeng == 27, "ingen etterbetaling");
}

static void Tegn()
{
	for (int s = -1; s <= int(Sak::Antall); ++s)
		for (int n = 0; n <= TAK; ++n) for (int styrke = -1; styrke <= 4; ++styrke)
		{
			const Sak sak = Sak(s);
			const bool lov = s >= 0 && sak < Sak::Antall && styrke >= 1 && styrke <= 3;
			Krev(Pris(sak, styrke) == (lov ? styrke : 0), "pris per tegn");
			Konto k{n,5};
			const bool kan = lov && n >= styrke;
			Krev(Kan(k, sak, styrke) == kan, "kan gi tegn");
			const int vekt = Gi(k, sak, styrke, 0);
			Krev((vekt > 0) == kan && k == Konto{kan ? n - styrke : n,5}, "trekk ved tegn, også om folk sier nei");
		}
	for (int s = 0; s < int(Sak::Antall); ++s)
	{
		for (int nylig : {0,1,4,10,INT_MAX})
		{
			int forrige = 0;
			for (int styrke = 1; styrke <= 3; ++styrke)
			{
				Konto k{30,1}, ny = k;
				const int vekt = Gi(k, Sak(s), styrke, nylig);
				Krev(vekt > forrige && vekt < 50, "sterkere tegn teller mer, men aldri halvparten av hundre");
				if (nylig) Krev(vekt < Gi(ny, Sak(s), styrke, 0) && k == ny, "gjentatte tegn teller mindre til samme pris");
				forrige = vekt;
			}
		}
	}
	Konto k{10,1};
	Krev(!Kan(k, Sak::Krig, 1, -1) && !Gi(k, Sak::Krig, 1, -1) && k.poeng == 10, "negativt antall tegn");
}

static std::string Runde(int fro, bool last)
{
	std::mt19937 rng(fro); Konto k;
	std::ostringstream spor;
	for (int dag = 1; dag <= 120; ++dag)
	{
		Dag d{10, int(rng()%11), int(rng()%7 == 0), int(rng()%21 == 0), dag};
		const int inn = Morgen(k, d);
		Krev(inn >= 0 && inn <= 3 && (!d.sultne || !inn), "dagspoeng", fro);
		if (last && dag == 60)
		{
			std::stringstream fil; Skriv(fil, k);
			Konto ny;
			Krev(Les(fil, ny) && ny == k, "lagring", fro);
			k = ny;
		}
		const Sak sak = Sak(rng()%int(Sak::Antall)); const int styrke = 1 + int(rng()%3), nylig = int(rng()%8);
		spor << inn << ':' << Gi(k, sak, styrke, nylig) << ':';
		Krev(!Morgen(k, d) && k.poeng >= 0 && k.poeng <= 30, "saldo etter tegn", fro);
		Skriv(spor, k);
	}
	return spor.str();
}

int main()
{
	Opptjening(); Tegn();
	for (int fro = 1; fro <= 100; ++fro)
	{
		const auto svar = Runde(fro, false);
		Krev(svar == Runde(fro, false) && svar == Runde(fro, true), "ulik utvikling", fro);
	}
	for (const char* tekst : {"", "2 1 1", "1 2", "1 -1 0", "1 31 2", "1 3 -1", "1 999999999999 1"})
	{
		std::istringstream fil(tekst); Konto k{5,6};
		Krev(!Les(fil, k) && k == Konto{5,6}, "ugyldig lagring endret konto");
	}
	std::cout << "Innflytelse, frø 1–100: " << feil << " feil\n";
	return feil ? 1 : 0;
}
