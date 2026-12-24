#include "Gjester.h"
#include <algorithm>

namespace gard::gjester
{
void Gjestebok::Oppdater(const nabo::Verden& v, const Hjem& vi)
{
	// fargene deles ut i samme rekkefølge som byene, så en by beholder sin når det kommer flere
	const std::vector<int> gamle = merker; const int gammel = egen; merker.clear(); nummer.clear(); navn.clear(); ute.clear(); egen = folkelag::Merke(*k, vi); std::vector<int> opptatt{egen};
	for (size_t i = 0; i < v.byer.size(); ++i) { const nabo::By& b = v.byer[i]; const int m = folkelag::Merke(*k, {b.fro, b.biom}, opptatt); merker.push_back(m); opptatt.push_back(m); nummer[b.fro] = int(i); navn[b.fro] = b.navn; for (const Innbygger& q : b.folk) if (q.fro != b.fro) ute[{q.fro, q.nr}] = {Rolle::Hjemme, int(i)}; }
	for (const nabo::Flokk& f : v.flokker) if (f.fra != nabo::VI) for (size_t i = 0; i < f.hvem.size(); ++i)
	{
		const Rolle r = f.aerend == nabo::Aerend::Handel && i == 0 ? Rolle::Handler : Rolle::Reisende; ute[{f.hvem[i].fro, f.hvem[i].nr}] = {r, f.fra};
	}
	if (egen != gammel || merker.size() < gamle.size() || !std::equal(gamle.begin(), gamle.end(), merker.begin())) sett.clear(); // en annen verden er lastet
}

Gjestebok::Sted Gjestebok::Hvor(const Innbygger& q) const
{
	if (const auto i = ute.find({q.fro, q.nr}); i != ute.end()) return i->second;
	const auto j = nummer.find(q.fro); return {Rolle::Hjemme, j == nummer.end() ? -1 : j->second};
}

const Gjest& Gjestebok::Finn(const Innbygger& q, bool vinter, Rolle rolle, int by)
{
	const Sted s{rolle, by};
	const auto n = std::make_tuple(q.fro, q.nr, q.alder, int(s.rolle), s.by, vinter); if (const auto i = sett.find(n); i != sett.end()) return i->second; if (sett.size() >= HUSKER) sett.clear();
	const Menneske m = folkelag::Innbygger(*k, {q.fro, q.biom}, q.nr, nabo::Levd(q.alder)); Gjest g; g.navn = m.navn; g.rolle = s.rolle; g.by = s.by;
	g.bakgrunn = folkelag::Bakgrunn(*k, m.person, m.yrke, int(q.biom), m.Barn(), m.utseende.fro, Bynavn(q));
	if (s.rolle == Rolle::Hjemme) g.drakt = utseende::Kle(*k, m.utseende, folkelag::Klaer(m, m.yrke, vinter));
	else if (s.rolle == Rolle::Handler) { g.drakt = utseende::Kle(*k, m.utseende, folkelag::Klaer(m, person::Fag::Ingen, vinter, "handler", Merke(s.by))); g.drakt.hals = {"skjerf"}; g.drakt.farge[int(drakt::Plass::Skjerf)] = Merke(s.by); }
	else if (s.rolle == Rolle::Fange)
	{
		g.drakt = utseende::Kle(*k, m.utseende, folkelag::Klaer(m, person::Fag::Ingen, vinter, "fange")); g.drakt.pynt.clear();
		for (const drakt::Plass p : {drakt::Plass::Topp, drakt::Plass::Arm, drakt::Plass::Lag, drakt::Plass::Bunn}) g.drakt.farge[int(p)] = drakt::Graatre; // også kåpa om vinteren, så de aldri ligner bygdas egne
	}
	else g.drakt = folkelag::Reisedrakt(*k, m, Merke(s.by), vinter, s.rolle == Rolle::Flyktning);
	return sett[n] = std::move(g);
}

Menneske Gjestebok::Innflytter(const Innbygger& q, const folkelag::Navneliste& tatt) const
{
	Menneske m = folkelag::Innbygger(*k, {q.fro, q.biom}, q.nr, nabo::Levd(q.alder)); m.bakgrunn = folkelag::Bakgrunn(*k, m.person, m.yrke, int(q.biom), m.Barn(), m.utseende.fro, Bynavn(q));
	if (std::find(tatt.begin(), tatt.end(), m.navn) != tatt.end()) m.navn = folkelag::LedigNavn(*k, m.kvinne, m.hjem, m.utseende.fro, tatt);
	return m;
}
}
