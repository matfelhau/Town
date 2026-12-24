#include "Brev.h"
#include <climits>
#include <istream>
#include <ostream>

namespace gard::brev
{
constexpr int VERSJON = 1, MIN_DAGER = 1, MAKS_DAGER = 3;

bool Send(Brev& b, int fra, int til, int dag, Reise r, uint32_t slump)
{
	if (b != Brev{} || fra < 0 || til < 0 || fra == til || dag < 1 || !r.ute) return false;
	if (!r.mistetNoen && !r.trygg && !r.savner) return false;
	const int tid = MIN_DAGER + int(slump % (MAKS_DAGER - MIN_DAGER + 1));
	if (dag > INT_MAX - tid) return false;
	const Nytt nytt = r.mistetNoen ? Nytt::Tap : r.trygg ? Nytt::IBehold : Nytt::Savn;
	b = {fra, til, dag, dag + tid, -1, nytt, r.fortrolig};
	return true;
}

Hendelse Aapne(Brev& b, int dag, Leser l)
{
	if (b.til < 0 || b.valg != Valg::Underveis || dag < b.framme || l.id < 0 || l.id == b.fra) return {};
	b.lestAv = l.id;
	if (l.id == b.til)
	{
		if (b.nytt == Nytt::Tap && l.skaanerAndre) b.valg = Valg::Gjem;
		else b.valg = l.selskapelig && !b.hemmelig ? Valg::LesHoyt : Valg::Behold;
		return {b.valg};
	}

	// En venn av mottakeren sier fra først. Ellers kan finneren svare avsenderen i fortrolighet.
	if (b.hemmelig && !l.vennAvMottaker)
	{
		if (l.vennAvAvsender) { b.valg = Valg::Svar; return {b.valg, b.fra}; }
		if (l.skaanerAndre) { b.valg = Valg::Brenn; return {b.valg}; }
	}
	b.valg = Valg::SiFra;
	return {b.valg, b.til};
}

void Skriv(std::ostream& o, const Brev& b)
{
	o << VERSJON << ' ' << b.fra << ' ' << b.til << ' ' << b.sendt << ' ' << b.framme << ' ' << b.lestAv << ' '
		<< int(b.nytt) << ' ' << int(b.hemmelig) << ' ' << int(b.valg) << ' ';
}

static bool Gyldig(const Brev& b)
{
	if (b == Brev{}) return true;
	if (b.fra < 0 || b.til < 0 || b.fra == b.til || b.sendt < 1 || b.framme < b.sendt ||
		b.framme - b.sendt < MIN_DAGER || b.framme - b.sendt > MAKS_DAGER) return false;
	if (b.valg == Valg::Underveis) return b.lestAv == -1;
	if (b.lestAv < 0 || b.lestAv == b.fra) return false;
	if (b.lestAv == b.til) return b.valg == Valg::Behold || (b.valg == Valg::LesHoyt && !b.hemmelig)
		|| (b.valg == Valg::Gjem && b.nytt == Nytt::Tap);
	return b.valg == Valg::SiFra || (b.hemmelig && (b.valg == Valg::Brenn || b.valg == Valg::Svar));
}

bool Les(std::istream& i, Brev& b)
{
	Brev ny; int v, n, valg, hemmelig;
	if (!(i >> v >> ny.fra >> ny.til >> ny.sendt >> ny.framme >> ny.lestAv >> n >> hemmelig >> valg) ||
		v != VERSJON || n < 0 || n > int(Nytt::Tap) || hemmelig < 0 || hemmelig > 1 ||
		valg < 0 || valg > int(Valg::Svar)) return false;
	ny.nytt = Nytt(n); ny.hemmelig = hemmelig != 0; ny.valg = Valg(valg);
	if (!Gyldig(ny)) return false;
	b = ny; return true;
}
}
