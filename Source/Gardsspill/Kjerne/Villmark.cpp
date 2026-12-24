#include "Villmark.h"
#include <istream>
#include <ostream>

namespace gard::villmark
{
const villfare::Kropp& Tilstand::Kroppen(int id) const { static const villfare::Kropp FRISK; const auto k = kropper.find(id); return k == kropper.end() ? FRISK : k->second; }
void Tilstand::Sett(int id, const villfare::Kropp& k) { if (k == villfare::Kropp{}) kropper.erase(id); else kropper[id] = k; }
std::vector<villvarer::Sted>& Tilstand::Vokser(uint32_t fro, Felt f, const std::array<int, ALLE_BIOMER>& ruter)
{
	const auto q = felt.find(f); return q != felt.end() ? q->second : felt[f] = villvarer::Stedene(fro, f.first, f.second, ruter);
}
int Tilstand::NyMorgen(bool vinter) { for (auto& [f, l] : felt) for (villvarer::Sted& s : l) villvarer::NyMorgen(s, vinter); return villvarer::NyMorgen(bod); }

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << t.felt.size() << ' '; for (const auto& [f, l] : t.felt) { o << f.first << ' ' << f.second << ' ' << l.size() << ' '; for (const villvarer::Sted& s : l) villvarer::Skriv(o, s); }
	villvarer::Skriv(o, t.bod); o << t.kropper.size() << ' '; for (const auto& [id, k] : t.kropper) { o << id << ' '; villfare::Skriv(o, k); }
}
bool Les(std::istream& i, Tilstand& ut)
{
	Tilstand t; size_t n = 0; i >> n; if (!i) return false;
	while (n--)
	{
		Felt f; size_t m = 0; i >> f.first >> f.second >> m; if (!i || m > size_t(villvarer::SLAG) * villvarer::FLEST) return false;
		std::vector<villvarer::Sted> l; while (m--) { villvarer::Sted s; if (!villvarer::Les(i, s)) return false; l.push_back(s); }
		if (!t.felt.emplace(f, std::move(l)).second) return false;
	}
	if (!villvarer::Les(i, t.bod)) return false;
	i >> n; if (!i) return false; while (n--) { int id = -1; villfare::Kropp k; i >> id; if (!i || id < 0 || !villfare::Les(i, k) || !t.kropper.emplace(id, k).second) return false; }
	ut = std::move(t); return true;
}
}
