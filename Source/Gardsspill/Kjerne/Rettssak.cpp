#include "Rettssak.h"
#include <istream>
#include <ostream>

namespace gard::rettssak
{
static bool Gyldig(const Sak& s)
{
	return s.skade >= 0 && s.skade <= MAKS && s.bevis >= -MAKS && s.bevis <= MAKS &&
		s.klager >= -1 && s.klager <= MAKS && s.anklaget >= -1 && s.anklaget <= MAKS &&
		s.vitne >= -MAKS && s.vitne <= MAKS && (s.hortVitne || !s.vitne) && (!s.angrer || s.anklaget >= 0);
}

bool Hor(Sak& s, Side side, int tillit, bool angrer)
{
	if (!Gyldig(s) || tillit < -MAKS || tillit > MAKS || (angrer && side != Side::Anklaget)) return false;
	if (side == Side::Vitne && !s.hortVitne)
	{
		s.vitne = tillit; s.hortVitne = true;
		return true;
	}
	if (tillit < 0) return false;
	if (side == Side::Klager && s.klager < 0) { s.klager = tillit; return true; }
	if (side == Side::Anklaget && s.anklaget < 0) { s.anklaget = tillit; s.angrer = angrer; return true; }
	return false;
}

Svar Vurder(const Sak& s, Lov lov, bool skaanerVenn)
{
	if (!Gyldig(s) || s.klager < 0 || s.anklaget < 0 || lov.krav < 1 || lov.krav > 3*MAKS ||
		lov.litenSkade < 0 || lov.litenSkade > MAKS || lov.tapVedFavorisering < 0 || lov.tapVedFavorisering > MAKS) return {};
	if (s.bevis + s.klager - s.anklaget + s.vitne < lov.krav) return {Utfall::Fri};
	if (s.angrer && s.skade <= lov.litenSkade) return {Utfall::Unnskyldning};
	if (skaanerVenn) return {Utfall::Fri,lov.tapVedFavorisering};
	return {Utfall::Dom};
}

void Skriv(std::ostream& o, const Sak& s)
{
	o << UTGAVE << ' ' << s.skade << ' ' << s.bevis << ' ' << s.klager << ' ' << s.anklaget << ' '
		<< s.vitne << ' ' << int(s.hortVitne) << ' ' << int(s.angrer) << '\n';
}

bool Les(std::istream& i, Sak& s)
{
	int v, hort, angrer;
	Sak ny;
	if (!(i >> v >> ny.skade >> ny.bevis >> ny.klager >> ny.anklaget >> ny.vitne >> hort >> angrer) ||
		v != UTGAVE || hort < 0 || hort > 1 || angrer < 0 || angrer > 1) return false;
	ny.hortVitne = hort != 0; ny.angrer = angrer != 0;
	if (!Gyldig(ny)) return false;
	s = ny;
	return true;
}
}
