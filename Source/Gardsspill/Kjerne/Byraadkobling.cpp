#include "Byraadkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::byraadkobling
{
constexpr int VERSJON = 1, MAKS_BYER = 5000, MAKS_BESOK = 100000, MAKS_HANDLER = 10;

byraad::By Egen(const Bygd& g, int nr)
{
	const auto& b = g.utland.byer.at(nr);
	byraad::By egen;
	egen.dag = g.Dag()+1; egen.folk = b.Folk(); egen.voksne = b.Voksne(); egen.vakter = b.Krigere();
	egen.hus = b.hus; egen.matdager = b.MatPerDag() ? b.lager[nabo::Mat]/b.MatPerDag() : 0;
	egen.lynne.stolthet = b.stridslyst;
	egen.lynne.forsiktighet = 100-b.stridslyst;
	egen.lynne.graadighet = b.handel;
	return egen;
}

std::vector<byraad::Forhold> Kjent(const Bygd& g, int nr, const Raad& r)
{
	const auto& v = g.utland; const auto& b = v.byer.at(nr);
	std::vector<byraad::Forhold> svar;
	nabo::Bygda vi; vi.x = v.hx; vi.y = v.hy;
	const auto legg = [&](int mot, int tillit)
	{
		byraad::Forhold f;
		f.by = mot; f.tillit = tillit; f.avstand = nabo::Reise(v,nr,mot,vi);
		// Ingen oversikt over andres forsvar. Uten eget vitne til angrep antas jevn styrke.
		f.styrke = b.Krigere();
		if (const auto i = r.husker.find(mot); i != r.husker.end())
		{
			const auto& h = i->second; f.handler = h.handler; f.sisteUrett = h.angrep;
			if (h.angrep)
			{
				f.styrke = h.vakter;
				f.frykt = int(std::min(100LL,100LL*h.vakter/std::max(1,b.Krigere())));
			}
		}
		svar.push_back(f);
	};
	if (b.kjenner) legg(nabo::VI,b.tillit);
	for (int mot : b.naboer)
	{
		const auto i = v.vennskap.find(std::minmax(nr,mot));
		if (i != v.vennskap.end()) legg(mot,i->second);
	}
	return svar;
}

void Morgen(Maaling& m, const Bygd& g)
{
	if (m.dag >= g.Dag()+1) return;
	m.dag = g.Dag()+1;
	const auto& v = g.utland;
	for (int nr = 0; nr < int(v.byer.size()); ++nr)
	{
		const auto& b = v.byer[nr];
		if (!b.lever) { m.byer.erase(nr); continue; }
		auto& r = m.byer[nr];
		if (r.grunnlagt != b.grunnlagt) { r = {}; r.grunnlagt = b.grunnlagt; }
		// Snu setter gikk til dagen flokken dro hjem. Bare mottakeren så dette besøket.
		for (const auto& f : v.flokker) if (f.hjem && f.til == nr && f.gikk == g.Dag())
		{
			if (f.aerend == nabo::Aerend::Handel && !f.ranet)
			{
				auto& n = r.husker[f.fra].handler; n = std::min(MAKS_HANDLER,n+1);
			}
			if (f.aerend == nabo::Aerend::Angrep)
			{
				auto& h = r.husker[f.fra]; h.angrep = f.gikk; h.vakter = f.vakter;
			}
		}
		r.plan = byraad::Tenk(Egen(g,nr),Kjent(g,nr,r),r.plan,b.fro + uint32_t(m.dag));
	}
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.byer.size() << ' ';
	for (const auto& [nr,r] : m.byer)
	{
		o << nr << ' ' << r.grunnlagt << ' '; byraad::Skriv(o,r.plan);
		o << r.husker.size() << ' ';
		for (const auto& [mot,h] : r.husker) o << mot << ' ' << h.handler << ' ' << h.angrep << ' ' << h.vakter << ' ';
	}
}

bool Les(std::istream& i, Maaling& m)
{
	Maaling ny; int v,n,ledig = MAKS_BESOK;
	if (!(i >> v >> ny.dag >> n) || v != VERSJON || ny.dag < 0 || n < 0 || n > MAKS_BYER) return false;
	while (n--)
	{
		int nr,k; Raad r;
		if (!(i >> nr >> r.grunnlagt) || nr < 0 || nr >= MAKS_BYER || r.grunnlagt > ny.dag || !byraad::Les(i,r.plan) ||
			r.plan.siden > ny.dag || r.plan.mot == nr || r.plan.mot >= MAKS_BYER || !(i >> k) || k < 0 || k > ledig) return false;
		ledig -= k;
		while (k--)
		{
			int mot; Besok h;
			if (!(i >> mot >> h.handler >> h.angrep >> h.vakter) || mot < nabo::VI || mot >= MAKS_BYER || mot == nr ||
				h.handler < 0 || h.handler > MAKS_HANDLER || h.angrep < 0 || h.angrep > ny.dag || h.vakter < 0 ||
				(!h.angrep && h.vakter) || !r.husker.emplace(mot,h).second) return false;
		}
		if (!ny.byer.emplace(nr,std::move(r)).second) return false;
	}
	m = std::move(ny); return true;
}
}
