#include "../Source/Gardsspill/Kjerne/Hjemkomst.h"
#include <algorithm>
#include <climits>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::hjemkomst;
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)

static bool Last(const Bok& b, Bok& kopi)
{
	std::stringstream s; Skriv(s, b); return Les(s, kopi) && kopi == b;
}

int main()
{
	const feide::Romling r{17, "Ida", "Bo", 5};
	const std::vector<By> byer{
		{1,false,true,true,true}, {2,true,true,false,true},
		{4,true,false,true,false}, {3,true,false,true,false}
	};
	Bok b, kopi;
	SJEKK(Last(b, kopi));
	SJEKK(!Registrer(b, {-1,"","",1}, 0) && !Registrer(b, {1,"","",INT_MAX}, 0));
	SJEKK(Morgen(b, 17, 500, byer) == Svar{} && b.empty());
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		b.clear(); Bok lik;
		SJEKK(Registrer(b, r, fro) && Registrer(lik, r, fro) && b == lik);
		SJEKK(!Registrer(b, r, fro + 1) && b == lik);
		const int dag = r.dag + (3 + int(fro % 4)) * person::AAR;
		SJEKK(Morgen(b, 17, dag - 1, byer) == Svar{} && b.at(17).by == INGEN);
		SJEKK(Last(b, kopi));
		auto motsatt = byer; std::reverse(motsatt.begin(), motsatt.end());
		const auto flytt = Morgen(b, 17, dag, byer);
		SJEKK(flytt.bosatt == 3 && flytt.sett == INGEN);
		SJEKK(Morgen(kopi, 17, dag, motsatt) == flytt && b == kopi);
		SJEKK(Last(b, kopi));
		const By besok{3,true,false,false,true};
		SJEKK(Morgen(b, 17, dag, {besok}) == Svar{} && b == kopi);
		for (auto* bok : {&b, &kopi})
		{
			SJEKK(Morgen(*bok, 17, dag + 1, {byer[1]}) == Svar{} && bok->at(17).by == 3);
			auto funnet = Morgen(*bok, 17, dag + 2, {besok});
			SJEKK(funnet.bosatt == INGEN && funnet.sett == 3);
		}
		SJEKK(b == kopi && Last(b, kopi));
		SJEKK(Morgen(kopi, 17, dag + 3, {besok}) == Svar{} && !Registrer(kopi, r, fro));
	}

	b.clear();
	SJEKK(Registrer(b, r, 0) && Registrer(b, {18,"Ida","Ned",5}, 1));
	const int dag = r.dag + 3 * person::AAR;
	SJEKK(Morgen(b, 17, dag, {{0,true,false,false,true}}) == Svar{});
	SJEKK(Morgen(b, 17, dag + 1, {}) == Svar{});
	SJEKK(Last(b, kopi));
	SJEKK(Morgen(b, 17, dag + 2, {byer[1], byer[1]}) == Svar{} && b == kopi);
	auto sett = Morgen(b, 17, dag + 2, {byer[1]});
	SJEKK(sett.bosatt == 2 && sett.sett == 2 && b.at(18).by == INGEN);
	SJEKK(Last(b, kopi));
	for (auto feil : {"2 0", "1 -1", "1 100001", "1 1 17 5 42 42 3 0", "1 1 17 5 41 40 3 0",
		"1 1 17 5 41 41 -1 1", "1 1 17 5 41 41 3 2", "1 1 17 5 41 41 3", "1 2 17 5 41 41 3 1 17 5 41 41 3 1"})
	{
		std::istringstream s(feil); SJEKK(!Les(s, kopi) && b == kopi);
	}
	std::cout << "Hjemkomst OK, 100 frø før og etter lasting\n";
}
