#pragma once
// En kveld om gangen. Bygda leverer de som vil inn og ett tall fra Slump().
#include <cstdint>
#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace gard::vertshus
{
constexpr int BEST = 100, VANLIG = 50;
struct Gjest
{
	int id = -1; bool reisende = false; int humor = VANLIG;
	bool operator==(const Gjest&) const = default;
};

// Lagre køen og trekningen sammen hvis spillet lagres før kvelden er gjort opp.
struct Vertshus
{
	std::vector<Gjest> gjester; int mat = 0, plasser = 0; uint32_t slump = 0;
	bool operator==(const Vertshus&) const = default;
};

struct Utfall
{
	std::vector<int> inne, overnatter; // id i bordrekkefølge. Reisende med plass overnatter
	int brukt = 0;                     // én porsjon til hver av de første brukt gjestene
	std::vector<std::pair<int,int>> kjent;
	std::vector<int> gladere;
	int forteller = -1;
	std::string historie;
	bool operator==(const Utfall&) const = default;
};

Utfall Kveld(const std::vector<Gjest>& gjester, int mat, int plasser, uint32_t slump);
void Skriv(std::ostream& o, const Vertshus& v);
bool Les(std::istream& i, Vertshus& v);
}
