#include "Minner.h"
#include <algorithm>
#include <iomanip>
#include <istream>
#include <iterator>
#include <ostream>
#include <set>

namespace gard::minner
{
namespace
{
constexpr int AAR = person::AAR;
// styrke: gikk ut over en selv, familien, en venn, så det, hørte det. varer: dager for en selv og familien, venner og andre. verdi: hva det gjør med synet på den som gjorde det, i prosent av styrken
struct Rad { const char* navn; int styrke[5], varer[3], verdi; bool alle /* teller også når det gikk ut over andre enn oss */, stor /* spares til historien om byen */; };
constexpr Rad T[] =
{
	{"a killing",         {100, 100, 70, 60, 30}, {ALLTID, 4 * AAR, 2 * AAR},   -100, false, true},
	{"an attack",       {90, 80, 60, 50, 30},   {4 * AAR, 3 * AAR, 2 * AAR},  -80,  false, true},
	{"a fight",     {60, 50, 40, 30, 15},   {3 * AAR, 2 * AAR, 2 * AAR},  -50,  false, false},
	{"a fire",        {80, 70, 50, 40, 30},   {4 * AAR, 3 * AAR, 2 * AAR},  -80,  false, true},
	{"killing the helpless",  {100, 100, 70, 70, 40}, {ALLTID, 6 * AAR, 6 * AAR},   -90,  true,  true},
	{"a rescue",       {80, 50, 30, 20, 10},   {4 * AAR, 4 * AAR, 4 * AAR},  100,  false, false},
	{"shared food",          {60, 40, 25, 15, 8},    {4 * AAR, 4 * AAR, 4 * AAR},  100,  false, false},
	{"a hungry winter",  {70, 70, 70, 70, 40},   {3 * AAR, 3 * AAR, 3 * AAR},  0,    false, true},
	{"a promise kept", {40, 40, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  70,   false, false},
	{"a broken promise", {40, 40, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  -100, false, false},
	{"a gift",         {40, 40, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  70,   false, false},
	{"a theft",       {60, 50, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  -80,  false, false},
	{"kindness to prisoners",   {60, 50, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  50,   false, false},
	{"cruelty to prisoners",   {80, 70, 50, 40, 40},   {4 * AAR, 3 * AAR, 2 * AAR},  -60,  false, false},
	{"a body found",          {40, 60, 50, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  0,    false, false},
	{"a confession",   {40, 60, 50, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  0,    false, false},
	{"a judgement",          {60, 50, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  0,    false, false},
	{"a pardon",     {60, 50, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  0,    false, false},
	{"making peace",      {40, 40, 40, 40, 40},   {2 * AAR, 2 * AAR, 2 * AAR},  50,   false, false},
	{"an old grudge",      {0, 0, 0, 0, 0},        {1, 1, 1},                    -100, true,  false},
};
static_assert(std::size(T) == size_t(Slag::Antall));
const Rad& Raden(Slag s) { return T[int(s)]; }

Minne Lag(const Hendelse& h, Kilde k, Naer n, bool barn, int dag)
{
	const Rad& r = Raden(h.slag); Minne m; m.nr = h.nr; m.kilde = k; m.dag = dag; m.tror = h.av;
	m.styrke = r.styrke[k == Kilde::Rammet ? 0 : n != Naer::Andre ? int(n) : k == Kilde::Hoerte ? 4 : 3];
	m.varer = r.varer[k == Kilde::Rammet || k == Kilde::Gjorde || n <= Naer::Familie ? 0 : n == Naer::Venn ? 1 : 2];
	if (barn && h.slag == Slag::Sultevinter) m.varer *= 2; // den som sultet som barn, glemmer det sent
	return m;
}

void Husk(std::vector<Minne>& l, const Minne& ny, int dag)
{
	if (ny.styrke <= 0) return;
	l.push_back(ny); if (int(l.size()) <= PLASS) return;
	const auto vekt = [&](const Minne& m) { return Styrke(m, dag) + (m.varer == ALLTID ? 1000 : 0); };
	l.erase(std::min_element(l.begin(), l.end(), [&](const Minne& a, const Minne& c) { return vekt(a) < vekt(c); })); // er to like svake, går det eldste ut
}

bool Passer(const Hvem& t, const Hvem& q) { return q.id >= 0 ? t.id == q.id : q.fremmed.nr ? t.fremmed == q.fremmed : q.by >= 0 && t.by == q.by; }
Minne* Finn(Minnebok& b, int id, int nr) { return const_cast<Minne*>(Vet(b, id, nr)); }
}

int Styrke(const Minne& m, int dag)
{
	if (m.varer == ALLTID) return m.styrke;
	const int igjen = m.varer - std::max(0, dag - m.dag); return igjen <= 0 ? 0 : (m.styrke * igjen + m.varer - 1) / m.varer;
}

// ------------------------------------------------ det bygda melder
int Skjedde(Minnebok& b, Hendelse h, const std::vector<Vitne>& vitner)
{
	h.nr = b.neste++; h.fortalt = false; const Hendelse& e = b.hendt[h.nr] = h;
	for (const Vitne& v : vitner)
	{
		if (Vet(b, v.id, e.nr)) continue; // sto det samme navnet to ganger, gjelder det første
		Minne m = Lag(e, v.kilde, v.naer, v.barn, e.dag); m.tiltro = std::clamp(v.tiltro, 0, 100); if (v.feil && v.kilde != Kilde::Gjorde) m.tror = v.tror;
		Husk(b.folk[v.id], m, e.dag);
	}
	return e.nr;
}

bool Fortell(Minnebok& b, int fra, int til, int nr, Naer naer, int dag)
{
	const Minne* f = Vet(b, fra, nr); const auto h = b.hendt.find(nr); if (!f || f->tier || fra == til || h == b.hendt.end() || Styrke(*f, dag) <= 0) return false;
	const int tiltro = std::max(1, f->tiltro * HOERT / 100); const Hvem tror = f->tror;
	if (Minne* m = Finn(b, til, nr))
	{
		if (m->kilde == Kilde::Gjorde) return true;
		if (m->tror == tror) m->tiltro += (100 - m->tiltro) * tiltro / 300; // to som sier det samme
		else if (!m->tror.Kjent() || (m->kilde == Kilde::Hoerte && tiltro > m->tiltro)) { m->tror = tror; m->tiltro = tiltro; m->fra = fra; }
		return true;
	}

	Minne m = Lag(h->second, Kilde::Hoerte, naer, false, dag); m.tror = tror; m.tiltro = tiltro; m.fra = fra; Husk(b.folk[til], m, dag); return true;
}

void NyMorgen(Minnebok& b, const std::vector<int>& voksne, const std::function<Naer(int, const Hendelse&)>& naer, int dag)
{
	for (auto& [nr, h] : b.hendt)
	{
		if (h.fortalt || h.skjult || h.dag >= dag) continue;
		h.fortalt = true;
		// alle sier det samme som den sikreste, og den som gjorde det, sier ikke noe
		Minne sikrest; int fra = -1; for (const auto& [id, l] : b.folk) for (const Minne& m : l) if (m.nr == nr && m.kilde != Kilde::Gjorde && !m.tier && (fra < 0 || (m.tror.Kjent() && !sikrest.tror.Kjent()) || (m.tror.Kjent() == sikrest.tror.Kjent() && m.tiltro > sikrest.tiltro))) { sikrest = m; fra = id; }
		if (fra < 0 && Vet(b, h.av.id, nr)) continue; // bare den som gjorde det, vet det
		for (int id : voksne) if (!Vet(b, id, nr)) { Minne m = Lag(h, Kilde::Hoerte, naer(id, h), false, dag); m.fra = fra; if (fra >= 0) { m.tror = sikrest.tror; m.tiltro = std::max(1, sikrest.tiltro * HOERT / 100); } Husk(b.folk[id], m, dag); }
	}
	std::set<int> brukt;
	for (auto i = b.folk.begin(); i != b.folk.end();)
	{
		std::erase_if(i->second, [&](const Minne& m) { return Styrke(m, dag) <= 0; }); for (const Minne& m : i->second) brukt.insert(m.nr);
		i = i->second.empty() ? b.folk.erase(i) : std::next(i);
	}
	std::erase_if(b.hendt, [&](const auto& p) { return p.second.dag < dag && !Raden(p.second.slag).stor && !brukt.count(p.first); });
	for (auto i = b.hendt.begin(); int(b.hendt.size()) > STORE && i != b.hendt.end();) i = brukt.count(i->first) || i->second.dag >= dag ? std::next(i) : b.hendt.erase(i); // de eldste først
}

void Borte(Minnebok& b, int id) { b.folk.erase(id); }

Naer Naerhet(const hevn::En& e, int offer)
{
	if (e.id == offer) return Naer::Selv;
	const auto har = [&](const std::vector<int>& l) { return std::find(l.begin(), l.end(), offer) != l.end(); };
	if (offer >= 0 && (e.partner == offer || har(e.foreldre) || har(e.barn) || har(e.familie))) return Naer::Familie;
	return e.hvem && person::Til(*e.hvem, offer) >= person::Forhold::Venn ? Naer::Venn : Naer::Andre;
}

// ------------------------------------------------ oppslagene
const Minne* Vet(const Minnebok& b, int id, int nr)
{
	const auto i = b.folk.find(id); if (i == b.folk.end()) return nullptr;
	for (const Minne& m : i->second) if (m.nr == nr) return &m;
	return nullptr;
}

std::vector<Kjenner> HvemVet(const Minnebok& b, int nr, int dag)
{
	std::vector<Kjenner> ut; for (const auto& [id, l] : b.folk) for (const Minne& m : l) if (const int s = m.nr == nr ? Styrke(m, dag) : 0) ut.push_back({id, m.kilde, m.tiltro, s, m.tror});
	std::stable_sort(ut.begin(), ut.end(), [](const Kjenner& a, const Kjenner& c) { return a.tiltro > c.tiltro; }); return ut;
}

std::vector<const Minne*> Om(const Minnebok& b, int id, const Sok& s, int dag)
{
	std::vector<const Minne*> ut; const auto i = b.folk.find(id); if (i == b.folk.end()) return ut;
	for (const Minne& m : i->second)
	{
		const Hendelse* h = Sannhet(b, m.nr); if (!h || Styrke(m, dag) <= 0 || (s.slag >= 0 && int(h->slag) != s.slag) || h->dag < s.siden) continue;
		if (!s.hvem.Kjent() || Passer(m.tror, s.hvem) || Passer(h->mot, s.hvem)) ut.push_back(&m);
	}
	std::stable_sort(ut.begin(), ut.end(), [&](const Minne* a, const Minne* c) { return Styrke(*a, dag) > Styrke(*c, dag); }); return ut;
}

Mening Mener(const Minnebok& b, int id, const Hvem& hvem, int dag)
{
	Mening ut; const auto i = b.folk.find(id); if (i == b.folk.end() || !hvem.Kjent()) return ut;
	int tyngst = 0; for (const Minne& m : i->second)
	{
		if (m.kilde == Kilde::Gjorde || !Passer(m.tror, hvem)) continue;
		const Hendelse* h = Sannhet(b, m.nr); if (!h) continue;
		const Rad& r = Raden(h->slag); if (!r.alle && h->mot.Kjent() && !h->mot.Vaar()) continue; // det våre fiender gjør mot andre
		const int p = Styrke(m, dag) * r.verdi / 100; ut.tall += p; if (std::abs(p) > tyngst) { tyngst = std::abs(p); ut.nr = m.nr; ut.slag = h->slag; ut.dag = h->dag; }
	}
	ut.tall = std::clamp(ut.tall, -100, 100); return ut;
}

Stemning Folkets(const Minnebok& b, const std::vector<int>& voksne, const Hvem& hvem, int dag)
{
	Stemning s; for (int id : voksne) { const int n = Mener(b, id, hvem, dag).tall; s.godt += n > 0; s.vondt += n < 0; s.snitt += n; }
	if (!voksne.empty()) s.snitt /= int(voksne.size());
	return s;
}

const Hendelse* Sannhet(const Minnebok& b, int nr) { const auto i = b.hendt.find(nr); return i == b.hendt.end() ? nullptr : &i->second; }
const Hendelse* Hva(const Minnebok& b, int id, int nr) { return Vet(b, id, nr) ? Sannhet(b, nr) : nullptr; }

// ------------------------------------------------ lagring
// Versjon 1. Det som er som vanlig, skrives ikke, for det er mange minner: flagg sier hva som følger
namespace
{
constexpr int VERSJON = 1;
enum Flagg : int { TIER = 1, FRA = 2, TILTRO = 4, TROR = 8, DAG = 16, ALLE = 32 };
void Ut(std::ostream& o, const Hvem& h) { o << h.id << ' ' << h.fremmed.fro << ' ' << h.fremmed.nr << ' ' << h.by << ' '; }
bool Inn(std::istream& i, Hvem& h) { i >> h.id >> h.fremmed.fro >> h.fremmed.nr >> h.by; return i && h.id >= -1 && h.fremmed.nr >= 0 && h.by >= -1; }
}

void Skriv(std::ostream& o, const Minnebok& b)
{
	o << VERSJON << ' ' << b.neste << ' ' << b.hendt.size() << ' ';
	for (const auto& [nr, h] : b.hendt)
	{
		o << nr << ' ' << int(h.slag) << ' ' << h.dag << ' ' << h.x << ' ' << h.y << ' '; Ut(o, h.av); Ut(o, h.mot);
		o << std::quoted(h.avNavn) << ' ' << std::quoted(h.motNavn) << ' ' << (int(h.skjult) | int(h.fortalt) << 1 | int(h.oppdiktet) << 2) << ' ';
	}
	o << b.folk.size() << ' ';
	for (const auto& [id, l] : b.folk)
	{
		o << id << ' ' << l.size() << ' ';
		for (const Minne& m : l)
		{
			const Hendelse* h = Sannhet(b, m.nr); const int f = (m.tier ? TIER : 0) | (m.fra >= 0 ? FRA : 0) | (m.tiltro != 100 ? TILTRO : 0) | (!h || m.tror != h->av ? TROR : 0) | (!h || m.dag != h->dag ? DAG : 0);
			o << m.nr << ' ' << int(m.kilde) << ' ' << f << ' ' << m.styrke << ' ' << m.varer << ' ';
			if (f & FRA) o << m.fra << ' ';
			if (f & TILTRO) o << m.tiltro << ' ';
			if (f & TROR) Ut(o, m.tror);
			if (f & DAG) o << m.dag << ' ';
		}
	}
}

bool Les(std::istream& i, Minnebok& ut)
{
	Minnebok b; int v = 0, n = 0; i >> v >> b.neste >> n; if (!i || v != VERSJON || b.neste < 1 || n < 0 || n > 100000) return false;
	while (n--)
	{
		Hendelse h; int s = 0, f = 0; i >> h.nr >> s >> h.dag >> h.x >> h.y; if (!i || h.nr < 1 || h.nr >= b.neste || s < 0 || s >= int(Slag::Antall) || !Inn(i, h.av) || !Inn(i, h.mot)) return false;
		i >> std::quoted(h.avNavn) >> std::quoted(h.motNavn) >> f; if (!i || f < 0 || f > 7) return false;
		h.slag = Slag(s); h.skjult = (f & 1) != 0; h.fortalt = (f & 2) != 0; h.oppdiktet = (f & 4) != 0; if (!b.hendt.emplace(h.nr, h).second) return false;
	}
	i >> n; if (!i || n < 0 || n > 100000) return false;
	while (n--)
	{
		int id = 0, k = 0; i >> id >> k; if (!i || id < 0 || k < 1 || k > PLASS) return false;
		std::vector<Minne>& l = b.folk[id]; if (!l.empty()) return false;
		while (k--)
		{
			Minne m; int kilde = 0, f = 0; i >> m.nr >> kilde >> f >> m.styrke >> m.varer; const Hendelse* h = Sannhet(b, m.nr);
			if (!i || !h || kilde < 0 || kilde >= int(Kilde::Antall) || f < 0 || f >= ALLE || m.styrke < 1 || m.styrke > 100 || m.varer < 0) return false;
			m.kilde = Kilde(kilde); m.tier = (f & TIER) != 0; m.tror = h->av; m.dag = h->dag;
			if (f & FRA) i >> m.fra;
			if (f & TILTRO) i >> m.tiltro;
			if ((f & TROR) && !Inn(i, m.tror)) return false;
			if (f & DAG) i >> m.dag;
			if (!i || m.fra < -1 || m.tiltro < 0 || m.tiltro > 100) return false;
			l.push_back(m);
		}
	}
	ut = std::move(b); return true;
}

void FraHevn(Minnebok& b, const hevn::Hevner& h, int dag)
{
	std::map<std::pair<int, Fremmed>, int> kjent; // én hendelse for hver by og fiende, som alle deler
	const auto husk = [&](int id, int by, Fremmed f, const std::string& navn, const std::string& offer, int sinne, int varer)
	{
		if (sinne <= 0) return;
		int& nr = kjent[{by, f}]; if (!nr) { Hendelse e; e.slag = Slag::Gammelt; e.dag = dag; e.av.by = by; e.av.fremmed = f; e.avNavn = navn; e.motNavn = offer; nr = Skjedde(b, e, {}); b.hendt[nr].fortalt = true; }
		Minne m; m.nr = nr; m.dag = dag; m.styrke = sinne; m.varer = varer; m.tror = b.hendt[nr].av; Husk(b.folk[id], m, dag);
	};
	for (const auto& [id, s] : h.folk)
	{
		std::map<int, int> by = s.by;
		for (const hevn::Fiende& f : s.fiender) { husk(id, f.by, f.hvem, f.navn, f.offer, f.sinne, f.lofte ? ALLTID : f.sinne * hevn::GLEMMER_FIENDE); by[f.by] -= f.sinne; } // et minne om en fiende teller også mot byen hans
		for (const auto& [n, sinne] : by) husk(id, n, {}, "", "", sinne, sinne * hevn::GLEMMER_BY);
	}
}

const char* Navn(Slag s) { return Raden(s).navn; }
}
