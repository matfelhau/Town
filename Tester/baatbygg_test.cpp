#include "../Source/Gardsspill/Kjerne/Baatbygg.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <set>
#include <sstream>

using namespace gard;
using namespace gard::baatbygg;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Båtbyggeri: %s\n", hva); std::exit(1); }
}

static void Byggeplass(int slag)
{
	const auto& b = BAATER[slag];
	for (int stopp = 0; stopp < b.ved; ++stopp)
	{
		Verft v; seilas::Flaate f;
		Krev(Start(v, slag) && !Start(v, slag) && !Klar(v), "nytt skrog");
		Krev(Bygg(v, 0, INT_MAX) == Brukt{} && Bygg(v, 1, -1) == Brukt{}, "mangler ved eller arbeid");
		const Brukt foer = Bygg(v, INT_MAX, (stopp + 1) * b.arbeidPerVed - 1);
		Krev(foer.ved == stopp && foer.ved == v.paaLand.ved, "ved før stans");
		Krev(Stopp(v) && !Stopp(v) && !Start(v, (slag + 1) % std::size(BAATER)), "byttet skrog");
		const Verft pause = v;
		Krev(Bygg(v, 20, INT_MAX) == Brukt{} && Sjosett(v, f, 1) == -1 && v == pause, "endring i pause");
		std::stringstream del; Skriv(del, v); Verft lest;
		Krev(Les(del, lest, f) && lest == pause && Start(v, slag) && Start(lest, slag), "fortsett etter lasting");
		const Brukt en = Bygg(v, 1, INT_MAX);
		Krev(en == Brukt{1, 1} && en == Bygg(lest, 1, 1), "siste arbeid på bordet");
		const Brukt rest = Bygg(v, INT_MAX, INT_MAX);
		Krev(rest == Bygg(lest, INT_MAX, INT_MAX) && lest == v && Klar(v), "ulik ferdig båt");
		Krev(foer.ved + en.ved + rest.ved == b.ved && foer.arbeid + en.arbeid + rest.arbeid == b.ved * b.arbeidPerVed, "sum ved og arbeid");
		Krev(Bygg(v, 1, INT_MAX) == Brukt{} && Sjosett(v, f, 7) > 0 && Sjosett(v, f, 7) == -1, "sjøsett bare én gang");
	}
}

static int Ny(Verft& v, seilas::Flaate& f, int slag, uint32_t fro)
{
	Krev(Start(v, slag) && Bygg(v, INT_MAX, INT_MAX).ved == BAATER[slag].ved, "ved for ny båt");
	const int nr = Sjosett(v, f, fro);
	Krev(nr > 0 && v.slag.at(nr) == slag && f.baater.count(nr), "feil båtnummer");
	return nr;
}

static void Navn()
{
	Verft v, lest; seilas::Flaate f, kopi; std::set<std::string> navn;
	for (int i = 0; i < 80; ++i)
	{
		const int slag = i % std::size(BAATER);
		const int nr = Ny(v, f, slag, 42);
		Krev(navn.insert(f.baater.at(nr).navn).second, "to båter med samme navn");
		if (i == 39)
		{
			std::stringstream del; f.Skriv(del); Skriv(del, v);
			Krev(kopi.Les(del) && Les(del, lest, kopi) && lest == v, "last båtlista");
		}
		if (i >= 40) Krev(nr == Ny(lest, kopi, slag, 42) && kopi.baater.at(nr).navn == f.baater.at(nr).navn, "annet navn etter lasting");
	}
	f.baater.erase(1); Morgen(v, f);
	Krev(!v.slag.count(1) && v.slag.size() == f.baater.size(), "forlist båt står igjen");
}

