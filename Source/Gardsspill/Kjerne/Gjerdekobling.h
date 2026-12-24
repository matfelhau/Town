#pragma once
#include "Gjerde.h"
#include <map>
#include <utility>

namespace gard { class Bygd; }
namespace gard::gjerdekobling
{
constexpr int NAER = 8; // høyst så mange tomme ruter mellom veggene, vannrett pluss loddrett
using Par = std::pair<int,int>; // hus-id, laveste først
struct Naboskap
{
	gjerde::Naboer naboer;
	int avstand = 0;
	bool operator==(const Naboskap&) const = default;
};
struct Maaling
{
	int dag = 0;
	long long pardager = 0, bebodd = 0, laan = 0, sent = 0, grense = 0, krangler = 0;
	std::map<Par, Naboskap> par;
	bool operator==(const Maaling&) const = default;
};

// Les hver morgen. Lån og flytting av gjerder skjer bare i målingen.
void Morgen(Maaling& m, const Bygd& g);
void Skriv(std::ostream& o, const Maaling& m);
bool Les(std::istream& i, Maaling& m);
}
