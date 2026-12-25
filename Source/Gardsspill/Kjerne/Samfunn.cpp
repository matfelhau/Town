#include "Bygd.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>

// Kobler reglene om samfunnet til bygda: Bytrinn, Eie, Mening, Marked, Samling og Kallenavn. Reglene kjenner ikke Bygd, så her får de vite hvordan det står til.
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
	const auto liten = [](std::string s) { for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; }; const bytrinn::Trinn forrige = bytrinnet.trinn;
	if (bytrinn::Morgen(bytrinnet, TilTrinn(), Dag())) Si(Hendelse::Trinn, "Our " + liten(bytrinn::Navn(forrige)) + " has grown into a " + liten(bytrinn::Navn(bytrinnet.trinn)), nullptr);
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
	const auto foer = eiere; for (auto i = eiere.begin(); i != eiere.end();) { (dod ? eie::Dod : eie::Dro)(i->second, s, her, Dag()); i = i->second.eiere.empty() ? eiere.erase(i) : std::next(i); }
	if (!dod) return;
	const auto hjemme = Hjemmene(); for (const auto& [id, h] : eiere) if (!eie::EierAv(foer.at(id), f.id)) continue; else // søsken som arver sammen, kan bli uenige om hvem huset er for
	{
		auto alle = Tvistfolk(); std::vector<tvist::En> arvinger; for (tvist::En& e : alle) if (eie::EierAv(h, e.id) && !eie::EierAv(foer.at(id), e.id) && e.id != f.partner) { const auto b = hjemme.find(e.id); e.bor = b != hjemme.end() && b->second == id; arvinger.push_back(std::move(e)); }
		if (arvinger.size() > 1) Tvistnytt(tvist::Arvet(tvister, arvinger, id, Dag(), tvist::Overflod(Mat() / std::max(1, MatPerDag())), Kast()));
	}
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
int Bygd::Markedsnr() const
{
	const int tid = int(Tid()), dag = (Dag() - 1 - nullDag) % (4 * AARSDAGER) - tid * AARSDAGER, lengde = Tid() == Aarstid::Host ? 2 * AARSDAGER - Vinterdager() : AARSDAGER; // vinteren tar av høsten, så den er kortere på hard og lengre på rolig
	return Tid() != Aarstid::Vinter && dag == (lengde - 1) / 2 ? (Aar() - 1) * 3 + tid : -1;
}

std::vector<marked::Bod> Bygd::Husstander() const
{
	std::map<int, std::vector<const Folk*>> bor; const auto& hjemme = Hjemmene(); for (const Folk& f : folk) if (const auto h = hjemme.find(f.id); h != hjemme.end()) bor[h->second].push_back(&f);
	const int nr = Markedsnr(); std::vector<marked::Bod> boder; for (const auto& [id, inne] : bor)
	{
		std::vector<int> voksne; for (const Folk* f : inne) if (!f->barn) voksne.push_back(f->id);
		if (!voksne.empty()) boder.push_back({id, voksne[size_t(std::max(0, nr)) % voksne.size()], int(inne.size()), int(inne.size() - voksne.size())}); // de bytter på å stå i boden, og alle får sin tur
	}
	return boder;
}

void Bygd::Markedsmorgen()
{
	const int nr = Markedsnr(); const std::vector<marked::Bod> boder = Husstander(); const auto sted = [&] { if (const auto& baal = Alle(Slag::Baal); !baal.empty()) { hendelser.back().x = ting.at(baal[0]).x; hendelser.back().y = ting.at(baal[0]).y; } };
	if (nr >= 0 && marked::Marked(marked, boder, Dag()))
	{
		std::set<int> med; for (const marked::Bytte& b : marked.sist) { med.insert({b.hus, b.tilHus}); if (Folk *a = Finn(b.hvem), *c = Finn(b.tilHvem); a && c) Samtale(*a, *c); } // høyst én prat om dagen for hvert par
		Si(Hendelse::Nytt, "Market day: " + std::to_string(med.size()) + " households traded " + std::to_string(2 * marked.sist.size()) + " things", nullptr); sted();
	}
	if (Tid() == Aarstid::Vinter && Tid(Dag() - 1) != Aarstid::Vinter) marked::Slit(marked);
	for (const marked::Bod& b : boder) for (const Folk& f : folk) if (!f.barn && (Dag() + f.id) % marked::HVER == 0 && Hjem(f) == b.hus) marked::Lag(marked, b, f.id);
	if (const size_t n = nr >= 0 && marked.sist.empty() ? Selgere().size() : 0) { Si(Hendelse::Nytt, "Market day: " + std::to_string(n) + " households show what they made", nullptr); sted(); } // etter at dagens ting er laget, så tallet er det samme som bodene
}

