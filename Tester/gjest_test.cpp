#include "../Source/Gardsspill/Kjerne/Gjest.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::gjest;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Besok Last(const Besok& b)
{
	std::stringstream s; Skriv(s,b); Besok ny; KREV(Les(s,ny) && ny == b); return ny;
}

static void Opphold(uint32_t fro, int lager, bool husly)
{
	Besok b, kopi; const int start = lager;
	KREV(Kom(b,0,1,fro) && Kom(kopi,0,1,fro) && b == kopi);
	const auto foer = b; KREV(!Kom(b,0,2,fro) && b == foer);
	int brukt = 0, gode = 0;
	for (int dag = 1; dag <= SISTE; ++dag)
	{
		kopi = Last(kopi);
		const auto m = NyDag(b,lager,husly,Beskjed::Ingen,fro);
		KREV(m == NyDag(kopi,lager,husly,Beskjed::Ingen,fro) && kopi == b);
		KREV(m.brukt >= 0 && m.brukt <= lager && m.brukt == std::min(MALTID,lager));
		lager -= m.brukt; brukt += m.brukt;
		KREV(lager+brukt == start);
		if (m.brukt == MALTID && husly) ++gode;
		const int slutt = fro < BLIR ? SISTE : AVTALT;
		KREV(m.drar == (dag == slutt) && m.blirLenger == (!m.drar && dag >= AVTALT));
		KREV(m.hjelper == (!m.drar && m.brukt == MALTID && fro < HJELPER));
		KREV(m.inviterer == (m.drar && gode >= TAKK));
		if (m.drar)
		{
			KREV(Last(b) == Besok{} && NyDag(b,INT_MAX,true,Beskjed::Ingen,0) == Morgen{});
			KREV(Kom(b,2,1,fro)); return;
		}
	}
	KREV(false);
}

static void Hint()
{
	Besok b;
	KREV(!Kom(b,-1,0,0) && !Kom(b,0,-1,0) && !Kom(b,1,1,0));
	for (uint32_t fro : {OVERSER-1, OVERSER})
	{
		KREV(Kom(b,2,0,fro));
		KREV(!NyDag(b,INT_MIN,true,Beskjed::Ingen,0).brukt);
		const auto m = NyDag(b,MALTID,true,Beskjed::Hint,HJELPER);
		KREV(!m.inviterer && !m.hjelper && m.drar == (fro == OVERSER));
		if (!m.drar) KREV(NyDag(b,0,false,Beskjed::Reis,0).drar);
		KREV(b == Besok{});
	}
	KREV(Kom(b,0,1,0));
	const auto foer = b;
	for (const char* fil : {"2 -1 -1 0 0 0","1 0 -1 0 0 0","1 -1 0 0 0 0","1 0 0 0 0 0","1 0 1 -1 0 0",
		"1 0 1 5 0 1","1 0 1 2 0 0","1 0 1 1 -1 2","1 0 1 1 2 2","1 0 1 1 1 -1","1 0 1 1 1 3","1 0 1 1 1"})
	{
		std::istringstream s(fil); KREV(!Les(s,b) && b == foer);
	}
}

int main()
{
	Hint();
	for (uint32_t fro = 0; fro < PROSENT; ++fro) for (bool husly : {false,true})
	{
		for (int lager = 0; lager <= MALTID*SISTE; ++lager) Opphold(fro,lager,husly);
		Opphold(fro,INT_MAX,husly);
	}
	std::cout << "2400 besøk, mat, avreise, hint, hjelp og gjenbesøk OK\n";
}
