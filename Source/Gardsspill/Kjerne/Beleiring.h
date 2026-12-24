#pragma once
#include "Tall.h"
#include <cstdint>
#include <iosfwd>

namespace gard::beleiring
{
constexpr int MAKS_DAGER = 4 * tall::AARSDAGER, VANN_DAGER = 2, VINTER_I_TELT = 2, FORBI_PROSENT = 50;
enum class Utfall { Ingen, Paagaar, BygdaGaOpp, LeirenDro, HjelpKom };
enum class Tur { Elv, Hjelp };
struct Forraad
{
	int mat = 0, perDag = 1; // måltider ved start og vanlig dagsbehov
	bool operator==(const Forraad&) const = default;
};
struct Ring
{
	Forraad bygd, leir; // gjenstående del av maten som allerede fantes
	int dager = 0, vann = 0;
	bool bronn = false, proevd = false, bud = false, venter = false;
	Utfall utfall = Utfall::Ingen;
	bool operator==(const Ring&) const = default;
};
struct Spist { int bygd = 0, leir = 0; bool operator==(const Spist&) const = default; };

bool Start(Ring& r, Forraad bygd, Forraad leir, bool bronn);
bool Stengt(const Ring& r); // også mens folk ser etter bakhold
int Matdager(Forraad f, bool vinterITelt); // hele døgn
bool Snik(Ring& r, Tur tur, std::uint32_t slump); // én tur per dag. Meld vellykket bud til naboen
Spist Morgen(Ring& r, bool vinter, bool hjelpKom); // trekk bare det som ble spist fra hvert lager
void Skriv(std::ostream& o, const Ring& r);
bool Les(std::istream& i, Ring& r);
}
