#include "Bygd.h"
#include <istream>
#include <ostream>

// Liv, død og uvennskap i bygda. Reglene står i Livslop og Feide, og her får de vite hva som har hendt, og bygda gjør det de sier.
namespace gard
{
std::string Vedvarsel(const Bygd&); // i Skogvarsel.cpp. Må stå her og ikke inne i funksjonen, for der legger MSVC den utenfor gard
using person::Dodsfall; using FH = feide::Hendelse;
constexpr int SER_HVERANDRE = 100, ALENE = 25, SAMMEN = NATT / 6; // tikk mellom hver gang folk ser om noen er i nærheten, ruter, og så lenge to må ha arbeidet side om side
constexpr int FAA_VOKSNE = 5; // en firedel av de voksne må skaffe mat, og en femdel er for lite. Fra så mange er én for lite
constexpr int GRAVSKRIFT = 3, GAMMEL_GRAV = 2 * person::AAR; // så mange linjer av livet er igjen på graven etter så mange dager. Slektsboken har resten, og uten dette vokser lagringen for alltid

static person::Baand Baandet(const familie::Person& den, const Folk& f) { return f.partner == den.id ? person::Baand::Partner : den.mor == f.id || den.far == f.id ? person::Baand::Barn : f.mor == den.id || f.far == den.id || familie::Sosken(f.mor, f.far, den.mor, den.far) ? person::Baand::Familie : person::Baand::Ingen; }
static familie::Person Slekt(const Folk& f) { familie::Person p; p.id = f.id; p.navn = f.navn; p.figur = f.figur; p.kvinne = f.kvinne; p.gammel = f.gammel; p.barn = f.barn; p.alder = f.alder; p.partner = f.partner; p.mor = f.mor; p.far = f.far; return p; }
static familie::Folkeliste Gravlagte(const std::vector<livslop::Grav>& g) { familie::Folkeliste l; for (const auto& x : g) l.push_back(x.hvem); return l; }

void Bygd::Si(Hendelse::Slag s, const std::string& tekst, const Folk* f, int alvor) { Meld(s, f); hendelser.back().tekst = tekst; hendelser.back().alvor = alvor; }
static int Alvor(FH::Slag s)
{
	switch (s)
	{
	case FH::Fare: case FH::Angrep: case FH::Mord: case FH::Funnet: case FH::Tilstod: case FH::Avslort: case FH::Overbevist: case FH::Romte: case FH::Dommen: case FH::Gammelt: return 2;
	case FH::Rolig: case FH::Megling: case FH::Renvasket: return 0;
	default: return 1;
	}
}
familie::Folkeliste Bygd::Foer() const
{
	auto l = Gravlagte(graver); for (const auto& x : savnede) l.push_back(x.hvem); // slekten gjelder også før noen har funnet dem
	for (const Ferd& q : ferder) for (const Folk& f : q.folk) l.push_back(Slekt(f)); // foreldre på reise binder fortsatt slekten sammen
	for (const auto& [id, over] : dratt) { familie::Person p; p.id = id; p.mor = over.first; p.far = over.second; l.push_back(p); }
	return l;
}


// Den som ikke har noen i nærheten, er alene ute
void Bygd::SeHverandre()
{
	if (tikk % SER_HVERANDRE) return;
	for (size_t i = 0; i < folk.size(); ++i) for (size_t j = i + 1; j < folk.size(); ++j) if (Folk &a = folk[i], &b = folk[j]; std::max(std::abs(a.x - b.x), std::abs(a.y - b.y)) <= ALENE) a.saaNoen = b.saaNoen = tikk;
}

std::vector<Folk*> Bygd::AlleFolk() { std::vector<Folk*> l; for (Folk& f : folk) l.push_back(&f); for (Ferd& q : ferder) for (Folk& f : q.folk) l.push_back(&f); return l; }

// Døgnet som gikk: hva hver person fikk, og hvem den arbeidet eller sov ved siden av. Må leses før NyttDoegn begynner på nytt
Bygd::Doegnet Bygd::Natten() const
{
	Doegnet n; const auto huset = [&](const Folk& f) { const auto t = ting.find(f.plan.maal); return f.plan.gjor == Gjor::Sov && t != ting.end() && t->second.slag == Slag::Hus ? t->first : -1; };
	for (const Folk& f : folk) { Natta& a = n[f.id]; a.d = f.doegn; const int h = a.hus = huset(f); for (const Folk& b : folk) if (const auto i = f.naer.find(b.id); b.id != f.id && ((i != f.naer.end() && i->second >= SAMMEN) || (h >= 0 && huset(b) == h))) a.naer.push_back(b.id); }
	return n;
}

// Legger ned det personen bar, og rydder alt som peker på den. Den som er borte, får grav nå, eller når noen finner den
livslop::Grav Bygd::Bort(int id, Dodsfall av)
{
	Folk& f = *Finn(id); Arves(f, {id}, true); LeggNed(f); Villbort(id); person::Avslutt(f.person, av, Dag());
	livslop::Grav g; g.hvem = Slekt(f); g.av = av; g.dag = Dag(); g.aar = Aar(); g.historie = f.person.historie;
	const Folk borte = f; folk.erase(folk.begin() + (&f - folk.data())); hevn::Borte(hevner, id); minner::Borte(minnebok, id); tegn::Borte(tegnbok, id); tvist::Borte(tvister, id); krigsfolk::Borte(krigsfolk, id); Verktoyarv(borte);
	for (Folk* p : AlleFolk()) { Folk& a = *p; if (a.partner == id) a.partner = -1; if (a.med == id) a.med = -1; a.kjent.erase(id); a.naer.erase(id); a.pratet.erase(id); a.unna.erase(id); }
	return g;
}

void Bygd::Gravlegg(livslop::Grav g)
{
	if (!Gravsted(g.x, g.y)) if (const int r = NaermesteFri(B / 2, H / 2, true); r >= 0) { g.x = r % B; g.y = r / B; veier.bestilt.erase(Veisted(r)); } // hele landet er skog eller bygd på
	for (Folk* p : AlleFolk()) { Folk& f = *p; familie::Person den = g.hvem; const auto baand = Baandet(den, f); person::Dode(f.person, den.id, den.navn, den.partner == f.id ? person::Baand::Partner : baand, g.av, Dag()); if (den.partner == f.id || baand != person::Baand::Ingen) Preges(f); }
	++dode[int(g.av)]; graver.push_back(std::move(g)); Si(Hendelse::Dod, livslop::Tekst(graver.back()), nullptr, 2); hendelser.back().x = graver.back().x; hendelser.back().y = graver.back().y;
}

// Barn uten foreldre får en voksen som passer på dem
void Bygd::Verger()
{
	const auto alle = Liste(); auto doede = Gravlagte(graver); for (const auto& g : savnede) doede.push_back(g.hvem);
	std::vector<int> v; for (const Folk& f : folk) if (f.barn && f.verge >= 0) v.push_back(f.verge);
	for (Folk& f : folk)
	{
		if (!f.barn || Finn(f.mor) || Finn(f.far) || Borte(f.mor) || Borte(f.far)) { f.verge = -1; continue; }
		if (Finn(f.verge) || Borte(f.verge)) continue; // en som er ute og reiser, kommer hjem igjen
		f.verge = livslop::Verge(alle, doede, v, f.id); if (f.verge < 0) continue;
		v.push_back(f.verge); Si(Hendelse::Nytt, Finn(f.verge)->navn + " takes care of " + f.navn, &f);
	}
}

// Hver morgen etter NyttDoegn: varslene, og høyst én som døde i natt
bool Bygd::LivOgDod(const Doegnet& natt)
{
	for (auto& g : graver) if (Dag() - g.dag > GAMMEL_GRAV && int(g.historie.size()) > GRAVSKRIFT) person::Forkort(g.historie, GRAVSKRIFT);
	std::vector<livslop::En> l;
	for (Folk& f : folk) { const Folk::Doegn& d = natt.at(f.id).d; l.push_back({f.id, &f.liv, &f.person, {f.barn, f.alder, d.maaltider, d.sulten, d.kald}}); }
	const livslop::Morgen m = livslop::NyMorgen(l, Kast()); for (const auto& v : m.varsler) if (const Folk* f = Finn(v.id)) Si(Hendelse::Varsel, livslop::Tekst(f->navn, v), f, v.trinn);
	if (m.dod >= 0) Gravlegg(Bort(m.dod, m.av));
	Verger(); return m.dod >= 0;
}

sykdom::Dogn Bygd::Sykdogn(const Folk& f) const
{
	sykdom::Dogn d; d.barn = f.barn; d.alder = f.alder; d.kald = livslop::Trinn(f.liv, Dodsfall::Kulde) > 0; d.sulten = livslop::Trinn(f.liv, Dodsfall::Sult) > 0;
	d.lege = f.stelt; d.plass = !f.barn && f.jobb != Jobb::Ingen && sykdom::Arbeider(f.syk, sykvalg) ? f.id : -1; return d; // id-en, for folk flest arbeider ikke på noe felles sted
}
std::string Bygd::Feber(const Folk& f) const
{
	const auto t = sykdom::Trinnet(f.syk); if (t == sykdom::Trinn::Frisk) return Bitt(f) ? std::string("Snakebite: ") + (sykvalg == sykdom::Valg::Hjemme ? "resting helps" : "should rest") : ""; // se Villmarken.cpp
	const std::string r = sykdom::Raad(f.syk, Sykdogn(f), f.person); return r == "Recovering" ? std::string(t == sykdom::Trinn::Kritisk ? "Gravely ill" : sykdom::Navn(t)) + ", but recovering" : std::string(sykdom::Navn(t)) + ": " + r; // den som er på bedringens vei, er ikke døende
}

// Feberen går sin gang også på reise. Den som går med feber, blir verre til hen er alvorlig syk og må hvile på kjerra. Følget kan bli smittet. Bare voksne som ikke er gamle, reiser, så ingen blir døende der ute. Hjemme vet ingen noe før de er tilbake, se KomHjem
void Bygd::Reisefeber()
{
	for (Ferd& q : ferder) if (std::any_of(q.folk.begin(), q.folk.end(), [](const Folk& f) { return f.syk.tyngde > 0; }))
	{
		std::vector<sykdom::En> l; for (Folk& f : q.folk) { sykdom::Dogn d; d.barn = f.barn; d.alder = f.alder; d.plass = sykdom::Trinnet(f.syk) <= sykdom::Trinn::Feber ? f.id : -1; for (const Folk& a : q.folk) if (a.id != f.id) d.naer.push_back(a.id); l.push_back({f.id, &f.syk, &f.person, std::move(d)}); }
		sykdom::Bygda b; b.dag = Dag(); b.vinter = Tid() == Aarstid::Vinter; b.dodAlt = true; sykdom::NyMorgen(l, b, Kast()); for (Folk& f : q.folk) f.syk.full = 0;
	}
}
// Hver morgen etter LivOgDod: feberen. Det som hjelper, er hvile, varme, mat og stell i legehytta. Urtene er ikke laget ennå. Gir true når noen døde
bool Bygd::Feberen(bool doede, const Doegnet& natt)
{
	std::vector<sykdom::En> l;
	for (Folk& f : folk)
	{
		const Natta& n = natt.at(f.id); sykdom::Dogn d = Sykdogn(f); d.hus = n.hus;
		for (int id : n.naer) if (n.hus < 0 || natt.at(id).hus != n.hus) d.naer.push_back(id);
		d.fare = rasjon::Smitte(porsjon, f.barn, Dag()) * behov::Smittefare(f.behov) / 100;
		if (sykdom::Trinnet(f.syk) >= sykdom::Trinn::Verre && villmark.bod.Inne(villvarer::Slag::Legeplante) > int(std::count_if(folk.begin(), folk.end(), [&](const Folk& q) { return Bitt(q); }))) { d.urt = villvarer::Ta(villmark.bod, villvarer::Slag::Legeplante, 1, villvarer::Til::Brukt) > 0; Si(Hendelse::Nytt, f.navn + " was given a healing plant for the fever", &f); } // de som er bitt, går foran
		l.push_back({f.id, &f.syk, &f.person, std::move(d)});
	}
	sykdom::Bygda b; b.dag = Dag(); b.host = Tid() == Aarstid::Host; b.vinter = Tid() == Aarstid::Vinter; b.dodAlt = doede; for (int id : Alle(Slag::Legehytte)) if (b.lege < 0 && ting.at(id).mengde) if (const auto hos = Leger(id); !hos.empty()) b.lege = hos[0]; const sykdom::Morgen m = sykdom::NyMorgen(l, b, Kast());
	for (const auto& x : m.nytt) if (const Folk* f = Finn(x.id)) { const Folk* fra = Finn(x.fra); Si(Hendelse::Nytt, sykdom::Tekst(f->navn, x, fra ? fra->navn : ""), f, x.bedre ? 0 : x.trinn == sykdom::Trinn::Kritisk ? 2 : 1); }
	if (m.dod >= 0) Gravlegg(Bort(m.dod, Dodsfall::Sykdom)), Verger();
	Reisefeber(); return m.dod >= 0;
}

// Hver morgen etter LivOgDod: uvennskap, etterforskning og det folkene bestemmer. doede er sann når noen alt døde i natt
std::vector<feide::En> Bygd::Uvennene(const Doegnet& natt)
{
	std::vector<feide::En> l;
	for (Folk& f : folk)
	{
		feide::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.humor = Humor(f); e.voksen = !f.barn; e.sulten = livslop::Trinn(f.liv, Dodsfall::Sult) > 0; e.fryser = livslop::Trinn(f.liv, Dodsfall::Kulde) > 0; e.mett = f.sult > tall::METT / 2; e.partner = f.partner; e.farlig = Farlig(f); e.naer = natt.at(f.id).naer; e.ute = tikk - f.saaNoen > DOGN / 4;
		for (const Folk& a : folk) if (a.id != f.id && a.id != f.partner && (Baandet(Slekt(a), f) != person::Baand::Ingen || Baandet(Slekt(f), a) != person::Baand::Ingen)) e.familie.push_back(a.id);
		l.push_back(std::move(e));
	}
	return l;
}
void Bygd::Uvennskap(bool doede, const Doegnet& natt)
{
	auto l = Uvennene(natt); feide::Natt n; n.rolig = doede; n.knapp = feide::Knapphet(Mat() / std::max(1, MatPerDag())); n.borte = Reisende(); if (Tid() == Aarstid::Vinter) n.sno = Slump(4) ? feide::Sno::Ligger : feide::Sno::Faller; // finnes det vær en dag, skal snøen komme derfra
	EtterFeide(feide::NyMorgen(uvenner, l, Dag(), n, Kast()));
}
void Bygd::EtterFeide(const feide::Morgen& m)
{
	const auto navn = [&](int id) { const Folk* f = Finn(id); return f ? f->navn : std::string(); };
	for (const FH& h : m.hendelser) ++feider[h.slag], Si(Hendelse::Nytt, feide::Tekst(h, navn(h.a), navn(h.b), navn(h.c)), Finn(h.a >= 0 ? h.a : h.b), Alvor(h.slag));
	for (const FH& h : m.hendelser) teller.drapsforsok += h.slag == FH::Angrep, teller.oppklart += h.slag == FH::Avslort, teller.uoppklart += h.slag == FH::Uoppklart; // det bygda vet. Et skjult drap telles når det er funnet
	Husk(m);
	for (const FH& h : m.hendelser) if (h.slag == FH::Funnet) for (size_t i = 0; i < savnede.size(); ++i) if (savnede[i].hvem.id == h.b) { Gravlegg(std::move(savnede[i])); savnede.erase(savnede.begin() + long(i)); break; }
	if (m.dod >= 0) { livslop::Grav g = Bort(m.dod, Dodsfall::Drap); if (m.savnet) savnede.push_back(std::move(g)); else Gravlegg(std::move(g)); }
	if (m.forvist >= 0) Dra(m.forvist);
	Verger();
}

// ------------------------------------------------ krig og hevn
// ------------------------------------------------ matrasjoner
rasjon::Bygda Bygd::Matbod() const
{
	rasjon::Bygda b; b.mat = Mat(); b.dag = Dag(); for (const Folk& f : folk) ++(f.barn ? b.barn : b.voksne);
	const int foer = DagerTilVinter(); if (foer <= rasjon::VARSEL) for (b.tilVaar = foer; Tid(Dag() + b.tilVaar) == Aarstid::Vinter; ++b.tilVaar) {}
	b.overVinter = b.tilVaar ? b.tilVaar : DagerTilVinter() <= AARSDAGER ? DagerTilVinter() + Vinterdager() : 0;
	return b;
}
bool Bygd::VelgPorsjon(rasjon::Porsjon p) { return rasjon::Velg(porsjon, p, Dag()); }
// Fiske går hele året. Åkeren og skogen gir ingenting om vinteren
int Bygd::Matfolk() const { int n = 0; for (const Folk& f : folk) n += !f.barn && (f.jobb == Jobb::Fiske || (Tid() != Aarstid::Vinter && (f.jobb == Jobb::Dyrk || f.jobb == Jobb::Sank))); return n; }
std::string Bygd::Matvarsel() const
{
	const rasjon::Bygda b = Matbod(); const int n = Matfolk(); if (!b.voksne || n > 1 || (n && b.voksne < FAA_VOKSNE)) return "";
	if (rasjon::DagerMat(rasjon::Porsjon::Full, b) >= std::max(b.tilVaar, 2 * rasjon::LITE)) return "";
	return n ? "Only one person is making food" : "Nobody is making food";
}
// Flere ganger i døgnet: tilbake til fulle måltider når det er trygt, og én beskjed hver morgen så lenge nesten ingen skaffer mat. Den første dagen kommer den midt på dagen, så spilleren har rukket å gi jobber og kan rette det før maten er slutt
void Bygd::Matvakt()
{
	if (rasjon::SeEtter(porsjon, Matbod())) Si(Hendelse::Nytt, "There is enough food. Everyone gets full meals again", nullptr);
	if (tikk % DOGN == DOGN / rasjon::TRYGT * (tikk < DOGN ? 5 : 1)) if (const std::string s = Matvarsel(); !s.empty()) Si(Hendelse::Nytt, s, nullptr);
	if (tikk % DOGN == 2 * (DOGN / rasjon::TRYGT) && Tid() != Aarstid::Vinter && (Dag() == 1 || Tid() != Tid(Dag() - 1)))
	{
		const std::string ved = Vedvarsel(*this), skog = Skogvarsel();
		// På første spilledag samles rådene så de ikke skyver ut hverandre.
		if (Dag() == 1 && !ved.empty() && !skog.empty()) Si(Hendelse::Nytt, skog + ". " + ved, nullptr);
		else
		{
			if (!skog.empty()) Si(Hendelse::Nytt, skog, nullptr);
			if (!ved.empty()) Si(Hendelse::Nytt, ved, nullptr);
		}
	}
}
bool Bygd::FaarMat(const Folk& f) const
{
	if (porsjon.valg == rasjon::Porsjon::Full) return true;
	rasjon::Bygda b = Matbod(); for (const Folk& a : folk) b.mat -= a.id != f.id && a.plan.gjor == Gjor::Spis && !a.plan.begynt; // det andre er på vei for å spise, er ikke til overs for barna
	return rasjon::FaarSpise(porsjon, b, f.barn, f.id, f.doegn.maaltider, livslop::Trinn(f.liv, Dodsfall::Sult) >= livslop::KRITISK);
}

// Er det nesten ingen igjen når våren kommer, kommer det noen uansett senger og mat
void Bygd::Vaarfolk()
{
	if (Tid() != Aarstid::Vaar || Tid(Dag() - 1) != Aarstid::Vinter) return;
	int voksne = 0; for (const Folk& f : folk) voksne += !f.barn; voksne += Ute(); const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal).back()); if (!baal) return;
	for (int n = livslop::NyeOmVaaren(voksne); n-- > 0;)
	{
		const int r = NaermesteUte(baal->x, baal->y + 1, true); if (r < 0) return;
		int id = -1; if (Deler) id = Innflytter(r % B, r / B); else { auto doede = Gravlagte(graver); for (const auto& g : savnede) doede.push_back(g.hvem); if (const auto* v = livslop::NyInnflytter(Liste(), doede, Kast())) id = NyFolk(v->navn, r % B, r / B); }
		if (id < 0) return;
		sistKom = Dag(); Meld(Hendelse::Kom, Finn(id));
	}
}

