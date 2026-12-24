#pragma once
#include "Vaer.h"
#include "Tellere.h"

namespace gard
{
class Bygd;
namespace vaer
{
struct Dag
{
	Vaer registrert; // det statistikken får i dag
	Slag forslag, varsel;
	int vekst; // prosent på en sådd, vannet åker. Ingen vekst om vinteren.
	bool operator==(const Dag&) const = default;
};
Dag Morgen(Tilstand& t, const Bygd& g);
// Vekst mellom to tidspunkter i samme døgn. Differansen bevarer brøkdeler mellom tikk.
int Vekst(const Dag& d, int fra, int til);
}
}
