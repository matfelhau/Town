#include "../Source/Gardsspill/Kjerne/Kausjon.h"
#include <climits>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::kausjon;
constexpr gjeld::Krav K{1, 2, VED};
constexpr auto VENN = person::Forhold::Venn;
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)

static Bok Start()
{
	Bok b;
	for (int id : {1, 2, 3, 4}) b.laan.hus[id] = {};
	b.laan.hus[1].varer[VED] = 10;
	b.laan.hus[3].varer[VED] = 5;
	return b;
}
static std::string Lagret(const Bok& b)
{
	std::ostringstream o; Skriv(o, b); return o.str();
}
static long long Ved(const Bok& b)
{
	long long n = 0;
	for (auto& [id, hus] : b.laan.hus) n += hus.varer[VED];
	return n;
}

int main()
{
	// Null er et gyldig husnummer og første dag kan allerede låneren ha rømt.
	Bok null = Start();
	null.laan.hus[0].varer[VED] = 2;
	SJEKK(Laan(null, K, 1, 1, 0, person::Forhold::NaerVenn) == 1);
	SJEKK(!Forfall(null, K, 0, false, true).fraVenn);
	SJEKK(Forfall(null, K, 1, false, true).fraVenn == 1 && null.lofter.empty());
	SJEKK(Ved(null) == 17);
	std::istringstream tom(Lagret(null));
	Bok kopiNull;
	SJEKK(Les(tom, kopiNull) && kopiNull == null);

	Bok to = Start();
	to.laan.hus[4].varer[VED] = 2;
	SJEKK(Laan(to, K, 4, 1, 3, VENN) == 4);
	SJEKK(Laan(to, {1, 3, VED}, 1, 1, 4, VENN) == 1);
	SJEKK(to.lofter.size() == 2 && Ved(to) == 17);
	SJEKK(!Forfall(to, {2, 1, VED}, 2, false, true).fraVenn);

	Bok b = Start();
	for (int venn : {-1, 1, 2, 4, 5}) SJEKK(!Laan(b, K, 1, 1, venn, VENN));
	SJEKK(!Laan(b, K, 4, 1, 3, person::Forhold::Bekjent));
	SJEKK(!Laan(b, K, 5, 1, 3, VENN));
	SJEKK(!Laan(b, {1, 2, VARER}, 1, 1, 3, VENN));
	SJEKK(b == Start());
	SJEKK(Laan(b, K, 4, 1, 3, VENN) == 4);
	SJEKK(!Laan(b, {1, 4, VED}, 1, 1, 3, VENN));
	SJEKK(b.laan.hus.at(3).varer[VED] == 5 && Ved(b) == 15);
	SJEKK(Betal(b, K, 4) == 4 && b == Start());
	SJEKK(Laan(b, K, 4, 1, 3, VENN) && Arbeid(b, K, 4) == 4 && b.lofter.empty() && Ved(b) == 15);

	b = Start();
	SJEKK(Laan(b, K, 4, 1, 3, VENN));
	b.laan.hus.at(2).varer[VED] = 2; // to brukt
	SJEKK(!Forfall(b, K, 6, false, false).fraLaaner.betalt);
	auto r = Forfall(b, K, 7, true, false);
	SJEKK(r.fraLaaner.utsatt && r.fraLaaner.betalt == 2 && !r.fraVenn);
	SJEKK(!Forfall(b, K, 9, false, false).fraVenn);
	r = Forfall(b, K, 10, true, false);
	SJEKK(r.fraLaaner.mistetTillit && r.venn == 3 && r.fraVenn == 2);
	SJEKK(b.laan.hus.at(1).varer[VED] == 10 && b.laan.hus.at(3).varer[VED] == 3 && Ved(b) == 13);
	SJEKK(b.lofter.empty() && b.laan.krav.empty() && Forfall(b, K, 11, false, true) == Oppgjor{});

	for (unsigned fro = 1; fro <= 20; ++fro)
	{
		b = Start();
		SJEKK(Laan(b, K, 4, 1, 3, person::Forhold::NaerVenn));
		int ledig = fro % 4;
		b.laan.hus.at(1).varer[VED] = INT_MAX - ledig;
		long long sum = Ved(b);
		r = Forfall(b, K, 2, true, true);
		SJEKK(r.fraLaaner.mistetTillit && r.fraVenn == ledig && Ved(b) == sum && b.laan.krav.at(K).rest == 4 - ledig);
		Bok lest;
		std::istringstream i(Lagret(b));
		SJEKK(Les(i, lest) && b == lest);
		for (auto* p : {&b, &lest})
		{
			p->laan.hus.at(1).varer[VED] -= 4;
			r = Forfall(*p, K, 8, false, false);
			SJEKK(!r.fraLaaner.mistetTillit && !r.fraLaaner.betalt && r.fraVenn == 4 - ledig);
			SJEKK(Ved(*p) == sum - 4 && p->laan.hus.at(2).varer[VED] == 4 && p->lofter.empty());
		}
		SJEKK(Lagret(lest) == Lagret(b));
	}
	b = Start();
	SJEKK(Laan(b, K, 4, 1, 3, VENN));
	Bok gammel = b;
	SJEKK(gjeld::Dodsbo(b.laan, 3) && !Forfall(b, K, 2, false, true).fraVenn);
	b = gammel;
	b.laan.hus.at(2).varer[VED] = 0;
	SJEKK(gjeld::Dodsbo(b.laan, 2) && Forfall(b, K, 2, false, false).fraLaaner.slettet == 4 && b.lofter.empty());

	std::ostringstream o; o << "1 "; gjeld::Skriv(o, gammel.laan);
	Bok mal = Start();
	for (auto hale : {"1 1 2 0 3", "1 1 2 0 2 0", "1 1 2 0 3 1", "1 1 4 0 3 0", "-1", "2"})
	{
		std::istringstream i(o.str() + hale);
		SJEKK(!Les(i, mal) && mal == Start());
	}
	std::cout << "Kausjon OK, 20 oppgjør etter lasting\n";
}
