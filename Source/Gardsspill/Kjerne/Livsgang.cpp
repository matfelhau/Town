#include "Bygd.h"
#include <istream>
#include <ostream>

// Liv, død og uvennskap i bygda. Reglene står i Livslop og Feide, og her får de vite hva som har hendt, og bygda gjør det de sier.
namespace gard
{
using person::Dodsfall; using FH = feide::Hendelse;
constexpr int SER_HVERANDRE = 100, ALENE = 25, SAMMEN = NATT / 6; // tikk mellom hver gang folk ser om noen er i nærheten, ruter, og så lenge to må ha arbeidet side om side
constexpr int FAA_VOKSNE = 5; // en firedel av de voksne må skaffe mat, og en femdel er for lite. Fra så mange er én for lite
constexpr int GRAVPLASS = 7, GRAVER_BRED = 6;   // så langt fra bålet ligger gravene, og så mange på rad

static person::Baand Baandet(const familie::Person& den, const Folk& f) { return f.partner == den.id ? person::Baand::Partner : den.mor == f.id || den.far == f.id ? person::Baand::Barn : f.mor == den.id || f.far == den.id || (f.mor >= 0 && f.mor == den.mor) || (f.far >= 0 && f.far == den.far) ? person::Baand::Familie : person::Baand::Ingen; }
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
	for (const auto& [id, over] : dratt) { familie::Person p; p.id = id; p.mor = over.first; p.far = over.second; l.push_back(p); }
	return l;
}


// Den som ikke har noen i nærheten, er alene ute
void Bygd::SeHverandre()
{
	if (tikk % SER_HVERANDRE) return;
	for (size_t i = 0; i < folk.size(); ++i) for (size_t j = i + 1; j < folk.size(); ++j) if (Folk &a = folk[i], &b = folk[j]; std::max(std::abs(a.x - b.x), std::abs(a.y - b.y)) <= ALENE) a.saaNoen = b.saaNoen = tikk;
}

// Døgnet som gikk: hva hver person fikk, og hvem den arbeidet eller sov ved siden av. Må leses før NyttDoegn begynner på nytt
Bygd::Doegnet Bygd::Natten() const
{
	Doegnet n; const auto huset = [&](const Folk& f) { const auto t = ting.find(f.plan.maal); return f.plan.gjor == Gjor::Sov && t != ting.end() && t->second.slag == Slag::Hus ? t->first : -1; };
	for (const Folk& f : folk) { Natta& a = n[f.id]; a.d = f.doegn; const int h = huset(f); for (const Folk& b : folk) if (const auto i = f.naer.find(b.id); b.id != f.id && ((i != f.naer.end() && i->second >= SAMMEN) || (h >= 0 && huset(b) == h))) a.naer.push_back(b.id); }
	return n;
}

// Legger ned det personen bar, og rydder alt som peker på den. Den som er borte, får grav nå, eller når noen finner den
livslop::Grav Bygd::Bort(int id, Dodsfall av)
{
	Folk& f = *Finn(id); LeggNed(f); person::Avslutt(f.person, av, Dag());
	livslop::Grav g; g.hvem = Slekt(f); g.av = av; g.dag = Dag(); g.aar = Aar(); g.historie = f.person.historie;
	folk.erase(folk.begin() + (&f - folk.data())); for (Folk& a : folk) { if (a.partner == id) a.partner = -1; if (a.med == id) a.med = -1; a.kjent.erase(id); a.naer.erase(id); a.pratet.erase(id); a.unna.erase(id); }
	hevn::Borte(hevner, id); return g;
}

void Bygd::Gravlegg(livslop::Grav g)
{
	const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]); const int n = int(graver.size()), x = (baal ? baal->x : B / 2) + n % GRAVER_BRED, y = (baal ? baal->y : H / 2) + GRAVPLASS + n / GRAVER_BRED;
	if (const int r = NaermesteFri(std::clamp(x, 0, B - 1), std::clamp(y, 0, H - 1), true); r >= 0) { g.x = r % B; g.y = r / B; }
	for (Folk& f : folk) { familie::Person den = g.hvem; const auto baand = Baandet(den, f); person::Dode(f.person, den.id, den.navn, den.partner == f.id ? person::Baand::Partner : baand, g.av, Dag()); }
	++dode[int(g.av)]; graver.push_back(std::move(g)); Si(Hendelse::Dod, livslop::Tekst(graver.back()), nullptr, 2); hendelser.back().x = graver.back().x; hendelser.back().y = graver.back().y;
}

