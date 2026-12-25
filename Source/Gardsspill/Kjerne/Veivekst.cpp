// Når folk selv gjør en sti til grusvei og en grusvei til steinvei. Tallene står i Veivekst.h. De velger om morgenen, én strekning om gangen, og legger den som alt annet i Veiarbeid.cpp: når mat og hus ikke trenger dem.
#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard
{
using veinett::Rute;

namespace veivekst
{
void Skriv(std::ostream& ut, const Tilstand& t) { ut << VERSJON << ' ' << t.neste << ' '; sti::Skriv(ut, t.trafikk); }
bool Les(std::istream& inn, Tilstand& t) { int v = 0; Tilstand ny; if (!(inn >> v >> ny.neste) || v != VERSJON || ny.neste < 0 || !sti::Les(inn, ny.trafikk)) return false; t = std::move(ny); return true; }
}

// Steinen lageret har til overs når det byggeplassene mangler, er trukket fra
int Bygd::Steinrest() const { int n = Antall(STEIN); for (const int id : Byggeplasser()) { const Ting& q = ting.at(id); n -= std::max(0, Trengs(q).stein - Kommet(q, STEIN)); } return n; }

// Strekningen folk helst vil gjøre om til trinnet nå, i den rekkefølgen man går. Den er kortere når steinen ikke rekker, og tom når det ikke er noe å gjøre
std::vector<std::pair<int, int>> Bygd::Veiutvei(const veivekst::Trinn& t) const
{
	if (int(folk.size()) < t.folk || bytrinnet.trinn < t.by) return {};
	const int raad = (Steinrest() - t.spar) / veinett::Koster(t.slag).antall; if (raad < veinett::MIN_FORSLAG) return {};
	std::map<Rute, int> slitte; std::set<Rute> vei; const int fra = t.skritt * sti::SKRITT; const bool grus = t.slag == veinett::Slag::Grus;
	const auto med = [&](int x, int y, int s) { if (s >= fra && HindringVei(x + HjorneX(), y + HjorneY()) == Byggfeil::Ingen && !Gravmark(x + HjorneX(), y + HjorneY())) slitte[{x, y}] = std::min(veinett::MEST_SLITT, s / fra); };
	if (grus) stier.HverSlitt(med); else veivekst.trafikk.HverSlitt(med);
	for (const auto& [r, s] : veier.lagt) if (grus || s != veinett::Slag::Grus) vei.insert(r);
	// Går den på skrå, legges hjørnet også, det mest slitte av de to. Ellers ligger rutene som løse flekker
	std::vector<Rute> u; std::set<Rute> med4 = vei; const auto kan = [&](Rute r) { return HindringVei(r.first + HjorneX(), r.second + HjorneY()) == Byggfeil::Ingen && !Gravmark(r.first + HjorneX(), r.second + HjorneY()); };
	const auto ta = [&](Rute r) { if (med4.insert(r).second) u.push_back(r); };
	for (const auto& [x, y] : veinett::Forslag(slitte, vei))
	{
		const bool inntil = med4.count({x + 1, y}) || med4.count({x - 1, y}) || med4.count({x, y + 1}) || med4.count({x, y - 1}); Rute best; int mest = -1;
		if (!inntil) for (const int a : {-1, 1}) for (const int b : {-1, 1}) if (med4.count({x + a, y + b})) for (const Rute& r : {Rute(x + a, y), Rute(x, y + b)}) if (const int s = stier.Slitt(r.first, r.second) + veivekst.trafikk.Slitt(r.first, r.second); s > mest && kan(r)) { mest = s; best = r; }
		if (mest >= 0) ta(best); ta({x, y});
	}
	if (int(u.size()) > raad) u.resize(size_t(raad)); for (auto& [x, y] : u) { x += HjorneX(); y += HjorneY(); } return u;
}

void Bygd::Veimorgen()
{
	const bool vinter = Tid() == Aarstid::Vinter; veivekst.trafikk.Morgen(vinter);
	if (!veier.bestilt.empty()) { veivekst.neste = std::max(veivekst.neste, Dag() + veivekst::PAUSE); return; }
	if (vinter || strid.flokk || Dag() < veivekst.neste || Mat() < MatPerDag() * veivekst::MATDAGER) return;
	for (const veivekst::Trinn& t : veivekst::TRINN) if (const auto u = Veiutvei(t); !u.empty())
	{
		const bool foerste = std::none_of(veier.lagt.begin(), veier.lagt.end(), [&](const auto& p) { return p.second == t.slag; }); if (!LeggVei(u, t.slag)) continue;
		if (foerste) { Si(Hendelse::Nytt, t.nytt, nullptr); hendelser.back().x = u[u.size() / 2].first; hendelser.back().y = u[u.size() / 2].second; } return;
	}
}
}
