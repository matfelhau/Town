#include "Slektsbok.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <sstream>

namespace gard::slekt
{
using person::Minne;
static_assert(int(Minne::Antall) <= int(Linje::Jobb), "minnene og bokens egne linjer har fått samme tall");
static_assert(int(Jobb::Antall) <= person::FAG, "jobbene er de første fagene");
static bool Dagbokslag(int s) { return (s >= 0 && s < Minne::Antall) || (s >= Linje::Jobb && s < Linje::Slutt); }

// Hvor viktig en linje er. Hvordan livet begynte og sluttet, glemmes aldri
static int Vekt(const Linje& l)
{
	switch (l.slag)
	{
	case Minne::Kom: case Minne::Fodt: case Minne::Dod: case Linje::Dro: return 100;
	case Minne::Barn: case Minne::Par: case Minne::Drepte: case Minne::Dom: return 9;
	case Minne::Skam: case Minne::Sverget: case Minne::Hevnet: case Minne::Angret: return 8;
	case Minne::Dode: case Minne::Mester: return 7;
	case Minne::Fiende: case Minne::Talent: case Minne::Vendte: case Minne::Voksen: return 6;
	case Linje::Jobb: { const int n = (l.til < 0 ? l.dag + 12 : l.til) - l.dag; return n >= 12 ? 7 : n >= 4 ? 5 : 2; }
	case Linje::Land: case Linje::Laget: case Linje::Felt: case Linje::Plantet: case Linje::Levert: case Minne::HardVinter: case Minne::Meglet: return 5;
	case Minne::Venn: case Minne::Forsont: case Minne::Mistet: return 4;
	default: return 3;
	}
}

static void Kutt(std::vector<Linje>& liv, int tak) { while (int(liv.size()) > tak) liv.erase(std::min_element(liv.begin(), liv.end(), [](const Linje& a, const Linje& b) { return Vekt(a) < Vekt(b); })); }

// Linjene står alltid etter dagen, og de fra samme dag i den rekkefølgen de kom
void Bok::Skriv(Blad& a, Linje l)
{
	a.liv.insert(std::upper_bound(a.liv.begin(), a.liv.end(), l.dag, [](int d, const Linje& q) { return d < q.dag; }), std::move(l)); Kutt(a.liv, LINJER);
}

// Minnet har bare navnet på den andre. Den som har det navnet og er nærmest, er den det gjelder
int Bok::Hvem(int selv, const person::Person* p, const Minne& m) const
{
	if (m.navn.empty()) return -1;
	const Blad& a = blad.at(selv); const auto er = [&](int id) { const Blad* q = Finn(id); return id != selv && q && q->navn == m.navn; };
	for (int id : a.partnere) if (er(id)) return id;
	for (int id : {a.mor, a.far}) if (er(id)) return id;
	if (p) for (const auto& [id, k] : p->kjente) if (k.navn == m.navn && er(id)) return id;
	for (auto i = blad.rbegin(); i != blad.rend(); ++i) if (er(i->first) && i->second.kom <= m.dag && (i->second.skjebne == Skjebne::Her || i->second.slutt >= m.dag - 1)) return i->first; // den yngste først, så et barn går foran en navnebror
	return -1;
}

// Kopierer minner som ikke står i boken fra før. Bare de fra og med dagen fra kan være nye
void Bok::Minnene(const Bygd& b, int id, const person::Person& p, const std::vector<Minne>& h, int fra)
{
	(void)b; Blad& a = blad[id];
	for (const Minne& m : h)
	{
		if (m.dag < fra) continue;
		if (std::any_of(a.liv.begin(), a.liv.end(), [&](const Linje& l) { return l.slag == int(m.slag) && l.dag == m.dag && l.tall == m.tall && l.navn == m.navn; })) continue;
		Linje l; l.slag = int(m.slag); l.dag = m.dag; l.tall = m.tall; l.navn = m.navn; l.hvem = Hvem(id, &p, m); Skriv(a, std::move(l));
	}
}

static void Oppdater(Blad& a, const Folk& f, int dag)
{
	a.barn = f.barn; a.gammel = f.gammel; a.fodt = dag - f.alder; a.mor = f.mor; a.far = f.far;
	if (a.figur != f.figur) a.figur = f.figur;
	if (f.partner >= 0 && (a.partnere.empty() || a.partnere.back() != f.partner)) { std::erase(a.partnere, f.partner); a.partnere.push_back(f.partner); }
}

void Bok::Ny(const Bygd& b, const Folk& f)
{
	Blad& a = blad[f.id]; a.navn = f.navn; a.kvinne = f.kvinne; a.utseende = f.utseende; Oppdater(a, f, b.Dag()); a.kom = b.Dag();
	for (const Minne& m : f.person.historie) if (m.slag == Minne::Kom || m.slag == Minne::Fodt) a.kom = m.dag;
	Naa& n = naa[f.id]; n.jobb = int(f.jobb); n.fra = b.Dag();
}

// Gravene finnes først når reglene om liv og død er med. Uten dem har alle som er borte, dratt
template <class T> static const auto* Graven(const T& b, int id)
{
	if constexpr (requires { b.graver; }) { for (auto i = b.graver.rbegin(); i != b.graver.rend(); ++i) if (i->hvem.id == id) return &*i; return static_cast<decltype(&*b.graver.rbegin())>(nullptr); }
	else return static_cast<const int*>(nullptr);
}
template <class G> static void Begravet(Blad& a, const G& g) { if constexpr (requires { g.av; }) { a.skjebne = Skjebne::Dod; a.slutt = g.dag; a.av = int(g.av); } }
template <class G> static const std::vector<Minne>* Gravskrift(const G& g) { if constexpr (requires { g.historie; }) return &g.historie; else return nullptr; }

void Bok::Vekk(const Bygd& b, int id)
{
	Blad& a = blad[id]; a.skjebne = Skjebne::Dro; a.slutt = b.Dag(); const int fra = naa.count(id) ? b.Dag() - 1 : INT_MIN; naa.erase(id); ++borte;
	if (const auto* g = Graven(b, id)) { Begravet(a, *g); if (const auto* h = Gravskrift(*g)) Minnene(b, id, person::Person(), *h, fra); }
	for (Linje& l : a.liv) if (l.slag == Linje::Jobb && l.til < 0) l.til = a.slutt;
	if (a.skjebne == Skjebne::Dro) { Linje l; l.slag = Linje::Dro; l.dag = a.slutt; Skriv(a, std::move(l)); }
}

// Når mange er borte, huskes bare det viktigste om dem som har vært borte lengst. Hvem de var, og slekten, glemmes aldri
void Bok::Spar() { if (borte <= GAMLE) return; const auto alle = Borte(); for (size_t i = GAMLE; i < alle.size(); ++i) Kutt(blad[alle[i]].liv, LINJER_GAMLE); }

template <class T> static void Allebegravde(const T& b, std::map<int, Blad>& blad)
{
	if constexpr (requires { b.graver; }) for (const auto& g : b.graver)
	{
		Blad& a = blad[g.hvem.id]; a.navn = g.hvem.navn; a.figur = g.hvem.figur; a.kvinne = g.hvem.kvinne; a.barn = g.hvem.barn; a.gammel = g.hvem.gammel; a.fodt = g.dag - g.hvem.alder; a.mor = g.hvem.mor; a.far = g.hvem.far; if (g.hvem.partner >= 0) a.partnere = {g.hvem.partner};
		a.kom = a.fodt; for (const Minne& m : g.historie) if (m.slag == Minne::Kom || m.slag == Minne::Fodt) a.kom = m.dag;
		if (Bygd::Deler) a.utseende = utseende::FraFigur(*Bygd::Deler, a.figur, a.navn);
		Begravet(a, g);
	}
}

void Bok::Start(const Bygd& b)
{
	*this = Bok(); sistDag = b.Dag(); Allebegravde(b, blad); borte = int(blad.size()); for (const Folk& f : b.folk) Ny(b, f);
	for (auto& [id, a] : blad) if (a.skjebne == Skjebne::Dod) for (int p : a.partnere) if (const auto i = blad.find(p); i != blad.end() && std::find(i->second.partnere.begin(), i->second.partnere.end(), id) == i->second.partnere.end()) i->second.partnere.insert(i->second.partnere.begin(), id);
	for (auto& [id, a] : blad) if (a.skjebne == Skjebne::Dod) if (const auto* g = Graven(b, id)) if (const auto* h = Gravskrift(*g)) Minnene(b, id, person::Person(), *h, INT_MIN);
	for (const Folk& f : b.folk) { Minnene(b, f.id, f.person, f.person.historie, INT_MIN); Naa& n = naa[f.id]; n.antall = f.person.historie.size(); if (n.antall) n.sist = f.person.historie.back(); }
	lest = b.hendelser.size(); Spar();
}

void Bok::Folg(const Bygd& b)
{
	const int dag = sistDag = b.Dag(); size_t kjent = 0;
	for (const Folk& f : b.folk) { if (const auto i = blad.find(f.id); i == blad.end() || i->second.skjebne != Skjebne::Her) Ny(b, f); else Oppdater(i->second, f, dag); ++kjent; }
	if (naa.size() > kjent) { std::vector<int> vekk; for (const auto& [id, n] : naa) if (std::none_of(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return f.id == id; })) vekk.push_back(id); for (int id : vekk) Vekk(b, id); Spar(); }
	for (const Folk& f : b.folk)
	{
		Naa& n = naa[f.id]; const auto& h = f.person.historie;
		if (n.antall != h.size() || (!h.empty() && !(n.sist == h.back()))) { Minnene(b, f.id, f.person, h, n.antall ? dag - 1 : INT_MIN); n.antall = h.size(); n.sist = h.empty() ? Minne() : h.back(); }
		if (f.barn) { n.jobb = 0; n.fra = dag; continue; }
		Blad& a = blad[f.id]; const auto siste = [&]() -> Linje* { for (auto i = a.liv.rbegin(); i != a.liv.rend(); ++i) if (i->slag == Linje::Jobb) return &*i; return nullptr; };
		if (n.jobb != int(f.jobb)) { if (Linje* l = siste(); l && l->til < 0) l->til = dag; n.jobb = int(f.jobb); n.fra = dag; }
		else if (n.jobb && dag - n.fra >= FAST_JOBB)
		{
			// den som bare var innom noe annet, har hatt jobben hele tiden
			Linje* l = siste(); if (l && l->til < 0) continue;
			if (l && l->tall == n.jobb && n.fra - l->til <= FAST_JOBB) { l->til = -1; continue; }
			Linje ny; ny.slag = Linje::Jobb; ny.dag = n.fra; ny.tall = n.jobb; Skriv(a, std::move(ny));
		}
	}
	// skjermen tømmer hendelsene når den har lest dem
	if (b.hendelser.size() < lest) lest = 0;
	for (; lest < b.hendelser.size(); ++lest) if (const Hendelse& q = b.hendelser[lest]; q.slag == Hendelse::Land && q.biom >= 0) if (const auto i = blad.find(q.folk); i != blad.end()) { Linje l; l.slag = Linje::Land; l.dag = dag; l.tall = q.biom; Skriv(i->second, std::move(l)); }
}