// ------------------------------------------------ lagring, siste del av filen
static void Skrivliste(std::ostream& o, const std::vector<livslop::Grav>& v) { o << v.size() << ' '; for (const auto& g : v) livslop::Skriv(o, g); }
static bool Lesliste(std::istream& i, std::vector<livslop::Grav>& v) { int n = 0; i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { livslop::Grav g; if (!livslop::Les(i, g)) return false; v.push_back(std::move(g)); } return true; }

void Bygd::SkrivLiv(std::ostream& o) const
{
	const auto en = [&](const Folk& f) { livslop::Skriv(o, f.liv); o << f.verge << ' '; }; for (const Folk& f : folk) en(f); for (const Ferd& q : ferder) for (const Folk& f : q.folk) en(f);
	Skrivliste(o, graver); rasjon::Skriv(o, porsjon); for (int d = 0; d < person::FORSTE_DODSFALL; ++d) o << dode[d] << ' ';
	o << dratt.size() << ' '; for (const auto& [id, over] : dratt) o << id << ' ' << over.first << ' ' << over.second << ' ';
}

// Hvor mange som døde av det som er kommet til siden. Antallet står først, så det kan komme flere
void Bygd::SkrivDode(std::ostream& o) const { constexpr int F = person::FORSTE_DODSFALL, N = int(person::Dodsfall::Antall); o << N - F << ' '; for (int d = F; d < N; ++d) o << dode[d] << ' '; }
bool Bygd::LesDode(std::istream& i)
{
	int n = 0; i >> n; if (!i || n < 0 || n > int(person::Dodsfall::Antall) - person::FORSTE_DODSFALL) return false;
	for (int d = 0; d < n; ++d) { long long& x = dode[person::FORSTE_DODSFALL + d]; i >> x; if (!i || x < 0) return false; }
	return true;
}
bool Bygd::LesLiv(std::istream& i, bool slekt)
{
	int n = 0;
	for (Folk* f : AlleFolk()) { if (!livslop::Les(i, f->liv)) return false; i >> f->verge; }
	if (!Lesliste(i, graver) || !rasjon::Les(i, porsjon)) return false;
	for (int d = 0; d < person::FORSTE_DODSFALL; ++d) i >> dode[d];
	if (slekt) { i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { int id = 0, mor = 0, far = 0; i >> id >> mor >> far; if (!i || id < 0 || mor < -1 || far < -1) return false; dratt[id] = {mor, far}; } }
	return bool(i);
}

