#pragma once
#include "Byraad.h"
#include <map>

namespace gard
{
class Bygd;
namespace byraadkobling
{
struct Besok
{
	int handler = 0, angrep = 0, vakter = 0;
	bool operator==(const Besok&) const = default;
};
struct Raad
{
	int grunnlagt = 0;
	byraad::Plan plan;
	std::map<int,Besok> husker;
	bool operator==(const Raad&) const = default;
};
struct Maaling
{
	int dag = 0;
	std::map<int,Raad> byer;
	bool operator==(const Maaling&) const = default;
};

byraad::By Egen(const Bygd& g, int nr);
std::vector<byraad::Forhold> Kjent(const Bygd& g, int nr, const Raad& r);
void Morgen(Maaling& m, const Bygd& g); // rett før tikket som starter neste dag
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
}
