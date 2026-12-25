// Husene i bygda: å bygge dem ut, reparere dem og holde av ved til nettene. Hva hver del koster og gir, står i Husbygg.*, og her er det som gjelder kartet, varene og folkene.
#include "Bygd.h"

#include <algorithm>

namespace gard
{
using husbygg::Del;

const husbygg::Hus& Bygd::Huset(int id) const { static const husbygg::Hus gammelt = husbygg::Gammelt(); const auto i = hus.find(id); return i == hus.end() ? gammelt : i->second; }
int Bygd::Sengene() const { int n = 0; for (int id : Alle(Slag::Hus)) n += husbygg::Senger(Huset(id)); return n; }
int Bygd::Bor(int id) const { int n = 0; for (const auto& [f, h] : Hjemmene()) n += h == id; return n; }

// ------------------------------------------------ byggeplassene
bool Bygd::Bygges(const Ting& t) const { return t.slag == Slag::Tomt || (t.slag == Slag::Hus && Huset(t.id).bygger != Del::Ingen) || Trinnet(t.id).bygger || Murarbeid(t); }
bool Bygd::Boligarbeid(const Ting& t) const { return t.slag == Slag::Hus || (t.slag == Slag::Tomt && t.blir == Slag::Hus) || Trinnet(t.id).bygger; } // også et lager eller en hytte som oppgraderes. Ingen fryser for et større lager heller
std::vector<int> Bygd::Byggeplasser() const
{
	std::vector<int> u = Alle(Slag::Tomt); const size_t n = u.size(); for (int id : Alle(Slag::Hus)) if (Huset(id).bygger != Del::Ingen) u.push_back(id);
	std::inplace_merge(u.begin(), u.begin() + std::ptrdiff_t(n), u.end()); const size_t m = u.size(); for (Slag s : {Slag::Mur, Slag::Port, Slag::Brygge}) for (int id : Alle(s)) if (Murarbeid(ting.at(id))) u.push_back(id);
	for (const auto& [id, s] : trinn) if (s.bygger) u.push_back(id);
	if (u.size() > m) std::sort(u.begin(), u.end());
	return u;
}

husbygg::Kost Bygd::Trengs(const Ting& t) const
{
	if (t.slag == Slag::Hus) return husbygg::Koster(Huset(t.id), Huset(t.id).bygger);
	if (Trinnet(t.id).bygger) return Tallene(t.slag, Trinnet(t.id).nivaa + 1)->kost;
	husbygg::Kost k; if (t.slag != Slag::Tomt) return k;
	Pris(t.blir, k.ved, k.stein); k.arbeid = Arbeid(t.blir); if (t.blir == Slag::Hus && hus.count(t.id)) k = {tall::HUS_VED, tall::HUS_STEIN, tall::ARBEID_HUS}; // satt ned før husene kunne bygges ut
	return k;
}

int Bygd::Byggere(int id, const Folk* uten) const { int n = 0; for (const Folk& a : folk) n += &a != uten && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Bygg && a.plan.maal == id; return n; }
void Bygd::Brukt(Ting& t) { byggved += t.varer[VED]; for (int v = 0; v < VARER; ++v) { brukt[v] += t.varer[v]; t.varer[v] = 0; } }

// Arbeidet på huset er slutt. De som bygde eller bar materialer dit, finner på noe annet
void Bygd::Slepp(int id)
{
	for (Folk& f : folk) { const bool hit = f.tilTomt == id || (f.plan.jobb == Jobb::Bygg && f.plan.gjor == Gjor::Arbeid && f.plan.maal == id) /* de som bare henter noe på lageret til et annet sted, går videre */; if (f.tilTomt == id) f.tilTomt = -1; if (hit) Avbryt(f, false); }
}

// Et hus er ikke verdt at noen fryser. Om høsten og vinteren blir det liggende ved til alle nettene fram til våren.
// Den som reparerer, regner med det huset sparer når det er helt, så et lekt tak kan komme foran et nytt rom
int Bygd::Vedreserve(const Ting& t) const
{
	if (!Boligarbeid(t) && !ErMur(t.blir)) return 0; const int til = DagerTilVinter(); if (til > AARSDAGER) return 0;
	const int netter = til ? Vinterdager() : 4 * AARSDAGER - (Dag() - 1 - nullDag) % (4 * AARSDAGER); // med den som kommer
	int sum = netter * ((int(folk.size()) > Sengene() ? tall::VED_BAAL : 0) + (t.slag == Slag::Tomt && t.blir == Slag::Hus ? husbygg::VED : 0));
	for (int id : Alle(Slag::Hus)) // et større hus brenner mer når det er ferdig, også de andre som er i gang, og alle slites utover vinteren
	{
		husbygg::Hus naa = Huset(id), siden = naa; const bool rep = id == t.id && naa.bygger == Del::Reparasjon; husbygg::Bygg(siden, siden.igjen, Dag());
		if (til) for (int d = 0; d < til; ++d) for (auto* h : {&naa, &siden}) husbygg::NyDag(*h, d + 1 == til, false, true);
		for (int n = 0; n < netter; ++n) { sum += rep ? husbygg::VedPerNatt(siden) : std::max(husbygg::VedPerNatt(naa), husbygg::VedPerNatt(siden)); for (auto* h : {&naa, &siden}) husbygg::NyDag(*h, true, false, true); }
	}
	sum = Vinterved(sum); const int plass = Lagerplass(); return til ? std::min(sum, plass * 9 / 10) : sum; // om høsten kan det hogges mer, og et fullt lager skal ikke stoppe arbeidet
}

// ------------------------------------------------ det spilleren gjør
husbygg::Feil Bygd::HindringUt(int id, Del d) const
{
	const auto i = ting.find(id); if (i == ting.end() || i->second.slag != Slag::Hus) return husbygg::Feil::Finnes;
	const Ting& t = i->second; const husbygg::Hus& h = Huset(id); if (const auto f = husbygg::Hindring(h, d); f != husbygg::Feil::Ingen) return f;
	const auto r = husbygg::Plass(h, d, t.x, t.y); if (!r.b) return husbygg::Feil::Ingen;
	const Byggfeil f = r.x < 0 || r.x + r.b > B ? Byggfeil::Opptatt : Hindret(Slag::Hus, r.x, r.y, r.b, r.h); return f == Byggfeil::Ingen ? husbygg::Feil::Ingen : f == Byggfeil::Stenger ? husbygg::Feil::Stenger : husbygg::Feil::IngenPlass;
}

bool Bygd::ByggUt(int id, Del d)
{
	if (HindringUt(id, d) != husbygg::Feil::Ingen) return false;
	const auto r = husbygg::Plass(Huset(id), d, ting.at(id).x, ting.at(id).y); if (!husbygg::Start(hus.at(id), d)) return false;
	if (!r.b) return true;
	// plassen tas med en gang. Var den fri til rommet var ferdig, kunne noen satt noe der imens
	for (int y = r.y; y < r.y + r.h; ++y) for (int x = r.x; x < r.x + r.b; ++x) if (oppslag[y * B + x]) TaBort(oppslag[y * B + x]);
	Ting& t = ting.at(id); t.x = std::min(t.x, r.x); t.b += r.b;
	for (int y = r.y; y < r.y + r.h; ++y) for (int x = r.x; x < r.x + r.b; ++x) { oppslag[y * B + x] = id; dekket[y * B + x] = 1; }
	Byttet(t, Slag::Hus); return true;
}

bool Bygd::StansUt(int id)
{
	const auto i = ting.find(id); const auto j = hus.find(id); if (strid.flokk || i == ting.end() || j == hus.end() || i->second.slag != Slag::Hus) return false;
	const Del d = j->second.bygger; if (!husbygg::Stans(j->second)) return false;
	Ting& t = i->second;
	if (d == Del::RomHoyre || d == Del::RomVenstre)
	{
		const int x0 = d == Del::RomVenstre ? t.x : t.x + t.b - husbygg::ROM_B; t.b -= husbygg::ROM_B; if (d == Del::RomVenstre) t.x += husbygg::ROM_B;
		for (int y = t.y; y < t.y + t.h; ++y) for (int x = x0; x < x0 + husbygg::ROM_B; ++x) { const int r = y * B + x; oppslag[r] = dekket[r] = 0; if (!vann[r] && kjent[r]) { sperret[r] = 0; Aapnet(r); } }
	}
	Byttet(t, Slag::Hus); Slepp(id); int varer[VARER]; for (int v = 0; v < VARER; ++v) { varer[v] = t.varer[v]; t.varer[v] = 0; }
	const int x = t.x, y = t.y; for (int v = 0; v < VARER; ++v) Dropp(x, y, v, varer[v]);
	return true;
}

bool Bygd::Stell(int id, husbygg::Tak tak, husbygg::Dor dor, int pynt, bool speilvendt)
{
	const auto i = ting.find(id); const auto j = hus.find(id); if (i == ting.end() || j == hus.end() || i->second.slag != Slag::Hus) return false;
	if (int(tak) < 0 || tak >= husbygg::Tak::Antall || int(dor) < 0 || dor >= husbygg::Dor::Antall || pynt < 0 || pynt > husbygg::ALL_PYNT) return false;
	husbygg::Hus& h = j->second; h.tak = tak; h.dor = dor; h.pynt = pynt; h.speilvendt = speilvendt; stelt.insert(id); return true;
}

Del Bygd::Raad(int id) const
{
	const auto i = ting.find(id); if (i == ting.end() || i->second.slag != Slag::Hus) return Del::Ingen;
	int bor = 0, venter = 0; for (const auto& [f, h] : Hjemmene()) if (h == id) for (const Folk& a : folk) if (a.id == f) { ++bor; venter += a.partner > a.id; } // hvert par kan få et barn til
	const auto kan = [&](Del d) { return HindringUt(id, d) == husbygg::Feil::Ingen; }; return husbygg::Raad(Huset(id), bor, venter, kan(Del::RomHoyre), kan(Del::RomVenstre));
}

// ------------------------------------------------ hver morgen
void Bygd::MeldHus(Hendelse::Slag s, const Ting& t) { Meld(s); Hendelse& h = hendelser.back(); h.x = t.x + t.b / 2; h.y = t.y + t.h; }

// Vær og vinter sliter. De som har jobben Bygg, ser etter slitte hus selv, så ingen må gå rundt og lete etter dem
void Bygd::Husmorgen()
{
	std::set<int> sovested; for (const Folk& f : folk) if (f.plan.gjor == Gjor::Sov) sovested.insert(f.plan.maal);
	bool bygger = false; for (const Folk& f : folk) bygger |= !f.barn && f.jobb == Jobb::Bygg;
	for (int id : Alle(Slag::Hus))
	{
		husbygg::Hus& h = hus.at(id);
		if (husbygg::NyDag(h, Tid() == Aarstid::Vinter, false, sovested.count(id) > 0)) MeldHus(husbygg::Standen(h) == husbygg::Stand::Lekk ? Hendelse::Lekk : Hendelse::Slitt, ting.at(id));
		if (bygger && h.bygger == Del::Ingen) husbygg::Start(h, Del::Reparasjon); // går bare når huset er slitt
	}
}
}
