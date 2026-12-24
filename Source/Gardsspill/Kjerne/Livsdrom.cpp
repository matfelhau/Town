#include "Livsdrom.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::livsdrom
{
static_assert(std::size(ONSKER) == int(Maal::Antall));
static bool Finnes(Maal m) { return m > Maal::Ingen && m < Maal::Antall; }
static void Start(Liv& l, Maal m, bool hemmelig)
{
	l.maal = m; l.fase = Fase::Vil; l.innsats = l.ventet = l.tom = 0; l.hemmelig = hemmelig;
}

Svar Morgen(Liv& l, const Dag& d, uint32_t slump)
{
	Svar s;
	if (d.voksen && l.avkall != Maal::Ingen) { s.oppdaget = l.avkall; l.avkall = Maal::Ingen; }
	if (l.fase == Fase::Tom && --l.tom == 0) l.fase = Fase::Naadd;
	if ((l.fase == Fase::Uten || l.fase == Fase::Naadd) && Finnes(d.lyst) && d.lyst != l.maal) { Start(l, d.lyst, slump % HEMMELIG == 0); s.ny = true; return s; }
	if (l.fase != Fase::Vil) return s;
	if (d.naadde == l.maal)
	{
		l.fase = Fase::Tom; l.tom = HVILE; l.innsats = l.ventet = 0; l.hemmelig = false;
		l.glede = std::min(MAKS_GLEDE, l.glede + GLEDE); s.oppfylt = true; return s;
	}
	if (d.vendepunkt && Finnes(d.lyst) && d.lyst != l.maal) { Start(l, d.lyst, slump % HEMMELIG == 0); s.endret = true; return s; }
	l.ventet = std::min(UTSATT, l.ventet + 1);
	if (d.enAnnenNaadde == l.maal) { s.gratulererOgGaar = true; return s; }
	const Onske& m = ONSKER[int(l.maal)];
	s.hjelp = d.gammel && d.venner && !l.hemmelig && l.ventet == UTSATT && l.innsats < m.dagsverk;
	if (s.hjelp) l.innsats = std::min(m.dagsverk, l.innsats + HJELP);
	if (m.vaar)
	{
		s.pakker = d.vaarstart;
		if (s.pakker && l.innsats < m.dagsverk) ++l.innsats;
		s.drar = s.pakker && l.innsats == m.dagsverk && d.kanDra;
	}
	else if (d.overskudd && l.innsats < m.dagsverk) { s.ekstraArbeid = true; ++l.innsats; }
	s.klar = l.innsats == m.dagsverk; return s;
}

static void Avslutt(Liv& l, Fase f) { l.fase = f; l.ventet = l.innsats = 0; l.hemmelig = false; }
bool GiVidere(Liv& forelder, Liv& barn, Maal barnetsLyst)
{
	if (forelder.fase != Fase::Vil || forelder.ventet < UTSATT || barn.fase != Fase::Uten || barnetsLyst != forelder.maal) return false;
	Start(barn, barnetsLyst, false); Avslutt(forelder, Fase::Gitt);
	forelder.glede = std::min(MAKS_GLEDE, forelder.glede + STOLTHET); return true;
}
bool LeggBort(Liv& forelder, Liv& barn, bool barnetTrengerHjelp)
{
	if (&forelder == &barn || forelder.fase != Fase::Vil || !barnetTrengerHjelp || barn.avkall != Maal::Ingen) return false;
	barn.avkall = forelder.maal; Avslutt(forelder, Fase::Ofret); return true;
}

void Skriv(std::ostream& o, const Liv& l)
{
	o << VERSJON << ' ' << int(l.maal) << ' ' << int(l.fase) << ' ' << l.innsats << ' ' << l.ventet << ' ' << l.tom << ' ' << l.glede << ' ' << int(l.hemmelig) << ' ' << int(l.avkall) << ' ';
}

bool Les(std::istream& i, Liv& l)
{
	int v, m, f, h, a; Liv n;
	if (!(i >> v >> m >> f >> n.innsats >> n.ventet >> n.tom >> n.glede >> h >> a) || v != VERSJON) return false;
	if (m < 0 || m >= int(Maal::Antall) || f < 0 || f >= int(Fase::Antall) || h < 0 || h > 1 || a < 0 || a >= int(Maal::Antall)) return false;
	n.maal = Maal(m); n.fase = Fase(f); n.hemmelig = h != 0; n.avkall = Maal(a);
	if (n.innsats < 0 || n.innsats > ONSKER[m].dagsverk || n.ventet < 0 || n.ventet > UTSATT || n.tom < 0 || n.tom > HVILE || n.glede < 0 || n.glede > MAKS_GLEDE) return false;
	if ((n.fase == Fase::Uten) != (n.maal == Maal::Ingen) || (n.fase == Fase::Tom) != (n.tom > 0)) return false;
	if ((n.fase == Fase::Tom || n.fase == Fase::Naadd) && n.glede < GLEDE) return false;
	if (n.fase == Fase::Gitt && n.glede < STOLTHET) return false;
	if (n.fase != Fase::Vil && (n.hemmelig || n.innsats || n.ventet)) return false;
	l = n; return true;
}
}
