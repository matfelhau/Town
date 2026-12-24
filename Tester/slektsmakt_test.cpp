#include "../Source/Gardsspill/Kjerne/Slektsmakt.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace gard::slektsmakt;
static void Krev(bool ok, const char* hva) { if (!ok) { std::cerr << hva << '\n'; std::exit(1); } }
static void Sjekk(const Slekter& s)
{
	const auto r = Regn(s); int sum = 0, sist = SUM; Slekter igjen = s;
	for (const Plass& p : r)
	{
		Krev(igjen.at(p.id).folk > 0, "utdødd slekt"); igjen.erase(p.id);
		Krev(p.andel <= sist && p.andel >= (r.size() <= SUM ? 1 : 0), "feil rangering eller tom andel");
		Krev(r.size() == 1 || p.andel <= TAK, "mer enn halvparten");
		const auto& g = p.grunner;
		Krev(g[0].tekst[0] && g[1].tekst[0] && std::abs(g[0].poeng) >= std::abs(g[1].poeng), "mangler grunner");
		sum += p.andel; sist = p.andel;
	}
	for (const auto& [id, slekt] : igjen) Krev(!slekt.folk, "glemte levende slekt");
	Krev(sum == (r.empty() ? 0 : SUM), "feil sum");
}
static std::string Rang(const Slekter& s)
{
	std::ostringstream ut;
	for (const auto& p : Regn(s))
	{
		ut << p.id << ' ' << p.andel << ' ';
		for (const Grunn& g : p.grunner) ut << g.tekst << ' ' << g.poeng << ' ';
	}
	return ut.str();
}
static void Grenser()
{
	// Med én hundredel til hver er 9997 igjen. Vektene 11 og 9 har begge rest 13 av 26.
	const auto rest = Regn({{0, {3}}, {1, {4, 0, 1}}, {2, {5, 0, 1}}});
	Krev(rest.size() == 3 && rest[0].id == 2 && rest[0].andel == 4231 && rest[1].id == 1 && rest[1].andel == 3461
		&& rest[2].id == 0 && rest[2].andel == 2308, "størst vekt først ved lik rest");
	// Vektene 4, 5 og 6 gir rester 13, 5 og 12 av 15. Den minste får den første hundredelen.
	const auto ulik = Regn({{0, {2}}, {1, {2, 0, 1}}, {2, {3}}});
	Krev(ulik.size() == 3 && ulik[0].andel == 4000 && ulik[1].andel == 3333 && ulik[2].andel == 2667, "størst rest før vekt");
	// Etter avrunding deler de to letteste plass, og vekten avgjør selv om den minste hadde størst rest.
	const auto jevn = Regn({{0, {5000, 0, 1}}, {1, {5001}}, {2, {5002}}});
	Krev(jevn.size() == 3 && jevn[0].andel == 3334 && jevn[1].andel == 3333 && jevn[2].andel == 3333
		&& jevn[1].id == 1 && jevn[2].id == 0, "ny rangering etter avrunding");
	// Vektene 4999, 2499 og 2499 treffer taket helt uten avrunding.
	for (int vekt : {4999, 5000})
	{
		const auto r = Regn({{8, {1, 0, vekt - 2}}, {2, {1, 0, 2497}}, {5, {1, 0, 2497}}});
		Krev(r.size() == 3 && r[0].id == 8 && r[0].andel == 5000 && r[1].id == 2 && r[1].andel == 2500
			&& r[2].id == 5 && r[2].andel == 2500, "taket og lik vekt");
	}
	const auto to = Regn({{0, {1}}, {1, {2, 1}}});
	Krev(to.size() == 2 && to[0].id == 1 && to[0].andel == TAK && to[1].andel == TAK, "vekt avgjør rekkefølgen ved taket");
	const auto& g = to[0].grunner;
	Krev(std::string(g[0].tekst) == "Living relatives" && std::string(g[1].tekst) == "Houses owned", "like sterke grunner");
	for (const char* data : {"1 0", "1 1 0 0 0 0 0 0"})
	{
		Slekter lest; std::istringstream inn(data);
		Krev(Les(inn, lest) && Regn(lest).empty(), "tom by eller utdødd slekt ved lasting");
	}
}

int main()
{
	Grenser();
	Slekter s; Sjekk(s);
	for (int i = 1; i <= 3; ++i) { s[i] = {4, 2, 10, 1, 0}; Sjekk(s); }
	const auto like = Regn(s);
	Krev(like[0].id == 1 && like[0].andel == 3334 && like[1].andel == 3333 && like[2].andel == 3333, "avrunding ved lik makt");
	for (const auto felt : {&Slekt::folk, &Slekt::hus, &Slekt::arbeid, &Slekt::gode})
	{
		Slekter mer = s; ++(mer[2].*felt); const auto r = Regn(mer);
		Krev(r[0].id == 2 && r[0].andel > like[0].andel, "fortjeneste uten utslag");
	}
	s[2].urett = 2; const Plass p = Regn(s).back();
	Krev(p.id == 2 && p.andel < like[2].andel && std::string(p.grunner[0].tekst) == "Unfair treatment of others"
		&& p.grunner[0].poeng == -12 && std::string(p.grunner[1].tekst) == "Work done" && p.grunner[1].poeng == 10, "urett eller grunner");
	s[1].hus = 1000000; Sjekk(s); Krev(Regn(s)[0].andel == TAK, "tok ikke i bruk hele taket");
	std::stringstream fil; Skriv(fil, s); Slekter kopi; Krev(Les(fil, kopi) && kopi == s, "lagring");
	for (int i = 1; i <= 3; ++i)
	{
		s[i].folk = kopi[i].folk = 0; ++s[3].gode; ++kopi[3].gode;
		Sjekk(s); Krev(Rang(s) == Rang(kopi), "ulik fortsettelse etter lasting");
	}
	Krev(Regn(s).empty(), "siste slekt forsvant ikke");
	for (const char* feil : {"2 0", "1 -1", "1 1 -1 1 0 0 0 0", "1 1 0 1 0 0 0 -1", "1 1 0 1 99999999 0 0 0", "1 1 1 1", "1 2 1 1 0 0 0 0 1 1 0 0 0 0"})
	{
		std::istringstream inn(feil); Krev(!Les(inn, kopi) && kopi == s, "ugyldig lagring");
	}
	for (int a = 0; a < 24; ++a) for (int b = 0; b < 24; ++b) for (int c = 0; c < 24; ++c)
		Sjekk({{1, {1, a}}, {2, {1, 0, b}}, {3, {1, 0, 0, c}}, {4, {2, 0, 0, 0, c}}});
	Slekter stor; for (int i = 0; i <= SUM; ++i) stor[i] = {1000000, 1000000, 1000000, 1000000, 0}; Sjekk(stor);
	stor.erase(SUM); stor[0] = {1}; Sjekk(stor); // akkurat nok hundredeler til alle, også den minste
	// Grensen for antall er lovlig. Leseren må prøve første slekt og oppdage at raden mangler.
	std::istringstream kortFil("1 1000000 ");
	Krev(!Les(kortFil, kopi) && kortFil.fail() && kopi == s, "avkortet fil ved øvre grense");
	std::cout << "Slektsmakt OK\n";
}
