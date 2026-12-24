#include "Stedlyd.h"

#include <algorithm>
#include <cmath>

namespace klang
{
static constexpr double REKKER = 16.0;                    // ruter fra midten av kameraet til kroa ikke høres lenger
static constexpr float KRUS_MIN = 3.0f, KRUS_MAKS = 7.0f; // sekunder mellom hver gang én gjest setter ned kruset
static constexpr int MANGE = 6;                           // flere enn dette gir ikke tettere lyd
static constexpr float PEIS = 0.7f;                       // peisen er mindre enn bålet

void Kroliv::Folg(const std::vector<Kro>& alle, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser)
{
	tid += dt; ild = 0.0f; std::map<int, Sett> na;
	for (const Kro& k : alle)
	{
		const float n = std::clamp(float(1.0 - std::hypot(k.x - kx, k.y - ky) / REKKER), 0.0f, 1.0f); const int gjester = std::max(0, k.gjester);
		const auto si = [&](Effekt e, float styrke) { if (n > 0.05f) hendelser.push_back({e, n * styrke}); };
		const auto neste = [&] { return tid + double(r.Mellom(KRUS_MIN, KRUS_MAKS)) / std::sqrt(double(std::clamp(gjester, 1, MANGE))); };
		const auto i = kroer.find(k.id); Sett s = i == kroer.end() ? Sett{gjester, neste(), -1.0} : i->second;
		if (gjester > s.gjester) { si(Effekt::Benk, 0.6f); if (gjester > 1) s.skaal = tid + 1.2; } // den første har ingen å skåle med
		if (gjester != s.gjester) s.krus = std::min(s.krus, neste());
		s.gjester = gjester;
		if (gjester < 2) s.skaal = -1.0;
		if (s.skaal >= 0.0 && tid >= s.skaal) { si(Effekt::Skaal, 0.8f); s.skaal = -1.0; s.krus = neste(); }
		if (tid >= s.krus) { if (gjester) si(Effekt::Krus, 0.6f); s.krus = neste(); }
		if (gjester) ild = std::max(ild, n * PEIS);
		na[k.id] = s;
	}
	kroer = std::move(na);
}
}
