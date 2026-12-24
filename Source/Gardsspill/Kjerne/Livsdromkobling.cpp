#include "Livsdromkobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::livsdrom
{
constexpr int DEL = 1, GRENSE = 1000000;

bool Naadde(const Liv& l) { return l.fase == Fase::Tom || l.fase == Fase::Naadd; }

void LesBygd(Kobling& k, const Bygd& g, uint32_t fro, const std::set<int>& fikkEgenSmie)
{
	const int dag = g.tikk / DOGN;
	if (dag <= k.dag) return;
	k.dag = dag;
	for (const auto* liste : {&g.graver,&g.savnede})
		for (const auto& grav : *liste)
			if (k.folk.contains(grav.hvem.id)) k.dode.insert(grav.hvem.id);
	// På reise beholder de drømmen. Fravær er ikke et dødsfall.
	for (const Folk& f : g.folk)
	{
		if (f.barn || k.dode.contains(f.id)) continue;
		auto& l = k.folk[f.id];
		Dag d;
		d.voksen = true; d.gammel = f.gammel;
		d.lyst = l.maal;
		if (d.lyst == Maal::Ingen) d.lyst = f.person.trekk[int(person::Akse::Ute)] > 0 ? Maal::Hav : Maal::Smie;
		d.vaarstart = dag % (4*tall::AARSDAGER) == 0;
		d.overskudd = !f.syk.tyngde && f.person.trekk[int(person::Akse::Flid)] > 0;
		if (fikkEgenSmie.contains(f.id)) d.naadde = Maal::Smie;
		if (d.lyst == Maal::Hav && g.BiomPaa(f.x,f.y) == Biom::Kyst) d.naadde = Maal::Hav;
		Morgen(l,d,fro ^ uint32_t(f.id));
	}
}

void Skriv(std::ostream& o, const Kobling& k)
{
	o << DEL << ' ' << k.dag << ' ' << k.folk.size() << ' ';
	for (const auto& [id,l] : k.folk)
	{
		o << id << ' ' << int(k.dode.contains(id)) << ' ';
		Skriv(o,l);
	}
}

bool Les(std::istream& i, Kobling& k)
{
	int v,n;
	Kobling ny;
	if (!(i >> v >> ny.dag >> n) || v != DEL || ny.dag < -1 || n < 0 || n > GRENSE || (ny.dag < 0 && n)) return false;
	for (int j = 0; j < n; ++j)
	{
		int id,dod;
		Liv l;
		if (!(i >> id >> dod) || id < 0 || dod < 0 || dod > 1 || !Les(i,l) || l.maal == Maal::Ingen
			|| !ny.folk.emplace(id,l).second) return false;
		if (dod) ny.dode.insert(id);
	}
	k = std::move(ny);
	return true;
}
}
