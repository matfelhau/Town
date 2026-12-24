#include "Fyrtaarn.h"
#include <istream>
#include <ostream>

namespace gard::fyrtaarn
{
constexpr int VERSJON = 1;

int Vakt(Fyr& f, int dag, int vokter, int ved)
{
	if (dag < 1 || dag < f.dag) return 0;
	if (dag != f.dag) f = Fyr{dag};
	f.vokter = vokter >= 0 ? vokter : -1;
	if (f.vokter < 0 || f.fyrt || ved < VED_PER_NATT) return 0;
	f.fyrt = true;
	return VED_PER_NATT;
}

bool Lyser(const Fyr& f, int dag, bool natt)
{
	return natt && dag == f.dag && f.fyrt && f.vokter >= 0;
}

Utfall Innseiling(const Fyr& f, int dag, bool natt, bool taake, int avstand, uint32_t slump)
{
	const Sikt& s = natt ? (taake ? NATTAAKE : MORKT) : (taake ? DAGTAAKE : KLART);
	const bool ser = Lyser(f, dag, natt) && avstand >= 0 && avstand <= s.rekkevidde;
	// Samme kast i mørket og med lys. Begge faregrensene synker når de ser fyret.
	const int kast = int(slump % PROSENT), deler = ser ? LYSFAKTOR : 1;
	if (kast < s.grunn / deler) return Utfall::Grunn;
	if (kast < (s.grunn + s.vente) / deler) return Utfall::Vent;
	return Utfall::Hjemme;
}

void Skriv(std::ostream& o, const Fyr& f)
{
	o << VERSJON << ' ' << f.dag << ' ' << f.vokter << ' ' << int(f.fyrt) << ' ';
}

bool Les(std::istream& i, Fyr& f)
{
	Fyr ny; int v, fyrt;
	if (!(i >> v >> ny.dag >> ny.vokter >> fyrt) || v != VERSJON || ny.dag < 0 || ny.vokter < -1 ||
		fyrt < 0 || fyrt > 1 || (!ny.dag && (ny.vokter >= 0 || fyrt))) return false;
	ny.fyrt = fyrt != 0; f = ny; return true;
}
}
