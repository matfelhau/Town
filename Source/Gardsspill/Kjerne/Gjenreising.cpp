#include "Gjenreising.h"
#include <istream>
#include <ostream>

namespace gard::gjenreising
{
constexpr int VERSJON = 1;

bool StoreTap(const Bygda& b)
{
	return b.voksne > 0 && b.foerTapet > b.voksne && (b.foerTapet - b.voksne) * 100LL >= TAP_PROSENT * 1LL * b.foerTapet;
}

Behov Haster(const Bygda& b)
{
	if (b.voksne <= 0) return Behov::Ingen;
	if (b.manglerMat > 0) return Behov::Mat;
	if (b.utenTak > 0) return Behov::Tak;
	if (b.manglerVed > 0) return Behov::Ved;
	if (b.voksne <= FAA || StoreTap(b)) return Behov::Hender;
	return Behov::Ingen;
}

Valg Morgen(Tvil& t, int dag, const Bygda& b, std::uint32_t slump)
{
	if (dag <= t.dag || t.valg == Valg::Dratt) return t.valg;
	t.dag = dag;
	const bool tviler = b.voksne > FAA && StoreTap(b) && slump % 100 < VIL_DRA_PROSENT;
	t.valg = tviler ? Valg::VilDra : Valg::Blir;
	return t.valg;
}

bool Overtal(Tvil& t, int dag, int person, int nabo)
{
	if (dag != t.dag || t.valg != Valg::VilDra || person <= 0 || nabo <= 0 || person == nabo) return false;
	t.valg = Valg::Overtalt;
	return true;
}

bool Kveld(Tvil& t, int dag, int voksne)
{
	if (dag != t.dag || t.valg != Valg::VilDra) return false;
	t.valg = voksne > FAA ? Valg::Dratt : Valg::Blir;
	return t.valg == Valg::Dratt;
}

void Skriv(std::ostream& o, const Tvil& t) { o << VERSJON << ' ' << t.dag << ' ' << int(t.valg) << ' '; }
bool Les(std::istream& i, Tvil& t)
{
	int versjon = 0, dag = 0, valg = 0;
	if (!(i >> versjon) || versjon != VERSJON || !(i >> dag >> valg)) return false;
	if (dag < 0 || valg < 0 || valg > int(Valg::Dratt) || (!dag && valg != int(Valg::Blir))) return false;
	t = {dag, Valg(valg)};
	return true;
}
}