// Barn uten foreldre får en voksen som passer på dem
void Bygd::Verger()
{
	const auto alle = Liste(); auto doede = Gravlagte(graver); for (const auto& g : savnede) doede.push_back(g.hvem);
	std::vector<int> v; for (const Folk& f : folk) if (f.barn && f.verge >= 0) v.push_back(f.verge);
	for (Folk& f : folk)
	{
		if (!f.barn || Finn(f.mor) || Finn(f.far)) { f.verge = -1; continue; }
		if (Finn(f.verge)) continue;
		f.verge = livslop::Verge(alle, doede, v, f.id); if (f.verge < 0) continue;
		v.push_back(f.verge); Si(Hendelse::Nytt, Finn(f.verge)->navn + " takes care of " + f.navn, &f);
	}
}

// Hver morgen etter NyttDoegn: varslene, og høyst én som døde i natt
bool Bygd::LivOgDod(const Doegnet& natt)
{
	std::vector<livslop::En> l;
	for (Folk& f : folk) { const Folk::Doegn& d = natt.at(f.id).d; l.push_back({f.id, &f.liv, &f.person, {f.barn, f.alder, d.maaltider, d.sulten, d.kald}}); }
	const livslop::Morgen m = livslop::NyMorgen(l, Kast()); for (const auto& v : m.varsler) if (const Folk* f = Finn(v.id)) Si(Hendelse::Varsel, livslop::Tekst(f->navn, v), f, v.trinn);
	if (m.dod >= 0) Gravlegg(Bort(m.dod, m.av));
	Verger(); return m.dod >= 0;
}

// Hver morgen etter LivOgDod: uvennskap, etterforskning og det folkene bestemmer. doede er sann når noen alt døde i natt
void Bygd::Uvennskap(bool doede, const Doegnet& natt)
{
	std::vector<feide::En> l;
	for (Folk& f : folk)
	{
		feide::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.humor = Humor(f); e.voksen = !f.barn; e.sulten = livslop::Trinn(f.liv, Dodsfall::Sult) > 0; e.fryser = livslop::Trinn(f.liv, Dodsfall::Kulde) > 0; e.mett = f.sult > tall::METT / 2; e.partner = f.partner; e.naer = natt.at(f.id).naer; e.ute = tikk - f.saaNoen > DOGN / 4;
		for (const Folk& a : folk) if (a.id != f.id && a.id != f.partner && (Baandet(Slekt(a), f) != person::Baand::Ingen || Baandet(Slekt(f), a) != person::Baand::Ingen)) e.familie.push_back(a.id);
		l.push_back(std::move(e));
	}
	feide::Natt n; n.rolig = doede; if (Tid() == Aarstid::Vinter) n.sno = Slump(4) ? feide::Sno::Ligger : feide::Sno::Faller; // finnes det vær en dag, skal snøen komme derfra
	const feide::Morgen m = feide::NyMorgen(uvenner, l, Dag(), n, Kast());
	const auto navn = [&](int id) { const Folk* f = Finn(id); return f ? f->navn : std::string(); };
	for (const FH& h : m.hendelser) ++feider[h.slag], Si(Hendelse::Nytt, feide::Tekst(h, navn(h.a), navn(h.b), navn(h.c)), Finn(h.a >= 0 ? h.a : h.b), Alvor(h.slag));
	for (const FH& h : m.hendelser) if (h.slag == FH::Funnet) for (size_t i = 0; i < savnede.size(); ++i) if (savnede[i].hvem.id == h.b) { Gravlegg(std::move(savnede[i])); savnede.erase(savnede.begin() + long(i)); break; }
	if (m.dod >= 0) { livslop::Grav g = Bort(m.dod, Dodsfall::Drap); if (m.savnet) savnede.push_back(std::move(g)); else Gravlegg(std::move(g)); }
	if (m.forvist >= 0) Dra(m.forvist);
	Verger();
}

