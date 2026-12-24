#include "Arvefolge.h"
#include <istream>
#include <ostream>
#include <set>

namespace gard::arvefolge
{
constexpr int VERSJON = 1, FAMILIE = 2, ERFARING = 1, MAKS_FOLK = 100000;

static bool Gyldig(const Verv& v)
{
	if (v.sist < 0 || v.leder < FRI || v.sliten < 0 || v.sliten >= SLITEN || v.sliten > v.sist) return false;
	if (v.leder == FRI && v.sliten) return false;
	if (v.foreslaatt == FRI) return v.forrige == FRI;
	return v.leder == FRI && v.sist > 0 && v.foreslaatt >= 0 && v.forrige >= 0 && v.foreslaatt != v.forrige;
}

template<class T> static bool Entydig(const std::vector<T>& folk)
{
	if (folk.size() > MAKS_FOLK) return false;
	std::set<int> sett;
	for (const auto& f : folk) if (f.id < 0 || !sett.insert(f.id).second) return false;
	return true;
}

static int Anbefal(int leder, const std::vector<Kandidat>& kandidater)
{
	int best = FRI, poeng = -1;
	for (const auto& k : kandidater) if (k.voksen && k.vil && k.id != leder)
	{
		const int n = k.lederbarn * FAMILIE + k.erfaren * ERFARING;
		if (n > poeng || (n == poeng && k.id < best)) { best = k.id; poeng = n; }
	}
	return best;
}

static Svar SvarFraBygda(int leder, int id, const std::vector<Kandidat>& kandidater, const std::vector<Velger>& velgere)
{
	Svar s; s.anbefalt = id;
	for (const auto& k : kandidater) if (k.id == id && k.voksen && k.vil)
	{
		for (const auto& f : velgere) if (f.voksen && f.id != leder && f.id != id)
		{
			if (k.lederbarn && f.motFordeler && (!k.erfaren || !f.kjennerKandidaten))
			{
				++s.protester; ++s.nei;
			}
			else if (k.erfaren ? f.stolerPaaLeder || f.kjennerKandidaten : f.stolerPaaLeder && f.kjennerKandidaten) ++s.ja;
			else ++s.nei;
		}
		if (s.ja > s.nei) s.valgt = id;
		return s;
	}
	s.faltBort = true; return s; // flyttet, døde eller ombestemte seg
}

Svar Morgen(Verv& v, int dag, bool utslitt, const std::vector<Kandidat>& kandidater, const std::vector<Velger>& velgere)
{
	if (!Gyldig(v) || dag <= v.sist || !Entydig(kandidater) || !Entydig(velgere)) return {};
	if (v.foreslaatt != FRI)
	{
		const Svar s = SvarFraBygda(v.forrige, v.foreslaatt, kandidater, velgere);
		v = {s.valgt, dag};
		return s;
	}
	if (dag - v.sist > 1 || !utslitt || v.leder == FRI) v.sliten = 0;
	v.sist = dag;
	if (v.leder == FRI || !utslitt || ++v.sliten < SLITEN) return {};
	Svar s; s.gikkAv = v.leder; s.anbefalt = Anbefal(v.leder, kandidater);
	v = {FRI, dag};
	if (s.anbefalt != FRI) { v.forrige = s.gikkAv; v.foreslaatt = s.anbefalt; }
	return s;
}

void Skriv(std::ostream& o, const Verv& v)
{
	o << VERSJON << ' ' << v.leder << ' ' << v.sist << ' ' << v.sliten << ' ' << v.forrige << ' ' << v.foreslaatt << ' ';
}

bool Les(std::istream& i, Verv& v)
{
	Verv ny; int versjon;
	if (!(i >> versjon >> ny.leder >> ny.sist >> ny.sliten >> ny.forrige >> ny.foreslaatt) || versjon != VERSJON || !Gyldig(ny)) return false;
	v = ny; return true;
}
}
