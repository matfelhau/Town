#include "Analyse.h"
#include <algorithm>
#include <sstream>

namespace gard::stat
{
// ------------------------------------------------ hva som sinker
// Huset, hytta, jordet eller lageret turen gjelder. Den som jobber ute fra en hytte, går for hytta. Et tre eller en stein er ikke noe sted man kan flytte
static int Stedet(const Bygd& b, const Folk& f)
{
	if (const auto i = b.ting.find(f.plan.maal); i != b.ting.end() && (i->second.slag == Slag::Lager || i->second.slag == Slag::Aaker || Bygd::Plassen(i->second.slag))) return i->first;
	return f.plan.gjor == Gjor::Arbeid && (f.plan.jobb == Jobb::Sank || f.plan.jobb == Jobb::Skog) && b.ting.count(f.hytte) ? f.hytte : -1;
}
static int Paavei(const Bygd& b, const Folk& f) // stedet noen er på vei til, eller -1
{
	const Plan& p = f.plan; return !f.barn && (p.gjor == Gjor::Hent || p.gjor == Gjor::Lever || (p.gjor == Gjor::Arbeid && !p.begynt && p.jobb != Jobb::Utforsk)) ? Stedet(b, f) : -1;
}

void Sinke::Start(const Bygd& b) { dager.clear(); sist.clear(); for (const Folk& f : b.folk) if (const int s = Paavei(b, f); s >= 0) sist[f.id] = s; }
void Sinke::Folg(const Bygd& b)
{
	const int dag = b.Dag(); if (dager.empty() || dager.back().dag != dag) { dager.emplace_back().dag = dag; if (dager.size() > SINKEDAGER + 1) dager.erase(dager.begin()); }
	Dag& d = dager.back(); for (const Folk& f : b.folk)
	{
		if (f.barn) continue; const Plan& p = f.plan; int t = -1;
		if (p.gjor == Gjor::Arbeid) t = p.begynt || p.jobb == Jobb::Utforsk ? JOBBET : GIKK; else if (p.gjor == Gjor::Gaa && p.jobb == Jobb::Utforsk) t = JOBBET; else if (p.gjor == Gjor::Hent || p.gjor == Gjor::Lever) t = BAR;
		else if (p.gjor == Gjor::Ingenting && !b.Natt() && f.jobb != Jobb::Ingen && f.grunn != Grunn::Ingen && int(f.grunn) < GRUNNER) { t = VENTET; ++d.grunn[size_t(f.grunn)]; }
		if (const bool hjelper = Hjelper(f); t >= 0 && (hjelper || (f.jobb != Jobb::Ingen && f.jobb < Jobb::Antall))) ++d.jobb[hjelper ? 0 : size_t(f.jobb)][size_t(t)];
		const auto i = sist.find(f.id); const int foer = i == sist.end() ? -1 : i->second, naa = Paavei(b, f); if (naa >= 0) { Vei& v = d.sted[naa]; ++v.tid; v.turer += naa != foer; sist[f.id] = naa; } else if (i != sist.end()) sist.erase(i);
	}
	if (b.tikk % 100 == 0) { for (Dag& q : dager) std::erase_if(q.sted, [&](const auto& s) { return !b.ting.count(s.first); }); std::erase_if(sist, [&](const auto& s) { return std::none_of(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return f.id == s.first; }); }); }
}
Sinke::Dag Sinke::Sum() const
{
	Dag ut; ut.dag = int(dager.size()); for (const Dag& d : dager) { for (size_t j = 0; j < d.jobb.size(); ++j) for (size_t t = 0; t < TIDER; ++t) ut.jobb[j][t] += d.jobb[j][t]; for (size_t g = 0; g < GRUNNER; ++g) ut.grunn[g] += d.grunn[g]; for (const auto& [id, v] : d.sted) { Vei& q = ut.sted[id]; q.tid += v.tid; q.turer += v.turer; } } return ut;
}

