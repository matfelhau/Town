#include "Bryllupkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::bryllupkobling
{
constexpr int VERSJON = 1, MAKS_PAR = 100000;

static const Folk* Finn(const Bygd& g, int id)
{
	for (const auto& f : g.folk) if (f.id == id) return &f;
	for (const auto& tur : g.ferder) for (const auto& f : tur.folk) if (f.id == id) return &f;
	return nullptr;
}

// Bygda gir dem partner straks. Bare i prøvens kopi står det at de venter på vielsen.
static bryllup::By Kopi(const Bygd& g, int a, int b)
{
	bryllup::By by; by.foer = g.Foer();
	by.sultevinter = g.Tid() == Aarstid::Vinter && !g.sultet.empty();
	const auto persondata = [](const Folk& f) {
		familie::Person p; p.id = f.id; p.partner = f.partner; p.mor = f.mor; p.far = f.far; p.barn = f.barn;
		return p;
	};
	for (const auto& f : g.folk)
	{
		auto p = persondata(f);
		if (p.id == a || p.id == b) p.partner = -1;
		by.her.push_back(p);
		if (person::Sorger(f.person,g.Dag())) by.sorg.push_back(f.id);
	}
	// Reisende kan være slektsledd, men kan ikke møte som gjester.
	for (const auto& tur : g.ferder) for (const auto& f : tur.folk) by.foer.push_back(persondata(f));
	return by;
}

void Se(Maaling& m, const Bygd& g)
{
	const int dag = g.Dag();
	for (const auto& f : g.folk) if (f.partner > f.id)
	{
		const int a = f.id, b = f.partner;
		if (m.par.contains({a,b}) || m.par.size() >= MAKS_PAR) continue;
		const auto* q = Finn(g,b);
		if (!q || q->partner != a) continue;
		// Fast kast fra hjemsted, dag og personnumre. Tar ingen tall fra bygdas Slump.
		const auto p = bryllup::Avtal(Kopi(g,a,b),a,b,dag,g.Hjemsted().fro + uint32_t(dag) + uint32_t(a) + uint32_t(b));
		if (p.dag > 0) m.par.emplace(std::pair{a,b},Par{dag,p.dag});
	}
	if (m.dag >= dag) return;
	m.dag = dag;
	// Bygda bruker ikke festmaten. Trekk tidligere fester fra det vi kan tilby nå.
	int mat = g.Mat();
	for (const auto& [id,p] : m.par) mat = std::max(0,mat-p.mat);
	for (auto& [id,p] : m.par) if (!p.gift)
	{
		const auto [a,b] = id;
		const auto* f = Finn(g,a); const auto* q = Finn(g,b);
		if (!f || !q || f->partner != b || q->partner != a) { p.gift = -1; continue; }
		if (p.avtalt > dag) continue;
		auto by = Kopi(g,a,b); by.mat = mat;
		if (std::count_if(by.her.begin(),by.her.end(),[&](const auto& v) { return v.id == a || v.id == b; }) != bryllup::PAR) continue;
		bryllup::Plan plan{a,b,p.avtalt};
		p.mat = bryllup::Morgen(plan,by,dag);
		if (p.mat) { p.gift = dag; mat -= p.mat; }
		else if (plan.dag < 0) p.gift = -1;
	}
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.par.size() << ' ';
	for (const auto& [id,p] : m.par) o << id.first << ' ' << id.second << ' ' << p.sammen << ' ' << p.avtalt << ' ' << p.gift << ' ' << p.mat << ' ';
}

bool Les(std::istream& i, Maaling& m)
{
	Maaling ny; int v, n;
	if (!(i >> v >> ny.dag >> n) || v != VERSJON || ny.dag < 0 || n < 0 || n > MAKS_PAR) return false;
	while (n--)
	{
		int a,b; Par p;
		if (!(i >> a >> b >> p.sammen >> p.avtalt >> p.gift >> p.mat) || a < 0 || a >= b ||
			p.sammen < 1 || p.sammen > ny.dag || p.avtalt <= p.sammen || p.avtalt-p.sammen > bryllup::VENTEDAGER ||
			p.gift < -1 || p.gift > ny.dag || (p.gift > 0 ? p.gift < p.avtalt || p.mat < bryllup::Mat({}) : p.mat != 0) ||
			!ny.par.emplace(std::pair{a,b},p).second) return false;
	}
	m = std::move(ny); return true;
}
}
