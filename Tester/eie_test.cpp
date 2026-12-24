#include "../Source/Gardsspill/Kjerne/Eie.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
using namespace gard::eie;

static void Krev(bool ok, const char* hva) { if (!ok) throw std::runtime_error(hva); }

static Hus Kopi(const Hus& h)
{
	std::stringstream fil; Skriv(fil, h);
	Hus ny; Krev(Les(fil, ny) && ny == h, "ulik etter lasting");
	return ny;
}

static void Grenser()
{
	Hus h{40, {}, 0};
	Krev(Flytt(h, {8,1,8,-1}, 2) && h == Hus{40,{1,8},2}, "flytting");
	Krev(!Flytt(h, {1,8}, 3) && h.siden == 2, "samme eiere");
	Krev(!Flytt(h, {}, 1) && EierAv(h, 1), "gammel flytting");
	Slekt s{1,{8,8},{2,3,2},{4,5},{6,7}};
	Krev(Dod(h, s, {2,3,4,5,6,7,8}, 4) && h == Hus{40,{8},4}, "partner som alt eier");
	Krev(!Dod(h, s, {2,3}, 5) && h.siden == 4, "arvet to ganger");
	for (auto arv : {Dod, Dro})
	{
		Hus a{42,{1,9},2}; s.partner = {1,-1,8};
		Krev(arv(a, s, {2,3,4,5,6,7,9}, 6) && a == Hus{42,{2,3,9},6}, "barna likt, medeier består");
		Hus b{43,{1},2}; arv(b, s, {4,5,6,7}, 6);
		Krev(b.eiere == std::vector<int>({4,5}), "foreldre før søsken");
		Hus c{44,{1},2}; arv(c, s, {6}, 6);
		Krev(c.eiere == std::vector<int>({6}), "bare gjenlevende søsken");
		Hus d{45,{1},2}; arv(d, s, {}, 6);
		Krev(Kopi(d) == Hus{45,{},6}, "ingen arvinger");
	}
	for (const char* feil : {"", "2 40 4 0", "1 -1 4 0", "1 40 -1 0", "1 40 4 -1", "1 40 4 2 8", "1 40 4 1 -1", "1 40 4 2 8 8", "1 40 4 2 8 2"})
	{
		std::istringstream fil(feil);
		Krev(!Les(fil, h) && h == Hus{40,{8},4}, "skadet lagring");
	}
}

// Ti søsken. Hver gang noen dør, skal alle som er igjen, eie sammen.
static std::string Ti(int fro, bool last)
{
	std::vector<int> alle={1,2,3,4,5,6,7,8,9,10}, tur=alle;
	std::set<int> her(alle.begin(), alle.end());
	std::mt19937 rng(fro);
	for (int i=9; i>0; --i) std::swap(tur[i], tur[rng()%(i+1)]);
	Hus h{10,{},0}; Flytt(h, alle, 1);
	std::ostringstream spor;
	int dag=1;
	for (int id : tur)
	{
		Slekt s; s.person=id; s.sosken=alle; std::erase(s.sosken,id);
		her.erase(id);
		Krev(Dod(h,s,her,++dag), "eier ble ikke fjernet");
		Krev(h.eiere == std::vector<int>(her.begin(),her.end()), "død, manglende eller dobbel eier");
		if (last && her.size()==5) h=Kopi(h);
		Skriv(spor,h);
	}
	Krev(h.eiere.empty(), "ikke felles etter ti dødsfall");
	return spor.str();
}

int main()
{
	int fro=1;
	try
	{
		Grenser();
		for (; fro<=1000; ++fro) Krev(Ti(fro,false)==Ti(fro,true), "ulik fortsettelse");
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
	std::cout << "1000 rekkefølger med ti dødsfall, samme svar etter lasting\n";
}
