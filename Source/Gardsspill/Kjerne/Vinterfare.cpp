#include "Vinterfare.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::vinterfare
{
static constexpr bool Hele() { for (const Regel& r : REGLER) for (int v = 0; v < 3; ++v) if (r.dager[v] < 1 || r.dager[v] > tall::VINTERDAGER[v] || r.sjanse[v] < 0 || r.sjanse[v] > 100 || r.tap[v] < 0 || r.tap[v] > 100) return false; return true; }
static_assert(Hele() && ROYK < SKJER && SKJER < DOGN, "en hendelse skal få plass i vinteren, og varsles før den skjer");

void Trekk(Farene& a, int vinter, int dager, int vanskelighet, uint32_t slump)
{
	a = {}; for (int s = 0; s < SLAG; ++s)
	{
		const Regel& r = REGLER[s]; slump = slump * 1664525u + 1013904223u; const uint32_t k = slump >> 8; const int n = std::min(r.dager[vanskelighet], dager);
		if (!r.paa || int(k % 100) >= r.sjanse[vanskelighet]) continue;
		a.f[s].fra = vinter + int(k / 100 % uint32_t(dager - n + 1)); a.f[s].til = a.f[s].fra + n - 1;
	}
}
bool Naa(const Farene& a, Slag s, int dag) { const Fare& f = a.f[int(s)]; return f.fra && dag >= f.fra && dag <= f.til; }
bool Varsles(const Farene& a, Slag s, int dag) { const Fare& f = a.f[int(s)]; return f.fra && dag == f.fra - (s != Slag::Brann); }
bool Kjent(const Farene& a, Slag s, int dag, int tikk)
{
	const Fare& f = a.f[int(s)]; if (!f.fra || dag > f.til) return false;
	return s == Slag::Brann ? dag == f.fra && tikk >= ROYK && tikk <= SKJER : dag >= f.fra - 1 && (s == Slag::Storm || dag < f.til || tikk <= SKJER);
}
bool Tom(const Farene& a) { return a == Farene{}; }
int Trengs(Slag s, int folk) { const int n = REGLER[int(s)].folk; return n ? std::max(1, (folk + n - 1) / n) : 0; }
int Tap(Slag s, int vanskelighet, int hjelpere, int folk)
{
	const Regel& r = REGLER[int(s)]; const int n = Trengs(s, folk), tap = r.tap[vanskelighet]; return n ? tap - tap * r.hjelp * std::clamp(hjelpere, 0, n) / (100 * n) : tap;
}
void Skriv(std::ostream& o, const Farene& a) { o << SLAG; for (const Fare& f : a.f) o << ' ' << f.fra << ' ' << f.til; }
bool Les(std::istream& i, Farene& a)
{
	a = {}; int n = 0; if (!(i >> n) || n < 0 || n > SLAG) return false; // en eldre lagring kan ha færre
	for (int s = 0; s < n; ++s) { Fare& f = a.f[s]; if (!(i >> f.fra >> f.til) || (f.fra ? f.fra < 2 || f.til < f.fra || f.til - f.fra > tall::AARSDAGER * 2 : f.til != 0)) return false; }
	return true;
}

std::string Varselet(Slag s, int vanskelighet)
{
	switch (s)
	{
	case Slag::Rotter: return "Rats are near the storage. Couriers can keep them away";
	case Slag::Storm: return REGLER[int(s)].dager[vanskelighet] > 1 ? "A snowstorm comes tomorrow. No outdoor work for " + std::to_string(REGLER[int(s)].dager[vanskelighet]) + " days" : "A snowstorm comes tomorrow. No outdoor work that day";
	case Slag::Brann: return "Someone smells smoke by the storage. Guards and couriers can put it out";
	default: return "";
	}
}
static std::string Varene(int mat, int ved) { return (mat ? std::to_string(mat) + " food" : "") + (mat && ved ? " and " : "") + (ved ? std::to_string(ved) + " wood" : ""); }
std::string Etter(Slag s, int mat, int ved, bool hjulpet)
{
	if (s == Slag::Storm) return "The snowstorm is over";
	if (!mat && !ved) return s == Slag::Brann ? "The fire in the storage is out. Nothing was lost" : "";
	return s == Slag::Rotter ? "Rats ate " + Varene(mat, ved) + " last night" : hjulpet ? "The fire is out. It took " + Varene(mat, ved) : "A fire in the storage took " + Varene(mat, ved);
}
}
