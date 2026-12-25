// C++20 sammen med Smie.cpp. Arbeidsdager uten gange og pauser.
#include "../Source/Gardsspill/Kjerne/Smie.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace gard::smie;
constexpr int DAG = 2000, FART = 100, AVSTAND = 200;
static void Krev(bool ok, int fro) { if (!ok) { std::fprintf(stderr,"Frø %d\n",fro); std::exit(1); } }
struct Maal
{
	int tikk = 0, jern = 0, ved = 0, brukt = 0, smi = 0, antall = 0;
	int liv = 0, brakk = 0, betalt = 0, forste = 0, varer = 0;
};

static Maal Grav(int fro, int evne)
{
	// Egne trekk for fjell, smiing og slitasje gir samme malm med og uten hakke.
	std::mt19937 fjell(fro), smed(fro+AVSTAND), slit(fro+2*AVSTAND);
	Gruve g = NyGruve(fjell()); Smie s; Raad r{0,0,10000,g.jern}; Maal m;
	int vanlig = 0, alder = 0, med = 0;
	for (;;)
	{
		const auto n = Nest(g); if (n.steg == Steg::Tom) break;
		if (evne >= 0 && !Med(s,1,Fag::Gruve))
		{
			const Bestilling b{Bestilling::Smi,Slag::Hakke,1};
			if (s.ko.empty()) Krev(Bestill(s,b),fro);
			while (!s.ko.empty() && Koster(s,b,r).nok)
			{
				const int tid = (Arbeid(b)+FART-1)/FART;
				m.smi += tid; m.tikk += tid;
				auto u = Smi(s,{2,"A",evne},0,r,1+m.tikk/DAG,smed()); Krev(u.gjort,fro);
				r.jern -= u.brukt.jern; r.kull -= u.brukt.kull; r.ved -= u.brukt.ved;
				if (u.redskap >= 0)
				{
					Krev(Gi(s,u.redskap,1,"B"),fro); ++m.antall; alder = 0;
					if (!m.forste) m.forste = m.tikk;
				}
			}
		}
		int arbeid = n.arbeid;
		while (arbeid > 0)
		{
			const auto* hakke = Med(s,1,Fag::Gruve);
			const int fart = Fart(s,1,Fag::Gruve);
			int tid = (arbeid+fart-1)/fart;
			if (hakke) tid = std::min(tid,gard::person::OVE_TIKK-med);
			arbeid -= tid*fart; m.tikk += tid;
			if (!hakke) continue;
			alder += tid; med += tid;
			if (med == gard::person::OVE_TIKK)
			{
				med = 0;
				if (Bruk(s,1,Fag::Gruve,slit())) { m.liv += alder; ++m.brakk; }
			}
		}
		vanlig += (n.arbeid+FART-1)/FART;
		if (!m.betalt && m.tikk < vanlig) m.betalt = m.tikk;
		const auto funn = Ferdig(g,r.ved,fjell());
		Krev(funn.ved == n.ved && (funn.aapnet || funn.antall > 0),fro); r.ved -= funn.ved;
		m.varer += funn.antall;
		if (funn.stoff == Stoff::Jern) { m.jern += funn.antall; r.jern += funn.antall; }
		if (funn.stoff == Stoff::Kull) r.kull += funn.antall;
	}
	m.ved = 10000-r.ved; m.brukt = s.inn;
	int bundet = 0; for (auto& t : s.ting) bundet += t.jern;
	Krev(m.jern == r.jern+s.inn && s.inn == bundet+s.skrap+s.tapt && Nest(g).steg == Steg::Tom,fro);
	return m;
}

int main(int argc, char** argv)
{
	const int N = argc > 1 ? std::atoi(argv[1]) : 200;
	if (N < 1 || N > 10000) return 2;
	std::puts("evne jern jern/dag tikk/jern ved brukt smidd dagerSmie dagerHakke forste betalt tom raskere betalte");
	for (int evne : {-1,0,STOE_HENDER})
	{
		long long tid = 0, jern = 0, ved = 0, brukt = 0, antall = 0, smi = 0, liv = 0, brakk = 0, betalt = 0, forste = 0;
		int raskere = 0, betalte = 0, laget = 0;
		for (int i = 1; i <= N; ++i)
		{
			const auto uten = Grav(i,-1), m = evne < 0 ? uten : Grav(i,evne);
			Krev(uten.jern == m.jern && uten.varer == m.varer,i);
			tid += m.tikk; jern += m.jern; ved += m.ved; brukt += m.brukt; antall += m.antall; smi += m.smi;
			liv += m.liv; brakk += m.brakk; betalt += m.betalt; forste += m.forste;
			raskere += m.tikk < uten.tikk; betalte += m.betalt > 0; laget += m.forste > 0;
		}
		std::printf("%d %.2f %.3f %.1f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %d %d\n",evne,
			double(jern)/N,double(jern)*DAG/tid,double(tid)/jern,double(ved)/N,double(brukt)/N,double(antall)/N,
			double(smi)/DAG/N,brakk ? double(liv)/DAG/brakk : 0,laget ? double(forste)/DAG/laget : 0,
			betalte ? double(betalt)/DAG/betalte : 0,double(tid)/DAG/N,raskere,betalte);
	}
}
