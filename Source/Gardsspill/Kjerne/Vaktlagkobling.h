#pragma once
#include "Vaktlag.h"

namespace gard { class Bygd; }
namespace gard::vaktlagkobling
{
constexpr int UTGAVE = 1;
struct Forsok
{
	vaktlag::Lag lag;
	int natt = 0;
	bool operator==(const Forsok&) const = default;
};
// Ett kall etter tikk. Med dugnad får også andre voksne hjemme ta en natt.
bool Folg(Forsok& f, const Bygd& g, bool dugnad = false);
void Skriv(std::ostream& o, const Forsok& f);
bool Les(std::istream& i, Forsok& f);
}
