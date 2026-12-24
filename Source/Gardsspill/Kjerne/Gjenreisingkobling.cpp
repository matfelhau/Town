#include "Gjenreisingkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::gjenreising
{
constexpr int UTGAVE = 1;

// Samme avrunding som Bygd::MatPerDag med færre voksne, samme antall barn.
static int Maaltider(int voksne, int barn)
{
	constexpr int PER_PROSENT = (NATT * tall::SULT_DAG + (DOGN - NATT) * tall::SULT_NATT) / 100;
	const long long porsjoner = 100LL * voksne + 1LL * familie::BARN_PORSJON * barn;
	return int((porsjoner * PER_PROSENT + tall::MAALTID - 1) / tall::MAALTID);
}

Raad Morgen(Kobling& k, const Bygd& g)
{
	const auto voksne = [](const auto& folk)
	{
		return int(std::count_if(folk.begin(), folk.end(), [](const Folk& f) { return !f.barn; }));
	};
	const int hjemme = voksne(g.folk), barn = int(g.folk.size()) - hjemme;
	int alle = hjemme;
	for (const auto& tur : g.ferder) alle += voksne(tur.folk);
	k.dag = g.Dag(); k.flest = std::max(k.flest, alle);
	const int senger = g.Sengene(), mat = g.Mat();
	// Behold samme øvre vedbudsjett for husene. De står fortsatt etter tapet.
	const int ved = g.Tid() == Aarstid::Vinter ? std::max(0, g.VedPerNatt() - g.Antall(VED)) : 0;
	Raad r;
	r.naa = {alle, k.flest, std::max(0, hjemme + barn - senger), std::max(0, g.MatPerDag() - mat), ved};
	const int tap = int((1LL * alle * TAP_PROSENT + 99) / 100);
	if (tap <= hjemme && tap < alle)
	{
		r.tapt = tap;
		r.etter = {alle - tap, alle, std::max(0, hjemme - tap + barn - senger),
			std::max(0, Maaltider(hjemme - tap, barn) - mat), ved};
	}
	return r;
}

void Skriv(std::ostream& o, const Kobling& k) { o << UTGAVE << ' ' << k.dag << ' ' << k.flest << ' '; }
bool Les(std::istream& i, Kobling& k)
{
	int v = 0; Kobling ny;
	if (!(i >> v) || v != UTGAVE || !(i >> ny.dag >> ny.flest) || ny.dag < 0 || ny.flest < 0 || (!ny.dag && ny.flest)) return false;
	k = ny;
	return true;
}
}
