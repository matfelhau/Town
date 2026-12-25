#include "Laerling.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::laerling
{
static constexpr int UTGAVE = 1, MAKS_AVTALER = 100000;
static constexpr int SLEKT = 250, VENN = 300, FART = 150; // poeng i valget, prosent av vanlig øvelse

static bool Gyldig(Fag f) { return f > Fag::Ingen && f < Fag::Antall; }

const Avtale* Laeretid::Hos(int elev) const
{
	auto it = avtaler.find(elev);
	return it == avtaler.end() ? nullptr : &it->second;
}

bool Laeretid::Ledig(int mester) const
{
	int n = 0;
	for (const auto& [id, a] : avtaler) if (a.mester == mester && ++n >= PLASSER) return false;
	return true;
}

int Laeretid::Velg(Person elev, bool ungVoksen, const std::vector<Kandidat>& kandidater)
{
	if (const auto* a = Hos(elev.id)) return a->mester;
	if (!ungVoksen || elev.id < 0 || !Gyldig(elev.fag) || elev.ferdighet < 0 || avtaler.size() >= MAKS_AVTALER) return -1;
	int valgt = -1, best = -1;
	for (const auto& k : kandidater)
	{
		const auto& m = k.mester;
		if (m.id < 0 || m.id == elev.id || m.fag != elev.fag || m.ferdighet < person::MESTER ||
			m.ferdighet > person::TAK || m.ferdighet <= elev.ferdighet) continue;
		const int poeng = m.ferdighet + SLEKT * k.slekt + VENN * k.venn;
		if ((poeng > best || (poeng == best && m.id < valgt)) && Ledig(m.id)) { valgt = m.id; best = poeng; }
	}
	if (valgt >= 0) avtaler.emplace(elev.id, Avtale{valgt, elev.fag});
	return valgt;
}

void Laeretid::Borte(int id)
{
	std::erase_if(avtaler, [id](const auto& p) { return p.first == id || p.second.mester == id; });
}

int Laeretid::Ov(Person elev, Person mester, bool sammen, int vanlig) const
{
	const Avtale* a = Hos(elev.id);
	if (!a || a->mester != mester.id || a->fag != elev.fag || a->fag != mester.fag ||
		elev.ferdighet < 0 || mester.ferdighet > person::TAK || mester.ferdighet <= elev.ferdighet || vanlig <= 0) return 0;
	const int steg = std::min(vanlig, person::TAK);
	return std::min(mester.ferdighet - elev.ferdighet, sammen ? (steg * FART + 99) / 100 : steg);
}

void Skriv(std::ostream& o, const Laeretid& l)
{
	o << UTGAVE << ' ' << l.avtaler.size();
	for (const auto& [id, a] : l.avtaler) o << ' ' << id << ' ' << a.mester << ' ' << int(a.fag);
}

bool Les(std::istream& i, Laeretid& l)
{
	int v, n;
	if (!(i >> v >> n) || v != UTGAVE || n < 0 || n > MAKS_AVTALER) return false;
	Laeretid ny; std::map<int, int> antall;
	while (n--)
	{
		int id, m, f;
		if (!(i >> id >> m >> f) || id < 0 || m < 0 || id == m || !Gyldig(Fag(f)) ||
			++antall[m] > PLASSER || !ny.avtaler.emplace(id, Avtale{m, Fag(f)}).second) return false;
	}
	l = std::move(ny);
	return true;
}
}
