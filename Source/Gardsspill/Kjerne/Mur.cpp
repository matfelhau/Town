// Mur av stokker og port. Hver rute mur er sin egen ting, så den kan bygges, skades og rives hver for seg. Porten er to ruter, og alle herfra går rett gjennom den.
// Muren stenger aldri bygda inne: den ruten som ville lukket ringen, blir nektet, og der kan det stå en port. Det gjelder også hus og trær som ville stengt utgangen.
// Fienden er det Slagene.cpp som slipper inn. Porten er stengt for dem når noen rakk å lukke den. Ellers står den åpen.
#include "Bygd.h"

#include <algorithm>
#include <cstdlib>
#include <unordered_set>

namespace gard
{
using herjing::Flate;
constexpr int STOR = 200; // så mye land kan ingen gjerde bort uten å sette en port
constexpr int NAER = 12;  // ruter videre langs muren man bærer det som er igjen i hendene

// Er området rundt r stort når disse rutene er stengt?
bool Bygd::Stor(const Flis<uint8_t>& vegg, int r) const
{
	std::vector<int> ko{r}; std::unordered_set<int> sett{r};
	for (size_t n = 0; n < ko.size() && ko.size() < STOR; ++n)
	{
		const int q = ko[n], x = q % B, y = q / B; const auto til = [&](int k) { if (!vegg[k] && sett.insert(k).second) ko.push_back(k); };
		if (x) til(q - 1);
		if (x + 1 < B) til(q + 1);
		if (y) til(q - B);
		if (y + 1 < H) til(q + B);
	}
	return ko.size() >= STOR;
}

// ------------------------------------------------ det spilleren gjør
// Kan ruten brukes, uten å se på om den stenger noe?
Byggfeil Bygd::Murplass(int x, int y, bool overMur) const
{
	if (strid.flokk) return Byggfeil::Angrep;
	if (x < 0 || y < 0 || x >= B || y >= H || !kjent[size_t(y) * B + x] || vann[size_t(y) * B + x] || vad[size_t(y) * B + x]) return Byggfeil::Opptatt;
	if (const Ting* t = Paa(x, y); t && t->slag != Slag::Spire && t->slag != Slag::Plante && !(overMur && (t->slag == Slag::Mur || (t->slag == Slag::Tomt && t->blir == Slag::Mur)))) return Byggfeil::Opptatt;
	if (const Ting* t = Paa(x, y); Grav(x, y) && !(t && t->slag != Slag::Spire && t->slag != Slag::Plante)) return Byggfeil::Grav; // står det alt en mur oppå graven fra før, kan den bli en port
	for (int by = Byen(x, y, 1, 1); by >= 0; by = Byen(x, y, 1, 1, by + 1)) if (utland.byer[size_t(by)].lever) return Byggfeil::Opptatt;
	return Byggfeil::Ingen;
}

std::vector<Byggfeil> Bygd::HindringMur(const std::vector<std::pair<int, int>>& ruter) const
{
	std::vector<Byggfeil> ut(ruter.size(), Byggfeil::Ingen); std::vector<Ting> nye; std::vector<size_t> hvor; std::set<std::pair<int, int>> sett; const auto start = VedBaalet(sperret);
	for (size_t i = 0; i < ruter.size(); ++i)
	{
		const auto [x, y] = ruter[i]; if (!sett.insert(ruter[i]).second) { ut[i] = Byggfeil::Opptatt; continue; }
		if ((ut[i] = Murplass(x, y, false)) != Byggfeil::Ingen) continue;
		if (!KanNaas(Slag::Mur, x, y)) { ut[i] = Byggfeil::IngenVei; continue; }
		Ting t; t.slag = t.blir = Slag::Mur; t.x = x; t.y = y; nye.push_back(t); hvor.push_back(i);
	}
	// mer mur stenger aldri mindre, så den første som er for mye, finnes ved å halvere. Den tas ut, og så ses det på resten
	size_t greit = 0; while (greit < nye.size() && StengerAlle(nye, true))
	{
		size_t a = greit, b = nye.size(); while (b - a > 1) { const size_t m = (a + b) / 2; (StengerAlle({nye.begin(), nye.begin() + std::ptrdiff_t(m)}, true) ? b : a) = m; }
		ut[hvor[a]] = Byggfeil::Stenger; nye.erase(nye.begin() + std::ptrdiff_t(a)); hvor.erase(hvor.begin() + std::ptrdiff_t(a)); greit = a;
	}
	return ut;
}

int Bygd::ByggMur(const std::vector<std::pair<int, int>>& ruter)
{
	const auto l = HindringMur(ruter); int n = 0;
	for (size_t i = 0; i < l.size(); ++i) if (l[i] == Byggfeil::Ingen)
	{
		const auto [x, y] = ruter[i]; if (const int gammel = oppslag[size_t(y) * B + x]) TaBort(gammel);
		Ting t; t.slag = Slag::Tomt; t.blir = Slag::Mur; t.arbeid = Arbeid(Slag::Mur); t.x = x; t.y = y; SettInn(t); ++n;
	}
	return n;
}

Byggfeil Bygd::HindringPort(int x, int y, bool opp) const
{
	bool vei = false; for (int d = 0; d < 2; ++d) { const int a = x + (opp ? 0 : d), b = y + (opp ? d : 0); if (const Byggfeil f = Murplass(a, b, true); f != Byggfeil::Ingen) return f; vei |= KanNaas(Slag::Mur, a, b); }
	return vei ? Byggfeil::Ingen : Byggfeil::IngenVei;
}

int Bygd::ByggPort(int x, int y, bool opp)
{
	if (HindringPort(x, y, opp) != Byggfeil::Ingen) return -1;
	Ting t; t.slag = Slag::Tomt; t.blir = Slag::Port; t.arbeid = Arbeid(Slag::Port); t.x = x; t.y = y; t.b = opp ? 1 : 2; t.h = opp ? 2 : 1;
	for (int d = 0; d < 2; ++d) if (const int id = oppslag[size_t(y + (opp ? d : 0)) * B + x + (opp ? 0 : d)])
	{
		const Ting gammel = ting.at(id); Slepp(id); TaBort(id);
		if (gammel.slag == Slag::Mur) { t.varer[VED] += tall::MUR_VED; laget[VED] += tall::MUR_VED; } // stokkene brukes i porten
		for (int v = 0; v < VARER; ++v) t.varer[v] += gammel.varer[v];
	}
	static_assert(2 * tall::MUR_VED <= tall::PORT_VED); return SettInn(t);
}

int Bygd::RivMur(const std::vector<std::pair<int, int>>& ruter, bool paa)
{
	std::set<int> hvem; for (const auto& [x, y] : ruter) if (const Ting* t = Paa(x, y); t && (ErMur(t->slag) || (paa && t->slag == Slag::Tomt && ErMur(t->blir)))) hvem.insert(t->id);
	int n = 0; for (const int id : hvem) { if (ting.at(id).slag == Slag::Tomt) n += Fjern(id); else if (paa) { if (rives.insert(id).second) { ting.at(id).arbeid = 0; ++n; } } else if (rives.erase(id)) { ting.at(id).arbeid = 0; ++n; Slepp(id); } }
	return n;
}

// ------------------------------------------------ de som bygger
// Mange ruter mur er ikke mye arbeid, så de skal ikke dra alle bort fra det andre
int Bygd::Byggverk() const { int n = 0, mur = 0; for (const int id : Byggeplasser()) { const Ting& t = ting.at(id); if (ErMur(t.slag) || (t.slag == Slag::Tomt && ErMur(t.blir))) ++mur; else n += t.slag == Slag::Tomt; } return n + (mur + tall::MUR_LAG - 1) / tall::MUR_LAG; }

int Bygd::NesteMur(const Folk& f, int x, int y) const
{
	int best = -1, bd = NAER + 1; for (const int id : Alle(Slag::Tomt)) if (const Ting& t = ting.at(id); ErMur(t.blir)) if (const int d = std::abs(t.x - x) + std::abs(t.y - y); d < bd && KanNaa(t) && Mangler(t, f.vare, f) > 0) { bd = d; best = id; }
	return best;
}

// Lapper eller river en rute mur, eller en port
void Bygd::ArbeidMur(Folk& f, Ting& t, int fart)
{
	if (!rives.count(t.id))
	{
		t.arbeid += fart; const int n = t.arbeid / tall::MUR_LAPP; t.arbeid %= tall::MUR_LAPP; t.mengde = std::max(0, t.mengde - n);
		if (!t.mengde) { t.arbeid = 0; Slepp(t.id); } else if (f.plan.igjen <= 0) Avbryt(f, false);
		return;
	}
	if (t.arbeid <= 0) t.arbeid = tall::ARBEID_RIV * t.b * t.h;
	if ((t.arbeid -= fart) > 0) { if (f.plan.igjen <= 0) Avbryt(f, false); return; }
	const Ting var = t; int ved = 0, stein = 0; Pris(var.slag, ved, stein); Slepp(var.id); TaBort(var.id); laget[VED] += ved / 2; Dropp(var.x, var.y, VED, ved / 2);
}

// ------------------------------------------------ når noen angriper
bool Bygd::Portvakt(const Ting& p) const { return std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return !f.barn && f.plan.gjor != Gjor::Sov && std::max(std::abs(f.x - p.x), std::abs(f.y - p.y)) <= tall::PORTVAKT; }); }

