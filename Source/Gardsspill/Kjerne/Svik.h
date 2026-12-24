#pragma once
#include "Tall.h"
#include <iosfwd>

namespace gard::svik
{
constexpr int UTGAVE = 1, SMAA = 3, VAKT = 8, VENTETID = 2*4*tall::AARSDAGER;
enum class Valg { ForlotVenn, Tvunget, VilleReddeLiv, EgenFordel, HoldtLoftet, Antall };
enum class Familie { Blir, Flytter, JobberDobbelt, Antall };
enum class Ansvar { Lite, Vanlig, Vakt };
struct Sak
{
	int person = -1, mistenkt = -1;
	Valg valg = Valg::EgenFordel;
	bool partnerVet = false, tilsto = false, kjent = false;
	Familie familie = Familie::Blir;
	int dager = 0, steg = 0;
	bool gjort = false;
	bool operator==(const Sak&) const = default;
};
bool Start(Sak& s, int person, Valg valg, bool partnerVet);
bool Mistenk(Sak& s, int person);
bool Avslor(Sak& s, bool sierDetSelv, Familie familie);
bool Frikjent(const Sak& s, int person);
int Omdoemme(const Sak& s); // utslag når sannheten kommer fram
Ansvar Tillatt(const Sak& s);
void Morgen(Sak& s);
bool Proev(Sak& s, Ansvar ansvar, bool fikkSjanse, bool holdtOrd);
void Skriv(std::ostream& o, const Sak& s);
bool Les(std::istream& i, Sak& s);
}