void Bok::Gjort(int id, int slag, long long antall)
{
	const auto i = blad.find(id); if (i == blad.end() || !naa.count(id)) return;
	static const int LAGET[] = {100, 500, 2000, 10000}, FELT[] = {25, 100, 500, 2000}, PLANTET[] = {25, 100, 500, 2000}, LEVERT[] = {250, 1000, 5000, 20000};
	const int* g = slag == Linje::Laget ? LAGET : slag == Linje::Felt ? FELT : slag == Linje::Plantet ? PLANTET : slag == Linje::Levert ? LEVERT : nullptr; if (!g || antall < g[0]) return;
	int n = g[0]; for (int k = 1; k < 4; ++k) if (antall >= g[k]) n = g[k];
	auto& liv = i->second.liv; const auto l = std::find_if(liv.begin(), liv.end(), [&](const Linje& q) { return q.slag == slag; }); if (l != liv.end()) { if (l->tall >= n) return; liv.erase(l); } // bare den største grensen står
	Linje ny; ny.slag = slag; ny.dag = sistDag; ny.tall = n; Skriv(i->second, std::move(ny));
}

// ------------------------------------------------ slekten
static void Eldst(const std::map<int, Blad>& alle, std::vector<int>& l) { std::stable_sort(l.begin(), l.end(), [&](int a, int b) { return alle.at(a).fodt < alle.at(b).fodt; }); }
static void Legg(std::vector<int>& l, int id) { if (std::find(l.begin(), l.end(), id) == l.end()) l.push_back(id); }