int Bygd::Murliv(int id, int del) const
{
	const auto i = ting.find(id); if (i == ting.end() || !ErMur(i->second.slag)) return -1; const Ting& t = i->second; const int x = t.x + (t.b > 1 ? del : 0), y = t.y + (t.h > 1 ? del : 0);
	return IStriden(x, y) ? strid.slag.mur[size_t(y - StridY()) * strid.slag.B + x - StridX()] : tall::MUR_HEL - t.mengde;
}
bool Bygd::PortStengt(const Ting& t) const { if (!IStriden(t.x, t.y)) return false; const auto& s = strid.slag; return s.flate[size_t(t.y - StridY()) * s.B + t.x - StridX()] == Flate::Port || s.flate[size_t(t.y + t.h - 1 - StridY()) * s.B + t.x + t.b - 1 - StridX()] == Flate::Port; }

// Muren legges inn i slaget. En åpen port er fri mark, men har fortsatt liv, så den ikke regnes som brutt etterpå
void Bygd::MurIStrid(int x0, int y0)
{
	auto& s = strid.slag;
	for (const Slag hva : {Slag::Mur, Slag::Port}) for (const int id : Alle(hva)) { const Ting& t = ting.at(id); const bool stengt = hva == Slag::Mur || s.varslet || Portvakt(t); for (int y = t.y - y0; y < t.y - y0 + t.h; ++y) for (int x = t.x - x0; x < t.x - x0 + t.b; ++x) if (s.Inne(x, y)) { herjing::Mur(s, x, y, hva == Slag::Port, tall::MUR_HEL - t.mengde); if (!stengt) s.flate[size_t(y) * s.B + x] = Flate::Fri; } }
}

