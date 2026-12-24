#include "Kunnskap.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard::kunnskap
{
static bool Gyldig(Fag fag) { return int(fag) >= 0 && int(fag) < ANTALL; }

bool Finnes(const Arkiv& a, Fag fag)
{
	return Gyldig(fag) && (FAG[int(fag)].livsviktig || a[int(fag)].skrevet || !a[int(fag)].mestere.empty());
}

bool Kan(const Arkiv& a, Fag fag, int person)
{
	return person > 0 && Gyldig(fag) && (FAG[int(fag)].livsviktig || a[int(fag)].mestere.contains(person));
}

bool Innflytter(Arkiv& a, Fag fag, int person)
{
	return person > 0 && Gyldig(fag) && !FAG[int(fag)].livsviktig && a[int(fag)].mestere.insert(person).second;
}

bool LaerBort(Arkiv& a, Fag fag, int mester, int elev)
{
	return Kan(a,fag,mester) && Innflytter(a,fag,elev);
}

bool SkrivNed(Arkiv& a, Fag fag, int mester)
{
	if (!Kan(a,fag,mester) || a[int(fag)].skrevet) return false;
	a[int(fag)].skrevet = true;
	return true;
}

bool Studer(Arkiv& a, Fag fag, int elev)
{
	return Gyldig(fag) && a[int(fag)].skrevet && Innflytter(a,fag,elev);
}

int Borte(Arkiv& a, int person)
{
	int tapt = 0;
	for (int j = 0; j < ANTALL; ++j)
		if (a[j].mestere.erase(person) && !Finnes(a,Fag(j))) ++tapt;
	return tapt;
}

void Skriv(std::ostream& o, const Arkiv& a)
{
	o << UTGAVE << ' ' << ANTALL << '\n';
	for (const auto& k : a)
	{
		o << int(k.skrevet) << ' ' << k.mestere.size();
		for (int id : k.mestere) o << ' ' << id;
		o << '\n';
	}
}

bool Les(std::istream& i, Arkiv& a)
{
	Arkiv ny;
	int v, antall;
	if (!(i >> v >> antall) || v != UTGAVE || antall < 0 || antall > ANTALL) return false;
	for (int j = 0; j < antall; ++j)
	{
		int skrift, n, id;
		if (!(i >> skrift >> n) || skrift < 0 || skrift > 1 || n < 0 || (FAG[j].livsviktig && n)) return false;
		ny[j].skrevet = skrift != 0;
		for (int k = 0; k < n; ++k)
			if (!(i >> id) || id <= 0 || !ny[j].mestere.insert(id).second) return false;
	}
	a = std::move(ny);
	return true;
}
}
