#include "Gjeld.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::gjeld
{
constexpr int VERSJON = 1, MAKS_HUS = 100000, MAKS_KRAV = 1000000;
static bool Gyldig(const Bok& b, Krav k)
{
	return k.giver >= 0 && k.laaner >= 0 && k.giver != k.laaner && b.hus.contains(k.giver) && b.hus.contains(k.laaner)
		&& k.vare >= 0 && k.vare < VARER;
}

int Laan(Bok& b, Krav k, int antall, int dag)
{
	if (!Gyldig(b, k) || antall <= 0 || dag < 1 || dag > INT_MAX - LAANEDAGER || b.krav.size() >= MAKS_KRAV) return 0;
	auto& fra = b.hus.at(k.giver); auto& til = b.hus.at(k.laaner);
	if (fra.bo || til.bo || fra.varer[k.vare] < antall || til.varer[k.vare] > INT_MAX - antall) return 0;
	if (!b.krav.emplace(k, Avtale{antall, dag + LAANEDAGER}).second) return 0;
	fra.varer[k.vare] -= antall; til.varer[k.vare] += antall;
	return antall;
}

static int Trekk(Bok& b, Krav k, int antall, bool arbeid)
{
	auto i = b.krav.find(k);
	if (i == b.krav.end() || antall <= 0 || !Gyldig(b, k)) return 0;
	auto& fra = b.hus.at(k.laaner); auto& til = b.hus.at(k.giver);
	int n = std::min(antall, i->second.rest);
	if (arbeid)
	{
		if (fra.bo || til.bo) return 0;
	}
	else
	{
		n = std::min({n, fra.varer[k.vare], INT_MAX - til.varer[k.vare]});
		fra.varer[k.vare] -= n; til.varer[k.vare] += n;
	}
	i->second.rest -= n;
	if (!i->second.rest) b.krav.erase(i);
	return n;
}
int Betal(Bok& b, Krav k, int antall) { return Trekk(b, k, antall, false); }
int Arbeid(Bok& b, Krav k, int okter) { return Trekk(b, k, okter, true); }

bool Dodsbo(Bok& b, int hus)
{
	auto i = b.hus.find(hus);
	if (i == b.hus.end() || i->second.bo) return false;
	i->second.bo = true; return true;
}

Oppgjor Forfall(Bok& b, Krav k, int dag, bool girUtsettelse)
{
	Oppgjor svar;
	auto i = b.krav.find(k);
	if (i == b.krav.end() || dag < 1 || !Gyldig(b, k)) return svar;
	const auto& fra = b.hus.at(k.laaner);
	if (!fra.bo && dag < i->second.frist) return svar;
	svar.betalt = Betal(b, k, i->second.rest);
	i = b.krav.find(k);
	// Har låneren mer igjen, var det giveren som ikke hadde plass. Prøv på nytt senere.
	if (i == b.krav.end() || fra.varer[k.vare] > 0) return svar;
	auto& a = i->second;
	if (fra.bo) { svar.slettet = a.rest; b.krav.erase(i); }
	else if (!a.brutt && !a.utsatt && girUtsettelse && dag <= INT_MAX - UTSETTELSE)
	{
		a.frist = dag + UTSETTELSE; a.utsatt = svar.utsatt = true;
	}
	else if (!a.brutt) a.brutt = svar.mistetTillit = true;
	return svar;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.hus.size() << ' ';
	for (const auto& [id, h] : b.hus)
	{
		o << id << ' ' << int(h.bo) << ' ';
		for (int n : h.varer) o << n << ' ';
	}
	o << b.krav.size() << ' ';
	for (const auto& [k, a] : b.krav)
		o << k.giver << ' ' << k.laaner << ' ' << k.vare << ' ' << a.rest << ' ' << a.frist << ' ' << int(a.utsatt) << ' ' << int(a.brutt) << ' ';
}

bool Les(std::istream& i, Bok& b)
{
	Bok ny; int v, n;
	if (!(i >> v >> n) || v != VERSJON || n < 0 || n > MAKS_HUS) return false;
	while (n--)
	{
		int id; Konto h;
		if (!(i >> id >> h.bo) || id < 0) return false;
		for (int& antall : h.varer) if (!(i >> antall) || antall < 0) return false;
		if (!ny.hus.emplace(id, h).second) return false;
	}
	if (!(i >> n) || n < 0 || n > MAKS_KRAV) return false;
	while (n--)
	{
		Krav k; Avtale a;
		if (!(i >> k.giver >> k.laaner >> k.vare >> a.rest >> a.frist >> a.utsatt >> a.brutt) || !Gyldig(ny, k)
			|| a.rest <= 0 || a.frist < 1 || !ny.krav.emplace(k, a).second) return false;
	}
	b = std::move(ny); return true;
}
}