// ------------------------------------------------ tvister om arv og handel
// De voksne som er i bygda nå
std::vector<tvist::En> Bygd::Tvistfolk() { std::vector<tvist::En> l; for (Folk& f : folk) if (!f.barn) { tvist::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; l.push_back(std::move(e)); } return l; }

void Bygd::Tvistnytt(const std::vector<tvist::Hendelse>& nytt) { for (const auto& h : nytt) Si(Hendelse::Nytt, tvist::Tekst(h), Finn(h.t.fra)); }

void Bygd::Tvistmorgen(const Doegnet& natt)
{
	const bool handlet = marked.dag == Dag() && !marked.sist.empty(); if (tvister.empty() && !handlet) return;
	auto l = Tvistfolk(); for (tvist::En& e : l) if (const auto n = natt.find(e.id); n != natt.end()) e.naer = n->second.naer;
	if (!tvister.empty()) Tvistnytt(tvist::Morgen(tvister, l, Dag(), Kast()));
	if (const int o = tvist::Overflod(Mat() / std::max(1, MatPerDag())); handlet && o) { std::vector<tvist::Bytte> b; for (const marked::Bytte& x : marked.sist) b.push_back({x.hvem, x.tilHvem, int(x.gir), int(x.faar)}); Tvistnytt(tvist::Handlet(tvister, l, b, Dag(), o, Kast())); }
}

bool Bygd::LesTvist(std::istream& i)
{
	if (!tvist::Les(i, tvister)) return false;
	std::set<int> her; for (const Folk* f : AlleFolk()) if (!f->barn) her.insert(f->id);
	return std::all_of(tvister.begin(), tvister.end(), [&](const tvist::Tvist& t) { return her.count(t.fra) && her.count(t.mot) && t.dag <= Dag(); });
}

void Bygd::SkrivMarked(std::ostream& o) const { marked::Skriv(o, marked); }

bool Bygd::LesMarked(std::istream& i)
{
	if (!marked::Les(i, marked) || marked.dag > Dag()) return false;
	return std::all_of(marked.skap.begin(), marked.skap.end(), [&](const auto& s) { const auto t = ting.find(s.first); return t != ting.end() && t->second.slag == Slag::Hus; });
}

// De som byttet noe, viser det de ga bort, og de andre det de har mest av. Én husstand alene er ikke noe marked
std::vector<Bygd::Utsalg> Bygd::Selgere() const
{
	std::vector<Utsalg> ut; if (marked.dag != Dag() || Markedsnr() < 0) return ut;
	const auto med = [&](int id, int hvem, marked::Kram t) { for (Utsalg& u : ut) if (u.hus == id) { if (u.en == u.to) u.to = t; return; } ut.push_back({id, hvem, 0, 0, t, t}); };
	for (const marked::Bytte& b : marked.sist) { med(b.hus, b.hvem, b.gir); med(b.tilHus, b.tilHvem, b.faar); }
	for (const marked::Bod& b : Husstander()) if (const auto s = marked.skap.find(b.hus); s != marked.skap.end() && std::none_of(ut.begin(), ut.end(), [&](const Utsalg& u) { return u.hus == b.hus; }))
	{
		std::vector<int> t; for (int n = 0; n < marked::TING; ++n) if (s->second[size_t(n)] > 0) t.push_back(n);
		std::stable_sort(t.begin(), t.end(), [&](int p, int q) { return s->second[size_t(p)] > s->second[size_t(q)]; }); if (!t.empty()) { med(b.hus, b.hvem, marked::Kram(t[0])); if (t.size() > 1) med(b.hus, b.hvem, marked::Kram(t[1])); }
	}
	if (ut.size() < 2) ut.clear();
	return ut;
}

