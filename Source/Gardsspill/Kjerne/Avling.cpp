#include "Avling.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::avling
{
static constexpr int UTGAVE = 1;

static bool Kjent(int slag) { return slag >= 0 && slag < ANTALL; }
bool KanSaa(int slag, int aarstid) { return Kjent(slag) && aarstid >= VAAR && aarstid < VINTER && SLAG[slag].saa[aarstid]; }
bool Visner(const Plante& p) { return !Kjent(p.slag) || p.tort >= TORKETID || p.hoster >= SLAG[p.slag].hoster; }
bool Moden(const Plante& p) { return !Visner(p) && p.alder >= SLAG[p.slag].vekst; }

void Voks(Plante& p, bool vannet, int aarstid, int tikk)
{
	if (tikk <= 0 || aarstid < VAAR || aarstid > VINTER || Visner(p) || Moden(p)) return;
	if (aarstid == VINTER) { p.vann = 0; p.tort = TORKETID; return; }
	const Slag& s = SLAG[p.slag];
	if (vannet) { p.vann = s.vann; p.tort = 0; }
	const int vekst = std::min({tikk, p.vann, s.vekst - p.alder});
	p.alder += vekst; p.vann -= vekst;
	if (p.alder < s.vekst) p.tort += std::min(tikk - vekst, TORKETID - p.tort);
}

int Host(Plante& p, int kvalitet)
{
	if (!Moden(p)) return 0;
	const Slag& s = SLAG[p.slag];
	++p.hoster; p.alder = p.vann = p.tort = 0;
	return s.gir + (kvalitet >= GOD_KVALITET ? s.ekstra : 0);
}

void Skriv(std::ostream& o, const Plante& p)
{
	o << UTGAVE << ' ' << p.slag << ' ' << p.alder << ' ' << p.vann << ' ' << p.tort << ' ' << p.hoster << ' ';
}

bool Les(std::istream& i, Plante& p)
{
	Plante ny; int utgave;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.slag >> ny.alder >> ny.vann >> ny.tort >> ny.hoster) || !Kjent(ny.slag)) return false;
	const Slag& s = SLAG[ny.slag];
	if (ny.alder < 0 || ny.alder > s.vekst || ny.vann < 0 || ny.vann > s.vann || ny.tort < 0 || ny.tort > TORKETID || ny.hoster < 0 || ny.hoster > s.hoster) return false;
	if (ny.tort && (ny.vann || ny.alder == s.vekst)) return false;
	if (ny.hoster == s.hoster && (ny.alder || ny.vann || ny.tort)) return false;
	p = ny;
	return true;
}
}
