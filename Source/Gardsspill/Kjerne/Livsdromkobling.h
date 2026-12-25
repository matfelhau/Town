#pragma once
#include "Livsdrom.h"
#include <map>
#include <set>

namespace gard { class Bygd; }
namespace gard::livsdrom
{
struct Kobling
{
	int dag = -1;
	std::map<int,Liv> folk;
	std::set<int> dode;
	bool operator==(const Kobling&) const = default;
};
// Ved dagens begynnelse. En felles smie er ikke en egen smie.
void LesBygd(Kobling& k, const Bygd& g, uint32_t fro, const std::set<int>& fikkEgenSmie = {});
bool Naadde(const Liv& l);
void Skriv(std::ostream& o, const Kobling& k);
bool Les(std::istream& i, Kobling& k);
}
