#include "Arbeidsdyr.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>

namespace gard::arbeidsdyr
{
constexpr int VERSJON = 1;
struct Egenskap { husdyr::Behov behov; int vei, skog; bool folger; };
constexpr Egenskap TABELL[] = {
	{ { 3, 0, 0, 1, 12, 180, 0 }, 8, 3, false },
	{ { 1, 0, 0, 1, 6, 120, 0 }, 0, 0, true }
};
static_assert(sizeof(TABELL) / sizeof(*TABELL) == int(Art::Antall));

static bool Gyldig(const Dyr& d) { return int(d.art) >= 0 && d.art < Art::Antall; }
static const Egenskap& Krav(const Dyr& d) { return TABELL[int(d.art)]; }
bool Gammelt(const Dyr& d) { return Gyldig(d) && d.alder >= Krav(d).behov.levealder; }

int Morgen(Dyr& d, int forlager)
{
	if (!Gyldig(d)) return 0;
	if (!Gammelt(d)) ++d.alder;
	int mat = Krav(d).behov.forbruk;
	d.mett = forlager >= mat;
	return d.mett ? mat : 0;
}

void Hvil(Dyr& d) { d.sliten = false; }

static bool Klar(const Dyr& d)
{
	return Gyldig(d) && d.mett && !d.sliten && d.alder >= Krav(d).behov.voksen && !Gammelt(d);
}

int Trekk(Dyr& d, Lass& lass, Underlag hvor)
{
	if (!Klar(d) || lass.igjen <= 0 || lass.framme < 0) return 0;
	const auto& k = Krav(d);
	int antall = std::min({ lass.igjen, hvor == Underlag::Vei ? k.vei : k.skog,
		std::numeric_limits<int>::max() - lass.framme });
	if (antall <= 0) return 0;
	lass.igjen -= antall;
	lass.framme += antall;
	d.sliten = true;
	return antall;
}

bool Folg(Dyr& d, int person)
{
	if (!Klar(d) || !Krav(d).folger || person <= 0 || (d.folger && d.folger != person)) return false;
	d.folger = person;
	d.sliten = true;
	return true;
}

void Skriv(std::ostream& o, const Dyr& d)
{
	o << VERSJON << ' ' << int(d.art) << ' ' << d.alder << ' ' << d.folger
		<< ' ' << int(d.mett) << ' ' << int(d.sliten) << '\n';
}

bool Les(std::istream& i, Dyr& d)
{
	int v, art, mett, sliten;
	Dyr lest{};
	if (!(i >> v >> art >> lest.alder >> lest.folger >> mett >> sliten) ||
		v != VERSJON || art < 0 || art >= int(Art::Antall) || mett < 0 || mett > 1 ||
		sliten < 0 || sliten > 1 || lest.folger < 0) return false;
	lest.art = Art(art);
	const auto& k = Krav(lest);
	if (lest.alder < 0 || lest.alder > k.behov.levealder || (lest.folger && !k.folger) ||
		((lest.folger || sliten) && lest.alder < k.behov.voksen) || (sliten && k.folger && !lest.folger)) return false;
	lest.mett = mett != 0;
	lest.sliten = sliten != 0;
	d = lest;
	return true;
}
}
