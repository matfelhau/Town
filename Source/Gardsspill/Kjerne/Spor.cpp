#include "Spor.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::spor
{
bool Legg(Sak& s, Slag slag, int person, int nr)
{
	if (s.skyldig >= 0 || int(slag) < 0 || slag >= Slag::Antall || person < 0 || nr < 0 || s.tegn.size() >= MAKS_SPOR) return false;
	for (const auto& t : s.tegn)
	{
		if (t.nr != nr) continue;
		if (slag == Slag::Fot ? t.slag == Slag::Fot && t.person == person : t.slag != Slag::Fot) return false;
	}
	s.tegn.push_back({slag,person,nr});
	return true;
}

void Morgen(Sak& s, bool nysno)
{
	// Det som ble sett før snøen falt, huskes selv når avtrykkene er borte.
	for (auto& t : s.tegn) if (!t.funnet) --t.dager;
	std::erase_if(s.tegn,[nysno](const Tegn& t) { return !t.dager || (!t.funnet && nysno && t.slag == Slag::Fot); });
}

int Let(Sak& s, int rute)
{
	int nye = 0;
	for (auto& t : s.tegn)
		if (!t.funnet && t.slag == Slag::Fot && t.nr == rute) { t.funnet = true; ++nye; }
	return nye;
}

bool Undersok(Sak& s, int redskap)
{
	for (auto& t : s.tegn)
		if (!t.funnet && t.slag != Slag::Fot && t.nr == redskap) { t.funnet = true; return true; }
	return false;
}

int Mistanke(const Sak& s, int person)
{
	int sum = 0;
	for (const auto& t : s.tegn) if (t.funnet && t.person == person) sum += VEKT[int(t.slag)];
	return sum;
}

bool Anklag(Sak& s, int person)
{
	if (s.skyldig >= 0 || s.anklaget >= 0 || Mistanke(s,person) < SIKKER) return false;
	s.anklaget = person;
	return true;
}

bool Oppklar(Sak& s, int skyldig)
{
	if (skyldig < 0 || s.skyldig >= 0) return false;
	s.skyldig = skyldig;
	return true;
}

bool FeilPerson(const Sak& s) { return s.anklaget >= 0 && s.skyldig >= 0 && s.anklaget != s.skyldig; }

void Skriv(std::ostream& o, const Sak& s)
{
	o << UTGAVE << ' ' << s.anklaget << ' ' << s.skyldig << ' ' << s.tegn.size();
	for (const auto& t : s.tegn) o << ' ' << int(t.slag) << ' ' << t.person << ' ' << t.nr << ' ' << t.dager << ' ' << int(t.funnet);
	o << '\n';
}

bool Les(std::istream& i, Sak& s)
{
	Sak ny;
	int v, a, skyldig, n;
	if (!(i >> v >> a >> skyldig >> n) || v != UTGAVE || a < -1 || skyldig < -1 || n < 0 || n > MAKS_SPOR) return false;
	for (int j = 0; j < n; ++j)
	{
		int slag, person, nr, dager, funnet;
		if (!(i >> slag >> person >> nr >> dager >> funnet) || dager < 1 || dager > VARIGHET ||
			funnet < 0 || funnet > 1 || !Legg(ny,Slag(slag),person,nr)) return false;
		ny.tegn.back().dager = dager;
		ny.tegn.back().funnet = funnet != 0;
	}
	if (a >= 0 && !Anklag(ny,a)) return false;
	ny.skyldig = skyldig;
	s = std::move(ny);
	return true;
}
}
