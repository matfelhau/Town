#include "../Source/Gardsspill/Kjerne/Brev.h"
#include <climits>
#include <iostream>
#include <sstream>

using namespace gard::brev;
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)

static bool Last(const Brev& b, Brev& kopi)
{
	std::stringstream s; Skriv(s, b);
	return Les(s, kopi) && b == kopi;
}

int main()
{
	constexpr Reise hjem{true, true, false, false, false};
	constexpr Leser nabo{3, true, true, false, false};
	Brev b, kopi;
	SJEKK(Last(b, kopi) && Aapne(b, 10, nabo) == Hendelse{});
	SJEKK(!Send(b, 1, 2, 1, {false, true, false, false, false}, 0));
	SJEKK(!Send(b, 1, 2, 1, {true, false, false, false, true}, 0));
	SJEKK(!Send(b, 1, 1, 1, hjem, 0) && !Send(b, 1, 2, INT_MAX, hjem, 0) && b == Brev{});

	struct Tilfelle { Reise reise; Leser leser; Nytt nytt; Hendelse svar; };
	constexpr Reise tap{true, true, true, true, false}, skjult{true, false, true, false, true};
	constexpr Tilfelle alle[] = {
		{hjem, {2, true, true, false, false}, Nytt::Savn, {Valg::LesHoyt}},
		{tap, {2, true, true, false, false}, Nytt::Tap, {Valg::Gjem}},
		{tap, {2, true, false, false, false}, Nytt::Tap, {Valg::LesHoyt}},
		{hjem, {2, false, false, false, false}, Nytt::Savn, {Valg::Behold}},
		{skjult, {2, true, false, false, false}, Nytt::IBehold, {Valg::Behold}},
		{hjem, nabo, Nytt::Savn, {Valg::SiFra, 2}},
		{skjult, nabo, Nytt::IBehold, {Valg::Brenn}},
		{skjult, {3, true, true, true, false}, Nytt::IBehold, {Valg::Svar, 1}},
		{skjult, {3, false, true, true, true}, Nytt::IBehold, {Valg::SiFra, 2}},
		{skjult, {3, true, false, false, false}, Nytt::IBehold, {Valg::SiFra, 2}}
	};
	int antall = 0;
	for (unsigned fro = 0; fro < 30; ++fro) for (const auto& t : alle)
	{
		Brev a, lik;
		SJEKK(Send(a, 1, 2, 4, t.reise, fro) && a.nytt == t.nytt && a.framme == 5 + int(fro % 3));
		SJEKK(Send(lik, 1, 2, 4, t.reise, fro) && a == lik && !Send(a, 1, 3, 4, hjem, fro));
		SJEKK(Aapne(a, a.framme - 1, t.leser) == Hendelse{} && a == lik);
		SJEKK(Aapne(a, a.framme, {1, false, false, false, false}) == Hendelse{} && a == lik);
		SJEKK(Last(a, kopi));
		SJEKK(Aapne(a, a.framme, t.leser) == t.svar && a.lestAv == t.leser.id && a.valg == t.svar.valg);
		SJEKK(Aapne(kopi, kopi.framme, t.leser) == t.svar && kopi == a);
		SJEKK(Last(a, b) && Aapne(b, b.framme + 1, nabo) == Hendelse{} && b == a);
		++antall;
	}
	for (auto feil : {"2 1 2 4 5 -1 0 0 0", "1 1 1 4 5 -1 0 0 0", "1 1 2 4 8 -1 0 0 0", "1 1 2 4 5 2 1 1 1",
		"1 1 2 4 5 2 0 0 3", "1 1 2 4 5 3 0 0 5", "1 1 2 4 5 1 2 1 6", "1 1 2 4 5 2 3 0 2", "1 1 2 4 5"})
	{
		auto foer = b;
		std::istringstream s(feil);
		SJEKK(!Les(s, b) && b == foer);
	}
	std::cout << antall << " brev, likt før og etter lasting\n";
}
