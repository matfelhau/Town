#include "Sosken.h"
#include "Skole.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::sosken
{
constexpr int VERSJON = 1, MAKS = 1000000;
using familie::Person;
static std::pair<int,int> Par(int a, int b) { return {std::min(a, b), std::max(a, b)}; }

bool Sosken(const Person& a, const Person& b)
{
	if (a.id < 0 || b.id < 0 || a.id == b.id) return false;
	for (int id : {a.mor, a.far}) if (id >= 0 && (id == b.mor || id == b.far)) return true;
	return false;
}

Pass Passe(const Bok& bok, const Person& eldre, const Person& liten, bool voksenTilStede)
{
	if (!Sosken(eldre, liten) || !liten.barn || liten.alder < 0 || liten.alder >= skole::SKOLE_FRA ||
		eldre.alder < skole::SKOLE_FRA || bok.uenige.contains(Par(eldre.id, liten.id))) return Pass::Nei;
	if (eldre.barn || eldre.alder < familie::VOKSEN_ALDER) return voksenTilStede ? Pass::MedVoksen : Pass::Nei;
	return Pass::Alene;
}

int Fart(const Bok& bok, const Person& a, Arbeid x, const Person& b, Arbeid y)
{
	if (!Sosken(a, b) || a.alder < skole::SKOLE_FRA || b.alder < skole::SKOLE_FRA || x.verksted < 0 || x.verksted != y.verksted || x.fag != y.fag ||
		x.fag <= person::Fag::Ingen || x.fag >= person::Fag::Antall) return PROSENT;
	const auto i = bok.uenige.find(Par(a.id, b.id));
	if (i == bok.uenige.end()) return SAMMEN;
	return i->second.igjen ? 0 : PROSENT;
}

bool Krangle(Bok& bok, const Person& a, const Person& b, Grunn grunn, uint32_t slump)
{
	if (!Sosken(a, b) || grunn < Grunn::Mat || grunn >= Grunn::Antall || bok.uenige.size() >= MAKS) return false;
	// Nye meldinger om samme krangel skal ikke skyve slutten foran seg.
	return bok.uenige.emplace(Par(a.id, b.id), Strid{grunn, DAGER, int(slump % PROSENT) < NAG_SJANSE}).second;
}

void Morgen(Bok& bok, int dag)
{
	if (dag <= bok.dag) return;
	const int siden = dag - bok.dag; bok.dag = dag;
	for (auto i = bok.uenige.begin(); i != bok.uenige.end(); )
	{
		auto& s = i->second; s.igjen = std::max(0, s.igjen - siden);
		if (!s.igjen && !s.blirNag) i = bok.uenige.erase(i); else ++i;
	}
}

bool Forson(Bok& bok, int a, int b, Mote hvor)
{
	if (hvor != Mote::Bryllup && hvor != Mote::Grav) return false;
	return bok.uenige.erase(Par(a,b)) != 0;
}

void Skriv(std::ostream& o, const Bok& bok)
{
	o << VERSJON << ' ' << bok.dag << ' ' << bok.uenige.size() << ' ';
	for (const auto& [par, s] : bok.uenige)
		o << par.first << ' ' << par.second << ' ' << int(s.grunn) << ' ' << s.igjen << ' ' << int(s.blirNag) << ' ';
}

bool Les(std::istream& i, Bok& bok)
{
	Bok ny; int v, n;
	if (!(i >> v >> ny.dag >> n) || v != VERSJON || ny.dag < 0 || n < 0 || n > MAKS) return false;
	while (n--)
	{
		int a, b, g, dager, nag;
		if (!(i >> a >> b >> g >> dager >> nag) || a < 0 || b <= a || g < 0 || g >= int(Grunn::Antall) ||
			dager < 0 || dager > DAGER || nag < 0 || nag > 1 || (!dager && !nag)) return false;
		if (!ny.uenige.emplace(Par(a,b), Strid{Grunn(g), dager, nag != 0}).second) return false;
	}
	bok = std::move(ny); return true;
}
}
