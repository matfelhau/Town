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
int main()
{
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
	std::cout << "Slektsmakt OK\n";
}
