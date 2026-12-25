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
	std::map<Rute, int> slitte; std::set<Rute> vei; const int fra = t.skritt * sti::SKRITT; const bool grus = t.slag == veinett::Slag::Grus, gate = t.slag == veinett::Slag::Gate; const auto& baal = Alle(Slag::Baal); if (t.naer && baal.empty()) return {};
	const auto naer = [&](Rute r) { if (!t.naer) return true; const Ting& b = ting.at(baal[0]); return std::max(std::abs(r.first + HjorneX() - b.x), std::abs(r.second + HjorneY() - b.y)) <= t.naer; };
	const auto kan = [&](Rute r) { return naer(r) && HindringVei(r.first + HjorneX(), r.second + HjorneY(), t.slag) == Byggfeil::Ingen && !Gravmark(r.first + HjorneX(), r.second + HjorneY()); };
	const auto steinlagt = [&](Rute r) { const auto i = veier.lagt.find(r); return i != veier.lagt.end() && i->second == veinett::Slag::Vei; }; // en gate begynner alltid som steinvei
	const auto med = [&](int x, int y, int s) { if (s >= fra && (!gate || steinlagt({x, y})) && kan({x, y})) slitte[{x, y}] = std::min(veinett::MEST_SLITT, s / fra); };
	if (grus) stier.HverSlitt(med); else veivekst.trafikk.HverSlitt(med);
	for (const auto& [r, s] : veier.lagt) if (veinett::Rang(s) >= veinett::Rang(t.slag)) vei.insert(r);
	// Går den på skrå, legges hjørnet også, det mest slitte av de to. Ellers ligger rutene som løse flekker
	std::vector<Rute> u; std::set<Rute> med4 = vei;
	const auto ta = [&](Rute r) { if (med4.insert(r).second) u.push_back(r); };
	for (const auto& [x, y] : veinett::Forslag(slitte, vei))
	{
		const bool inntil = med4.count({x + 1, y}) || med4.count({x - 1, y}) || med4.count({x, y + 1}) || med4.count({x, y - 1}); Rute best; int mest = -1;
		if (!inntil) for (const int a : {-1, 1}) for (const int b : {-1, 1}) if (med4.count({x + a, y + b})) for (const Rute& r : {Rute(x + a, y), Rute(x, y + b)}) if (const int s = stier.Slitt(r.first, r.second) + veivekst.trafikk.Slitt(r.first, r.second); s > mest && kan(r)) { mest = s; best = r; }
		if (mest >= 0) ta(best); ta({x, y});
	}
	if (t.bred) // naboen på den ene siden, den samme hele veien: sør for en gate som går bortover, og øst for en som går opp
	{
		const std::vector<Rute> smal = u; u.clear(); med4 = vei; for (const Rute& r : smal) med4.insert(r); const std::set<Rute> gata = med4;
		for (const Rute& r : smal)
		{
			const auto [x, y] = r; u.push_back(r); const bool bort = gata.count({x - 1, y}) || gata.count({x + 1, y}), opp = gata.count({x, y - 1}) || gata.count({x, y + 1});
			if (bort && kan({x, y + 1})) ta({x, y + 1}); if (opp && kan({x + 1, y})) ta({x + 1, y}); if (bort && opp && kan({x + 1, y + 1})) ta({x + 1, y + 1});
		}
	}
	if (int(u.size()) > raad) u.resize(size_t(raad)); for (auto& [x, y] : u) { x += HjorneX(); y += HjorneY(); } return u;
}

// Rutene i torget som mangler, i ring rundt bålet, og så mange som steinen rekker til
std::vector<std::pair<int, int>> Bygd::Torgutvei(const veivekst::Trinn& t) const
{
	const auto& baal = Alle(Slag::Baal); if (baal.empty() || int(folk.size()) < t.folk || bytrinnet.trinn < t.by) return {};
	const int raad = std::min((Steinrest() - t.spar) / veinett::Koster(t.slag).antall, veinett::MAKS_FORSLAG); if (raad < veinett::MIN_FORSLAG) return {};
	const Ting& b = ting.at(baal[0]); std::vector<std::pair<int, int>> u; const auto se = [&](int dx, int dy) { const int x = b.x + dx, y = b.y + dy; if (veivekst::Torg(dx, dy) && HindringVei(x, y, t.slag) == Byggfeil::Ingen && !Gravmark(x, y)) u.push_back({x, y}); };
	for (int n = 1; n <= veivekst::TORG_B; ++n) // innenfra og ut
	{
		for (int i = -n; i < n; ++i) se(i, -n); for (int i = -n; i < n; ++i) se(n, i); for (int i = n; i > -n; --i) se(i, n); for (int i = n; i > -n; --i) se(-n, i);
	}
	if (int(u.size()) < veinett::MIN_FORSLAG) return {}; if (int(u.size()) > raad) u.resize(size_t(raad)); return u;
}

const char* Bygd::Veiord(int r) const
{
	const auto i = veier.bestilt.find(Veisted(r)); const veinett::Slag s = i == veier.bestilt.end() ? veinett::Slag::Vei : i->second.slag;
	return s == veinett::Slag::Grus ? "Laying gravel" : s == veinett::Slag::Gate ? "Paving a street" : "Laying a road";
}

void Bygd::Veimorgen()
{
	const bool vinter = Tid() == Aarstid::Vinter; veivekst.trafikk.Morgen(vinter);
	if (!veier.bestilt.empty()) { veivekst.neste = std::max(veivekst.neste, Dag() + veivekst::PAUSE); return; }
	if (vinter || strid.flokk || Dag() < veivekst.neste || Mat() < MatPerDag() * veivekst::MATDAGER) return;
	const auto ny = [&](const std::vector<std::pair<int, int>>& u, const veivekst::Trinn& t, const char* nytt)
	{
		const bool foerste = std::none_of(veier.lagt.begin(), veier.lagt.end(), [&](const auto& p) { return p.second == t.slag; }); if (u.empty() || !LeggVei(u, t.slag)) return false;
		if (foerste) { Si(Hendelse::Nytt, nytt, nullptr); hendelser.back().x = u[u.size() / 2].first; hendelser.back().y = u[u.size() / 2].second; } return true;
	};
	if (ny(Torgutvei(veivekst::TRINN[0]), veivekst::TRINN[0], veivekst::TORGNYTT)) return;
	for (const veivekst::Trinn& t : veivekst::TRINN) if (ny(Veiutvei(t), t, t.nytt)) return;
}
}
