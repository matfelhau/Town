#include "../Source/Gardsspill/Kjerne/Laerling.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::laerling;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::cerr << "Laerling, fro 105: " << hva << '\n'; std::exit(1); }
}

static void Valg()
{
	const Person elev{1, Fag::Bygg, 100}, m{2, Fag::Bygg, 9100}, n{3, Fag::Bygg, 9200};
	Laeretid l;
	Krev(l.Velg(elev, false, {{m}}) == -1, "bare unge voksne");
	Krev(l.Velg(elev, true, {{{1, Fag::Bygg, 9500}}, {{4, Fag::Bygg, 8999}}, {{5, Fag::Smi, 10000}, true, true}}) == -1, "seg selv, for lavt eller feil fag");
	Krev(Laeretid().Velg(elev, true, {{m}, {n}}) == 3, "flinkest");
	Krev(Laeretid().Velg(elev, true, {{m, true}, {n}}) == 2, "slekt");
	Krev(l.Velg(elev, true, {{m, false, true}, {n}}) == 2, "venn");
	Krev(l.Velg(elev, true, {{n}}) == 2, "behold avtale");
	Krev(l.Velg({4, Fag::Bygg}, true, {{m}}) == 2, "andre plass");
	Krev(l.Velg({5, Fag::Bygg}, true, {{m}}) == -1, "tredje plass");
	Krev(l.Velg({5, Fag::Bygg}, true, {{m, true, true}, {n}}) == 3, "neste ledige mester");
	Krev(l.Ov(elev, m, true, 10) > l.Ov(elev, m, false, 10) && l.Ov(elev, m, false, 10) == 10, "laerer fortere sammen");
	Krev(l.Ov(elev, n, true, 10) == 0 && l.Ov({1, Fag::Smi}, m, true, 10) == 0, "feil mester eller fag");
	Krev(l.Ov({1, Fag::Bygg, 9099}, m, true, INT_MAX) == 1 && l.Ov({1, Fag::Bygg, 9100}, m, false, 3) == 0, "aldri forbi");
	l.Borte(4);
	Krev(!l.Hos(4) && l.Velg({6, Fag::Bygg}, true, {{m}}) == 2, "elev drar");
	l.Borte(2);
	Krev(!l.Hos(1) && !l.Hos(6) && l.Hos(5) && !l.Ov(elev, m, true, 10), "mester dor");
	for (const char* s : {"2 0", "1 -1", "1 1 1 1 2", "1 1 1 2 0", "1 1 1 2 99", "1 1 1", "1 2 1 2 3 1 4 3", "1 3 1 2 3 4 2 3 5 2 3"})
	{
		std::istringstream i(s); auto kopi = l;
		Krev(!Les(i, kopi) && kopi == l, "ugyldig lagring");
	}
}

static std::string Spill(unsigned fro, bool last, bool snu)
{
	Laeretid l;
	const Person m{8, Fag::Smi, 9300}, n{9, Fag::Smi, 9300};
	std::vector<Kandidat> folk = {{m}, {n}};
	if (snu) std::reverse(folk.begin(), folk.end());
	Person e{7, Fag::Smi, 8900};
	Krev(l.Velg(e, true, folk) == 8, "lik poengsum");
	std::ostringstream s;
	for (int dag = 1; dag <= 40; ++dag)
	{
		fro = fro * 1664525u + 1013904223u;
		e.ferdighet += l.Ov(e, m, fro % 2 == 0, 10);
		s << e.ferdighet << ' ';
		Krev(e.ferdighet <= m.ferdighet, "tak etter ovelse");
		if (last && dag == 20)
		{
			std::stringstream lagret; Skriv(lagret, l); l = {};
			Krev(Les(lagret, l) && l.Hos(7) && l.Hos(7)->mester == 8, "les avtale");
		}
	}
	Krev(e.ferdighet == m.ferdighet, "naadde mesteren");
	Skriv(s, l); return s.str();
}