// Bodene settes opp litt før folk kommer, og står til de går. Er det bygd der, får husstanden neste plass
std::vector<Bygd::Utsalg> Bygd::Boder() const
{
	constexpr int FOER = 7, ETTER = 5; static constexpr int PLASSER[][2] = {{-3, -2}, {3, -2}, {-4, 1}, {4, 1}, {0, -3}, {-2, 3}, {2, 3}}; // fra bålet til midt på bordet
	const samling::Regel& regel = samling::Regelen(samling::Slag::Marked); const auto& baal = Alle(Slag::Baal);
	if (marked.dag != Dag() || strid.flokk || baal.empty() || Klokke() < regel.fra - FOER || Klokke() >= regel.til + ETTER) return {};
	std::vector<Utsalg> ut = Selgere(); const Ting& midt = ting.at(baal[0]); const auto fritt = [&](int x, int y) { return Fri(x, y) && !Paa(x, y) && std::none_of(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return g.x == x && g.y == y; }); }; size_t n = 0;
	for (const auto& p : PLASSER) if (const int x = midt.x + p[0], y = midt.y + p[1]; n < ut.size() && fritt(x - 1, y) && fritt(x, y) && fritt(x + 1, y) && fritt(x, y - 1) && fritt(x, y + 1)) { ut[n].x = x; ut[n].y = y; ++n; }
	ut.resize(n); return ut;
}

// ------------------------------------------------ folk samler seg
// Hvem som kommer, bestemmes om morgenen. De går når tiden er inne, hvis ikke noe haster mer
void Bygd::Samlingsmorgen()
{
	// familie og venner husker dødsfallet fra dagen de fikk vite om det, se person::Dode. Et skjult drap kan være funnet lenge etterpå. Bekjente og uvenner blir hjemme
	const auto sorger = [&](const Folk& f, const livslop::Grav& g) { return std::any_of(f.person.historie.begin(), f.person.historie.end(), [&](const person::Minne& m) { return m.slag == person::Minne::Dode && m.dag >= std::max(g.dag, Dag() - 1) && m.navn == g.hvem.navn; }); };
	samlinger.liste.clear(); samling::Samling farvel; std::vector<const livslop::Grav*> doede;
	for (size_t n = size_t(std::max(0, samlinger.sett)); n < graver.size(); ++n) if (std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return sorger(f, graver[n]); })) doede.push_back(&graver[n]); // de noen fikk vite om siden i går morges. Gamle graver i en eldre lagring får ingen begravelse nå
	samlinger.sett = int(graver.size());
	for (const Folk& f : folk) if (std::any_of(doede.begin(), doede.end(), [&](const livslop::Grav* g) { return sorger(f, *g); })) farvel.kommer.push_back(f.id);
	if (!farvel.kommer.empty()) { farvel.x = doede[0]->x; farvel.y = doede[0]->y; for (const auto* g : doede) farvel.hvem.push_back(g->hvem.id); std::sort(farvel.hvem.begin(), farvel.hvem.end()); std::sort(farvel.kommer.begin(), farvel.kommer.end()); samlinger.liste.push_back(std::move(farvel)); }
	if (const auto baal = Alle(Slag::Baal); marked.dag == Dag() && !baal.empty())
	{
		samling::Samling s; s.slag = samling::Slag::Marked; s.x = ting.at(baal[0]).x; s.y = ting.at(baal[0]).y; std::set<int> med; for (const Utsalg& u : Selgere()) med.insert(u.hus);
		for (const auto& [id, hjem] : Hjemmene()) if (med.count(hjem)) s.kommer.push_back(id);
		if (!s.kommer.empty()) samlinger.liste.push_back(std::move(s));
	}
}

