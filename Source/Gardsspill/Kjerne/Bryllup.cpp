#include "Bryllup.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>

namespace gard::bryllup
{
static bool Mulig(const By& by, int a, int b)
{
	return a >= 0 && b >= 0 && familie::KanBliPar(by.her,a,b,by.foer);
}
Plan Avtal(const By& by, int a, int b, int dag, uint32_t slump)
{
	const int vent = 1 + int(slump % VENTEDAGER);
	if (dag < 0 || dag > INT_MAX - vent || !Mulig(by,a,b)) return {};
	return {a,b,dag + vent};
}

static bool Familie(const By& by, const Plan& p, int id)
{
	return familie::Slekt(by.her,p.a,id,by.foer) || familie::Slekt(by.her,p.b,id,by.foer);
}
std::vector<int> Gjester(const By& by, const Plan& p)
{
	std::vector<int> svar;
	if (!Mulig(by,p.a,p.b)) return svar;
	for (const auto& f : by.her)
		if (f.id >= 0 && f.id != p.a && f.id != p.b && Familie(by,p,f.id)) svar.push_back(f.id);
	std::sort(svar.begin(),svar.end());
	svar.erase(std::unique(svar.begin(),svar.end()),svar.end());
	return svar;
}
int Mat(const std::vector<int>& gjester) { return (PAR + int(gjester.size())) * MAALTIDER; }

int Morgen(Plan& p, const By& by, int dag)
{
	if (p.dag < 0 || dag < p.dag) return 0;
	if (!Mulig(by,p.a,p.b)) { p = {}; return 0; }
	if (by.sultevinter) return 0;
	for (int id : by.sorg)
		if (id >= 0 && (id == p.a || id == p.b || Familie(by,p,id))) return 0;
	const int kost = Mat(Gjester(by,p));
	if (by.mat < kost + RESERVE * static_cast<long long>(by.her.size())) return 0;
	p = {};
	return kost;
}

void Skriv(std::ostream& ut, const Plan& p) { ut << VERSJON << ' ' << p.a << ' ' << p.b << ' ' << p.dag << ' '; }
bool Les(std::istream& inn, Plan& p)
{
	int v; Plan ny;
	if (!(inn >> v >> ny.a >> ny.b >> ny.dag) || v != VERSJON) return false;
	p = ny.a < 0 || ny.b < 0 || ny.a == ny.b || ny.dag < 0 ? Plan{} : ny;
	return true;
}
}
