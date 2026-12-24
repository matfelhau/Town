#include "Bestandkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <set>
#include <utility>

namespace gard::bestand
{
constexpr int FULL = SLAG[FISK].tak;
constexpr int DX[] = {1,-1,0,0,1,1,-1,-1}, DY[] = {0,0,1,-1,1,-1,1,-1};

// Del et felt i åtte. Hver sammenhengende vannflate i en slik del er én bestand.
// Feltgrensene ligger fast når nye felt åpnes. Vi trenger bare å besøke berørte områder.
static int Omraade(const Bygd& b, int vann, std::set<int>* nabo = nullptr)
{
	constexpr int BREDDE = FELTB / 4, HOYDE = FELTH / 2;
	const int x0 = vann % b.B / BREDDE * BREDDE, y0 = vann / b.B / HOYDE * HOYDE;
	bool sett[HOYDE][BREDDE] = {}; int koe[HOYDE * BREDDE], n = 0, minst = vann;
	const auto legg = [&](int x, int y)
	{
		if (!b.Fiskevann(x, y)) return;
		const int r = y * b.B + x;
		if (x < x0 || x >= x0 + BREDDE || y < y0 || y >= y0 + HOYDE) { if (nabo) nabo->insert(r); return; }
		if (sett[y - y0][x - x0]) return;
		sett[y - y0][x - x0] = true; koe[n++] = r; minst = std::min(minst, r);
	};
	legg(vann % b.B, vann / b.B);
	for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) legg(koe[i] % b.B + DX[j], koe[i] / b.B + DY[j]);
	return n ? minst : -1;
}

Foer Se(const Bygd& b)
{
	Foer ut; ut.laget = b.laget[gard::FISK] - b.teller.kjopt[gard::FISK];
	for (const auto& f : b.folk)
		if (f.plan.gjor == Gjor::Arbeid && f.plan.jobb == Jobb::Fiske && f.plan.begynt)
			ut.kast.push_back({f.id, f.plan.rute, f.plan.antall});
	return ut;
}

std::vector<Fangst> Trekk(Kobling& k, const Bygd& b, const Foer& foer)
{
	std::vector<Fangst> ut;
	long long ny = b.laget[gard::FISK] - b.teller.kjopt[gard::FISK] - foer.laget;
	for (auto [id, strand, antall] : foer.kast)
	{
		if (ny <= 0) break;
		const auto f = std::find_if(b.folk.begin(), b.folk.end(), [id](const Folk& a) { return a.id == id; });
		if (f == b.folk.end() || f->kast || (f->plan.gjor == Gjor::Arbeid && f->plan.begynt)) continue;
		// Planen sier hvilken strand, ikke hvilken side. Bruk samme rekkefølge som VelgJobb.
		for (int j = 0; j < 4; ++j)
		{
			const int x = strand % b.B + DX[j], y = strand / b.B + DY[j];
			if (!b.Fiskevann(x, y)) continue;
			const int r = Omraade(b, y * b.B + x);
			int& igjen = k.fisk.try_emplace(r, FULL).first->second;
			Bestand fisk{FISK, {igjen}};
			const int onsket = int(std::min<long long>(ny, antall)), tatt = Ta(fisk, 0, onsket);
			igjen = fisk.antall.front(); ny -= onsket;
			ut.push_back({r, onsket, tatt, igjen}); break;
		}
	}
	// Den som har en fordel i faget, får mer enn planen sier. Blir flere ferdige i samme tikk, regnes det overskytende til den siste
	if (ny > 0 && !ut.empty())
	{
		Fangst& siste = ut.back(); int& igjen = k.fisk.at(siste.omraade); Bestand fisk{FISK, {igjen}};
		siste.onsket += int(ny); siste.tatt += Ta(fisk, 0, int(ny)); siste.igjen = igjen = fisk.antall.front();
	}
	return ut;
}

void Daggry(Kobling& k, const Bygd& b)
{
	// Bare tomme områder trenger naboene. Også en full giver må få tapet ført.
	std::map<int, int> nr; Bestand fisk{FISK, {}}; std::vector<Nabo> naboer;
	const auto legg = [&](int r, int n)
	{
		auto [i, ny] = nr.try_emplace(r, int(nr.size()));
		if (ny) fisk.antall.push_back(n);
		return i->second;
	};
	for (auto [r, n] : k.fisk) legg(r, n);
	for (auto [r, n] : k.fisk) if (!n)
	{
		std::set<int> kant; Omraade(b, r, &kant);
		for (int vann : kant) naboer.push_back({nr.at(r), legg(Omraade(b, vann), FULL)});
	}
	Morgen(fisk, naboer);
	k.fisk.clear();
	for (auto [r, i] : nr) if (fisk.antall[i] != FULL) k.fisk.emplace(r, fisk.antall[i]);
}

Vei Avstand(const Kobling& k, const Bygd& b)
{
	Vei ut; std::set<int> sett; std::vector<std::pair<int, int>> koe;
	for (int id : b.Alle(gard::Slag::Baal))
	{
		const auto& t = b.ting.at(id); koe.emplace_back(t.y * b.B + t.x, 0);
	}
	const auto fri = [&](int x, int y) { return b.Kjent(x, y) && b.Fri(x, y); };
	for (size_t i = 0; i < koe.size(); ++i)
	{
		const auto [r, steg] = koe[i]; const int x = r % b.B, y = r / b.B;
		if (steg && !b.Paa(x, y)) for (int j = 0; j < 4; ++j)
		{
			const int a = x + DX[j], c = y + DY[j]; if (!b.Fiskevann(a, c)) continue;
			if (ut.strand < 0) ut.strand = steg;
			const auto f = k.fisk.find(Omraade(b, c * b.B + a));
			if (f == k.fisk.end() || f->second > 0) { ut.medFisk = steg; return ut; }
			break; // samme strandvalg som Trekk
		}
		for (int j = 0; j < 8; ++j)
		{
			const int a = x + DX[j], c = y + DY[j];
			if (!fri(a, c) || (j >= 4 && (!fri(a, y) || !fri(x, c)))) continue;
			if (sett.insert(c * b.B + a).second) koe.emplace_back(c * b.B + a, steg + 1);
		}
	}
	return ut;
}

void Skriv(std::ostream& ut, const Kobling& k)
{
	ut << 1 << ' ' << k.fisk.size() << ' ';
	for (auto [r, n] : k.fisk) ut << r << ' ' << n << ' ';
}
bool Les(std::istream& inn, Kobling& k)
{
	int v, antall; Kobling ny;
	if (!(inn >> v >> antall) || v != 1 || antall < 0 || antall > 1000000) return false;
	while (antall--)
	{
		int r, n;
		if (!(inn >> r >> n) || r < 0 || n < 0 || n >= FULL || !ny.fisk.emplace(r, n).second) return false;
	}
	k = std::move(ny); return true;
}
}
