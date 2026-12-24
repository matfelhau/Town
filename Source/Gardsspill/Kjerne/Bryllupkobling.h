#pragma once
#include "Bryllup.h"
#include <map>
#include <utility>

namespace gard
{
class Bygd;
namespace bryllupkobling
{
struct Par
{
	int sammen = 0, avtalt = 0, gift = 0, mat = 0; // gift er 0 mens paret venter og -1 ved brudd
	bool operator==(const Par&) const = default;
};
struct Maaling
{
	int dag = 0;
	std::map<std::pair<int,int>,Par> par;
	bool operator==(const Maaling&) const = default;
};
void Se(Maaling& m, const Bygd& g); // før hvert tikk
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
}
