// Når folk selv gjør en sti til grusvei og en grusvei til steinvei. Tallene står i Veivekst.h. De velger om morgenen, én strekning om gangen, og legger den som alt annet i Veiarbeid.cpp: når mat og hus ikke trenger dem.
#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard
{
using veinett::Rute;
static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};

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
	if (t.bred) // inn til husene som står nær nok, på begge sider. Er det åpent, legges én rute til: sør for en gate som går bortover, og øst for en som går opp
	{
		const std::vector<Rute> smal = u; u.clear(); med4 = vei; for (const Rute& r : smal) med4.insert(r); const std::set<Rute> gata = med4;
		const auto glipe = [&](Rute r, int a, int b) { for (int n = 1; n <= veivekst::GLIPE + 1; ++n) { const int x = r.first + a * n + HjorneX(), y = r.second + b * n + HjorneY(); if (Bygning(x, y)) return n - 1; if (!Fri(x, y)) break; } return -1; }; // ruter til huset på den siden, eller -1
		for (const Rute& r : smal)
		{
			const auto [x, y] = r; u.push_back(r); const bool bort = gata.count({x - 1, y}) || gata.count({x + 1, y}), opp = gata.count({x, y - 1}) || gata.count({x, y + 1});
			const auto side = [&](int a, int b) { const int her = glipe(r, a, b), der = glipe(r, -a, -b); for (int n = 1; n <= std::max(her, der); ++n) { if (n <= her && kan({x + a * n, y + b * n})) ta({x + a * n, y + b * n}); if (n <= der && kan({x - a * n, y - b * n})) ta({x - a * n, y - b * n}); } if (her < 0 && der < 1 && kan({x + a, y + b})) ta({x + a, y + b}); };
			if (bort) side(0, 1); if (opp) side(1, 0); if (bort && opp && kan({x + 1, y + 1})) ta({x + 1, y + 1});
		}
	}
	if (int(u.size()) > raad) u.resize(size_t(raad)); for (auto& [x, y] : u) { x += HjorneX(); y += HjorneY(); } return u;
}

// Står det en bygning i ruten? Trær, stein, planter, jorder og bålet er ikke det
bool Bygd::Bygning(int x, int y) const
{
	const Ting* t = Paa(x, y); if (!t) return false; switch (t->slag) { case Slag::Tre: case Slag::Berg: case Slag::Aaker: case Slag::Plante: case Slag::Spire: case Slag::Haug: case Slag::Baal: case Slag::Fakkel: case Slag::Sted: case Slag::Mur: case Slag::Port: case Slag::Brygge: return false; default: return true; }
}

// Rutene i torget som mangler, innenfra og ut, og så mange som steinen rekker til
std::vector<std::pair<int, int>> Bygd::Torgutvei(const veivekst::Trinn& t) const
{
	using namespace veivekst; const auto& baal = Alle(Slag::Baal); if (baal.empty() || int(folk.size()) < t.folk || bytrinnet.trinn < t.by) return {};
	const int raad = std::min((Steinrest() - t.spar) / veinett::Koster(t.slag).antall, veinett::MAKS_FORSLAG); if (raad < veinett::MIN_FORSLAG) return {};
	const Ting& b = ting.at(baal[0]); std::vector<std::pair<int, int>> u, ko{{0, 0}}; std::set<std::pair<int, int>> med{{0, 0}};
	const auto ledig = [&](int dx, int dy) { return Oval(dx, dy, TORG_LANGT_B, TORG_LANGT_H) && Fri(b.x + dx, b.y + dy) && !Bygning(b.x + dx, b.y + dy); };
	const auto inntil = [&](int x, int y) { for (int n = 1; n <= GLIPE; ++n) for (int i = 0; i < 4; ++i) if (Bygning(x + DX[i] * n, y + DY[i] * n)) return true; return false; };
	for (size_t k = 0; k < ko.size(); ++k) for (int i = 0; i < 4; ++i) if (const int dx = ko[k].first + DX[i], dy = ko[k].second + DY[i]; !med.count({dx, dy}) && ledig(dx, dy) && (Oval(dx, dy, TORG_B, TORG_H) || inntil(b.x + dx, b.y + dy))) { med.insert({dx, dy}); ko.push_back({dx, dy}); }
	const auto fast = [&](int dx, int dy) { return med.count({dx, dy}) || Bygning(b.x + dx, b.y + dy); }; // hakk og hull med torg eller hus på to motsatte sider tettes, så det ikke blir fliker av gress
	for (bool flere = true; flere;) { flere = false; for (int dy = -TORG_LANGT_H; dy <= TORG_LANGT_H; ++dy) for (int dx = -TORG_LANGT_B; dx <= TORG_LANGT_B; ++dx) if (!med.count({dx, dy}) && ledig(dx, dy) && ((fast(dx - 1, dy) && fast(dx + 1, dy)) || (fast(dx, dy - 1) && fast(dx, dy + 1)))) { med.insert({dx, dy}); ko.push_back({dx, dy}); flere = true; } }
	std::stable_sort(ko.begin(), ko.end(), [](const auto& p, const auto& q) { return p.first * p.first + p.second * p.second < q.first * q.first + q.second * q.second; });
	for (const auto& [dx, dy] : ko) if (const int x = b.x + dx, y = b.y + dy; !Oval(dx, dy, PLASS_B, PLASS_H) && HindringVei(x, y, t.slag) == Byggfeil::Ingen && !Gravmark(x, y)) u.push_back({x, y});
	if (int(u.size()) > raad) u.resize(size_t(raad)); return u;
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