static void Tur(int slag)
{
	Verft v; seilas::Flaate f; const int nr = Ny(v, f, slag, 8); const auto& b = BAATER[slag];
	const auto reis = [&](int dag) { return f.LaUt(nr, seilas::Maal::Fiske, 0, 0, 100, 0, {{1, 50}, {2, 50}}, 99, 99, dag, seilas::Vaer::Stille); };
	int dag = 1;
	while (f.baater.at(nr).stand >= seilas::SKAL_UT)
	{
		const int foer = f.baater.at(nr).stand;
		Krev(reis(dag) > 0 && Lapp(v, f, nr, 1, INT_MAX) == Brukt{}, "avreise og lapping til sjøs");
		for (int d = 0; f.baater.at(nr).ute && d < 10; ++d)
		{
			++dag; f.Morgen(dag, seilas::Vaer::Stille, uint32_t(dag), {}); Morgen(v, f);
		}
		Krev(!f.baater.at(nr).ute && f.baater.at(nr).stand < foer, "tur uten slitasje");
	}
	Krev(reis(dag) < 0 && Lapp(v, f, nr, 1, b.arbeidPerLapp - 1) == Brukt{}, "må lappes før avreise");
	const int foer = f.baater.at(nr).stand;
	Krev(Lapp(v, f, nr, 1, INT_MAX) == Brukt{1, b.arbeidPerLapp} && f.baater.at(nr).stand == foer + b.lappPerVed, "første lapp");
	const auto resten = Lapp(v, f, nr, INT_MAX, INT_MAX);
	Krev(f.baater.at(nr).stand == 100 && 1 + resten.ved == (100 - foer + b.lappPerVed - 1) / b.lappPerVed, "ved til lapping");
	Krev(Lapp(v, f, nr, 1, INT_MAX) == Brukt{} && reis(dag) > 0, "avreise etter lapping");
}

static void Grenser()
{
	Verft v; seilas::Flaate f;
	Krev(!Stopp(v) && !Start(v,-1) && !Start(v,int(std::size(BAATER))), "ukjent skrog");
	Krev(Start(v,0) && Stopp(v) && Start(v,0), "stans i første rad");
	Krev(Bygg(v,-1,1) == Brukt{} && Bygg(v,1,0) == Brukt{} && v.paaLand.arbeid == 0, "uten ved eller arbeid");
	Bygg(v,1,1);
	Krev(Bygg(v,0,1) == Brukt{} && v.paaLand.arbeid == 1, "uten ved beholdes påbegynt bord");
	Bygg(v,INT_MAX,INT_MAX);
	const Verft klar = v;
	for (int nr : {0,INT_MAX})
	{
		f.neste = nr;
		Krev(Sjosett(v,f,0) == -1 && v == klar && f.baater.empty(), "ugyldig neste nummer");
	}
	f.neste = 1;
	const int nr = Sjosett(v,f,0);
	Krev(nr == 1, "første båtnummer");
	f.baater.at(nr).stand = 50;
	Krev(Lapp(v,f,nr,0,INT_MAX) == Brukt{} && Lapp(v,f,nr,1,0) == Brukt{} && Lapp(v,f,nr,-1,INT_MAX) == Brukt{} && Lapp(v,f,nr,1,-BAATER[0].arbeidPerLapp) == Brukt{}
		&& f.baater.at(nr).stand == 50, "negative materialer eller arbeid");
	for (const char* feil : {"1 0 0 -1 0 0","1 -1 0 0 0 -1","1 0 0 200 0 0"})
	{
		std::istringstream inn(feil); const Verft foer = v;
		Krev(!Les(inn,v,f) && v == foer, "ugyldig arbeid eller antall");
	}
	for (const char* gyldig : {"1 0 0 0 0 0","1 0 12 0 0 1 1 0"})
	{
		std::istringstream inn(gyldig); Krev(Les(inn,v,f), "tomt eller klart skrog");
	}
}

int main()
{
	Grenser();
	for (int i = 0; i < int(std::size(BAATER)); ++i) { Byggeplass(i); Tur(i); }
	Navn();
	Verft v; seilas::Flaate f; Ny(v, f, 0, 1); Ny(v, f, 0, 2); const Verft foer = v;
	for (const char* s : {"2 -1 0 0 0 0", "1 -1 1 0 0 0", "1 999 0 0 0 0", "1 0 -1 0 0 0", "1 0 1 99999 0 0",
		"1 0 99999 0 0 0", "1 -1 0 0 0 1 99 0", "1 -1 0 0 0 2 1 0 1 0", "1 -1 0 0 0 1 1 -1", "1 -1 0 0 0 1 1"})
	{
		std::istringstream i(s); Krev(!Les(i, v, f) && v == foer, "ødelagt lagring");
	}
	std::puts("Båtbyggeriet: ved, arbeid, stans, navn, turer, lapping og lagring OK.");
}