// En lagring midt i slaget: det som står av mur i slaget, må også stå i bygda. Kalles før oppslaget over rutene er laget
bool Bygd::MurStemmer() const
{
	const auto& s = strid.slag; std::set<int> her; for (const auto& [id, t] : ting) if (ErMur(t.slag)) for (int y = t.y - StridY(); y < t.y - StridY() + t.h; ++y) for (int x = t.x - StridX(); x < t.x - StridX() + t.b; ++x) if (s.Inne(x, y)) her.insert(y * s.B + x);
	for (int r = 0; r < s.B * s.H; ++r) if ((s.mur[size_t(r)] > 0 || s.flate[size_t(r)] == Flate::Mur || s.flate[size_t(r)] == Flate::Port) && !her.count(r)) return false;
	return true;
}

// Det de brøt ned, blir en byggeplass igjen, og det de bare hogg i, må lappes
void Bygd::MurEtterStrid(const herjing::Slag& s, int x0, int y0)
{
	for (const Slag hva : {Slag::Mur, Slag::Port}) for (const int id : std::vector<int>(Alle(hva)))
	{
		Ting& t = ting.at(id); int liv = tall::MUR_HEL; for (int y = t.y - y0; y < t.y - y0 + t.h; ++y) for (int x = t.x - x0; x < t.x - x0 + t.b; ++x) if (s.Inne(x, y)) liv = std::min(liv, s.mur[size_t(y) * s.B + x]);
		if (liv > 0) { t.mengde = std::max(t.mengde, tall::MUR_HEL - liv); continue; }
		rives.erase(id); t.slag = Slag::Tomt; t.blir = hva; t.arbeid = Arbeid(hva); t.mengde = 1; Byttet(t, hva); // mengde sier at det ligger en ødelagt mur der
	}
}
}
