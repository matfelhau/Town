#include "Kausjon.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::kausjon
{
constexpr int VERSJON = 1, EGEN_RESERVE = 1;

static bool Tredjepart(const Bok& b, gjeld::Krav k, int venn)
{
	return venn >= 0 && venn != k.giver && venn != k.laaner && b.laan.hus.contains(venn);
}

int Laan(Bok& b, gjeld::Krav k, int antall, int dag, int venn, person::Forhold forhold)
{
	if (!Tredjepart(b, k, venn) || k.vare < 0 || k.vare >= VARER || antall <= 0 ||
		(forhold != person::Forhold::Venn && forhold != person::Forhold::NaerVenn)) return 0;
	const auto& hus = b.laan.hus.at(venn);
	if (hus.bo) return 0;
	// Samme vedkubbe kan ikke garantere for to lån. Ingen varer flyttes før et brudd.
	long long fri = hus.varer[k.vare] - EGEN_RESERVE;
	for (const auto& [sak, l] : b.lofter)
		if (l.venn == venn && sak.vare == k.vare) fri -= b.laan.krav.at(sak).rest;
	if (fri < antall || !gjeld::Laan(b.laan, k, antall, dag)) return 0;
	b.lofter.emplace(k, Lofte{venn});
	return antall;
}

static int Rydd(Bok& b, gjeld::Krav k, int betalt)
{
	if (!b.laan.krav.contains(k)) b.lofter.erase(k);
	return betalt;
}
int Betal(Bok& b, gjeld::Krav k, int antall) { return Rydd(b, k, gjeld::Betal(b.laan, k, antall)); }
int Arbeid(Bok& b, gjeld::Krav k, int okter) { return Rydd(b, k, gjeld::Arbeid(b.laan, k, okter)); }

Oppgjor Forfall(Bok& b, gjeld::Krav k, int dag, bool girUtsettelse, bool stukketAv)
{
	Oppgjor svar;
	if (dag < 1 || !b.laan.krav.contains(k)) return svar;
	auto i = b.lofter.find(k);
	if (i == b.lofter.end() || b.laan.hus.at(k.laaner).bo)
	{
		svar.fraLaaner = gjeld::Forfall(b.laan, k, dag, girUtsettelse);
		Rydd(b, k, 0);
		return svar;
	}
	auto& l = i->second;
	svar.venn = l.venn;
	if (stukketAv || l.stukketAv)
	{
		// Varene som dro med låneren, er utilgjengelige også etter lasting.
		l.stukketAv = true;
		auto& a = b.laan.krav.at(k);
		svar.fraLaaner.mistetTillit = !a.brutt;
		a.brutt = true;
	}
	else
	{
		svar.fraLaaner = gjeld::Forfall(b.laan, k, dag, girUtsettelse);
		if (!b.laan.krav.contains(k)) { b.lofter.erase(i); return svar; }
	}
	auto& a = b.laan.krav.at(k);
	auto& hus = b.laan.hus.at(l.venn);
	if (!a.brutt || hus.bo) return svar;
	int& fra = hus.varer[k.vare];
	int& til = b.laan.hus.at(k.giver).varer[k.vare];
	int n = std::min({a.rest, fra, INT_MAX - til});
	fra -= n; til += n; a.rest -= n;
	svar.fraVenn = n;
	if (!a.rest) { b.laan.krav.erase(k); b.lofter.erase(i); }
	return svar;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ';
	gjeld::Skriv(o, b.laan);
	o << b.lofter.size() << ' ';
	for (const auto& [k, l] : b.lofter)
		o << k.giver << ' ' << k.laaner << ' ' << k.vare << ' ' << l.venn << ' ' << int(l.stukketAv) << ' ';
}

bool Les(std::istream& i, Bok& b)
{
	Bok ny; int v, n;
	if (!(i >> v) || v != VERSJON || !gjeld::Les(i, ny.laan) || !(i >> n) || n < 0 || size_t(n) > ny.laan.krav.size()) return false;
	while (n--)
	{
		gjeld::Krav k; Lofte l;
		if (!(i >> k.giver >> k.laaner >> k.vare >> l.venn >> l.stukketAv) || !ny.laan.krav.contains(k) ||
			!Tredjepart(ny, k, l.venn) || (l.stukketAv && !ny.laan.krav.at(k).brutt) || !ny.lofter.emplace(k, l).second) return false;
	}
	b = std::move(ny); return true;
}
}
