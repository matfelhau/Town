// Kroa i bygda: hvem som går dit om kvelden, de reisende som sover der, og det som blir igjen av kvelden når natten kommer. Selve kvelden regnes ut i Vertshus.*
// Folk velger selv. Den som mangler selskap eller moro når dagen er på hell, går hit framfor bålet, og den som er ledig, går når hen har lyst. Det må være plass, og ingen de hater kan sitte der.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
constexpr int GANG_KRO = 250; // så langt går noen for en kveld ute. En rute koster fem
constexpr int LYST = 45, LYST_SELSKAP = 20, LYST_VENN = 25; // prosent av kveldene en ledig vil ut, mer eller mindre for den selskapelige og den stille, og mer når en venn sitter der
constexpr int SITTER = 300;   // tikk ut i natten de reisende sitter før de legger seg

static bool PaaVei(const Folk& f, int id) { return f.plan.gjor == Gjor::Dekk && f.plan.behov != int(behov::Slag::Prat) && f.plan.hvor == int(behov::Sted::Vertshus) && f.plan.maal == id; }
bool Bygd::PaaKroa(const Folk& f) { return PaaVei(f, f.plan.maal) && f.plan.begynt && f.bane.empty() && !f.steg; }
std::vector<int> Bygd::Krogjester(int id) const { std::vector<int> ut; for (const Folk& f : folk) if (PaaVei(f, id) && PaaKroa(f)) ut.push_back(f.id); return ut; }

int Bygd::Kroa(int id) const { const int n = tikk % DOGN; return int(Krogjester(id).size()) + (Klokke() >= behov::KVELD && n < NATT + SITTER ? int(Overnatter(id).size()) : 0); }

// Handelsfolk som blir til neste morgen, eller venter på svar på et tilbud, sover på den første kroa
std::vector<Bygd::Reisende> Bygd::Overnatter(int id) const
{
	std::vector<Reisende> ut; const auto& alle = Alle(Slag::Kro); if (alle.empty() || alle[0] != id) return ut;
	for (const nabo::Flokk& f : utland.flokker) if (f.til == nabo::VI && f.fra >= 0 && !f.hjem && (f.vist || utland.tilbud.by == f.fra) && f.aerend == nabo::Aerend::Handel) for (const nabo::Innbygger& q : f.hvem) if (q.alder >= nabo::VOKSEN && int(ut.size()) < vertshus::REISENDE) ut.push_back({f.fra, &q});
	return ut;
}

// Om en ledig har lyst til å gå ut i kveld. Svaret er det samme hele kvelden, så lenge ingen venn kommer eller går
bool Bygd::Krolyst(const Folk& f) const
{
	if (f.barn || !Kroaapen() || Alle(Slag::Kro).empty()) return false;
	bool venn = false; for (const Folk& a : folk) venn |= PaaKroa(a) && person::Til(f.person, a.id) >= person::Forhold::Venn;
	uint32_t n = uint32_t(f.id) * 2654435761u ^ uint32_t(Dag()) * 0x9E3779B1u; n = (n ^ (n >> 15)) * 0x85EBCA6Bu; n ^= n >> 13;
	return int(n % 100) < LYST + LYST_SELSKAP * f.person.trekk[int(person::Akse::Selskap)] + (venn ? LYST_VENN : 0);
}

bool Bygd::VelgKro(Folk& f)
{
	if (f.barn || !Kroaapen() || Alle(Slag::Kro).empty() || Sengeliggende(f)) return false;
	Plan p; p.gjor = Gjor::Dekk; p.behov = int(behov::Slag::Moro); p.hvor = int(behov::Sted::Vertshus); p.igjen = behov::Dekker(behov::Sted::Vertshus, behov::Slag::Moro, false).tikk; int bd = GANG_KRO + 1; std::vector<int> kan;
	for (const int id : Alle(Slag::Kro))
	{
		const auto h = kroer.hus.find(id); const std::vector<int> ingen, &her = h == kroer.hus.end() ? ingen : h->second.gjester; if (std::find(her.begin(), her.end(), f.id) != her.end()) return false; // én tur hver kveld
		int tatt = int(her.size() + Overnatter(id).size()); bool vil = true;
		for (const Folk& a : folk) if (a.id != f.id && PaaVei(a, id)) { tatt += !a.plan.begynt; vil &= !f.unna.count(a.id) && person::Til(f.person, a.id) > person::Forhold::Fiende; }
		if (vil && tatt < vertshus::PLASSER) kan.push_back(id);
	}
	if (kan.empty()) return false;
	Vandre(f); while (iKoe && ferdig < GANG_KRO) Utover();
	for (const int id : kan) if (const int r = Naa(ting.at(id)); r >= 0 && avst[r] < bd && !Unngaas(f, id)) { bd = avst[r]; p.maal = id; p.rute = r; }
	return p.maal >= 0 && Sett(f, p);
}

void Bygd::InnPaaKroa(const Folk& f)
{
	auto& g = kroer.hus[f.plan.maal].gjester; if (int(g.size()) < vertshus::PLASSER && std::find(g.begin(), g.end(), f.id) == g.end()) g.push_back(f.id);
}

// Når natten kommer: de som var innom, ble bedre kjent, spiste av det bygda har til overs, og hørte på de reisende
void Bygd::Krokveld()
{
	std::erase_if(kroer.glad, [&](const auto& g) { return Dag() - g.second > vertshus::GLAD_DAGER; });
	for (const int id : Alle(Slag::Kro)) if (const auto h = kroer.hus.find(id); h != kroer.hus.end() || !Overnatter(id).empty()) Krokveld(id, kroer.hus[id]);
}
void Bygd::Krokveld(int id, vertshus::Hus& h)
{
	std::vector<vertshus::Gjest> l; const auto reisende = Overnatter(id);
	for (int n = 0; n < int(reisende.size()); ++n) l.push_back({n, true, false}); // de har med mat selv
	for (const int g : h.gjester) if (const Folk* f = Finn(g)) l.push_back({g, false, f->sult <= tall::METT - tall::MAALTID && FaarMat(*f)}); // et måltid skal aldri gå til spille
	h.gjester.clear(); if (l.empty()) return;
	const auto u = vertshus::Kveld(l, std::max(0, Mat() - vertshus::MATDAGER * MatPerDag()), vertshus::PLASSER, Kast()); const auto her = [&](int n) { return l[size_t(n)].reisende ? nullptr : Finn(l[size_t(n)].id); };
	for (const int n : u.spiser)
	{
		Folk& f = *her(n); Vare v = KAAL; for (const Vare q : {FISK, BAER}) if (Antall(q) > Antall(v)) v = q; TaVare(v, 1, false); // alltid av det bygda har mest av
		f.sult = std::min(tall::METT, f.sult + tall::MAALTID); ++f.doegn.maaltider; behov::Spiste(f.behov);
	}
	for (const auto& [a, b] : u.kjent) if (Folk *f = her(a), *m = her(b); f && m) Samtale(*f, *m);
	for (const int n : u.gladere) if (const Folk* f = her(n)) kroer.glad[f->id] = Dag();
	vertshus::Sist s; s.dag = Dag(); s.gjester = int(u.inne.size()); s.reisende = int(u.overnatter.size()); s.maaltider = int(u.spiser.size()); s.historie = u.historie;
	if (u.forteller >= 0) { const Reisende& r = reisende[size_t(l[size_t(u.forteller)].id)]; s.forteller = Navnet(*r.hvem); s.fra = utland.byer[size_t(r.by)].navn; }
	h.sist = std::move(s);
}
}