static const std::string_view SMERKE = "\nSINKE1 ", AMERKE = "\nAARBOK1 ";
static bool Les(std::istream& i, long long& ut, long long fra, long long til) { return bool(i >> ut) && ut >= fra && ut <= til; }
constexpr long long MEST = 1LL << 60;
std::string Sinke::Lagre() const
{
	std::ostringstream o; o << SMERKE << int(Jobb::Antall) << ' ' << int(TIDER) << ' ' << GRUNNER << ' ' << dager.size() << ' ';
	for (const Dag& d : dager) { o << d.dag << ' '; for (const auto& j : d.jobb) for (long long v : j) o << v << ' '; for (long long v : d.grunn) o << v << ' '; o << d.sted.size() << ' '; for (const auto& [id, v] : d.sted) o << id << ' ' << v.tid << ' ' << v.turer << ' '; }
	o << "SLUTT"; return o.str();
}
bool Sinke::Last(std::string_view fil, const Bygd& b)
{
	Start(b); const size_t m = fil.rfind(SMERKE); if (m == std::string_view::npos) return false; std::istringstream i{std::string(fil.substr(m + SMERKE.size(), 1 << 20))}; Sinke n; long long jobber, tider, grunner, antall, v, k;
	if (!Les(i, jobber, 1, int(Jobb::Antall)) || !Les(i, tider, TIDER, TIDER) || !Les(i, grunner, 1, GRUNNER) || !Les(i, antall, 0, SINKEDAGER + 1)) return false; // en eldre fil kan ha færre jobber og grunner
	for (; antall > 0; --antall)
	{
		Dag& d = n.dager.emplace_back(); if (!Les(i, v, 1, 1 << 30)) return false; d.dag = int(v); for (long long j = 0; j < jobber; ++j) for (long long& t : d.jobb[size_t(j)]) if (!Les(i, t, 0, MEST)) return false; for (long long g = 0; g < grunner; ++g) if (!Les(i, d.grunn[size_t(g)], 0, MEST)) return false;
		if (!Les(i, k, 0, 1000000)) return false; for (; k > 0; --k) { Vei q; if (!Les(i, v, 0, INT32_MAX) || !Les(i, q.tid, 0, MEST) || !Les(i, q.turer, 0, MEST)) return false; d.sted[int(v)] = q; } // et sted som er revet, ryddes bort av Folg
	}
	std::string slutt; if (!(i >> slutt) || slutt != "SLUTT") return false; dager = std::move(n.dager); return true;
}

// ------------------------------------------------ år mot år
const Aarslinje Aarslinjer[AARSTALL] =
{
	{Aarslinje::Sist, "People", 1, false, false}, {Aarslinje::Sum, "Born", 1, false, false}, {Aarslinje::Sum, "Moved in", 1, false, false}, {Aarslinje::Sum, "Moved away", -1, false, false}, {Aarslinje::Sum, "Deaths", -1, false, true},
	{Aarslinje::Sum, "Food made", 1, false, false}, {Aarslinje::Sum, "Food eaten", 0, false, false}, {Aarslinje::Minst, "Least food in storage", 1, false, false},
	{Aarslinje::Sum, "Wood made", 1, false, false}, {Aarslinje::Sum, "Wood burned", 0, false, false}, {Aarslinje::Minst, "Least wood in storage", 1, false, false}, {Aarslinje::Sum, "Stone made", 1, false, false}, {Aarslinje::Sum, "Buildings finished", 1, false, false},
	{Aarslinje::Snitt, "Hungry people, on average", -1, true, false}, {Aarslinje::Snitt, "Cold people, on average", -1, true, false}, {Aarslinje::Snitt, "Mood, %", 1, false, false}, {Aarslinje::Snitt, "Part of the day working, %", 0, false, false}, {Aarslinje::Snitt, "Part of the day walking, %", -1, false, false},
};

