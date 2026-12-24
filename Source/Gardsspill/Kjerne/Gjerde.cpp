#include "Gjerde.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::gjerde
{
static void Uenige(Naboer& n, Grunn grunn)
{
	n.grunn = grunn;
	n.krangel = std::min(GRENSE,n.krangel+STRID);
}

int Hos(const Naboer& n, int eier)
{
	if (eier != 0 && eier != 1) return -1;
	return n.laan[eier] ? 1-eier : eier;
}

bool Laan(Naboer& n, int eier)
{
	if (eier < 0 || Hos(n,eier) != eier) return false;
	n.laan[eier] = FRIST+1;
	return true;
}

bool Lever(Naboer& n, int eier)
{
	if (Hos(n,eier) < 0 || !n.laan[eier]) return false;
	if (n.laan[eier] > 1) n.vennskap = std::min(GRENSE,n.vennskap+TAKK);
	n.laan[eier] = 0;
	return true;
}

bool Flytt(Naboer& n, int retning)
{
	if (retning != 1 && retning != -1) return false;
	const int ny = n.skritt+retning;
	if (ny < -MAKS_SKRITT || ny > MAKS_SKRITT) return false;
	if (ny*retning > 0) Uenige(n,Grunn::Grense);
	n.skritt = ny;
	return true;
}

void PassHus(Naboer& n)
{
	n.vennskap = std::min(GRENSE,n.vennskap+TAKK);
	n.krangel = std::max(0,n.krangel-TAKK);
	if (!n.krangel) n.grunn = Grunn::Ingen;
}

void Morgen(Naboer& n)
{
	n.krangel = std::max(0,n.krangel-RO);
	if (!n.krangel) n.grunn = Grunn::Ingen;
	// Bare den første morgenen etter fristen gir en ny grunn.
	for (int& tid : n.laan) if (tid > 1 && --tid == 1) Uenige(n,Grunn::Stige);
}

void Skriv(std::ostream& o, const Naboer& n)
{
	o << UTGAVE << ' ' << n.laan[0] << ' ' << n.laan[1] << ' ' << n.skritt << ' '
		<< n.krangel << ' ' << n.vennskap << ' ' << int(n.grunn) << '\n';
}

bool Les(std::istream& i, Naboer& n)
{
	Naboer ny;
	int v, g;
	if (!(i >> v >> ny.laan[0] >> ny.laan[1] >> ny.skritt >> ny.krangel >> ny.vennskap >> g) ||
		v != UTGAVE || ny.skritt < -MAKS_SKRITT || ny.skritt > MAKS_SKRITT ||
		ny.krangel < 0 || ny.krangel > GRENSE || ny.vennskap < 0 || ny.vennskap > GRENSE ||
		g < 0 || g > int(Grunn::Grense) || (g == 0) != (ny.krangel == 0)) return false;
	for (int tid : ny.laan) if (tid < 0 || tid > FRIST+1) return false;
	ny.grunn = Grunn(g);
	n = ny;
	return true;
}
}
