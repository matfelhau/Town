#include "../Source/Gardsspill/Kjerne/Husdyr.h"
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
using namespace gard::husdyr;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok && ++feil <= 10) std::cerr << "Frø " << fro << " " << hva << "\n";
}

static Flokk Last(const Flokk& f, int fro = 1)
{
	std::stringstream fil; Skriv(fil, f); Flokk kopi;
	Krev(Les(fil, kopi) && f == kopi, "ulik etter lasting", fro);
	return kopi;
}

static void Livslop(Art art)
{
	const auto& a = Krav(art);
	Flokk f;
	Krev(!Nytt(f,art,a.plass-1) && Nytt(f,art,a.plass,"Little Star") == 1, "plass ved kjøp");
	for (int dag = 1; dag < a.voksen; ++dag)
	{
		if (f.dyr.empty()) { Krev(false, "dyret forsvant før tiden"); return; }
		f.dyr.at(0).stelt = true; const auto u = Morgen(f,a.forbruk,a.plass,1);
		Krev(!u.egg && !u.ull && u.fodte.empty(), "ungen produserte");
	}
	Flokk g = Last(f), sult = f; f.dyr.at(0).stelt = true;
	const auto god = Morgen(f,a.forbruk,a.plass,1), vanlig = Morgen(g,a.forbruk,a.plass,1);
	Krev(art == Art::Hone ? god.egg > vanlig.egg && vanlig.egg > 0 && !god.ull :
		god.ull > vanlig.ull && vanlig.ull > 0 && !god.egg, "stell eller feil vare");
	Krev(god.brukt == a.forbruk && vanlig.brukt == god.brukt && !f.dyr.at(0).stelt, "stell eller fôr telt feil");
	sult.dyr.at(0).stelt = true;
	const auto tom = Morgen(sult,a.forbruk-1,50,1);
	Krev(!tom.brukt && !tom.egg && !tom.ull && tom.fodte.empty(), "produksjon uten hel porsjon");
	for (int dag = 1; dag <= FRISK; ++dag)
	{
		const auto u = Morgen(f,a.forbruk,a.plass,1);
		if (dag < FRISK) Krev(u.dode.empty(), "død før varselet");
		if (dag == FRISK-1 || dag == FRISK-2) Krev(u.varsel == std::vector<int>{1}, "mangler to dagers varsel");
		if (dag == FRISK) Krev(f.dyr.empty() && u.dode.size() == 1 && u.dode.front().navn == "Little Star", "glemt dyr");
		f = Last(f);
	}
	if (!f.dyr.empty()) return; // feilen ved dødsfallet er meldt. Testen under krever tom innhegning
	Krev(Nytt(f,art,a.plass) == 2, "id brukt på nytt");
	for (int dag = 1; dag <= a.levealder; ++dag)
	{
		if (f.dyr.empty()) { Krev(false, "dyret forsvant før tiden"); return; }
		f.dyr.at(0).stelt = true; const auto u = Morgen(f,a.forbruk,a.plass,1);
		Krev(u.fodte.empty() && u.dode.size() == size_t(dag==a.levealder), "alder eller full innhegning");
		if (dag == a.levealder-1 || dag == a.levealder-2) Krev(u.varsel == std::vector<int>{2}, "alder uten varsel");
	}
}

static void Mange()
{
	int unger[2] = {};
	for (int fro = 1; fro <= 50; ++fro)
	{
		std::mt19937 rng(fro); Flokk f; std::map<int,int> varslet; std::set<int> id;
		const int plass = 6 + fro%15;
		for (Art art : {Art::Hone, Art::Sau}) { id.insert(Nytt(f,art,plass)); f.dyr.back().alder = Krav(art).voksen; }
		for (int dag = 1; dag <= 100; ++dag)
		{
			for (Dyr& d : f.dyr) d.stelt = dag < 30 || rng()%5 != 0;
			const int mat = dag < 30 ? plass : int(rng()%(plass+1));
			const uint32_t slump = rng(); auto kopi = Last(f,fro);
			const auto u = Morgen(f,mat,plass,slump);
			Krev(Morgen(kopi,mat,plass,slump) == u && kopi == f, "ulik fortsettelse", fro);
			Krev(Plass(f) <= plass && u.brukt <= mat, "for mye plass eller fôr", fro);
			if (!mat) Krev(!u.egg && !u.ull && u.fodte.empty(), "unge eller varer uten mat", fro);
			int spist = 0;
			for (const Dyr& d : u.dode)
			{
				Krev(id.erase(d.id) == 1 && varslet[d.id] >= 2, "død uten varsel", fro);
				if (d.mett) spist += Krav(d.art).forbruk;
			}
			for (const Dyr& d : u.fodte)
			{
				Krev(id.insert(d.id).second && !d.navn.empty() && !d.alder && !d.mett, "ugyldig unge", fro);
				++unger[int(d.art)];
			}
			Krev(id.size() == f.dyr.size(), "feil flokkstørrelse", fro);
			std::map<int,int> nye;
			for (int nr : u.varsel) nye[nr] = varslet[nr]+1;
			varslet = nye;
			for (const Dyr& d : f.dyr) if (d.mett) spist += Krav(d.art).forbruk;
			Krev(spist == u.brukt, "fôrregnskap", fro);
		}
	}
	Krev(unger[0] > 0 && unger[1] > 0, "begge artene skal få unger");
}

int main()
{
	Livslop(Art::Hone); Livslop(Art::Sau); Mange();
	Flokk f; Nytt(f, Art::Sau, 3);
	for (const char* s : {"", "2 1 0", "1 -1 0", "1 3 -1", "1 3 10001", "1 3 1 2 2 0 0 4 0 0 1 A",
		"1 3 1 2 1 0 0 5 0 0 1 A", "1 3 1 2 1 0 0 4 0 3 1 A", "1 3 1 2 1 0 0 4 0 0 2 A",
		"1 3 2 2 1 0 0 4 0 0 1 A 2 1 0 0 4 0 0 1 B"})
	{
		auto foer = f; std::istringstream fil(s); Krev(!Les(fil,f) && foer == f, "ugyldig lagring endret flokken");
	}
	std::cout << "Husdyr: " << feil << " feil\n";
	return feil ? 1 : 0;
}
