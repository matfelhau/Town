#include "Hevn.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::hevn
{
using person::Aarsak; using person::Akse; using person::Forhold; using person::Minne;
static_assert(BYGD + BARN < HUSKER && VENN + BARN >= HUSKER, "bare de som sto offeret nær, husker hvem det var");
static_assert(LOFTE < HEVN && SVERGET >= UFORSONLIG && UFORSONLIG >= HEVN, "et løfte tas opp igjen som voksen");

static bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
static En* Finn(std::vector<En>& alle, int id) { for (En& e : alle) if (e.id == id) return &e; return nullptr; }

static int Sint(const En& e, const Tap& t)
{
	const Forhold f = person::Til(*e.hvem, t.offer);
	const int n = (e.partner == t.offer || Har(e.foreldre, t.offer) || Har(e.barn, t.offer) ? NAERMEST : Har(e.familie, t.offer) ? FAMILIE : f == Forhold::NaerVenn ? NAER_VENN : f == Forhold::Venn ? VENN : BYGD) + (t.barn ? BARN : t.gammel ? GAMMEL : 0);
	return e.hvem->trekk[int(Akse::Flid)] < 0 ? n * 3 / 4 : n; // den bedagelige tar det med ro
}

std::vector<Hendelse> EtterSlag(Hevner& h, std::vector<En>& alle, const std::vector<Tap>& tap, int by, int dag)
{
	std::vector<Hendelse> ut;
	for (En& e : alle)
	{
		if (std::any_of(tap.begin(), tap.end(), [&](const Tap& t) { return t.offer == e.id; })) continue;
		for (const Tap& t : tap)
		{
			const int n = Sint(e, t); int& b = h.folk[e.id].by[by]; b = std::min(100, b + n);
			const bool lofte = !e.voksen && Har(e.foreldre, t.offer); if (!lofte && (!t.av.nr || n < HUSKER)) continue;
			auto& v = h.folk[e.id].fiender; auto f = std::find_if(v.begin(), v.end(), [&](const Fiende& x) { return x.hvem == t.av && x.by == by; });
			if (f == v.end()) { Fiende x; x.hvem = t.av; x.by = by; x.navn = t.av.nr ? t.avNavn : ""; v.push_back(x); f = v.end() - 1; }
			f->sinne = std::min(100, f->sinne + n); if (n > f->tyngst) { f->tyngst = n; f->offer = t.navn; f->dag = dag; }
			if (lofte && !f->lofte) { f->lofte = true; ut.push_back({Hendelse::Husker, e.id, by, t.av, t.navn, f->navn}); }
		}
	}
	if (const Rival r = Erkefienden(h); r.folk && r.hvem != h.erkefiende) { h.erkefiende = r.hvem; ut.push_back({Hendelse::Erkefiende, -1, r.by, r.hvem, "", r.navn}); }
	return ut;
}

std::vector<Hendelse> Skam(Hevner& h, std::vector<En>& alle, const std::vector<Udaad>& gjort, int by, int dag)
{
	std::vector<Hendelse> ut; std::map<int, int> skam; for (const Udaad& u : gjort) skam[u.hvem] = std::min(SKAM_MAKS, skam[u.hvem] + (u.barn ? SKAM_BARN : SKAM_GAMMEL));
	for (const auto& [id, n] : skam)
	{
		En* g = Finn(alle, id); if (!g) continue;
		person::Husk(*g->hvem, Minne::Skam, dag); bool noen = false;
		for (En& e : alle)
		{
			if (!e.voksen || e.id == id || MotBy(h, e.id, by) >= HEVN) continue; // den som selv vil ha hevn, synes de fikk som fortjent
			const bool glad = e.partner == id || Har(e.foreldre, id) || Har(e.barn, id) || Har(e.familie, id) || person::Til(*e.hvem, id) >= Forhold::Venn;
			person::Endre(*e.hvem, id, g->navn, -(glad ? n / 2 : n), Aarsak::Krig, dag); noen = true;
		}
		if (noen) ut.push_back({Hendelse::Mistillit, id, by, {}, "", ""});
	}
	return ut;
}

std::vector<Hendelse> NyMorgen(Hevner& h, std::vector<En>& alle, int dag)
{
	std::vector<Hendelse> ut;
	for (auto& [id, s] : h.folk)
	{
		const En* e = Finn(alle, id); std::map<int, int> bunn; // så lenge man hater noen derfra, er man ikke venn med byen
		for (Fiende& f : s.fiender)
		{
			if (dag % GLEMMER_FIENDE == 0) f.sinne = std::max(f.lofte ? LOFTE : 0, f.sinne - 1);
			if (f.lofte && !f.sverget && e && e->voksen) { f.sverget = true; f.sinne = std::max(f.sinne, SVERGET); person::Husk(*e->hvem, Minne::Sverget, dag, f.offer); ut.push_back({Hendelse::Sverget, id, f.by, f.hvem, f.offer, f.navn}); }
			bunn[f.by] = std::max(bunn[f.by], f.sinne / 2);
		}
		std::erase_if(s.fiender, [](const Fiende& f) { return f.sinne <= 0; });
		if (dag % GLEMMER_BY == 0) for (auto& [by, n] : s.by) n = std::max(bunn[by], n - 1);
		std::erase_if(s.by, [](const auto& x) { return x.second <= 0; });
	}
	std::erase_if(h.folk, [](const auto& x) { return x.second.by.empty() && x.second.fiender.empty(); });
	h.erkefiende = Erkefienden(h).hvem; return ut;
}

std::vector<Hendelse> Fred(Hevner& h, const std::vector<En>& alle, int by)
{
	std::vector<Hendelse> ut;
	for (const En& e : alle)
	{
		const auto i = h.folk.find(e.id); if (i == h.folk.end()) continue;
		const Fiende* verst = nullptr; for (const Fiende& f : i->second.fiender) if (f.by == by && f.sinne >= UFORSONLIG && (!verst || f.sinne > verst->sinne)) verst = &f;
		if (!verst) { if (const auto b = i->second.by.find(by); b != i->second.by.end()) b->second /= 2; } else if (e.voksen) ut.push_back({Hendelse::Uforsonlig, e.id, by, verst->hvem, verst->offer, verst->navn});
	}
	return ut;
}

std::vector<Hendelse> FiendeDod(Hevner& h, std::vector<En>& alle, Fremmed fiende, int drapsmann, int dag)
{
	std::vector<Hendelse> ut; if (!fiende.nr) return ut;
	const En* d = Finn(alle, drapsmann); Hendelse x; x.slag = Hendelse::Hevnet; x.a = d ? drapsmann : -1; x.fiende = fiende; int tyngst = 0;
	for (auto& [id, s] : h.folk) for (const Fiende& f : s.fiender)
	{
		if (f.hvem != fiende) continue;
		if (f.sinne > tyngst) { tyngst = f.sinne; x.by = f.by; x.offer = f.offer; x.fiendeNavn = f.navn; }
		if (const auto b = s.by.find(f.by); b != s.by.end()) b->second /= 2;
		if (En* e = Finn(alle, id)) { person::Husk(*e->hvem, Minne::Hevnet, dag, f.offer); if (d && id != drapsmann) person::Endre(*e->hvem, drapsmann, d->navn, 25, Aarsak::Hjelp, dag); }
	}
	for (auto& [id, s] : h.folk) std::erase_if(s.fiender, [&](const Fiende& f) { return f.hvem == fiende; });
	if (h.erkefiende == fiende) h.erkefiende = {};
	if (tyngst) ut.push_back(x);
	return ut;
}

void Borte(Hevner& h, int id) { h.folk.erase(id); }

// ------------------------------------------------ spørsmål
int MotBy(const Hevner& h, int id, int by) { const auto i = h.folk.find(id); if (i == h.folk.end()) return 0; const auto b = i->second.by.find(by); return b == i->second.by.end() ? 0 : b->second; }
int MotFiende(const Hevner& h, int id, Fremmed hvem) { const auto i = h.folk.find(id); if (i != h.folk.end() && hvem.nr) for (const Fiende& f : i->second.fiender) if (f.hvem == hvem) return f.sinne; return 0; }
int Mot(const Hevner& h, int id, int by, const std::vector<Fremmed>& motstandere) { int f = 0; for (const Fremmed& x : motstandere) f = std::max(f, MotFiende(h, id, x)); return MotBy(h, id, by) * MOT_BY / 100 + f * MOT_FIENDE / 100; }
int Stemning(const Hevner& h, const std::vector<En>& alle, int by) { int n = 0, sum = 0; for (const En& e : alle) if (e.voksen) { ++n; sum += MotBy(h, e.id, by); } return n ? sum / n : 0; }

Rival Erkefienden(const Hevner& h)
{
	std::map<Fremmed, Rival> alle; Rival r;
	for (const auto& [id, s] : h.folk) for (const Fiende& f : s.fiender) if (f.hvem.nr) { Rival& x = alle[f.hvem]; x.hvem = f.hvem; x.by = f.by; x.navn = f.navn; x.sinne += f.sinne; ++x.folk; }
	for (const auto& [hvem, x] : alle) if (x.sinne >= ERKEFIENDE && (x.sinne > r.sinne || (x.sinne == r.sinne && hvem == h.erkefiende))) r = x;
	return r;
}

person::Grunn Humor(const Hevner& h, int id)
{
	const auto i = h.folk.find(id); if (i == h.folk.end()) return {0, ""};
	const Fiende* f = nullptr; for (const Fiende& x : i->second.fiender) if (x.sinne >= HEVN && (!f || x.sinne > f->sinne)) f = &x;
	return f ? person::Grunn{-6, "Wants to avenge " + f->offer} : person::Grunn{0, ""};
}

// ------------------------------------------------ lagring. Et tomt navn skrives som en strek, og mellomrom som understrek
void Skriv(std::ostream& o, const Hevner& h)
{
	const auto ord = [](std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? std::string("-") : s; };
	o << h.erkefiende.fro << ' ' << h.erkefiende.nr << ' ' << h.folk.size() << ' ';
	for (const auto& [id, s] : h.folk)
	{
		o << id << ' ' << s.by.size() << ' '; for (const auto& [by, n] : s.by) o << by << ' ' << n << ' ';
		o << s.fiender.size() << ' '; for (const Fiende& f : s.fiender) o << f.hvem.fro << ' ' << f.hvem.nr << ' ' << f.by << ' ' << ord(f.navn) << ' ' << f.sinne << ' ' << ord(f.offer) << ' ' << f.tyngst << ' ' << f.dag << ' ' << f.lofte << ' ' << f.sverget << ' ';
	}
}

bool Les(std::istream& i, Hevner& ut)
{
	Hevner h; int n = 0; const auto antall = [&](int& x) { i >> x; return i && x >= 0 && x <= 100000; }; const auto ord = [&](std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); };
	i >> h.erkefiende.fro >> h.erkefiende.nr; if (!antall(n)) return false;
	while (n--)
	{
		int id = 0, k = 0; i >> id; if (!antall(k)) return false;
		Sinne& s = h.folk[id];
		while (k--) { int by = 0, x = 0; i >> by >> x; if (!i || x < 0 || x > 100) return false; s.by[by] = x; }
		if (!antall(k)) return false;
		while (k--) { Fiende f; i >> f.hvem.fro >> f.hvem.nr >> f.by; ord(f.navn); i >> f.sinne; ord(f.offer); i >> f.tyngst >> f.dag >> f.lofte >> f.sverget; if (!i || f.sinne < 0 || f.sinne > 100) return false; s.fiender.push_back(f); }
	}
	ut = std::move(h); return true;
}

// ------------------------------------------------ tekst
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& by)
{
	const std::string fiende = h.fiendeNavn.empty() ? "the people of " + by : h.fiendeNavn + " of " + by;
	switch (h.slag)
	{
	case Hendelse::Husker: return a + " will never forget what " + fiende + " did to " + h.offer;
	case Hendelse::Sverget: return a + " has grown up, and swears to avenge " + h.offer;
	case Hendelse::Erkefiende: return "The whole village now curses the name of " + fiende;
	case Hendelse::Mistillit: return "People turn away from " + a + " after what happened in " + by;
	case Hendelse::Hevnet: return a.empty() ? fiende + " is dead. " + h.offer + " is avenged" : a + " has avenged " + h.offer + ". " + fiende + " is dead";
	case Hendelse::Uforsonlig: return a + " cannot forgive " + by + " for the death of " + h.offer;
	default: return "";
	}
}
}
