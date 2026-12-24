#pragma once
#include <array>
#include <iosfwd>
#include <set>

namespace gard::kunnskap
{
constexpr int UTGAVE = 1;
enum class Fag { Sanke, TenneIld, Smi, Bake, Antall };
constexpr int ANTALL = int(Fag::Antall);
struct Emne { const char* navn; bool livsviktig; };
constexpr Emne FAG[] = {
	{"Gather food",true}, {"Light a fire",true}, {"Forge a blade",false}, {"Bake rye bread",false}
};
static_assert(std::size(FAG) == ANTALL);

struct Kilde
{
	std::set<int> mestere;
	bool skrevet = false;
	bool operator==(const Kilde&) const = default;
};
using Arkiv = std::array<Kilde,ANTALL>;
bool Finnes(const Arkiv& a, Fag fag);
bool Kan(const Arkiv& a, Fag fag, int person);
bool Innflytter(Arkiv& a, Fag fag, int person); // kan det fra før
bool LaerBort(Arkiv& a, Fag fag, int mester, int elev);
bool SkrivNed(Arkiv& a, Fag fag, int mester);
bool Studer(Arkiv& a, Fag fag, int elev);
int Borte(Arkiv& a, int person); // antall fag bygda mistet
void Skriv(std::ostream& o, const Arkiv& a);
bool Les(std::istream& i, Arkiv& a);
}
