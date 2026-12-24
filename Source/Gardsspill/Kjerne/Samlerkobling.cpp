#include "Samlerkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <set>
#include <utility>

namespace gard::samlerkobling
{
using katalog::Bland;

static void Besok(Maaling& m, const Bygd& g, uint32_t fro, Dagstall& d)
{
	std::vector<int> hus;
	for (int id : g.Alle(Slag::Hus)) if (g.Bor(id) > 0) hus.push_back(id);
	const auto plass = [&](int id) { return std::find(hus.begin(), hus.end(), id) != hus.end() && g.Bor(id) < husbygg::Senger(g.Huset(id)); };
	if (m.besok.vert >= 0)
	{
		const bool her = plass(m.besok.vert) && std::find(hus.begin(), hus.end(), m.besok.gjest) != hus.end();
		const auto si = !her ? gjest::Beskjed::Reis : m.besok.netter >= gjest::AVTALT ? gjest::Beskjed::Hint : gjest::Beskjed::Ingen;
		const auto s = gjest::NyDag(m.besok, her ? g.Mat() : 0, her, si, Bland(fro,1));
		d.netter = her; d.mat = s.brukt; d.hjalp = s.hjelper; d.invitasjoner = s.inviterer;
	}
	// Ett mulig besøk hver tredje dag. Hjemløse har ikke eget hus å invitere tilbake til.
	if (m.besok.vert >= 0 || hus.size() < 2 || (m.dag - 1) % AARSDAGER != 0) return;
	const size_t forst = Bland(fro,2) % hus.size();
	for (size_t i = 0; i < hus.size(); ++i)
	{
		const size_t j = (forst + i) % hus.size();
		if (plass(hus[j])) { d.besok = gjest::Kom(m.besok, hus[j], hus[(j+1) % hus.size()], Bland(fro,3)); break; }
	}
}

Dagstall Se(Maaling& m, const Bygd& g, int kaker)
{
	Dagstall d; if (g.Dag() <= m.dag) return d;
	m.dag = g.Dag(); const uint32_t fro = Bland(g.Hjemsted().fro, uint32_t(m.dag));
	Besok(m,g,fro,d);
	std::vector<samler::Person> her; std::map<int,int> arving; std::set<int> dode, barn;
	for (const auto& grav : g.graver) dode.insert(grav.hvem.id);
	for (const Folk& f : g.folk)
	{
		for (int id : {f.mor,f.far}) if (dode.contains(id) && (!arving.contains(id) || f.id < arving.at(id))) arving[id] = f.id;
		if (!f.barn)
		{
			const auto i = m.barn.find(f.id);
			if (i != m.barn.end()) { d.oppfinnsomme += barnestrek::Oppfinnsom(i->second); m.barn.erase(i); }
		}
		if ((f.barn && f.alder < skole::LEKER_FRA) || g.Sengeliggende(f)) continue;
		if (f.barn) barn.insert(f.id);
		her.push_back({f.id,samler::Liker(f.utseende.fro ? f.utseende.fro : Bland(g.Hjemsted().fro,uint32_t(f.id)))});
	}
	for (int id : dode) m.barn.erase(id);
	for (const auto& [fra,til] : arving) d.arvet += samler::Arv(m.samlinger,fra,til);
	std::sort(her.begin(),her.end(),[](const auto& a, const auto& b) { return a.id < b.id; });
	for (const auto& p : her)
	{
		const uint32_t tall = Bland(fro,uint32_t(p.id));
		if (Bland(tall,4) % FUNN_HVER == 0)
		{
			const int slag = int(Bland(tall,5) % std::size(samler::SLAG));
			const auto s = samler::Fant(m.samlinger,int(m.samlinger.ting.size()),p.id,slag,Bland(tall,6),her);
			d.funn += s.eier >= 0; d.gaver += s.gave;
		}
		if (!barn.contains(p.id) || (!m.barn.contains(p.id) && m.barn.size() >= MAKS_BARN)) continue;
		const auto b = barnestrek::EtterBakst(m.barn[p.id],kaker,Bland(tall,7));
		++d.barn; kaker -= b.brukt; d.kaker += b.brukt; d.rop += b.sprell == barnestrek::Sprell::Ulv; d.trodd += b.trodd;
	}
	return d;
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' '; samler::Skriv(o,m.samlinger); gjest::Skriv(o,m.besok);
	o << m.barn.size() << ' '; for (const auto& [id,b] : m.barn) { o << id << ' '; barnestrek::Skriv(o,b); }
}
bool Les(std::istream& i, Maaling& m)
{
	int v, n; Maaling ny;
	if (!(i >> v >> ny.dag) || v != VERSJON || ny.dag < 0 || !samler::Les(i,ny.samlinger) || !gjest::Les(i,ny.besok)) return false;
	int neste = 0; for (const auto& rad : ny.samlinger.ting) if (rad.first != neste++) return false;
	if (!(i >> n) || n < 0 || n > MAKS_BARN) return false;
	while (n--)
	{
		int id; barnestrek::Barn b;
		if (!(i >> id) || id < 0 || !barnestrek::Les(i,b) || !ny.barn.emplace(id,b).second) return false;
	}
	if (!ny.dag && ny != Maaling{}) return false;
	m = std::move(ny); return true;
}
}