void Aarbok::Legg(int dag, const std::array<long long, AARSTALL>& t)
{
	if (!dager.empty() && dag < dager.back().dag) return; if (dager.empty() || dager.back().dag != dag) { dager.emplace_back().dag = dag; if (dager.size() > AARSDAGER_HUSKET) dager.erase(dager.begin()); }
	Dag& d = dager.back(); for (size_t i = 0; i < AARSTALL; ++i) switch (Aarslinjer[i].slag) { case Aarslinje::Sum: case Aarslinje::Snitt: d.tall[i] += t[i]; break; case Aarslinje::Minst: d.tall[i] = d.n ? std::min(d.tall[i], t[i]) : t[i]; break; case Aarslinje::Sist: d.tall[i] = t[i]; break; } ++d.n;
}
bool Aarbok::Tallet(int linje, int fra, int til, double& ut) const
{
	const Aarslinje::Slags s = Aarslinjer[linje].slag; long long n = 0, sum = 0; bool noe = false;
	for (auto i = std::lower_bound(dager.begin(), dager.end(), fra, [](const Dag& d, int v) { return d.dag < v; }); i != dager.end() && i->dag <= til; ++i) { const long long v = i->tall[size_t(linje)]; sum = s == Aarslinje::Minst && noe ? std::min(sum, v) : s == Aarslinje::Sum || s == Aarslinje::Snitt ? sum + v : v; n += i->n; noe = true; }
	ut = s == Aarslinje::Snitt ? double(sum) / 10.0 / double(std::max(1LL, n)) : double(sum); return noe; // snittene er i tideler
}
std::string Aarbok::Lagre() const { std::ostringstream o; o << AMERKE << int(AARSTALL) << ' ' << dager.size() << ' '; for (const Dag& d : dager) { o << d.dag << ' ' << d.n << ' '; for (long long v : d.tall) o << v << ' '; } o << "SLUTT"; return o.str(); }
bool Aarbok::Last(std::string_view fil)
{
	dager.clear(); const size_t m = fil.rfind(AMERKE); if (m == std::string_view::npos) return false; std::istringstream i{std::string(fil.substr(m + AMERKE.size(), 1 << 20))}; std::vector<Dag> n; long long linjer, antall, v; if (!Les(i, linjer, 1, AARSTALL) || !Les(i, antall, 0, AARSDAGER_HUSKET)) return false;
	for (; antall > 0; --antall) { Dag d; if (!Les(i, v, n.empty() ? 1 : n.back().dag + 1, 1 << 30)) return false; d.dag = int(v); if (!Les(i, v, 1, 1 << 30)) return false; d.n = int(v); for (long long l = 0; l < linjer; ++l) if (!Les(i, d.tall[size_t(l)], 0, MEST)) return false; n.push_back(d); }
	std::string slutt; if (!(i >> slutt) || slutt != "SLUTT") return false; dager = std::move(n); return true;
}

Dager Aarstiden(const Bygd& b, int aar, int aarstid)
{
	int neste = b.Dag(); while (b.Aar(neste) == b.Aar()) ++neste; const int foerste = neste + (aar - b.Aar() - 1) * AARET_ER, vinter = AARET_ER - b.Vinterdager(); if (aarstid < 0) return {foerste, foerste + AARET_ER - 1};
	const auto fra = [&](int a) { return a >= int(Aarstid::Vinter) + 1 ? AARET_ER : a == int(Aarstid::Vinter) ? vinter : std::min(vinter, a * tall::AARSDAGER); }; return {foerste + fra(aarstid), foerste + fra(aarstid + 1) - 1};
}
Sammenligning Sammenlign(const Bygd& b, int aarstid)
{
	Sammenligning s; s.aar = b.Aar(); s.naa = Aarstiden(b, s.aar, aarstid); if (s.naa.fra > b.Dag() && s.aar > 1) s.naa = Aarstiden(b, --s.aar, aarstid);
	s.ferdig = s.naa.til < b.Dag(); s.naa.til = std::min(s.naa.til, b.Dag()); const int fjor = s.aar > 1 ? Aarstiden(b, s.aar - 1, aarstid).fra : 1; s.i_fjor = {fjor, s.aar > 1 ? fjor + s.naa.til - s.naa.fra : 0}; return s;
}

int Doeden::Mest() const { int m = -1; bool likt = false; for (int s = 0; s < SLAG; ++s) if (const int n = av[size_t(s)].antall; n) { if (m < 0 || n > av[size_t(m)].antall) { m = s; likt = false; } else likt |= n == av[size_t(m)].antall; } return likt ? -1 : m; }
Doeden Doedsfallene(const Bygd& b, const slekt::Bok& bok)
{
	Doeden d; const int foerste = Aarstiden(b, 1, -1).fra; int fra[4]; for (int a = 0; a < 4; ++a) fra[a] = Aarstiden(b, 1, a).fra - foerste; // årene er like lange, så det holder å se på det første
	for (const auto& [id, a] : bok.Alle())
	{
		if (a.skjebne != slekt::Skjebne::Dod || a.av < 0 || a.av >= Doeden::SLAG) continue; Doeden::Slag& s = d.av[size_t(a.av)]; ++s.antall; s.alder += a.Alder(a.slutt); s.sist = std::max(s.sist, a.slutt); ++d.antall;
		const int i = ((a.slutt - foerste) % AARET_ER + AARET_ER) % AARET_ER; int t = 3; while (t > 0 && i < fra[t]) --t; ++d.tid[size_t(t)]; ++d.hvem[size_t(a.barn ? Doeden::BARN : a.gammel ? Doeden::GAMLE : Doeden::VOKSNE)]; ++d.aar[b.Aar(a.slutt)][size_t(a.av)];
	}
	return d;
}
}
