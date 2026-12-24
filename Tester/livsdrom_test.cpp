#include "../Source/Gardsspill/Kjerne/Livsdrom.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::livsdrom;
static uint32_t fro = 1;
static int sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Liv Last(const Liv& l)
{
	std::stringstream s; Skriv(s, l); Liv n; KREV(Les(s, n) && l == n); return n;
}

static void Verksted()
{
	Liv l; Dag d; d.lyst = Maal::Smie; KREV(Morgen(l, d, fro).ny && !l.hemmelig);
	d.overskudd = true; d.enAnnenNaadde = Maal::Smie;
	KREV(Morgen(l, d, fro).gratulererOgGaar && !l.innsats && !l.glede);
	d.enAnnenNaadde = Maal::Ingen; d.lyst = Maal::Hav;
	const int nok = ONSKER[int(Maal::Smie)].dagsverk;
	for (int i = 1; i <= nok; ++i)
	{
		const Svar s = Morgen(l, d, fro); KREV(s.ekstraArbeid && s.klar == (i == nok) && !s.oppfylt && l.innsats == i);
		if (i == nok / 2) l = Last(l);
	}
	KREV(!Morgen(l, d, fro).ekstraArbeid && !l.glede);
	d.vendepunkt = true; d.naadde = Maal::Smie;
	KREV(Morgen(l, d, fro).oppfylt && l.glede == GLEDE && l.fase == Fase::Tom);
	l = Last(l); d = {}; d.lyst = Maal::Hav;
	for (int i = 1; i < HVILE; ++i) KREV(!Morgen(l, d, fro).ny && l.tom == HVILE - i);
	d.lyst = Maal::Smie; KREV(!Morgen(l, d, fro).ny && l.fase == Fase::Naadd);
	l = Last(l); d.lyst = Maal::Hav; KREV(Morgen(l, d, fro).ny && l.glede == GLEDE);
}

static void Reise()
{
	Liv l; Dag d; d.lyst = Maal::Smie; Morgen(l, d, fro); d.overskudd = true; Morgen(l, d, fro);
	d.lyst = Maal::Hav; d.vendepunkt = true; KREV(Morgen(l, d, fro).endret && !l.innsats);
	d = {}; d.kanDra = true;
	for (int i = 1; i <= ONSKER[int(Maal::Hav)].dagsverk; ++i)
	{
		KREV(!Morgen(l, d, fro).pakker && l.innsats == i - 1);
		d.vaarstart = true; d.kanDra = i < ONSKER[int(Maal::Hav)].dagsverk;
		const Svar s = Morgen(l, d, fro); KREV(s.pakker && !s.drar); d.vaarstart = false;
	}
	l = Last(l); d.kanDra = true; KREV(!Morgen(l, d, fro).drar); d.vaarstart = true;
	KREV(Morgen(l, d, fro).drar && l.fase == Fase::Vil); d.naadde = Maal::Hav;
	KREV(Morgen(l, d, fro).oppfylt && l.glede == GLEDE);
}

static void Familie()
{
	Liv l, barn; Dag d; d.lyst = Maal::Smie; d.gammel = d.venner = true; Morgen(l, d, fro);
	for (int i = 1; i < UTSATT; ++i) KREV(!Morgen(l, d, fro).hjelp);
	KREV(!GiVidere(l, barn, l.maal)); KREV(Morgen(l, d, fro).hjelp && l.innsats == HJELP);
	Liv annen = Last(l); KREV(!GiVidere(l, barn, Maal::Hav)); KREV(GiVidere(l, barn, Maal::Smie));
	KREV(!GiVidere(annen, barn, Maal::Smie) && !GiVidere(l, annen, Maal::Smie));
	KREV(Last(l).glede == STOLTHET && l.fase == Fase::Gitt && !Last(barn).innsats && barn.maal == Maal::Smie);
	KREV(!LeggBort(annen, annen, true) && !LeggBort(annen, barn, false));
	KREV(LeggBort(annen, barn, true) && Last(annen).fase == Fase::Ofret);
	KREV(Morgen(barn, {}, fro).oppdaget == Maal::Ingen); barn = Last(barn); d.voksen = true;
	KREV(Morgen(barn, d, fro).oppdaget == Maal::Smie && Morgen(barn, d, fro).oppdaget == Maal::Ingen);
}

int main()
{
	Verksted(); Reise(); Familie();
	for (fro = 0; fro < 64; ++fro)
	{
		Liv l, n; Dag d; d.lyst = Maal::Hav; d.gammel = d.venner = true;
		for (int i = 0; i <= UTSATT; ++i)
		{
			if (i == UTSATT / 2) n = Last(n);
			const Svar s = Morgen(l, d, fro); KREV(s == Morgen(n, d, fro) && n == l);
			KREV(s.hjelp == (i == UTSATT && fro % HEMMELIG != 0));
		}
	}
	fro = 1; Liv l; Morgen(l, {Maal::Smie}, fro); const Liv forrige = l;
	for (const char* feil : {"", "1 1 1", "2 0 0 0 0 0 0 0 0", "1 3 1 0 0 0 0 0 0", "1 2 1 4 0 0 0 0 0", "1 1 1 -1 0 0 0 0 0", "1 1 1 0 31 0 0 0 0", "1 1 2 0 0 0 3 0 0", "1 1 1 0 0 0 13 0 0", "1 1 1 0 0 0 0 2 0", "1 1 1 0 0 0 0 0 -1", "1 0 1 0 0 0 0 0 0", "1 2 4 1 0 0 0 0 0"})
	{
		std::istringstream i(feil); KREV(!Les(i, l) && l == forrige);
	}
	std::cout << sjekker << " sjekker, 0 feil\n";
}
