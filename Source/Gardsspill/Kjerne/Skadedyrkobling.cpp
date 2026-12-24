#include "Skadedyrkobling.h"
#include "Bygd.h"
#include "Katalog.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::skadedyrkobling
{
Dag Morgen(const Bygd& g, Bok& b, uint32_t fro)
{
	if (g.Dag() <= b.dag) return {};
	b.dag = g.Dag();
	Dag d;
	d.lager = g.Mat();
	d.udekket = std::max(0, b.borte - d.lager);
	b.borte -= d.udekket;
	const int mat = d.lager - b.borte;
	d.tatt = skadedyr::Morgen(b.flokk, mat, 0, katalog::Bland(fro, uint32_t(b.dag)));
	b.borte += d.tatt;
	d.igjen = d.lager - b.borte;
	const int behov = g.MatPerDag();
	d.underDogn = d.lager >= behov && d.igjen < behov;
	return d;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.dag << ' ' << b.borte << ' ';
	skadedyr::Skriv(o, b.flokk);
}
bool Les(std::istream& i, Bok& b)
{
	int v; Bok ny;
	if (!(i >> v >> ny.dag >> ny.borte) || v != VERSJON || ny.dag < 0 || ny.borte < 0 ||
		!skadedyr::Les(i, ny.flokk)) return false;
	b = ny;
	return true;
}
}