// Delen DRAP i lagringen: uvennskap og mord. Hevnen ligger i KRIG
constexpr int FEIDETALL_V1 = 26; // så mange slag hendelser fantes før Uro
void Bygd::SkrivDrap(std::ostream& o) const
{
	for (const Folk& f : folk) o << f.saaNoen << ' ';
	for (const Ferd& q : ferder) for (const Folk& f : q.folk) o << f.saaNoen << ' ';
	Skrivliste(o, savnede); feide::Skriv(o, uvenner); for (long long n : feider) o << n << ' ';
}
bool Bygd::LesDrap(std::istream& i, int v)
{
	for (Folk* f : AlleFolk()) i >> f->saaNoen;
	if (!Lesliste(i, savnede) || !feide::Les(i, uvenner)) return false;
	for (int k = 0; k < (v < 2 ? FEIDETALL_V1 : int(feide::Hendelse::Antall)); ++k) i >> feider[k];
	return bool(i);
}

// Delen FEBER i lagringen
void Bygd::SkrivFeber(std::ostream& o) const { for (const Folk& f : folk) sykdom::Skriv(o, f.syk); for (const Ferd& q : ferder) for (const Folk& f : q.folk) sykdom::Skriv(o, f.syk); o << int(sykvalg) << ' '; }
bool Bygd::LesFeber(std::istream& i, int)
{
	for (Folk* f : AlleFolk()) if (!sykdom::Les(i, f->syk)) return false;
	int v = -1; i >> v; if (v < 0 || v >= int(sykdom::Valg::Antall)) return false; sykvalg = sykdom::Valg(v); return true;
}
}
