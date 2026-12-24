// clang++ -std=c++20 Tester/smitte_test.cpp Source/Gardsspill/Kjerne/{Isolasjon,Smitte}.cpp -o /tmp/smitte && /tmp/smitte
#include "../Source/Gardsspill/Kjerne/Smitte.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>
using namespace gard::smitte;
namespace iso = gard::isolasjon;
static int feil = 0, sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x) && ++feil <= 8) std::printf("Feil på linje %d: %s\n", __LINE__, #x); } while (0)
static std::string Lagre(const Tilstand& s) { std::ostringstream o; Skriv(o, s); return o.str(); }
static Tilstand Last(const Tilstand& s)
{
	const std::string tekst = Lagre(s); std::istringstream i(tekst); Tilstand t; KREV(Les(i, t) && t == s && Lagre(t) == tekst); return t;
}
static void Bolgen()
{
	Tilstand s; KREV(Last(s) == s && !Start(s, -1, 1) && !Start(s, 0, -1)); KREV(Start(s, 7, 1) && !Start(s, 7, 2) && Last(s) == s);
	const std::vector<En> folk{{1, 10, false, 0}, {2, 20, true}, {3, 30}, {4, 20}};
	const std::vector<Mote> besok{{1, 2, Sted::Besok}, {1, 3, Sted::Torg}, {2, 4, Sted::Besok}};
	std::map<int, iso::Hus> hus; const iso::Person familie[] = {{-1, -1, -1}};
	for (int d = 7; d <= 8; ++d)
	{
		KREV(iso::Morgen(hus[10], Hoster(s, 1, d), familie, 99) == iso::Valg::Stengt);
		const auto r = Dag(s, d, folk, hus, besok); KREV(r.nye.empty() && r.omvei.empty() && r.forst == (d == 7 ? 1 : -1) && !r.nyBolge);
	}
	KREV(std::string(Forklaring()) == "It's just dust."); Tilstand venter = Last(s), kopi = Last(s);
	KREV(!Hoster(s, 1, 9) && !FriskIgjen(s, 1, 9)); KREV(iso::Morgen(hus[10], false, familie, 1) == iso::Valg::Frisk);
	KREV(Dag(venter, 9, folk, hus, {}).nye.empty());
	const auto ny = Dag(s, 9, folk, hus, besok); const std::vector<int> begge{2, 3};
	KREV(ny.hoster.empty() && ny.nye == begge && Dag(kopi, 9, folk, hus, besok) == ny);
	KREV(Dag(s, 9, folk, hus, besok) == Dagen{} && kopi == s);
	KREV(FriskIgjen(s, 1, 10) && !Hoster(s, 4, 10)); kopi = Last(s);
	const std::vector<Mote> stell{{2, 1, Sted::Stell}, {1, 3, Sted::Stell}};
	const auto neste = Dag(s, 10, folk, hus, stell);
	KREV(neste.nyBolge && neste.hoster == begge && neste.hjelper == std::vector<int>{1} && neste.nye.empty());
	KREV(neste == Dag(kopi, 10, folk, hus, stell) && Last(s) == kopi);
	const auto sen = Dag(venter, 10, folk, hus, besok); KREV(!sen.nyBolge && sen.nye.empty() && sen.hoster.empty());
	int igjen = 0;
	for (uint32_t kast = 0; kast < 100; ++kast)
	{
		auto t = s; auto l = folk; l[0].slump = kast;
		auto r = Dag(t, 11, l, hus, {{1, 2, Sted::Torg}}); igjen += int(r.nye.size()); KREV(Last(t) == t);
	}
	KREV(igjen == 5);
	const auto tekst = Lagre(s);
	for (size_t l = 0; l + 1 < tekst.size(); ++l) { std::istringstream i(tekst.substr(0, l)); KREV(!Les(i, s) && s == kopi); }
	for (const auto& q : {"2 -1 -1 0 0", "1 7 9 0 2 1 7 1 8", "1 7 9 0 2 1 7 2 7", "1 7 9 1 1 1 7", "1 7 9 0 1 1 11", "1 7 9 0 1 -1 7", "1 7 9 0 65537"})
	{
		std::istringstream i(q); KREV(!Les(i, s) && s == kopi);
	}
}

int main()
{
	Bolgen();
	std::vector<En> folk{{1, 10}, {2, 10}, {3, 20, true}, {4, -1}, {5, 50}, {6, 60}};
	std::vector<Mote> l{{1, 1, Sted::Torg}, {1, 2, Sted::Besok}, {3, 1, Sted::Torg}, {1, 4, Sted::Torg}, {4, 1, Sted::Torg}, {1, 5, Sted::Besok}, {5, 6, Sted::Torg}, {1, 99, Sted::Torg}};
	Tilstand a; KREV(Start(a, 0, 1)); auto b = a;
	const auto r = Dag(a, 0, folk, {}, l); const std::vector<int> nye{4, 5};
	KREV(r.nye == nye && r.omvei == std::vector<int>{3});
	std::reverse(l.begin(), l.end()); std::reverse(folk.begin(), folk.end()); KREV(Dag(b, 0, folk, {}, l) == r && a == b);
	KREV(Dag(a, 1, {{1, 1}, {1, 2}}, {}, {}) == Dagen{} && a == b);
	KREV(Dag(a, 1, folk, {}, l).nye == std::vector<int>{6});
	KREV(Dag(a, 2, {}, {}, l).hoster.empty() && a.start.empty() && Last(a) == a);
	std::printf("SMITTE: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
