#include "Hjelpere.h"
#include "Bygd.h"

#include <algorithm>

namespace gard
{
namespace hjelpere
{
using nabo::Aerend; using nabo::Flokk; using nabo::VI;
static bool Venner(const nabo::Verden& v, int a, int b) { const auto i = v.vennskap.find({std::min(a, b), std::max(a, b)}); return i != v.vennskap.end() && i->second >= nabo::VENN; }

const nabo::Innbygger* Hvem(const nabo::Verden& v, int nummer, int* by)
{
	if (nummer < herjing::GJEST) return nullptr; const int flokk = (nummer - herjing::GJEST) / PER; const size_t i = size_t((nummer - herjing::GJEST) % PER);
	for (const Flokk& f : v.flokker) if (f.id == flokk && f.aerend == Aerend::Vern && i < f.hvem.size()) { if (by) *by = f.fra; return &f.hvem[i]; }
	return nullptr;
}

// Bare når noen vet om angrepet, og bare de som rekker fram. En nabo av dem som angriper, så dem selv. De andre må først få bud fra bygda
std::vector<allianse::Nytt> Send(const allianse::Allianser& a, nabo::Verden& v, const nabo::Bygda& vi)
{
	struct Sak { int by, mot, folk; }; std::vector<Sak> saker; int trengs = 0; for (const Flokk& f : v.flokker) if (f.aerend == Aerend::Vern && f.til == VI && !f.hjem) trengs -= f.folk;
	for (const Flokk& f : v.flokker)
	{
		if (f.aerend != Aerend::Angrep || f.til != VI || f.hjem || f.slaass || !f.sett) continue;
		trengs += f.folk; const auto& naer = v.byer[size_t(f.fra)].naboer;
		for (const auto& [by, pakt] : a.pakter)
		{
			const nabo::By& b = v.byer[size_t(by)]; if (trengs <= 0 || by == f.fra || !allianse::Gjelder(a, by) || !b.lever || b.syk || b.sult || b.Voksne() < MINST || Venner(v, by, f.fra)) continue;
			const int vei = nabo::Reise(v, by, VI, vi) * (std::find(naer.begin(), naer.end(), by) != naer.end() ? 1 : 2); if (vi.dag + vei > f.framme) continue;
			if (std::any_of(saker.begin(), saker.end(), [&, by = by](const Sak& s) { return s.by == by; }) || std::any_of(v.flokker.begin(), v.flokker.end(), [&, by = by](const Flokk& q) { return (q.aerend == Aerend::Vern && q.fra == by) || (q.aerend == Aerend::Angrep && !q.hjem && (q.til == by || q.fra == by)); })) continue; // har alt sendt noen, eller har sin egen krig
			const int n = std::min({MEST, b.Krigere(), trengs}); saker.push_back({by, f.fra, n}); trengs -= n;
		}
	}
	std::vector<allianse::Nytt> ut; for (const Sak& s : saker) if (const int n = nabo::SendVern(v, vi, s.by, s.folk)) { allianse::Nytt q; q.slag = allianse::Nytt::Hjelper; q.by = s.by; q.annen = s.mot; q.dag = vi.dag; q.tall = n; ut.push_back(q); }
	return ut;
}
}

// ------------------------------------------------ i slaget
// De som er framme, stiller seg ved bålet sammen med våre
void Bygd::HjelpereInn(const std::function<int(int, int)>& plass, int x, int y)
{
	herjing::Slag& s = strid.slag; for (const nabo::Flokk& f : utland.flokker) if (f.aerend == nabo::Aerend::Vern && f.vist && !f.hjem) for (int i = 0; i < int(f.hvem.size()); ++i)
	{
		const int r = plass(x, y); if (r < 0) return;
		herjing::Kar k; k.id = hjelpere::Nummer(f.id, i); k.x = r % s.B; k.y = r / s.B; k.rolle = herjing::Rolle::Voksen; k.styrke = hjelpere::STYRKE; k.mot = hjelpere::MOT; s.folk.push_back(k);
	}
}
// De som falt. Alle finnes før noen tas ut, for nummeret er plassen i flokken
void Bygd::HjelpereUt(const herjing::Utfall& u)
{
	std::vector<std::pair<int, nabo::Innbygger>> falt; for (const auto& d : u.drap) if (int by = -1; !d.angriper) if (const nabo::Innbygger* q = hjelpere::Hvem(utland, d.offer, &by)) falt.push_back({by, *q});
	for (const auto& [by, q] : falt) if (nabo::FaltHosOss(utland, by, q)) { allianse::Nytt n; n.slag = allianse::Nytt::Falt; n.by = by; n.dag = Dag(); n.navn = Navnet(q); Fortell(n); }
}
}
