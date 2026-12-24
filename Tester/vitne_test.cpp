#include "../Source/Gardsspill/Kjerne/Vitne.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
using namespace gard::vitne;
static int feil = 0, sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x) && ++feil <= 8) { std::printf("Feil på linje %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
static std::string Lagre(const Sak& s) { std::ostringstream o; Skriv(o, s); return o.str(); }
static Sak Last(const Sak& s)
{
	const std::string tekst = Lagre(s); std::istringstream i(tekst); Sak t; KREV(Les(i, t) && t == s && Lagre(t) == tekst); return t;
}

static void Venner()
{
	std::vector<En> folk = {{1, 0, 0}, {2, 5, -5, true, 80}, {3, 0, 1}, {4, 2, 2, false}, {5, 0, 2, true, 0, false}, {6, 8, 8}, {7, 9, 9}, {8, 6, 0}};
	std::vector<Baand> baand = {{2, 7, 60}, {2, 6, 60}, {2, 2, 100}, {3, 1, 90}, {3, 4, 75}, {5, 1, 100}};
	std::vector<int> her = {1, 2, 3, 4, 5, 6, 7, 8};
	Sak s = Hendelse(10, 1, folk, baand);
	for (const auto& [id, m] : s.minner) { KREV(m.saa == (id == 2 || id == 3)); KREV(m.fortalt < 0); }
	KREV(Sammen(s, 6, 7) && Sammen(s, 7, 6) && !Sammen(s, 1, 5) && !Sammen(s, 7, 7) && !Sammen(s, 6, 99));
	KREV(!GiAlibi(s, 6, 7, {6}, baand) && !GiAlibi(s, 5, 1, her, baand) && !GiAlibi(s, 2, 1, her, baand));
	KREV(GiAlibi(s, 6, 7, her, baand) && !s.alibi.at(6).logn && !GiAlibi(s, 6, 7, her, baand));
	KREV(GiAlibi(s, 3, 1, her, baand) && !Avslort(s, 3) && s.alibi.at(3).logn && s.minner.at(3).saa);
	KREV(Morgen(s, 12, her, baand).empty()); Sak kopi = Last(s);
	std::reverse(her.begin(), her.end()); std::reverse(baand.begin(), baand.end()); std::reverse(folk.begin(), folk.end());
	KREV(Hendelse(10, 1, folk, baand).minner == s.minner);
	for (Sak* t : {&s, &kopi})
	{
		KREV(Morgen(*t, 13, her, baand) == std::vector<int>{2}); KREV(t->minner.at(2).til == 6);
		KREV(Avslort(*t, 3) && !Avslort(*t, 6) && !Avslort(*t, 9));
		KREV(Morgen(*t, 13, her, baand).empty() && Morgen(*t, 12, her, baand).empty());
		KREV(Morgen(*t, 14, {1, 3}, baand).empty()); // vennen er bortreist
		KREV(Morgen(*t, 15, {1, 4}, baand).empty()); // vitnet er borte
		KREV(Morgen(*t, 16, her, baand) == std::vector<int>{3} && t->minner.at(3).til == 4);
		KREV(Morgen(*t, 17, her, baand).empty());
	}
	KREV(Last(s) == kopi); KREV(Last({}) == Sak{});
	KREV(Hendelse(0, 1, {}, {}).minner.empty() && Hendelse(1, 1, {{1, 1, 1}, {1, 1, 1}}, {}).minner.empty());
	const std::string tekst = Lagre(s);
	for (size_t n = 0; n + 1 < tekst.size(); ++n) { Sak t = kopi; std::istringstream i(tekst.substr(0, n)); KREV(!Les(i, t) && t == kopi); }
	for (const auto& q : {"2 0 -1 0 0 0", "1 0 1 0 65537", "1 1 1 0 0 0", "1 0 1 0 0 0", "1 0 -1 0 0 -1"})
	{
		std::istringstream i(q); KREV(!Les(i, s) && s == kopi);
	}
	for (int n = 0; n < 8; ++n)
	{
		Sak d = kopi;
		switch (n)
		{
		case 0: d.minner.at(2).til = 1; break;
		case 1: d.minner.at(3).fortalt = 11; break;
		case 2: d.alibi.at(3).logn = false; break;
		case 3: d.alibi.at(6).forHvem = 4; break;
		case 4: d.minner.at(2).x = 6; break;
		case 5: d.minner.at(2).taus = 101; break;
		case 6: d.alibi.at(3).dag = 16; break;
		case 7: d.minner.at(2).vaaken = false; break;
		}
		std::istringstream i(Lagre(d)); KREV(!Les(i, s) && s == kopi);
	}
}

int main()
{
	// Fortalt på dag null er en forklaring. En taus venn kan røpe løgnen senere.
	const std::vector<int> her{0,1,2,3};
	auto s0 = Hendelse(0, 1, {{0,8,0},{1,0,0},{2,0,0},{3,0,0,true,60}}, {});
	KREV(!GiAlibi(s0, 2, 1, her, {{2,1,100}}));
	KREV(GiAlibi(s0, 3, 1, her, {{3,1,80}}) && Avslort(s0, 3));
	KREV(Last(s0) == s0);
	auto ulovlig = s0;
	ulovlig.alibi.emplace(2, Alibi{1,0,true});
	std::istringstream i(Lagre(ulovlig)); Sak u;
	KREV(!Les(i,u) && u == Sak{});
	KREV(Morgen(s0, 1, {1,2}, {{2,0,90}}).empty());
	KREV(Morgen(s0, 1, her, {{3,0,60}}).empty());
	KREV(Morgen(s0, 2, her, {{3,0,60},{3,2,60}}) == std::vector<int>{3});
	KREV(s0.minner.at(3).til == 0 && Last(s0) == s0);
	KREV(!Sammen(s0, 99, 2) && !GiAlibi(s0, 1, 3, her, {}));
	KREV(!GiAlibi(s0, 2, 2, her, {}) && !GiAlibi(s0, 2, 3, {3}, {}));
	KREV(Hendelse(-1, 1, {{1,0,0}}, {}).minner.empty());
	KREV(Hendelse(0, 1, {{1,0,0},{-1,0,0}}, {}).minner.empty());

	Venner();
	for (int frykt = 0; frykt <= 100; ++frykt)
	{
		Sak s = Hendelse(0, 0, {{0, 0, 0}, {1, 0, 0, true, frykt}}, {});
		const int dag = frykt < 60 ? 0 : (frykt - 60) / 10 + 1;
		KREV(s.minner.at(1).fortalt == (dag ? -1 : 0));
		for (int d = 1; d <= 6; ++d)
		{
			const auto l = Morgen(s, d, {0, 1, 2}, {{1, 2, 75}}); KREV(l.size() == size_t(d == dag));
			KREV(Last(s).minner.at(1).fortalt == (d < dag ? -1 : dag));
		}
	}
	std::printf("VITNE: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
