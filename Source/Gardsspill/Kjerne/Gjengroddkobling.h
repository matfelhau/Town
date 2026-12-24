#pragma once
#include "Gjengrodd.h"
#include <map>

namespace gard
{
class Bygd;
namespace gjengroddkobling
{
struct Hus
{
	gjengrodd::Tomt tomt;
	int sist = 0, dager = 0, tomme = 0, naa = 0, lengst = 0, foerInnflytting = 0;
	bool operator==(const Hus&) const = default;
};
struct Maaling
{
	int dag = 0;
	std::map<int,Hus> hus;
	bool operator==(const Maaling&) const = default;
};
void Morgen(Maaling& m, const Bygd& g);
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
}
