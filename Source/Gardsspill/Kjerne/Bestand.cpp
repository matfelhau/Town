#include "Bestand.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::bestand
{
constexpr int VERSJON = 1, MAKS_OMRAADER = 1000000;
static bool Kjent(int slag) { return slag >= 0 && slag < int(std::size(SLAG)); }
static bool Finnes(const Bestand& b, int i) { return i >= 0 && size_t(i) < b.antall.size(); }

int Ta(Bestand& b, int omraade, int onsket)
{
	if (!Kjent(b.slag) || !Finnes(b, omraade) || onsket <= 0) return 0;
	int& her = b.antall[omraade];
	if (her <= 0 || her > SLAG[b.slag].tak) return 0;
	const int n = std::min(onsket, her); her -= n; return n;
}

void Morgen(Bestand& b, const std::vector<Nabo>& naboer)
{
	if (!Kjent(b.slag)) return;
	const Slag& s = SLAG[b.slag];
	for (int& n : b.antall) if (n > 0 && n < s.tak) n = std::min(n + s.vekst, s.tak);

	// Tomme områder får én innflytter fra den rikeste naboen. Avgjør alle kilder
	// før noen flytter, så rekkefølgen på forbindelsene ikke påvirker resultatet.
	std::vector<int> fra(b.antall.size(), -1);
	const auto se = [&](int hit, int der) {
		if (b.antall[hit] || b.antall[der] <= s.reserve) return;
		int& i = fra[hit];
		if (i < 0 || b.antall[der] > b.antall[i] || (b.antall[der] == b.antall[i] && der < i)) i = der;
	};
	for (auto [a, c] : naboer) if (Finnes(b, a) && Finnes(b, c)) { se(a, c); se(c, a); }
	for (size_t i = 0; i < fra.size(); ++i) if (fra[i] >= 0 && b.antall[fra[i]] > s.reserve)
	{
		--b.antall[fra[i]]; ++b.antall[i];
	}
}

void Skriv(std::ostream& ut, const Bestand& b)
{
	ut << VERSJON << ' ' << b.slag << ' ' << b.antall.size() << ' ';
	for (int n : b.antall) ut << n << ' ';
}
bool Les(std::istream& inn, Bestand& b)
{
	int v, antall; Bestand ny;
	if (!(inn >> v >> ny.slag >> antall) || v != VERSJON || !Kjent(ny.slag) || antall < 0 || antall > MAKS_OMRAADER) return false;
	while (antall--)
	{
		int n; if (!(inn >> n) || n < 0 || n > SLAG[ny.slag].tak) return false;
		ny.antall.push_back(n);
	}
	b = std::move(ny); return true;
}
}