Tre Bok::Slekten(int id) const
{
	Tre t; const Blad* a = Finn(id); if (!a) return t; t.hvem = id;
	for (int f : {a->mor, a->far}) if (const Blad* q = Finn(f); q && f != id) { Legg(t.foreldre, f); for (int g : {q->mor, q->far}) if (Finn(g) && g != id) Legg(t.besteforeldre, g); }
	for (auto i = a->partnere.rbegin(); i != a->partnere.rend(); ++i) if (Finn(*i) && *i != id) Legg(t.partnere, *i);
	for (const auto& [k, q] : blad) { if (k == id) continue; if (q.mor == id || q.far == id) t.barn.push_back(k); else if ((q.mor >= 0 && q.mor == a->mor) || (q.far >= 0 && q.far == a->far)) t.sosken.push_back(k); }
	Eldst(blad, t.barn); Eldst(blad, t.sosken);
	for (int f : t.barn) { std::vector<int> l; for (const auto& [k, q] : blad) if ((q.mor == f || q.far == f) && k != id) l.push_back(k); Eldst(blad, l); for (int k : l) Legg(t.barnebarn, k); }
	return t;
}

Baand Bok::Hva(int fra, int til) const
{
	const Blad *a = Finn(fra), *b = Finn(til); if (!a || !b) return Baand::Ingen; if (fra == til) return Baand::Selv;
	if (til == a->mor || til == a->far) return Baand::Forelder;
	if (fra == b->mor || fra == b->far) return Baand::Barn;
	if (std::find(a->partnere.begin(), a->partnere.end(), til) != a->partnere.end()) return Baand::Partner;
	const bool mor = a->mor >= 0 && a->mor == b->mor, far = a->far >= 0 && a->far == b->far; if (mor || far) return mor && far ? Baand::Sosken : Baand::Halvsosken;
	for (int f : {a->mor, a->far}) if (const Blad* q = Finn(f); q && (q->mor == til || q->far == til)) return Baand::Besteforelder;
	for (int f : {b->mor, b->far}) if (const Blad* q = Finn(f); q && (q->mor == fra || q->far == fra)) return Baand::Barnebarn;
	return Baand::Ingen;
}

