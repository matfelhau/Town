#include "Bygd.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>

// Kobler reglene om samfunnet til bygda: Bytrinn og Eie. Reglene kjenner ikke Bygd, så her får de vite hvordan det står til.
namespace gard
{
bytrinn::By Bygd::TilTrinn() const
{
	bytrinn::By b; b.folk = int(folk.size()) + Ute(); b.senger = Sengene(); b.hus = int(Alle(Slag::Hus).size()); // en som er ute og reiser, bor her fortsatt
	b.matdager = Mat() / std::max(1, MatPerDag()); return b;
}

void Bygd::Trinnmorgen()
{
	const auto liten = [](std::string s) { for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; }; const bytrinn::Trinn forrige = trinn.trinn;
	if (bytrinn::Morgen(trinn, TilTrinn(), Dag())) Si(Hendelse::Trinn, "Our " + liten(bytrinn::Navn(forrige)) + " has grown into a " + liten(bytrinn::Navn(trinn.trinn)), nullptr);
}

// ------------------------------------------------ hvem som eier husene
// Et hus tilhører dem som bor der. Er det noen andre sitt, beholder eierne det så lenge en av dem ikke har noe annet hjem. Står det tomt, beholder eierne eller arvingene det
void Bygd::Eiemorgen()
{
	std::map<int, std::vector<const Folk*>> bor; const auto hjemme = Hjemmene(); for (const Folk& f : folk) if (const auto h = hjemme.find(f.id); h != hjemme.end()) bor[h->second].push_back(&f);
	for (const auto& [id, inne] : bor)
	{
		const auto her = [&](int hvem) { return std::any_of(inne.begin(), inne.end(), [&](const Folk* f) { return f->id == hvem; }); };
		eie::Hus& h = eiere.try_emplace(id, eie::Hus{id, {}, 0}).first->second; std::vector<int> nye = h.eiere;
		if (std::all_of(nye.begin(), nye.end(), [&](int e) { const auto i = hjemme.find(e); return i != hjemme.end() && i->second != id; }))
		{
			const Folk* forst = *std::min_element(inne.begin(), inne.end(), [](const Folk* a, const Folk* b) { return std::pair(a->barn, a->id) < std::pair(b->barn, b->id); }); nye = {forst->id}; // en voksen, og den som har bodd i bygda lengst
		}
		for (const Folk* f : inne) if (f->partner >= 0 && her(f->partner) && std::find(nye.begin(), nye.end(), f->partner) != nye.end()) nye.push_back(f->id); // et par eier sammen
		eie::Flytt(h, std::move(nye), Dag());
	}
}

// Den som dør eller drar, gir sin del videre før bygda glemmer slekten. med er alle som blir borte samtidig, så ingen av dem arver
void Bygd::Arves(const Folk& f, const std::vector<int>& med, bool dod)
{
	eie::Slekt s; s.person = f.id; std::set<int> her; const auto samme = [](int a, int b) { return a >= 0 && a == b; };
	for (const Folk* p : AlleFolk())
	{
		if (std::find(med.begin(), med.end(), p->id) == med.end()) her.insert(p->id);
		if (p->id == f.partner) s.partner.push_back(p->id);
		if (samme(p->mor, f.id) || samme(p->far, f.id)) s.barn.push_back(p->id);
		if (samme(f.mor, p->id) || samme(f.far, p->id)) s.foreldre.push_back(p->id);
		if (p->id != f.id && (samme(p->mor, f.mor) || samme(p->far, f.far))) s.sosken.push_back(p->id);
	}
	for (auto i = eiere.begin(); i != eiere.end();) { (dod ? eie::Dod : eie::Dro)(i->second, s, her, Dag()); i = i->second.eiere.empty() ? eiere.erase(i) : std::next(i); }
}

void Bygd::SkrivEie(std::ostream& o) const { o << eiere.size() << ' '; for (const auto& [id, h] : eiere) eie::Skriv(o, h); }

bool Bygd::LesEie(std::istream& i)
{
	size_t n = 0; if (!(i >> n)) return false; std::set<int> her; for (const Folk* f : AlleFolk()) her.insert(f->id); eiere.clear();
	while (n--)
	{
		eie::Hus h; if (!eie::Les(i, h) || h.eiere.empty() || h.siden > Dag() || !std::includes(her.begin(), her.end(), h.eiere.begin(), h.eiere.end())) return false;
		const auto t = ting.find(h.id); if (t == ting.end() || t->second.slag != Slag::Hus || !eiere.emplace(h.id, h).second) return false;
	}
	return true;
}
}