// ------------------------------------------------ krig og hevn
std::vector<hevn::En> Bygd::TilHevn()
{
	std::vector<hevn::En> l;
	for (Folk& f : folk)
	{
		hevn::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.voksen = !f.barn; e.partner = f.partner; for (int n : {f.mor, f.far}) if (n >= 0) e.foreldre.push_back(n);
		for (const Folk& a : folk) if (a.id != f.id) { if (a.mor == f.id || a.far == f.id) e.barn.push_back(a.id); else if (a.id != f.mor && a.id != f.far && a.id != f.partner && Baandet(Slekt(a), f) != person::Baand::Ingen) e.familie.push_back(a.id); }
		l.push_back(std::move(e));
	}
	return l;
}

// Hver morgen: sinnet som går over, og barna som er blitt voksne og husker
void Bygd::Hevnen() { auto l = TilHevn(); for (const auto& h : hevn::NyMorgen(hevner, l, Dag())) if (const Folk* f = Finn(h.a)) Si(Hendelse::Nytt, hevn::Tekst(h, f->navn, ""), f, 1); }

void Bygd::Krigstap(const std::vector<hevn::Tap>& tap, int by, const std::string& byNavn)
{
	auto l = TilHevn(); const auto m = hevn::EtterSlag(hevner, l, tap, by, Dag()); // før sorgen, for den bruker vennskapene
	for (const auto& t : tap) if (Finn(t.offer)) Gravlegg(Bort(t.offer, Dodsfall::Angrep));
	for (const auto& h : m) { const Folk* f = Finn(h.a); if (f || h.a < 0) Si(Hendelse::Nytt, hevn::Tekst(h, f ? f->navn : "", byNavn), f, 1); }
	Verger();
}

// ------------------------------------------------ matrasjoner
rasjon::Bygda Bygd::Matbod() const
{
	rasjon::Bygda b; b.mat = Mat(); b.dag = Dag(); for (const Folk& f : folk) ++(f.barn ? b.barn : b.voksne);
	if (Tid() == Aarstid::Vinter) while (Tid(Dag() + b.tilVaar) == Aarstid::Vinter) ++b.tilVaar;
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
// Flere ganger i døgnet: tilbake til fulle måltider når det er trygt, og én beskjed hver morgen så lenge nesten ingen skaffer mat. Den første dagen har spilleren ikke rukket å gi jobbene
void Bygd::Matvakt()
{
	if (rasjon::SeEtter(porsjon, Matbod())) Si(Hendelse::Nytt, "There is enough food. Everyone gets full meals again", nullptr);
	if (tikk >= DOGN && tikk % DOGN == DOGN / rasjon::TRYGT) if (const std::string s = Matvarsel(); !s.empty()) Si(Hendelse::Nytt, s, nullptr);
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
	int voksne = 0; for (const Folk& f : folk) voksne += !f.barn; const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal).back()); if (!baal) return;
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
	for (const Folk& f : folk) { livslop::Skriv(o, f.liv); o << f.verge << ' '; }
	Skrivliste(o, graver); rasjon::Skriv(o, porsjon); for (long long n : dode) o << n << ' ';
	o << dratt.size() << ' '; for (const auto& [id, over] : dratt) o << id << ' ' << over.first << ' ' << over.second << ' ';
}

bool Bygd::LesLiv(std::istream& i, bool slekt)
{
	int n = 0;
	for (Folk& f : folk) { if (!livslop::Les(i, f.liv)) return false; i >> f.verge; }
	if (!Lesliste(i, graver) || !rasjon::Les(i, porsjon)) return false;
	for (long long& x : dode) i >> x;
	if (slekt) { i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { int id = 0, mor = 0, far = 0; i >> id >> mor >> far; if (!i || id < 0 || mor < -1 || far < -1) return false; dratt[id] = {mor, far}; } }
	return bool(i);
}

// Delen DRAP i lagringen: uvennskap, mord og hevn
void Bygd::SkrivDrap(std::ostream& o) const
{
	for (const Folk& f : folk) o << f.saaNoen << ' ';
	Skrivliste(o, savnede); feide::Skriv(o, uvenner); hevn::Skriv(o, hevner); for (long long n : feider) o << n << ' ';
}
bool Bygd::LesDrap(std::istream& i)
{
	for (Folk& f : folk) i >> f.saaNoen;
	if (!Lesliste(i, savnede) || !feide::Les(i, uvenner) || !hevn::Les(i, hevner)) return false;
	for (long long& x : feider) i >> x;
	return bool(i);
}
}
