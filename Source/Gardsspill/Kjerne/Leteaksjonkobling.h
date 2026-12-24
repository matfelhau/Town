#pragma once
#include "Leteaksjon.h"

namespace gard { class Bygd; enum class Jobb : int; enum class Gjor : int; }
namespace gard::leteaksjon
{
struct Fravaer
{
	int id;
	bool forelder, kjenner;
	Gjor gjor;
	Jobb jobb;
	bool begynt;
	bool operator==(const Fravaer&) const = default;
};
struct Runde
{
	Rapport rapport;
	std::vector<Fravaer> borte;
	bool avbrutt = false;
	bool operator==(const Runde&) const = default;
};

// Ved melding om savnet barn, deretter én gang per leterunde. Skriv og Les bruker Sok direkte.
bool Start(Sok& s, const Bygd& g, int barn, uint32_t slump);
Runde Steg(Sok& s, const Bygd& g, bool hund = false, bool plagg = false);
}
