#include "Loefter.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard::loefter
{
bool Lov(Lofte& l, int kandidat, Sak sak, int maal, int frist)
{
	if (l.utfall != Utfall::Tom || kandidat < 0 || int(sak) < 0 || sak >= Sak::Antall || maal < 1 || frist < 1) return false;
	l = {kandidat,maal,frist,sak,Utfall::Valgkamp,{}};
	return true;
}

bool Hor(Lofte& l, int velger)
{
	return l.utfall == Utfall::Valgkamp && velger >= 0 && velger != l.kandidat &&
		l.horte.size() < MAKS_VELGERE && l.horte.insert(velger).second;
}

bool Valg(Lofte& l, int valgt, int dag)
{
	if (l.utfall != Utfall::Valgkamp || valgt < 0 || dag < 1 || dag > l.frist) return false;
	l.utfall = valgt == l.kandidat ? Utfall::Venter : Utfall::Tapte;
	return true;
}

bool Kveld(Lofte& l, int dag, Opptelling b)
{
	if (l.utfall != Utfall::Venter || dag != l.frist) return false;
	const int antall[] = {b.mat,b.senger,b.vakttaarn};
	static_assert(sizeof(antall)/sizeof(*antall) == int(Sak::Antall));
	const int n = antall[int(l.sak)];
	if (n < 0) return false;
	l.utfall = n >= l.maal ? Utfall::Holdt : Utfall::Brot;
	return true;
}

int Husker(const Lofte& l, int velger, int kandidat)
{
	if (kandidat != l.kandidat || !l.horte.contains(velger)) return 0;
	return l.utfall == Utfall::Holdt ? HOLDT : l.utfall == Utfall::Brot ? BROT : 0;
}

void Skriv(std::ostream& o, const Lofte& l)
{
	o << UTGAVE << ' ' << l.kandidat << ' ' << int(l.sak) << ' ' << l.maal << ' ' << l.frist << ' ' << int(l.utfall) << ' ' << l.horte.size();
	for (int id : l.horte) o << ' ' << id;
	o << '\n';
}

bool Les(std::istream& i, Lofte& l)
{
	int v, kandidat, sak, maal, frist, utfall, n;
	if (!(i >> v >> kandidat >> sak >> maal >> frist >> utfall >> n) || v != UTGAVE ||
		utfall < 0 || utfall >= int(Utfall::Antall) || n < 0 || n > MAKS_VELGERE) return false;
	Lofte ny;
	if (utfall == int(Utfall::Tom))
	{
		if (kandidat != -1 || sak != int(Sak::Mat) || maal || frist || n) return false;
	}
	else
	{
		if (!Lov(ny,kandidat,Sak(sak),maal,frist)) return false;
		for (int j = 0; j < n; ++j)
		{
			int id;
			if (!(i >> id) || !Hor(ny,id)) return false;
		}
		ny.utfall = Utfall(utfall);
	}
	l = std::move(ny);
	return true;
}
}