static void Fullt()
{
	// Fyll nøyaktig opp via lagring. Det skal fortsatt være lov å lese alle avtalene.
	std::ostringstream data; data << "1 100000";
	for (int id = 0; id < 100000; ++id) data << ' ' << id << ' ' << 100000 + id << " 1";
	std::istringstream inn(data.str()); Laeretid l;
	Krev(Les(inn, l) && l.Hos(99999), "siste tillatte avtale");
	Krev(l.Velg({200000,Fag::Bygg}, true, {{{200001,Fag::Bygg,9500}}}) == -1, "full laeretid");
}

static void Grenser()
{
	constexpr Fag f = Fag::Bygg;
	const Person e{0, f, 0}, m{1, f, gard::person::MESTER}, topp{2, f, gard::person::TAK};
	const auto nei = [](Person elev, Person kandidat) {
		Laeretid l; Krev(l.Velg(elev, true, {{kandidat}}) == -1 && !l.Hos(elev.id), "ugyldig avtale");
	};
	nei({-1, f}, m); nei({3, f, -1}, m); nei(e, {-1, f, 9000});
	nei(e, {2, f, 8999}); nei(e, {2, f, 10001});
	nei({3, f, 9000}, m); nei({3, f, 9001}, m);
	for (Fag fag : {Fag::Ingen, Fag::Antall}) nei({3, fag}, {4, fag, 9000});
	Laeretid l;
	Krev(l.Velg(e, true, {{m}}) == 1, "mester ved grensen");
	Krev(l.Velg({3,f}, true, {{topp}}) == 2 && l.Velg({4,f}, true, {{m}}) == 1, "to mestere har hver sine plasser");
	Krev(l.Velg({5,f}, true, {{m}}) == -1 && l.Velg({5,f}, true, {{topp}}) == 2, "begge fulle");
	std::stringstream fil; Skriv(fil, l); Laeretid ny;
	Krev(Les(fil, ny) && l == ny, "to elever per mester etter lasting");
	Krev(l.Ov(e, m, true, 1) == 2 && l.Ov(e, m, true, 3) == 5, "rund opp");
	Krev(l.Ov({3,f}, topp, true, 2) == 3 && l.Ov({3,f}, {2,f,10001}, true, 2) == 0, "mesterens tak");
	Krev(!l.Ov({0,f,-1}, m, true, 1) && !l.Ov(e, {1,Fag::Smi,9000}, true, 1), "ugyldig ovelse");
	Krev(!l.Ov(e, m, true, -1) && !l.Ov(e, m, false, 0) && !l.Ov({0,f,9001}, m, true, 2), "ingen negativ vekst");
	l.Borte(1);
	Krev(l.Velg({4,f}, true, {{{0,f,9000}}}) == 0 && l.Hos(4) && l.Hos(4)->mester == 0, "null er gyldig id");
	std::stringstream s; Skriv(s, l); Krev(Les(s, ny) && l == ny, "mester med id null");
	for (const char* tekst : {"1 -1","1 100001","1 1 -1 2 1","1 1 2 -1 1","1 1 1 2 15","1 1 1 1 1"})
	{
		std::istringstream inn(tekst); Krev(!Les(inn, ny) && l == ny, "ugyldig lagring ved grensen");
	}
	std::istringstream tom("1 0"); Krev(Les(tom, ny) && ny == Laeretid{}, "tom laeretid");
	// Ulik ferdighet, samme vekt med slektskap. Ved ett poeng ekstra vinner den flinkeste.
	for (int tillegg : {-1, 0, 1})
	{
		std::vector<Kandidat> k{{m, true}, {{3, f, 9250 + tillegg}}};
		for (int i = 0; i < 2; ++i)
		{
			Krev(Laeretid().Velg(e, true, k) == (tillegg > 0 ? 3 : 1), "lik vekt og motsatt rekkefolge");
			std::reverse(k.begin(), k.end());
		}
	}
}

int main()
{
	Grenser();
	Valg();
	Fullt();
	const auto svar = Spill(105, false, false);
	Krev(Spill(105, true, false) == svar && Spill(105, false, true) == svar, "samme fortsettelse og uavhengig av rekkefolge");
	std::cout << "Laerling OK, fro 105\n";
}
