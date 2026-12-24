#pragma once
#include "Mening.h"

namespace gard::streik
{
struct Tilstand // én per voksen, sammen med meningen
{
	int morgen = 0, hort = 0; // dagene regnes fra 1. Null betyr aldri
	mening::Sak sak = mening::Sak::Antall; // grunnen da arbeidet stanset
	bool operator==(const Tilstand&) const = default;
};

bool Streiker(const Tilstand& t); // før en jobb begynner eller fortsetter
bool Morgen(Tilstand& t, const mening::Tilstand& m, int dag); // etter mening::Morgen. Sann bare når streiken begynner
bool Lytt(Tilstand& t, int hvem, int tilhorer, mening::Sak sak); // når en annen har hørt hva denne personen ber om
void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
