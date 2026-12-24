#include "Leteaksjon.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::leteaksjon
{
bool Start(Sok& s, int barn, std::vector<int> steder, uint32_t slump)
{
	if (s.barn >= 0 || barn < 0 || steder.empty() || steder.size() > MAKS_STEDER) return false;
	std::sort(steder.begin(),steder.end());
	if (steder.front() < 0) return false;
	steder.erase(std::unique(steder.begin(),steder.end()),steder.end());
	s = {barn,0,0,int(slump%steder.size()),std::move(steder)};
	return true;
}

static int Vilje(const Nabo& n)
{
	return std::clamp(n.omsorg,-1,1) + int(n.kjenner) + int(n.ledig);
}

Rapport Steg(Sok& s, const std::vector<Nabo>& naboer, bool morkt, bool hund, bool plagg)
{
	Rapport r;
	if (s.barn < 0) return r;
	std::vector<Nabo> frivillige;
	for (auto& n : naboer)
		if (n.voksen && n.id >= 0 && n.id != s.barn && (n.forelder || Vilje(n) >= VIL_LETE))
			frivillige.push_back(n);
	std::sort(frivillige.begin(),frivillige.end(),[](const Nabo& a, const Nabo& b) {
		if (a.forelder != b.forelder) return a.forelder;
		if (Vilje(a) != Vilje(b)) return Vilje(a) > Vilje(b);
		return a.id < b.id;
	});
	for (auto& n : frivillige)
	{
		if (std::find(r.leter.begin(),r.leter.end(),n.id) == r.leter.end()) r.leter.push_back(n.id);
		if (r.leter.size() == MAKS_LETERE) break;
	}
	// I mørket går ingen alene. En hund trenger et plagg og en fører.
	r.pause = r.leter.empty() || (morkt && r.leter.size() < SAMMEN);
	if (r.pause) r.leter.clear();
	r.spor = !r.pause && hund && plagg;
	s.undersokt += (int(r.leter.size())+SAMMEN-1)/SAMMEN + (r.spor ? HUND : 0);
	// Barnets rop røper stedet selv om mørket hindrer letingen.
	if (++s.runder >= ROP || s.undersokt > s.mal)
	{
		r.funnet = s.barn; r.sted = s.steder[s.mal];
		s = {};
	}
	return r;
}

void Skriv(std::ostream& o, const Sok& s)
{
	o << UTGAVE << ' ' << s.barn << ' ' << s.runder << ' ' << s.undersokt << ' ' << s.mal << ' ' << s.steder.size();
	for (int id : s.steder) o << ' ' << id;
	o << '\n';
}

bool Les(std::istream& i, Sok& s)
{
	Sok ny;
	int v, n, id;
	if (!(i >> v >> ny.barn >> ny.runder >> ny.undersokt >> ny.mal >> n) || v != UTGAVE || n < 0 || n > MAKS_STEDER) return false;
	if (n == 0)
	{
		if (ny != Sok{}) return false;
	}
	else if (ny.barn < 0 || ny.runder < 0 || ny.runder >= ROP || ny.undersokt < 0 ||
		ny.undersokt > ny.mal || ny.mal >= n || ny.undersokt > ny.runder*((MAKS_LETERE+SAMMEN-1)/SAMMEN+HUND)) return false;
	for (int j = 0; j < n; ++j)
	{
		if (!(i >> id) || id < 0 || (j && id <= ny.steder.back())) return false;
		ny.steder.push_back(id);
	}
	s = std::move(ny);
	return true;
}
}
