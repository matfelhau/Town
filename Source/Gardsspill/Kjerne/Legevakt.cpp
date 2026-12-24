// Legehytta i bygda: hvem som er såret eller syk, hvem som ligger der, og hvordan legen steller dem. Reglene for sårene står i Lege.*, og for feberen i Sykdom.*
// Folk velger selv om de holder sengen. Den som gjør det, legger seg i hytta når det er en lege der og plass, ellers hjemme.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
void Bygd::Saare(Folk& f, int skade)
{
	const auto var = lege::Trinnet(f.saar); lege::Saaret(f.saar, skade);
	if (var < lege::Trinn::Livsfarlig && lege::Trinnet(f.saar) == lege::Trinn::Livsfarlig) Si(Hendelse::Varsel, f.navn + " is badly wounded and needs care", &f);
}
bool Bygd::Holdersengen(const Folk& f) const { return lege::Ligger(f.saar, f.person.trekk[int(person::Akse::Flid)]); }
bool Bygd::Sengeliggende(const Folk& f) const { return Holdersengen(f) || !sykdom::Arbeider(f.syk, sykvalg) || (Bitt(f) && sykvalg == sykdom::Valg::Hjemme /* giften, se Villmarken.cpp */); }
int Bygd::Pleiebehov(const Folk& f) const { return std::max(f.saar.betent ? std::max(f.saar.dybde, lege::LIVSFARLIG) : f.saar.dybde, f.syk.tyngde); }
static lege::Pasient Pasienten(const Bygd& g, const Folk& f) { return {f.id, g.Pleiebehov(f), f.barn, person::Fase(f.person, f.alder) == person::Livsfase::Skropelig}; }

std::vector<int> Bygd::Leger(int hytte) const { std::vector<int> ut; for (const Folk& f : folk) if (f.hytte == hytte && f.jobb == Jobb::Lege && !Sengeliggende(f)) ut.push_back(f.id); return ut; }
std::vector<int> Bygd::Pasienter(int hytte) const
{
	std::vector<lege::Pasient> l; for (const Folk& f : folk) if (f.plan.gjor == Gjor::Sov && f.plan.maal == hytte) l.push_back(Pasienten(*this, f));
	return lege::Forst(std::move(l), lege::SENGER);
}

// En seng i den nærmeste hytta med en lege. Trenger flere en seng enn det er plass til, får de som har det verst, gå først
bool Bygd::VelgSykeseng(Folk& f, Plan& p) const
{
	if (Alle(Slag::Legehytte).empty() || !Sengeliggende(f)) return false;
	std::vector<int> apne; for (int id : Alle(Slag::Legehytte)) if (!Leger(id).empty()) apne.push_back(id);
	std::vector<lege::Pasient> l; for (const Folk& a : folk) if (Sengeliggende(a)) l.push_back(Pasienten(*this, a));
	const auto faar = lege::Forst(std::move(l), int(apne.size()) * lege::SENGER); if (std::find(faar.begin(), faar.end(), f.id) == faar.end()) return false;
	int bd = 1 << 29; for (int id : apne)
	{
		const int r = Naa(ting.at(id)); if (r < 0 || Til(r) >= bd || Unngaas(f, id)) continue;
		int n = 0; for (const Folk& a : folk) n += a.id != f.id && a.plan.gjor == Gjor::Sov && a.plan.maal == id;
		if (n < lege::SENGER) { bd = Til(r); p.maal = id; p.rute = r; }
	}
	return bd < 1 << 29;
}

// Legen steller den som har det verst først, og rekker bare så mange om dagen. Hvor mange det er blitt i dag, står i mengde. hvor i planen er pasienten
bool Bygd::VelgStell(Folk& f, const Ting& h)
{
	int andre = 0; const auto tatt = [&](int id) { return std::any_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Lege && a.plan.hvor == id; }); };
	for (const Folk& a : folk) andre += a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Lege && a.plan.maal == h.id;
	f.grunn = Grunn::IngenSyke; f.neste = tikk + 20; if (h.mengde + andre >= int(Leger(h.id).size()) * lege::PASIENTER) return false;
	for (int id : Pasienter(h.id)) if (const Folk& q = *Finn(id); !q.stelt && q.bane.empty() && !q.steg && !tatt(id))
	{
		Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Lege; p.maal = h.id; p.rute = Naa(h); p.hvor = id; p.igjen = tall::ARBEID_STELL; return p.rute >= 0 && !Unngaas(f, h.id) && Sett(f, p);
	}
	return false;
}
void Bygd::Stell(Folk& f, Ting& h)
{
	Folk* q = Finn(f.plan.hvor); if (!q || q->stelt || q->plan.gjor != Gjor::Sov || q->plan.maal != h.id) { Avbryt(f, false); return; } // hen har stått opp for å spise, og legen venter på neste
	if (f.plan.igjen > 0) return;
	q->stelt = true; ++h.mengde; f.plan.begynt = false; Avbryt(f, false);
}

lege::Dogn Bygd::Saardogn(const Folk& f) const
{
	return {f.barn, person::Fase(f.person, f.alder) == person::Livsfase::Skropelig, Holdersengen(f), f.stelt, f.kulde > 0, f.sult < tall::SULT_SVAK};
}
std::string Bygd::Saartekst(const Folk& f) const { const std::string r = lege::Raad(f.saar, Saardogn(f)); return r.empty() ? r : std::string(lege::Navn(f.saar)) + ": " + r; }

// Hver morgen, etter livslop og feberen: sårene. Gir true når noen døde. Etterpå er ingen stelt ennå
bool Bygd::Saarene(bool doede, const Doegnet& natt)
{
	std::vector<lege::En> l; bool noen = false;
	for (Folk& f : folk) { lege::Dogn d = Saardogn(f); if (const auto n = natt.find(f.id); n != natt.end()) d.sulten |= n->second.d.sulten > 0; noen |= f.saar.dybde > 0; l.push_back({f.id, &f.saar, &f.person, d}); }
	const lege::Morgen m = noen ? lege::NyMorgen(l, doede, Kast()) : lege::Morgen{};
	for (Folk& f : folk) f.stelt = false; for (int id : Alle(Slag::Legehytte)) ting.at(id).mengde = 0;
	for (const auto& n : m.nytt) if (const Folk* f = Finn(n.id)) Si(n.slag == lege::Nytt::Betent || n.slag == lege::Nytt::Doende ? Hendelse::Varsel : Hendelse::Nytt, lege::Tekst(f->navn, n), f);
	if (m.dod >= 0) { Gravlegg(Bort(m.dod, person::Dodsfall::Angrep)); Verger(); }
	return m.dod >= 0;
}

// ------------------------------------------------ lagring
void Bygd::SkrivLege(std::ostream& o) const
{
	const auto en = [&](const std::vector<Folk>& l) { for (const Folk& f : l) { o << f.evne[int(Jobb::Lege)] << ' ' << f.stelt << ' '; lege::Skriv(o, f.saar); } }; en(folk); for (const Ferd& f : ferder) en(f.folk);
}
bool Bygd::LesLege(std::istream& i)
{
	for (Folk* f : AlleFolk()) if (!(i >> f->evne[int(Jobb::Lege)] >> f->stelt) || f->evne[int(Jobb::Lege)] < 0 || !lege::Les(i, f->saar)) return false;
	return true;
}
}
