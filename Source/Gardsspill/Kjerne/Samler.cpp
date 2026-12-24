#include "Samler.h"
#include <istream>
#include <iterator>
#include <ostream>
#include <utility>

namespace gard::samler
{
constexpr int VERSJON = 1;
static bool Gyldig(int slag) { return slag >= 0 && slag < int(std::size(SLAG)); }

int Liker(uint32_t fro)
{
	if (fro % PROSENT >= SAMLER) return -1;
	return int(fro / PROSENT % std::size(SLAG));
}

Svar Fant(Samlinger& s, int nr, int finner, int slag, uint32_t slump, const std::vector<Person>& her)
{
	if (nr < 0 || finner < 0 || !Gyldig(slag) || s.ting.size() >= MAKS_FUNN || s.ting.contains(nr)) return {};
	const bool sjelden = int(slump % PROSENT) < SLAG[slag].sjelden;
	int eier = finner;
	// Den med færrest ting får gaven. Laveste personnummer avgjør ved likt antall.
	if (sjelden)
	{
		std::map<int,int> antall;
		for (const Person& p : her) if (p.id >= 0 && p.id != finner && p.liker == slag) antall.emplace(p.id,0);
		if (!antall.empty())
		{
			for (const auto& [id,t] : s.ting) if (const auto a = antall.find(t.eier); a != antall.end()) ++a->second;
			int minst = MAKS_FUNN;
			for (auto [id,n] : antall) if (n < minst) { minst = n; eier = id; }
		}
	}
	s.ting.emplace(nr,Funn{slag,eier,sjelden});
	return {eier,eier != finner};
}

int Arv(Samlinger& s, int fra, int til)
{
	if (fra < 0 || til < 0 || fra == til) return 0;
	int n = 0;
	for (auto& [id,t] : s.ting) if (t.eier == fra) { t.eier = til; ++n; }
	return n;
}

int Antall(const Samlinger& s, int eier)
{
	int n = 0;
	for (const auto& [id,t] : s.ting) if (t.eier == eier) ++n;
	return n;
}

Plass Trenger(const Samlinger& s, int eier)
{
	const int n = Antall(s,eier);
	return n >= EGET_HUS ? Plass::EgetHus : n > HYLLE ? Plass::FlereHyller : Plass::Hylle;
}

void Skriv(std::ostream& o, const Samlinger& s)
{
	o << VERSJON << ' ' << s.ting.size() << ' ';
	for (const auto& [nr,t] : s.ting) o << nr << ' ' << t.slag << ' ' << t.eier << ' ' << t.sjelden << ' ';
}

bool Les(std::istream& i, Samlinger& s)
{
	Samlinger ny; int v, n;
	if (!(i >> v >> n) || v != VERSJON || n < 0 || n > MAKS_FUNN) return false;
	while (n--)
	{
		int nr; Funn t;
		if (!(i >> nr >> t.slag >> t.eier >> t.sjelden) || nr < 0 || !Gyldig(t.slag) || t.eier < 0 || !ny.ting.emplace(nr,t).second) return false;
	}
	s = std::move(ny); return true;
}
}
