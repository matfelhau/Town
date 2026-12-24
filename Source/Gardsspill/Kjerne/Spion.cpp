#include "Spion.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::spion
{
constexpr int VERSJON = 1, PROSENT = 100, PER_VAKT = 5, MAKS_RISIKO = 75;
constexpr int EKSTRA_VAKT = 1, EKSTRA_LAGER = 3;

static bool Gyldig(Liv liv) { return liv.hjemme >= 0 && liv.her >= 0; }

bool Ankom(Besok& b, int person, int hjem, int by, int dag, bool jobb, Liv liv)
{
	if (b.person != -1 || person < 0 || hjem < 0 || by < 0 || hjem == by || dag < 1 || !Gyldig(liv)) return false;
	bool tarJobb = jobb && liv.modig && liv.hjemme > liv.her;
	b = {person, hjem, by, dag - 1, tarJobb ? Rolle::Speider : Rolle::Gjest};
	return true;
}

static int Logn(int sant, int avvik) { return sant >= avvik ? sant - avvik : sant + avvik; }

Kveld Meld(Besok& b, int dag, Liv liv, Nytt sant, uint32_t slump)
{
	Kveld k;
	if (b.person < 0 || dag <= b.sist || !Gyldig(liv) || sant.vakter < 0 || sant.lager < 0) return k;
	b.sist = dag;
	if (b.rolle == Rolle::Gjest) { k.spor = liv.nysgjerrig; return k; }
	if (b.rolle == Rolle::Avslort) return k;
	if (b.rolle == Rolle::Speider)
	{
		k.spor = true;
		int risiko = std::min(sant.vakter, MAKS_RISIKO / PER_VAKT) * PER_VAKT;
		if (int(slump % PROSENT) < risiko)
		{
			// Etter avsløringen kan nye vennskap veie tyngre enn de gamle.
			k.avslort = true;
			b.rolle = liv.her > liv.hjemme ? Rolle::Dobbel : Rolle::Avslort;
			return k;
		}
		k.svar = sant;
	}
	else k.svar = {Logn(sant.vakter, EKSTRA_VAKT), Logn(sant.lager, EKSTRA_LAGER)};
	k.sendt = true;
	return k;
}

void Skriv(std::ostream& o, const Besok& b)
{
	o << VERSJON << ' ' << b.person << ' ' << b.hjem << ' ' << b.by << ' ' << b.sist << ' ' << int(b.rolle) << ' ';
}

bool Les(std::istream& i, Besok& b)
{
	int v, rolle; Besok ny;
	if (!(i >> v >> ny.person >> ny.hjem >> ny.by >> ny.sist >> rolle) || v != VERSJON ||
		rolle < int(Rolle::Gjest) || rolle > int(Rolle::Dobbel)) return false;
	ny.rolle = Rolle(rolle);
	if (ny != Besok{} && (ny.person < 0 || ny.hjem < 0 || ny.by < 0 || ny.hjem == ny.by || ny.sist < 0 ||
		(!ny.sist && (ny.rolle == Rolle::Avslort || ny.rolle == Rolle::Dobbel)))) return false;
	b = ny; return true;
}
}
