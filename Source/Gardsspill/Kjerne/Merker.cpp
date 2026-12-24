// Trær og berg spilleren har merket. Reglene for hvem som tar dem, står i VelgJobb
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard
{
std::vector<int> Bygd::IFirkant(Slag s, int x0, int y0, int x1, int y1) const
{
	std::vector<int> ut; if (x0 > x1) std::swap(x0, x1); if (y0 > y1) std::swap(y0, y1);
	for (int y = std::max(0, y0); y <= std::min(H - 1, y1); ++y) for (int x = std::max(0, x0); x <= std::min(B - 1, x1); ++x)
		if (Kjent(x, y)) if (const Ting* t = Paa(x, y); t && t->slag == s && t->x == x && t->y == y) ut.push_back(t->id);
	return ut;
}

int Bygd::Marker(const std::vector<int>& hvem, bool paa)
{
	int n = 0;
	for (const int id : hvem)
	{
		if (!paa) { n += int(merket.erase(id)); continue; }
		const auto t = ting.find(id); if (t != ting.end() && (t->second.slag == Slag::Tre || t->second.slag == Slag::Berg)) n += merket.insert(id).second;
	}
	return n;
}

int Bygd::Gevinst(const std::vector<int>& hvem) const
{
	int n = 0; for (const int id : hvem) if (const auto t = ting.find(id); t != ting.end()) n += t->second.slag == Slag::Tre ? tall::GIR_VED : t->second.slag == Slag::Berg ? t->second.mengde : 0;
	return n;
}

// Et tre inne i tett skog kan ikke nås før de rundt er borte. Er det ikke noe annet merket, velger folk selv
bool Bygd::MerketTil(const Folk& f, Jobb j) const
{
	if (merket.empty() || (j != Jobb::Hogg && j != Jobb::Gruve)) return false;
	const Slag s = j == Jobb::Hogg ? Slag::Tre : Slag::Berg; const bool letes = Omraade(vandretFra) < 0; // den som står inne i noe, vet ikke hva som kan nås før det er lett
	for (const int id : merket) if (const Ting& t = ting.at(id); t.slag == s && (letes ? Naa(t) >= 0 : KanNaa(t)) && !Unngaas(f, id) && !Tatt(id, f)) return true;
	return false;
}

void Bygd::SkrivMerker(std::ostream& o) const { o << merket.size(); for (const int id : merket) o << ' ' << id; }
bool Bygd::LesMerker(std::istream& i)
{
	size_t k = 0; if (!(i >> k) || k > ting.size()) return false; merket.clear();
	for (; k > 0; --k) { int id = 0; if (!(i >> id)) return false; const auto t = ting.find(id); if (t == ting.end() || (t->second.slag != Slag::Tre && t->second.slag != Slag::Berg) || !merket.insert(id).second) return false; }
	return true;
}
}
