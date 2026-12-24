#include "Bygd.h"
#include <istream>
#include <ostream>

// Liv og død i bygda. Reglene står i Livslop og Rasjon, og her får de vite hva som har hendt, og bygda gjør det de sier.
namespace gard
{
constexpr int FAA_VOKSNE = 5; // en firedel av de voksne må skaffe mat, og en femdel er for lite. Fra så mange er én for lite
using person::Dodsfall;
constexpr int GRAVPLASS = 7, GRAVER_BRED = 6;   // så langt fra bålet ligger gravene, og så mange på rad

static person::Baand Baandet(const familie::Person& den, const Folk& f) { return f.partner == den.id ? person::Baand::Partner : den.mor == f.id || den.far == f.id ? person::Baand::Barn : f.mor == den.id || f.far == den.id || (f.mor >= 0 && f.mor == den.mor) || (f.far >= 0 && f.far == den.far) ? person::Baand::Familie : person::Baand::Ingen; }
static familie::Person Slekt(const Folk& f) { familie::Person p; p.id = f.id; p.navn = f.navn; p.figur = f.figur; p.kvinne = f.kvinne; p.gammel = f.gammel; p.barn = f.barn; p.alder = f.alder; p.partner = f.partner; p.mor = f.mor; p.far = f.far; return p; }
static familie::Folkeliste Gravlagte(const std::vector<livslop::Grav>& g) { familie::Folkeliste l; for (const auto& x : g) l.push_back(x.hvem); return l; }

familie::Folkeliste Bygd::Foer() const
{
	auto l = Gravlagte(graver); for (const auto& [id, over] : dratt) { familie::Person p; p.id = id; p.mor = over.first; p.far = over.second; l.push_back(p); }
	return l;
}

void Bygd::Si(Hendelse::Slag s, const std::string& tekst, const Folk* f) { Meld(s, f); hendelser.back().tekst = tekst; }

std::vector<Folk*> Bygd::AlleFolk() { std::vector<Folk*> l; for (Folk& f : folk) l.push_back(&f); for (Ferd& q : ferder) for (Folk& f : q.folk) l.push_back(&f); return l; }

// Døgnet som gikk. Må leses før NyttDoegn begynner på nytt
Bygd::Doegnet Bygd::Natten() const { Doegnet n; for (const Folk& f : folk) n[f.id] = f.doegn; return n; }

// Legger ned det personen bar, og rydder alt som peker på den
livslop::Grav Bygd::Bort(int id, Dodsfall av)
{
	Folk& f = *Finn(id); LeggNed(f); person::Avslutt(f.person, av, Dag());
	livslop::Grav g; g.hvem = Slekt(f); g.av = av; g.dag = Dag(); g.aar = Aar(); g.historie = f.person.historie;
	folk.erase(folk.begin() + (&f - folk.data())); hevn::Borte(hevner, id); krigsfolk::Borte(krigsfolk, id);
	for (Folk* p : AlleFolk()) { Folk& a = *p; if (a.partner == id) a.partner = -1; if (a.med == id) a.med = -1; a.kjent.erase(id); a.naer.erase(id); a.pratet.erase(id); a.unna.erase(id); }
	return g;
}

void Bygd::Gravlegg(livslop::Grav g)
{
	const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]); const int n = int(graver.size()), x = (baal ? baal->x : B / 2) + n % GRAVER_BRED, y = (baal ? baal->y : H / 2) + GRAVPLASS + n / GRAVER_BRED;
	if (const int r = NaermesteFri(std::clamp(x, 0, B - 1), std::clamp(y, 0, H - 1), true); r >= 0) { g.x = r % B; g.y = r / B; }
	for (Folk* p : AlleFolk()) { Folk& f = *p; familie::Person den = g.hvem; const auto baand = Baandet(den, f); person::Dode(f.person, den.id, den.navn, den.partner == f.id ? person::Baand::Partner : baand, g.av, Dag()); }
	++dode[int(g.av)]; graver.push_back(std::move(g)); Si(Hendelse::Dod, livslop::Tekst(graver.back()), nullptr); hendelser.back().x = graver.back().x; hendelser.back().y = graver.back().y;
}

// Barn uten foreldre får en voksen som passer på dem
void Bygd::Verger()
{
	const auto alle = Liste(); const auto doede = Gravlagte(graver);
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
	std::vector<livslop::En> l;
	for (Folk& f : folk) { const Folk::Doegn& d = natt.at(f.id); l.push_back({f.id, &f.liv, &f.person, {f.barn, f.alder, d.maaltider, d.sulten, d.kald}}); }
	const livslop::Morgen m = livslop::NyMorgen(l, Kast()); for (const auto& v : m.varsler) if (const Folk* f = Finn(v.id)) Si(Hendelse::Varsel, livslop::Tekst(f->navn, v), f);
	if (m.dod >= 0) Gravlegg(Bort(m.dod, m.av));
	Verger(); return m.dod >= 0;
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
// Flere ganger i døgnet: tilbake til fulle måltider når det er trygt, og én beskjed hver morgen så lenge nesten ingen skaffer mat. Den første dagen kommer den midt på dagen, så spilleren har rukket å gi jobber og kan rette det før maten er slutt
void Bygd::Matvakt()
{
	if (rasjon::SeEtter(porsjon, Matbod())) Si(Hendelse::Nytt, "There is enough food. Everyone gets full meals again", nullptr);
	if (tikk % DOGN == DOGN / rasjon::TRYGT * (tikk < DOGN ? 5 : 1)) if (const std::string s = Matvarsel(); !s.empty()) Si(Hendelse::Nytt, s, nullptr);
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
		int id = -1; if (Deler) id = Innflytter(r % B, r / B); else { const auto doede = Gravlagte(graver); if (const auto* v = livslop::NyInnflytter(Liste(), doede, Kast())) id = NyFolk(v->navn, r % B, r / B); }
		if (id < 0) return;
		sistKom = Dag(); Meld(Hendelse::Kom, Finn(id));
	}
}

// ------------------------------------------------ lagring, siste del av filen
void Bygd::SkrivLiv(std::ostream& o) const
{
	const auto en = [&](const Folk& f) { livslop::Skriv(o, f.liv); o << f.verge << ' '; }; for (const Folk& f : folk) en(f); for (const Ferd& q : ferder) for (const Folk& f : q.folk) en(f);
	o << graver.size() << ' '; for (const auto& g : graver) livslop::Skriv(o, g);
	rasjon::Skriv(o, porsjon); for (int d = 0; d < person::FORSTE_DODSFALL; ++d) o << dode[d] << ' ';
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
	i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { livslop::Grav g; if (!livslop::Les(i, g)) return false; graver.push_back(std::move(g)); }
	if (!rasjon::Les(i, porsjon)) return false;
	for (int d = 0; d < person::FORSTE_DODSFALL; ++d) i >> dode[d];
	if (slekt) { i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { int id = 0, mor = 0, far = 0; i >> id >> mor >> far; if (!i || id < 0 || mor < -1 || far < -1) return false; dratt[id] = {mor, far}; } }
	return bool(i);
}
}
