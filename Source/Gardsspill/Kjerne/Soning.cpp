#include "Soning.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>

namespace gard::soning
{
constexpr int UTGAVE = 1, MAKS_KRAV = 1000000, DAGSVERK = 4;
constexpr int MEDFOLELSE = 5, TAP_AV_TILLIT = 5, TILLIT_JOBB = 45, TILLIT_VENN = 65, MAKS_TILLIT = 100;
static constexpr int VERDI[] = {1, 2, 8}; // korn, ved, dyr. Bruk den største enheten som passer først
static_assert(sizeof(VERDI) / sizeof(VERDI[0]) == VARER);

static bool Gyldig(const Dom& d)
{
	return d.hvem >= 0 && d.eier >= 0 && d.dommer >= 0 && d.hvem != d.eier && d.hvem != d.dommer
		&& d.dag >= 0 && d.skade >= 0 && d.skade <= MAKS_KRAV && d.krav > 0 && d.krav <= MAKS_KRAV;
}

bool Start(Sak& s, const Dom& dom)
{
	if (s != Sak{} || !Gyldig(dom)) return false;
	s.dom = dom; return true;
}

static long long Gjort(const Sak& s)
{
	long long n = s.arbeid; for (int v = 0; v < VARER; ++v) n += 1LL * s.betalt[v] * VERDI[v]; return n;
}

int Igjen(const Sak& s) { return int(std::max(0LL, s.dom.krav - Gjort(s))); }

// Hver nabo avgjør selv ut fra tilliten sin. Ta det beste tilbudet, med laveste id ved lik tillit.
static int NySjanse(const Dagen& d, int hvem, bool jobb)
{
	int best = jobb ? TILLIT_JOBB : TILLIT_VENN, valgt = -1;
	for (const Nabo& n : d.naboer)
	{
		if (n.id < 0 || n.id == hvem || (jobb && !n.harJobb) || n.tillit > MAKS_TILLIT) continue;
		if (n.tillit > best || (n.tillit == best && (valgt < 0 || n.id < valgt))) { valgt = n.id; best = n.tillit; }
	}
	return valgt;
}

Svar Morgen(Sak& s, int dag, const Dagen& d, Lager& egne, Lager& hosEier)
{
	Svar svar; if (s.dom.hvem < 0 || dag < s.dom.dag || dag <= s.sist) return svar;
	if (s.sist < 0 && s.dom.krav > s.dom.skade) { svar.medfolelse = MEDFOLELSE; svar.dommertillit = -TAP_AV_TILLIT; }
	s.sist = dag;
	if (!d.her) return svar;
	if (s.ferdig >= 0)
	{
		if (s.jobbHos < 0) svar.jobbHos = s.jobbHos = NySjanse(d, s.dom.hvem, true);
		if (s.venn < 0) svar.venn = s.venn = NySjanse(d, s.dom.hvem, false);
		return svar;
	}
	if (!d.eierHer) return svar;
	// Kan de møtes ved skaden, sparer den dømte varene og gjør arbeidet selv. Ellers går bare overskuddet til bot.
	if (d.vedSkaden && d.tid > 0)
	{
		svar.arbeid = std::min({DAGSVERK, d.tid, Igjen(s)}); s.arbeid += svar.arbeid;
	}
	else if (&egne != &hosEier)
	{
		for (int v = VARER - 1; v >= 0; --v)
		{
			if (egne[v] < 0 || d.trenger[v] < 0 || hosEier[v] < 0 || egne[v] <= d.trenger[v]) continue;
			const int n = std::min({egne[v] - d.trenger[v], Igjen(s) / VERDI[v], std::numeric_limits<int>::max() - hosEier[v]});
			egne[v] -= n; hosEier[v] += n; s.betalt[v] += n; svar.flyttet[v] = n;
		}
	}
	if (!Igjen(s)) { s.ferdig = dag; svar.ferdig = true; }
	return svar;
}

void Skriv(std::ostream& o, const Sak& s)
{
	const Dom& d = s.dom;
	o << UTGAVE << ' ' << d.hvem << ' ' << d.eier << ' ' << d.dommer << ' ' << d.dag << ' ' << d.skade << ' ' << d.krav << ' ' << s.sist << ' ' << s.arbeid << ' ';
	for (int n : s.betalt) o << n << ' ';
	o << s.ferdig << ' ' << s.jobbHos << ' ' << s.venn << ' ';
}

bool Les(std::istream& i, Sak& s)
{
	Sak t; Dom& d = t.dom; int v;
	if (!(i >> v >> d.hvem >> d.eier >> d.dommer >> d.dag >> d.skade >> d.krav >> t.sist >> t.arbeid) || v != UTGAVE || t.arbeid < 0) return false;
	for (int& n : t.betalt) if (!(i >> n) || n < 0) return false;
	if (!(i >> t.ferdig >> t.jobbHos >> t.venn)) return false;
	if (t == Sak{}) { s = t; return true; }
	if (!Gyldig(d) || (t.sist != -1 && t.sist < d.dag) || Gjort(t) > d.krav) return false;
	const int slutt = t.ferdig >= 0 ? t.ferdig : t.sist;
	if (t.ferdig < -1 || (t.ferdig >= 0) != (Gjort(t) == d.krav) || (t.ferdig >= 0 && (slutt < d.dag || slutt > t.sist))) return false;
	const long long dager = slutt < 0 ? 0 : 1LL + slutt - d.dag;
	if ((t.arbeid + DAGSVERK - 1) / DAGSVERK + (Gjort(t) > t.arbeid) > dager) return false;
	for (const int id : {t.jobbHos, t.venn}) if (id < -1 || id == d.hvem || (id >= 0 && (t.ferdig < 0 || t.sist == t.ferdig))) return false;
	s = t; return true;
}

}
