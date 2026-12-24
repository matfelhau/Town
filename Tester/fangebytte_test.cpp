#include "../Source/Gardsspill/Kjerne/Fangebytte.h"
#include <iostream>
#include <sstream>

using namespace gard::fangebytte;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)

static int Grenser()
{
	Register r, kopi;
	std::stringstream tom; Skriv(tom, r);
	PROV(Les(tom, kopi) && kopi.empty());
	PROV(!Fanget(r, {1, -1}, 2, 0));
	for (int i = 0; i < MAKS; ++i) PROV(Fanget(r, {1, i}, 2, 0));
	PROV(!Fanget(r, {1, MAKS}, 2, 0) && r.size() == MAKS);
	std::stringstream fil; Skriv(fil, r);
	PROV(Les(fil, kopi) && kopi == r);
	auto& s = r.at({1, 0});
	const auto krav = s.krav;
	PROV(Betal(s, s.vare, krav) == Betaling{s.vare, krav});
	PROV(s.sted == Sted::Hjemme);
	for (int n : {1, 2})
	{
		auto sak = kopi.at({1, 0});
		sak.krav = n;
		PROV(Forhandle(sak, 0) == (n == 2));
		PROV(sak.krav == 1 && sak.svart == (n == 2));
	}
	return 0;
}

int main()
{
	PROV(Grenser() == 0);
	const Hvem a{1, 8}, b{2, 8}, c{3, 9};
	for (int fro = 0; fro < SLAG * PROSENT; ++fro)
	{
		Register r, lik;
		PROV(Fanget(r, a, b.fro, fro) && Fanget(lik, a, b.fro, fro) && r == lik);
		PROV(!Fanget(r, a, c.fro, fro) && !Fanget(r, b, b.fro, fro) && r == lik);
		auto& s = r.at(a);
		int vare = fro % SLAG, krav = KRAV[vare].antall;
		PROV(s.krav == krav && s.vare == vare);
		PROV(Forhandle(s, fro) == (fro % PROSENT < GODTAR));
		Forhandle(lik.at(a), fro);
		PROV(r == lik && !Forhandle(s, 0));
		if (fro % PROSENT < GODTAR) krav -= krav / AVSLAG ? krav / AVSLAG : 1;
		PROV(s.krav == krav);
		PROV(Betal(s, vare, krav - 1) == Betaling{} && Betal(s, (vare + 1) % SLAG, krav) == Betaling{} && r == lik);
		int hjemme = 100, hos = 10;
		auto betalt = Betal(s, vare, hjemme);
		PROV(betalt == Betaling{vare, krav});
		hjemme -= betalt.antall; hos += betalt.antall;
		PROV(100 - hjemme == hos - 10 && hos - 10 == krav);
		PROV(s.sted == Sted::Hjemme && !s.krav && Betal(s, vare, hjemme) == Betaling{} && !Flukt(s, fro));

		Register vei = lik;
		auto& f = vei.at(a);
		PROV(Flukt(f, fro) && Flukt(lik.at(a), fro) && vei == lik);
		PROV(f.dager >= MIN_REISE && f.dager <= MAKS_REISE && !f.krav && !Flukt(f, fro));
		PROV(Morgen(f) == Ankomst{} && f.sted == Sted::Underveis);
		PROV(!Fanget(vei, a, c.fro, fro) && Betal(f, vare, 100) == Betaling{});
		std::stringstream fil;
		Skriv(fil, vei);
		Register lest;
		PROV(Les(fil, lest) && lest == vei);
		for (int igjen = f.dager; igjen > 0; --igjen)
		{
			auto ut = Morgen(f);
			PROV(ut == Morgen(lest.at(a)) && lest == vei);
			PROV(ut == (igjen == 1 ? Ankomst{true, true, true} : Ankomst{}));
			PROV(f.sted == (igjen == 1 ? Sted::Hjemme : Sted::Underveis));
		}
		PROV(Morgen(f) == Ankomst{});
	}

	Register r;
	PROV(Fanget(r, a, b.fro, 0) && Fanget(r, b, a.fro, 1) && Fanget(r, c, a.fro, 2));
	Nekt(r.at(a));
	PROV(!Forhandle(r.at(a), 0) && Betal(r.at(a), 0, 100) == Betaling{});
	Register forrige = r;
	PROV(!Bytt(r, a, a, true, true) && !Bytt(r, a, c, true, true));
	PROV(!Bytt(r, a, b, true, false) && !Bytt(r, a, b, false, true) && r == forrige);
	PROV(Bytt(r, a, b, true, true) && !Bytt(r, a, b, true, true));
	PROV(r.at(a).sted == Sted::Hjemme && r.at(b).sted == Sted::Hjemme && r.at(c) == forrige.at(c));

	auto& s = forrige.at(b);
	PROV(!VilBli(s, LANG_TID - 1, 100) && !VilBli(s, LANG_TID, 0));
	PROV(VilBli(s, LANG_TID, gard::krigsfolk::TRIVES) && s.sted == Sted::BleIgjen);
	PROV(!Bytt(forrige, a, b, true, true) && forrige.at(a).sted == Sted::Fanget);
	PROV(!Flukt(s, 0) && Betal(s, 1, 100) == Betaling{});
	std::stringstream fil;
	Skriv(fil, forrige);
	PROV(Les(fil, r) && r == forrige);
	for (auto tekst : {"99 0", "1 1 1 8", "1 2 1 8 2 0 0 1 0 0 1 8 3 0 0 1 0 0"})
	{
		std::istringstream feil(tekst);
		PROV(!Les(feil, r) && r == forrige);
	}
	std::istringstream grenser("1 2 1 8 2 1 99 80 -1 0 2 8 1 0 -1 1000 42 0");
	PROV(Les(grenser, r) && r.at(a).dager == 1 && !r.at(a).krav && r.at(a).vare == SLAG - 1);
	PROV(r.at(b).vare == 0 && r.at(b).krav == KRAV[0].antall && !r.at(b).dager);
	std::cout << "OK: " << SLAG * PROSENT << " frø, betaling, flukt, bytte, eget valg og lagring.\n";
}