std::vector<int> Bok::Borte() const
{
	std::vector<int> l; for (const auto& [id, a] : blad) if (a.skjebne != Skjebne::Her) l.push_back(id);
	std::stable_sort(l.begin(), l.end(), [&](int a, int b) { return blad.at(a).slutt > blad.at(b).slutt; }); return l;
}

const char* Slektsnavn(Baand b, bool k)
{
	switch (b)
	{
	case Baand::Besteforelder: return k ? "Grandmother" : "Grandfather";
	case Baand::Forelder: return k ? "Mother" : "Father";
	case Baand::Sosken: return k ? "Sister" : "Brother";
	case Baand::Halvsosken: return k ? "Half sister" : "Half brother";
	case Baand::Partner: return "Partner";
	case Baand::Barn: return k ? "Daughter" : "Son";
	case Baand::Barnebarn: return k ? "Granddaughter" : "Grandson";
	default: return "";
	}
}

// ------------------------------------------------ tekst
std::string Tekst(const Linje& l)
{
	static const char* const FUNN[] = {"a deep forest", "a wide meadow", "rocky mountains", "a misty bog", "a leafy wood", "the coast", "the frozen tundra", "a flower grove", "a red canyon", "the ashlands", "a giant forest"}; static_assert(sizeof FUNN / sizeof *FUNN == ALLE_BIOMER);
	const std::string n = std::to_string(l.tall);
	switch (l.slag)
	{
	case Linje::Jobb:
	{
		std::string fag = person::Fagnavn(person::Fag(l.tall)); if (l.til < 0) { if (!fag.empty()) fag[0] = char(std::tolower((unsigned char)(fag[0]))); return "Took up " + fag; }
		const int d = std::max(1, l.til - l.dag); return fag + " for " + std::to_string(d) + (d == 1 ? " day" : " days");
	}
	case Linje::Land: return l.tall < 0 || l.tall >= ALLE_BIOMER ? "" : std::string("Discovered ") + FUNN[l.tall];
	case Linje::Laget: return "Had made " + n + " goods";
	case Linje::Felt: return "Had felled " + n + " trees";
	case Linje::Plantet: return "Had planted " + n + " trees";
	case Linje::Levert: return "Had carried " + n + " goods home";
	case Linje::Dro: return "Moved away";
	default: { if (l.slag < 0 || l.slag >= Minne::Antall) return ""; Minne m; m.slag = Minne::Slag(l.slag); m.dag = l.dag; m.tall = l.tall; m.navn = l.navn; return person::Tekst(m); }
	}
}

std::string Skjebnen(const Blad& a, int aar)
{
	static const char* const N[] = {"Died of old age", "Died of hunger", "Froze to death", "Died of sickness", "Died in an attack", "Was murdered"}; static_assert(sizeof N / sizeof *N == size_t(person::Dodsfall::Antall));
	if (a.skjebne == Skjebne::Her) return "";
	return std::string(a.skjebne == Skjebne::Dro ? "Moved away" : a.av < 0 || a.av >= int(person::Dodsfall::Antall) ? "Died" : N[a.av]) + ", year " + std::to_string(aar);
}

