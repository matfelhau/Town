#include "Beleiring.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::beleiring
{
constexpr int VERSJON = 1;

static bool Lovlig(Forraad f) { return f.mat >= 0 && f.perDag > 0; }
static long long Behov(Forraad f, bool telt) { return 1LL * f.perDag * (telt ? VINTER_I_TELT : 1); }
int Matdager(Forraad f, bool vinterITelt) { return Lovlig(f) ? int(f.mat / Behov(f, vinterITelt)) : 0; }
bool Stengt(const Ring& r) { return r.utfall == Utfall::Paagaar || r.venter; }

bool Start(Ring& r, Forraad bygd, Forraad leir, bool bronn)
{
	if (Stengt(r) || !Lovlig(bygd) || !Lovlig(leir)) return false;
	r = {}; r.bygd = bygd; r.leir = leir; r.bronn = bronn;
	r.vann = VANN_DAGER; r.utfall = Utfall::Paagaar;
	return true;
}

bool Snik(Ring& r, Tur tur, std::uint32_t slump)
{
	if (r.utfall != Utfall::Paagaar || r.proevd) return false;
	if (tur == Tur::Elv ? (r.bronn || r.vann == VANN_DAGER) : (tur != Tur::Hjelp || r.bud)) return false;
	r.proevd = true;
	if (slump % 100 >= FORBI_PROSENT) return false;
	if (tur == Tur::Elv) r.vann = VANN_DAGER;
	else r.bud = true;
	return true;
}

Spist Morgen(Ring& r, bool vinter, bool hjelpKom)
{
	if (r.utfall != Utfall::Paagaar) { r.venter = false; return {}; }
	++r.dager; r.proevd = false;
	const auto inne = Behov(r.bygd, false), ute = Behov(r.leir, vinter);
	Spist spist{int(std::min<long long>(inne, r.bygd.mat)), int(std::min<long long>(ute, r.leir.mat))};
	r.bygd.mat -= spist.bygd; r.leir.mat -= spist.leir;
	const bool toerste = !r.vann;
	if (!r.bronn && r.vann) --r.vann;
	// Hvis begge mangler mat samtidig, må leiren bryte opp først.
	if (hjelpKom && r.bud) r.utfall = Utfall::HjelpKom;
	else if (spist.leir < ute) r.utfall = Utfall::LeirenDro;
	else if (spist.bygd < inne || toerste) r.utfall = Utfall::BygdaGaOpp;
	else if (r.dager >= MAKS_DAGER) r.utfall = Utfall::LeirenDro;
	r.venter = r.utfall == Utfall::LeirenDro || r.utfall == Utfall::HjelpKom;
	return spist;
}

void Skriv(std::ostream& o, const Ring& r)
{
	o << VERSJON << ' ' << int(r.utfall) << ' ' << r.bygd.mat << ' ' << r.bygd.perDag << ' ' << r.leir.mat << ' ' << r.leir.perDag << ' '
	  << r.dager << ' ' << r.vann << ' ' << r.bronn << ' ' << r.proevd << ' ' << r.bud << ' ' << r.venter << ' ';
}

bool Les(std::istream& i, Ring& r)
{
	Ring ny; int versjon = 0, utfall = 0;
	if (!(i >> versjon) || versjon != VERSJON || !(i >> utfall >> ny.bygd.mat >> ny.bygd.perDag >> ny.leir.mat >> ny.leir.perDag
		>> ny.dager >> ny.vann >> ny.bronn >> ny.proevd >> ny.bud >> ny.venter)) return false;
	if (utfall < 0 || utfall > int(Utfall::HjelpKom) || !Lovlig(ny.bygd) || !Lovlig(ny.leir)) return false;
	ny.utfall = Utfall(utfall);
	if (ny.dager < 0 || ny.dager > MAKS_DAGER || ny.vann < 0 || ny.vann > VANN_DAGER || (ny.bronn && ny.vann != VANN_DAGER)) return false;
	if (ny.utfall == Utfall::Ingen && ny != Ring{}) return false;
	if (ny.utfall == Utfall::Paagaar && ny.dager == MAKS_DAGER) return false;
	if (ny.utfall != Utfall::Paagaar && (ny.proevd || (!ny.dager && ny.utfall != Utfall::Ingen))) return false;
	if (ny.venter && ny.utfall != Utfall::LeirenDro && ny.utfall != Utfall::HjelpKom) return false;
	if (ny.utfall == Utfall::HjelpKom && !ny.bud) return false;
	r = ny;
	return true;
}
}
