#include "Svik.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::svik
{
constexpr int RYKTE[] = {-4,-1,-3,-5,2};
static_assert(sizeof(RYKTE)/sizeof(*RYKTE) == int(Valg::Antall));

bool Start(Sak& s, int person, Valg valg, bool partnerVet)
{
	if (s.person >= 0 || person < 0 || int(valg) < 0 || valg >= Valg::Antall) return false;
	s = {person,-1,valg,partnerVet};
	return true;
}

bool Mistenk(Sak& s, int person)
{
	if (s.person < 0 || s.kjent || s.mistenkt >= 0 || person < 0) return false;
	s.mistenkt = person;
	return true;
}

bool Avslor(Sak& s, bool sierDetSelv, Familie familie)
{
	if (s.person < 0 || s.kjent || int(familie) < 0 || familie >= Familie::Antall ||
		(s.valg == Valg::HoldtLoftet && (sierDetSelv || familie != Familie::Blir))) return false;
	s.kjent = true; s.tilsto = sierDetSelv; s.familie = familie;
	return true;
}

bool Frikjent(const Sak& s, int person)
{
	return s.kjent && person >= 0 && person == s.mistenkt && (s.person != person || s.valg == Valg::HoldtLoftet);
}

int Omdoemme(const Sak& s)
{
	if (!s.kjent) return 0;
	return RYKTE[int(s.valg)] + int(s.tilsto && s.partnerVet);
}

static bool Gjenoppbygger(const Sak& s) { return s.kjent && s.valg != Valg::HoldtLoftet; }

Ansvar Tillatt(const Sak& s)
{
	if (!Gjenoppbygger(s) || (s.dager >= VENTETID && s.steg >= VAKT)) return Ansvar::Vakt;
	return s.steg >= SMAA ? Ansvar::Vanlig : Ansvar::Lite;
}

void Morgen(Sak& s)
{
	if (!Gjenoppbygger(s)) return;
	s.gjort = false;
	if (s.dager < VENTETID) ++s.dager;
}

bool Proev(Sak& s, Ansvar ansvar, bool fikkSjanse, bool holdtOrd)
{
	if (!Gjenoppbygger(s) || !fikkSjanse || s.gjort || int(ansvar) < 0 || ansvar > Tillatt(s)) return false;
	s.gjort = true;
	if (!holdtOrd) { s.steg = 0; s.dager = 0; }
	else if (s.steg < SMAA || ansvar >= Ansvar::Vanlig) s.steg = std::min(VAKT,s.steg+1);
	return true;
}

void Skriv(std::ostream& o, const Sak& s)
{
	o << UTGAVE << ' ' << s.person << ' ' << s.mistenkt << ' ' << int(s.valg) << ' ' << int(s.partnerVet)
		<< ' ' << int(s.tilsto) << ' ' << int(s.kjent) << ' ' << int(s.familie) << ' ' << s.dager << ' ' << s.steg << ' ' << int(s.gjort) << '\n';
}

bool Les(std::istream& i, Sak& s)
{
	int v, person, mistenkt, valg, vet, tilsto, kjent, familie, dager, steg, gjort;
	if (!(i >> v >> person >> mistenkt >> valg >> vet >> tilsto >> kjent >> familie >> dager >> steg >> gjort) ||
		v != UTGAVE || person < -1 || mistenkt < -1 || vet < 0 || vet > 1 || tilsto < 0 || tilsto > 1 ||
		kjent < 0 || kjent > 1 || gjort < 0 || gjort > 1 || dager < 0 || dager > VENTETID ||
		steg < 0 || steg > VAKT || steg > dager+gjort) return false;
	Sak ny;
	if (person >= 0 ? !Start(ny,person,Valg(valg),vet != 0) : valg != int(ny.valg) || vet) return false;
	if (mistenkt >= 0 && !Mistenk(ny,mistenkt)) return false;
	if (kjent ? !Avslor(ny,tilsto != 0,Familie(familie)) : tilsto || familie) return false;
	if (!Gjenoppbygger(ny) && (dager || steg || gjort)) return false;
	ny.dager = dager; ny.steg = steg; ny.gjort = gjort != 0;
	s = ny;
	return true;
}
}