// ------------------------------------------------ lagring, som en egen del bak statistikken
static const std::string_view MERKE = "\nSLEKT1 ";
static std::string Ord(std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? "-" : s; }
static bool Les(std::istream& i, int& v, int fra = -1, int til = INT_MAX) { i >> v; return i && v >= fra && v <= til; }
static bool Les(std::istream& i, std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); return bool(i); }
static bool Les(std::istream& i, bool& b) { int v = 0; const bool ok = Les(i, v, 0, 1); b = v == 1; return ok; }

std::string Bok::Lagre() const
{
	std::ostringstream o; o << MERKE << sistDag << ' ' << blad.size() << ' ';
	for (const auto& [id, a] : blad)
	{
		o << id << ' ' << Ord(a.navn) << ' ' << Ord(a.figur) << ' ' << a.kvinne << ' ' << a.barn << ' ' << a.gammel << ' ' << a.fodt << ' ' << a.kom << ' ' << a.mor << ' ' << a.far << ' ' << int(a.skjebne) << ' ' << a.slutt << ' ' << a.av << ' '; utseende::Skriv(o, a.utseende);
		o << a.partnere.size() << ' '; for (int p : a.partnere) o << p << ' ';
		o << a.liv.size() << ' '; for (const Linje& l : a.liv) o << l.slag << ' ' << l.dag << ' ' << l.til << ' ' << l.hvem << ' ' << l.tall << ' ' << Ord(l.navn) << ' ';
	}
	o << naa.size() << ' '; for (const auto& [id, n] : naa) o << id << ' ' << n.jobb << ' ' << n.fra << ' ';
	o << "SLUTT"; return o.str();
}

bool Bok::Last(std::string_view fil, const Bygd& b)
{
	Start(b); const size_t m = fil.rfind(MERKE); if (m == std::string_view::npos) return false;
	std::istringstream i{std::string(fil.substr(m + MERKE.size()))}; Bok n; int antall = 0; if (!Les(i, n.sistDag, 0) || !Les(i, antall, 0, 1000000)) return false;
	while (antall--)
	{
		int id = 0, skjebne = 0, k = 0; Blad a; if (!Les(i, id, 0) || n.blad.count(id) || !Les(i, a.navn) || !Les(i, a.figur) || !Les(i, a.kvinne) || !Les(i, a.barn) || !Les(i, a.gammel) || !Les(i, a.fodt, -1000000) || !Les(i, a.kom, -1000000) || !Les(i, a.mor) || !Les(i, a.far) || !Les(i, skjebne, 0, int(Skjebne::Dro)) || !Les(i, a.slutt, 0) || !Les(i, a.av, -1, int(person::Dodsfall::Antall) - 1) || !utseende::Les(i, a.utseende)) return false;
		a.skjebne = Skjebne(skjebne); if (!Les(i, k, 0, 1000)) return false; while (k--) { int p = 0; if (!Les(i, p, 0)) return false; a.partnere.push_back(p); }
		if (!Les(i, k, 0, 1000)) return false;
		while (k--) { Linje l; if (!Les(i, l.slag, 0) || !Les(i, l.dag, -1000000) || !Les(i, l.til) || !Les(i, l.hvem) || !Les(i, l.tall) || !Les(i, l.navn)) return false; if (Dagbokslag(l.slag)) a.liv.push_back(std::move(l)); }
		n.borte += a.skjebne != Skjebne::Her; n.blad[id] = std::move(a);
	}
	if (!Les(i, antall, 0, 100000)) return false;
	while (antall--) { int id = 0; Naa q; if (!Les(i, id, 0) || !Les(i, q.jobb, 0, int(Jobb::Antall) - 1) || !Les(i, q.fra, 0) || !n.blad.count(id)) return false; n.naa[id] = q; }
	std::string slutt; i >> slutt; if (slutt != "SLUTT") return false;
	// boken må være om denne bygda. Alle som bor her, må stå i den som de er
	for (const Folk& f : b.folk) { const Blad* a = n.Finn(f.id); if (!a || a->skjebne != Skjebne::Her || a->navn != f.navn || a->mor != f.mor || a->far != f.far || !n.naa.count(f.id)) return false; Naa& q = n.naa[f.id]; q.antall = f.person.historie.size(); if (q.antall) q.sist = f.person.historie.back(); }
	if (n.naa.size() != b.folk.size()) return false;
	n.lest = b.hendelser.size(); *this = std::move(n); return true;
}
}
