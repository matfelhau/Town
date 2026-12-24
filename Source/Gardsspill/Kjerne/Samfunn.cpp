#include "Bygd.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>

// Kobler reglene om samfunnet til bygda: Bytrinn, Eie, Mening og Marked. Reglene kjenner ikke Bygd, så her får de vite hvordan det står til.
namespace gard
{
constexpr int SORG_DAGER = person::AAR / 2; // så lenge et dødsfall trekker ned det naboene synes om byen
constexpr int VANLIG_VEI = 20;              // ruter til jobben for dem som ikke har en fast arbeidsplass. Teller verken for eller mot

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

// Den som dør eller drar, gir huset sitt videre før bygda glemmer slekten, og mener ikke noe om byen lenger. med er alle som blir borte samtidig, så ingen av dem arver
void Bygd::Arves(const Folk& f, const std::vector<int>& med, bool dod)
{
	meninger.erase(f.id); eie::Slekt s; s.person = f.id; std::set<int> her; const auto samme = [](int a, int b) { return a >= 0 && a == b; };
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

// ------------------------------------------------ hva folk synes om byen
// Om natten som var, og om hvordan det står til nå. De som er ute og reiser, mener det de mente da de dro
void Bygd::Meningsmorgen()
{
	const auto hjemme = Hjemmene(); std::set<int> eier; for (const auto& h : eiere) eier.insert(h.second.eiere.begin(), h.second.eiere.end());
	const int mat = Mat() / std::max(1, MatPerDag()), sorg = int(std::count_if(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return Dag() - g.dag < SORG_DAGER; })); const auto baal = Alle(Slag::Baal);
	for (const Folk& f : folk)
	{
		if (f.barn) continue;
		const auto h = hjemme.find(f.id); const auto seng = ting.find(f.plan.maal); mening::Forhold q; q.matdager = mat; q.naboerDode = sorg; q.varme = f.kulde == 0; q.bosted = eier.count(f.id) > 0;
		q.seng = h != hjemme.end() || (f.plan.gjor == Gjor::Sov && seng != ting.end() && seng->second.slag == Slag::Hus);
		for (const Folk& a : folk) if (a.id != f.id) q.venner += a.id == f.partner || person::Til(f.person, a.id) >= person::Forhold::Venn;
		q.rettferdig = porsjon.valg != rasjon::Porsjon::BarnaForst || std::any_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.barn && (a.mor == f.id || a.far == f.id); }); // de uten barn synes ikke alltid det er rett at andres spiser først
		const auto jobb = ting.find(f.hytte), fra = ting.find(h != hjemme.end() ? h->second : baal.empty() ? -1 : baal[0]); q.arbeidsvei = jobb == ting.end() || fra == ting.end() ? VANLIG_VEI : std::abs(jobb->second.x - fra->second.x) + std::abs(jobb->second.y - fra->second.y);
		mening::Morgen(meninger[f.id], q);
	}
}

mening::Oversikt Bygd::Bymening() const { std::vector<mening::Tilstand> l; for (const auto& m : meninger) l.push_back(m.second); return mening::Byen(l); }

void Bygd::SkrivMening(std::ostream& o) const { o << meninger.size() << ' '; for (const auto& [id, m] : meninger) { o << id << ' '; mening::Skriv(o, m); } }

bool Bygd::LesMening(std::istream& i)
{
	size_t n = 0; if (!(i >> n)) return false; std::set<int> voksne; for (const Folk* f : AlleFolk()) if (!f->barn) voksne.insert(f->id); meninger.clear();
	while (n--) { int id = -1; mening::Tilstand m; if (!(i >> id) || !voksne.count(id) || !mening::Les(i, m) || !meninger.emplace(id, m).second) return false; }
	return true;
}

// ------------------------------------------------ markedsdagen
// Midt i hver årstid utenom vinteren. En husstand er de som bor i ett hus, og de som ikke har noe hjem, har ingen bod
bool Bygd::Markedsdag() const { return Tid() != Aarstid::Vinter && (Dag() - 1 - nullDag) % AARSDAGER == AARSDAGER / 2; }

void Bygd::Markedsmorgen()
{
	std::map<int, std::vector<Folk*>> bor; const auto hjemme = Hjemmene(); for (Folk& f : folk) if (const auto h = hjemme.find(f.id); h != hjemme.end()) bor[h->second].push_back(&f);
	std::vector<marked::Bod> boder; for (const auto& [id, inne] : bor)
	{
		std::vector<int> voksne; for (const Folk* f : inne) if (!f->barn) voksne.push_back(f->id);
		if (!voksne.empty()) boder.push_back({id, voksne[size_t(Dag()) % voksne.size()], int(inne.size()), int(inne.size() - voksne.size())}); // de bytter på å stå i boden
	}
	if (Markedsdag() && marked::Marked(marked, boder, Dag()))
	{
		std::set<int> med; for (const marked::Bytte& b : marked.sist) { med.insert({b.hus, b.tilHus}); if (Folk *a = Finn(b.hvem), *c = Finn(b.tilHvem); a && c) Samtale(*a, *c); } // høyst én prat om dagen for hvert par
		Si(Hendelse::Nytt, "Market day: " + std::to_string(med.size()) + " households traded " + std::to_string(2 * marked.sist.size()) + " things", nullptr);
	}
	if (Tid() == Aarstid::Vinter && Tid(Dag() - 1) != Aarstid::Vinter) marked::Slit(marked);
	for (const marked::Bod& b : boder) for (const Folk* f : bor.at(b.hus)) if (!f->barn && (Dag() + f->id) % marked::HVER == 0) marked::Lag(marked, b, f->id);
}

void Bygd::SkrivMarked(std::ostream& o) const { marked::Skriv(o, marked); }

bool Bygd::LesMarked(std::istream& i)
{
	if (!marked::Les(i, marked) || marked.dag > Dag()) return false;
	return std::all_of(marked.skap.begin(), marked.skap.end(), [&](const auto& s) { const auto t = ting.find(s.first); return t != ting.end() && t->second.slag == Slag::Hus; });
}
}