// Mat og ved går foran når det nesten er tomt
bool Bygd::Haster(const Folk& f) const
{
	const bool mat = Mat() < MatPerDag(), ved = Tid() == Aarstid::Vinter && Antall(VED) < VedPerNatt();
	return f.jobb == Jobb::Baer ? mat || ved : f.jobb == Jobb::Hogg ? ved : mat && (f.jobb == Jobb::Fiske || f.jobb == Jobb::Dyrk || f.jobb == Jobb::Sank);
}

const samling::Samling* Bygd::Samlingen(const Folk& f) const
{
	if (samlinger.liste.empty() || strid.flokk || Natt() || f.plan.gjor != Gjor::Ingenting || !f.bane.empty()) return nullptr;
	const auto* s = samling::Finn(samlinger, f.id, Klokke()); return s && samling::Inne(*s, f.tx, f.ty) ? s : nullptr;
}

bool Bygd::VelgSamling(Folk& f)
{
	if (samlinger.liste.empty() || strid.flokk || f.antall || (!f.barn && !Folkene(selvstyre::Omraade::Venner))) return false; // det man bærer på, leveres først
	const auto* s = samling::Finn(samlinger, f.id, Klokke()); if (!s || Haster(f)) return false;
	const std::vector<Utsalg> boder = s->slag == samling::Slag::Marked ? Boder() : std::vector<Utsalg>(); const auto mitt = std::find_if(boder.begin(), boder.end(), [&](const Utsalg& u) { return u.hvem == f.id; });
	const auto ledig = [&](int x, int y) // ingen står på en grav, i en dør eller oppå en annen
	{
		const int r = y * B + x; if (!samling::Inne(*s, x, y) || !Fri(x, y) || oppslag[r] || std::any_of(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return g.x == x && g.y == y; })) return false;
		for (const Utsalg& u : boder) if ((y == u.y && std::abs(x - u.x) <= 1) || (y == u.y - 1 && x == u.x && u.hvem != f.id)) return false; // bordet, og plassen til den som selger
		return std::none_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.id != f.id && (a.ty * B + a.tx == r || (a.plan.gjor == Gjor::Gaa && a.plan.rute == r)); });
	};
	const auto foran = [&](int x, int y) { return std::any_of(boder.begin(), boder.end(), [&](const Utsalg& u) { return y == u.y + 1 && std::abs(x - u.x) <= 1; }); };
	int valgt = -1; if (!boder.empty()) // den som selger, går bak bordet, og de andre til en bod det er plass foran
	{
		const int tid = (samling::Regelen(s->slag).til - Klokke()) * NATT / 100; const auto naar = [&](int x, int y) { return ledig(x, y) && Avstand(y * B + x) * 3 < tid; }; // god tid, for barna går saktere, og ingen bytter plass når det snart er over
		if (mitt != boder.end()) { if ((f.tx != mitt->x || f.ty != mitt->y - 1) && naar(mitt->x, mitt->y - 1)) valgt = (mitt->y - 1) * B + mitt->x; }
		else if (!foran(f.tx, f.ty) || !ledig(f.tx, f.ty)) for (size_t n = 0; n < boder.size() && valgt < 0; ++n) { const Utsalg& u = boder[(size_t(f.id) + n) % boder.size()]; for (const int d : {0, -1, 1}) if (valgt < 0 && naar(u.x + d, u.y + 1)) valgt = (u.y + 1) * B + u.x + d; }
	}
	if (valgt >= 0) { Plan p; p.gjor = Gjor::Gaa; p.rute = valgt; return Sett(f, p); }
	if (!ledig(f.tx, f.ty))
	{
		int best = -1; const int igjen = (samling::Regelen(s->slag).til * NATT + 99) / 100 - tikk % DOGN, /* på tikket, for klokka runder av */ bredde = samling::Regelen(s->slag).bredde;
		for (int d = 1; d <= bredde && best < 0; ++d) for (int y = s->y - d; y <= s->y + d; ++y) for (int x = s->x - d; x <= s->x + d; ++x) // innerst først
			if (std::max(std::abs(x - s->x), std::abs(y - s->y)) == d && ledig(x, y)) if (const int r = y * B + x; Avstand(r) / 5 * 7 < igjen && (best < 0 || avst[r] < avst[best])) best = r;
		Plan p; p.gjor = Gjor::Gaa; p.rute = best; return best >= 0 && Sett(f, p); // for langt unna eller ingen vei: som en vanlig dag
	}
	f.bane.clear(); f.grunn = Grunn::Ingen; { const int dag = tikk - tikk % DOGN, slutt = dag + (samling::Regelen(s->slag).til * NATT + 99) / 100; f.neste = std::min(f.neste, std::max(tikk + 1, slutt)); } // velger noe annet med en gang det er over
	if (s->slag == samling::Slag::Avreise) TokFarvel(f.id);
	if (!s->meldt) for (samling::Samling& a : samlinger.liste) if (&a == s) // når den første er framme
	{
		a.meldt = true; if (a.slag == samling::Slag::Avreise || a.slag == samling::Slag::Hjemkomst) Avskjedsnytt(a); if (a.slag != samling::Slag::Begravelse) continue; // markedet er meldt om morgenen
		const auto g = std::find_if(graver.begin(), graver.end(), [&](const livslop::Grav& q) { return q.hvem.id == a.hvem[0]; }); if (g == graver.end()) continue;
		Si(Hendelse::Nytt, a.hvem.size() == 1 ? "People gather at the grave to say goodbye to " + g->hvem.navn : "People gather at the graves to say goodbye", nullptr); hendelser.back().x = a.x; hendelser.back().y = a.y;
	}
	if (f.fritid == Fritid::Prat && f.friTid > 6) return true;
	f.fritid = Fritid::Staa; f.med = -1; f.friTid = 12; if (s->slag != samling::Slag::Marked) return true;
	for (Folk& a : folk) if (a.id != f.id && a.ty == f.ty && std::abs(a.tx - f.tx) <= 2 && !a.steg && !f.steg && a.fritid != Fritid::Prat && Samlingen(a) == s && !f.pratet.count(a.id) && !f.unna.count(a.id)) // de som står ved siden av hverandre på markedet, slår av en prat
	{
		f.fritid = a.fritid = Fritid::Prat; f.friTid = a.friTid = 100; f.med = a.id; a.med = f.id; if (Samtale(f, a)) f.friTid = a.friTid = 15; break;
	}
	return true;
}

// ------------------------------------------------ hva byen er kjent som
kallenavn::Dagen Bygd::Ryktet() const
{
	kallenavn::Dagen d; d.dag = Dag(); d.vi.folk = int(folk.size()) + Ute(); const auto verdi = [](const int* lager) { long long n = 0; for (int g = 0; g < nabo::GODS; ++g) n += 1LL * lager[g] * nabo::Vanlig(nabo::Gods(g)); return n; };
	const nabo::Bygda vi = Vi(); d.vi.varer = verdi(vi.lager);
	for (const nabo::By& b : utland.byer) if (b.lever) { d.andre.push_back({b.Folk() + b.ute, verdi(b.lager)}); d.kjent |= b.kjenner; d.hat = std::max(d.hat, b.hat); }
	d.vold = dode[int(person::Dodsfall::Angrep)] + dode[int(person::Dodsfall::Ulver)] + dode[int(person::Dodsfall::Drap)] + (teller.angrep - teller.vunnet); d.seire = teller.vunnet; d.fiender = teller.fiender; return d;
}

void Bygd::Ryktemorgen() { if (!utland.byer.empty() && !strid.flokk) kallenavn::Morgen(rykte, Ryktet()); } // et angrep som ikke er avgjort, er verken tapt eller vunnet
}
