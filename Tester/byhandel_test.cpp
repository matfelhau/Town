#include "../Source/Gardsspill/Kjerne/Nabo.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
using namespace gard;
using namespace gard::nabo;

static void Krev(bool ok, const char* tekst) { if (!ok) throw std::runtime_error(tekst); }
struct Tur { int folk, valg, last[GODS]; };
static int byttet=0, fred=0, avslag=0, falt=0;
static void Prov(int fro)
{
	std::mt19937 rng(fro);
	Verden v; v.rng=fro; v.byer.resize(1); v.vet.resize(1);
	By& b=v.byer.front(); b.navn="By"; b.fro=fro; b.x=200; b.lever=true; b.hus=6; b.handel=0;
	for (int i=1; i<=20; ++i) b.folk.push_back({uint32_t(fro),i,18+i,Biom::Eng});
	v.kom=20; b.nesteNr=21;
	Bygda vi; vi.voksne=vi.folk=60; vi.vakter=12;
	for (int g=0; g<GODS; ++g) { b.lager[g]=300; v.laget[g]=300; vi.lager[g]=500; }
	Se(v,0,0);
	// Før vårt eget lager fra det vi faktisk sendte og nyhetene som kom tilbake.
	const auto sjekk=[&] {
		for (int g=0; g<GODS; ++g)
		{
			long long n=vi.lager[g];
			for (const By& a : v.byer) n+=a.lager[g];
			for (const Flokk& f : v.flokker) n+=f.gods[g];
			Krev(n==500+v.laget[g]-v.brukt[g],"vare borte eller doblet");
		}
	};
	std::map<int,Tur> ute;
	std::array<int,4> valg={0,1,2,3};
	for (int i=3; i>0; --i) std::swap(valg[i],valg[rng()%(i+1)]);
	for (int a : valg)
	{
		Tur t{10,a,{}};
		const int gir=int(rng()%GODS);
		if (a!=3) t.last[gir]=a==2 ? (fro%2 ? 1 : 80) : 1+int(rng()%80);
		const bool ok=a==0 ? Handle(v,vi,0,t.last,t.folk,Gods((gir+1)%GODS)) :
			a==1 ? Gave(v,vi,0,t.last,t.folk) : a==2 ? SluttFred(v,vi,0,t.last,t.folk) : Angrip(v,vi,0,t.folk,8,20);
		Krev(ok && !v.flokker.empty(),"avvist tur");
		const Flokk& f=v.flokker.back();
		Krev(ute.emplace(f.id,t).second && f.folk==t.folk,"feil flokk ved avreise");
		for (int g=0; g<GODS; ++g) { Krev(f.gods[g]==t.last[g],"feil last"); vi.lager[g]-=t.last[g]; }
		sjekk();
	}
	for (int d=1; d<=30 && !ute.empty(); ++d)
	{
		vi.dag=d; vi.tid=d/tall::AARSDAGER%4;
		for (const Nyhet& n : NyMorgen(v,vi)) if (n.slag==Nyhet::Hjem || n.slag==Nyhet::Fred)
		{
			Krev(ute.count(n.flokk),"ukjent eller dobbel hjemkomst");
			const Tur t=ute.at(n.flokk); ute.erase(n.flokk);
			Krev(n.tall+n.doede==t.folk && n.skadde<=n.tall,"savnet reisende");
			falt+=n.doede;
			if (t.valg==2) { if (n.slag==Nyhet::Fred) ++fred; else ++avslag; }
			for (int g=0; g<GODS; ++g)
			{
				if (t.valg==1 || n.slag==Nyhet::Fred) Krev(n.gods[g]==0,"gave eller godtatt fred kom tilbake");
				if (t.valg==2 && n.slag==Nyhet::Hjem) Krev(n.gods[g]==t.last[g],"avvist fred uten retur");
				if (t.valg==0 && n.gods[g] && !t.last[g]) ++byttet;
				vi.lager[g]+=n.gods[g];
			}
		}
		sjekk();
		auto savnet=ute;
		for (const Flokk& f : v.flokker) if (f.fra==VI)
		{
			Krev(savnet.count(f.id) && f.folk+f.doede==savnet.at(f.id).folk,"folk borte på veien");
			savnet.erase(f.id);
		}
		Krev(savnet.empty(),"flokk borte uten nyhet");
	}
	Krev(ute.empty(),"ingen hjemkomst");
}

int main()
{
	for (int fro=1; fro<=200; ++fro)
		try { Prov(fro); } catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
	std::cout << "Frø 1–200: " << byttet << " bytter, " << fred << " fred, " << avslag << " avslag, " << falt << " falne\n";
	return byttet && fred && avslag && falt ? 0 : 1;
}
