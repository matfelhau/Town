#include "Vaktlag.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::vaktlag
{
constexpr int VERSJON = 1;

void Skift(Lag& l, const std::vector<int>& klare, const std::vector<std::pair<int,int>>& kjenner)
{
	auto folk = klare;
	std::erase_if(folk, [](int id) { return id < 0; });
	std::sort(folk.begin(),folk.end());
	folk.erase(std::unique(folk.begin(),folk.end()),folk.end());
	std::rotate(folk.begin(),std::upper_bound(folk.begin(),folk.end(),l.sist),folk.end());

	// Alle som har hatt fri går foran dem som står nå, også foran et kjent par.
	const auto forrige = std::move(l.vakt);
	l.vakt.clear(); l.blir.clear(); l.kjent = false;
	for (int id : folk)
	{
		if (l.vakt.size() == PLASSER) break;
		if (std::find(forrige.begin(),forrige.end(),id) == forrige.end()) l.vakt.push_back(id);
	}
	// Avløs først dem som ble stående sist. De står bakerst i forrige lag.
	for (int id : forrige)
	{
		if (l.vakt.size() == PLASSER) break;
		if (std::find(folk.begin(),folk.end(),id) == folk.end()) continue;
		l.vakt.push_back(id); l.blir.push_back(id);
	}
	if (l.vakt.empty()) return;
	l.sist = l.vakt.front();
	if (l.vakt.size() == 2) for (auto [a,b] : kjenner)
		if ((a == l.vakt[0] && b == l.vakt[1]) || (a == l.vakt[1] && b == l.vakt[0])) { l.kjent = true; break; }
}

int Sjanse(const Lag& l)
{
	if (l.vakt.empty()) return 0;
	const int grunn = ALENE + (int(l.vakt.size())-1)*EKSTRA_OYNE + (l.kjent ? KJENTE : 0);
	return std::clamp(grunn - int(l.blir.size())*OVERTID - std::max(0,l.rolige-FRED)*SLAPP,0,PROSENT);
}

bool Ser(const Lag& l, uint32_t slump) { return int(slump % PROSENT) < Sjanse(l); }
void Morgen(Lag& l, bool alarm) { l.rolige = alarm ? 0 : std::min(MAKS_RO,l.rolige+1); }

void Skriv(std::ostream& o, const Lag& l)
{
	o << VERSJON << ' ' << l.sist << ' ' << l.rolige << ' ' << l.kjent << ' ' << l.vakt.size() << ' ' << l.blir.size() << ' ';
	for (int id : l.vakt) o << id << ' ';
}

bool Les(std::istream& i, Lag& l)
{
	Lag ny; int v, n, blir;
	if (!(i >> v >> ny.sist >> ny.rolige >> ny.kjent >> n >> blir) || v != VERSJON || ny.sist < -1 ||
		ny.rolige < 0 || ny.rolige > MAKS_RO || n < 0 || n > PLASSER || blir < 0 || blir > n || (ny.kjent && n != 2)) return false;
	for (int j = 0; j < n; ++j)
	{
		int id;
		if (!(i >> id) || id < 0 || (!j && id != ny.sist) || std::find(ny.vakt.begin(),ny.vakt.end(),id) != ny.vakt.end()) return false;
		ny.vakt.push_back(id);
	}
	// De uten avløser velges alltid sist.
	ny.blir.assign(ny.vakt.end()-blir,ny.vakt.end());
	l = std::move(ny); return true;
}
}
