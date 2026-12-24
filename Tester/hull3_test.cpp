#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include "../Source/Gardsspill/Kjerne/Hevn.h"
#include "../Source/Gardsspill/Kjerne/Sykdom.h"
#include "../Source/Gardsspill/Kjerne/Veiledning.h"
#include "../Source/Gardsspill/Kjerne/Krigsfolk.h"
#include "../Source/Gardsspill/Kjerne/Byplan.h"
#include "../Source/Gardsspill/Kjerne/Feide.h"
#include "../Source/Gardsspill/Kjerne/Seilas.h"
#include "../Source/Gardsspill/Kjerne/Smie.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <iostream>
using namespace gard;
static int feil;
static void Krev(bool ok, const char* hva, int fro=1)
{
	if (!ok) { std::cerr << "Frø " << fro << " " << hva << "\n"; ++feil; }
}

static bool TrengerVed(int ved)
{
	Bygd b; b.Start(16,16);
	int l = b.NyTing(Slag::Lager,1,1,3,2);
	b.GiVarer(l,VED,ved);
	b.Bygg(Slag::Lager,7,7); b.GiJobb(b.NyFolk("Bo",5,5),Jobb::Bygg);
	veiledning::Veileder v;
	for (int i=0; i<400; ++i)
	{
		v.Folg(b,0.25);
		if (const auto* t=v.Naa()) { if (t->tips==veiledning::Tips::TomtVarer) return true; v.Lukk(); }
	}
	return false;
}

static void Hjorne()
{
	// Rute null er en lovlig arbeidsplass, både ved treet og ved hytta.
	Bygd g; g.Start(12,12);
	int tre = g.NyTing(Slag::Tre,1,0);
	g.NyTing(Slag::Skogvokterhytte,2,1,3,2);
	for (int y=2; y<10; ++y) for (int x=0; x<10; ++x)
		if (y>2 || x>4) g.NyTing(Slag::Tre,x,y);
	g.GiOppgave(g.NyFolk("Bo",0,0),2,1); g.Tikk();
	Krev(g.folk.front().plan.maal==tre,"kan hogge fra rute null");

	Bygd b; b.Start(12,12);
	int h = b.NyTing(Slag::Skogvokterhytte,1,0,3,2);
	b.GiOppgave(b.NyFolk("Bo",0,0),1,0);
	Folk& f = b.folk.front(); f.vare=VED; f.antall=f.plass; b.laget[VED]+=f.antall;
	b.Tikk();
	Krev(f.plan.maal==h || b.ting.at(h).varer[VED]>0,"kan levere fra rute null");
}

static void Fange()
{
	krigsfolk::Krigsfolk k;
	krigsfolk::NyFange(k,{11,1},"Ulf",3,true,1);
	person::Person lege, nabo; nabo.saertrekk=person::Saer::Gavmild;
	std::vector<hevn::En> alle={{1,"Ada",&lege},{2,"Bo",&nabo}};
	hevn::Hevner h; h.folk[1].by[3]=krigsfolk::LEGE_NEI; h.folk[2].by[3]=hevn::HUSKER;
	krigsfolk::Lege(k,alle,h,{11,1},1,1);
	Krev(!k.fanger.front().hjulpet && !nabo.kjente.count(1),"den som selv husker krigen, klandrer ikke legen");
}

static void Megling()
{
	for (int fro=1; fro<=100; ++fro)
	{
		person::Person a,b,c;
		person::Endre(a,2,"Bo",-person::NAER,person::Aarsak::Sjalusi,1);
		person::Endre(a,3,"Ned",person::VENN,person::Aarsak::Hjelp,1);
		a.kjente[2].hat=2*person::HAT_DAGER;
		std::vector<feide::En> alle={{1,"Ada",&a},{2,"Bo",&b},{3,"Ned",&c}};
		feide::Feider f; f.feider.push_back({1,2,person::Trussel::Hat});
		auto m=feide::NyMorgen(f,alle,10,{},fro);
		if (person::Til(a,2)==person::Forhold::Fiende) continue;
		bool meldt=false;
		for (const auto& e : m.hendelser) if (e.slag==feide::Hendelse::Megling && e.a==3) meldt=true;
		Krev(meldt && !c.historie.empty(),"vennens megling blir husket og meldt",fro);
		return;
	}
	Krev(false,"ingen megling på 100 frø");
}

static void Hval()
{
	using namespace seilas;
	for (int fro=1; fro<=100; ++fro)
	{
		Flaate f; f.fro=fro; int b=f.NyBaat("Bo");
		f.LaUt(b,Maal::Fiske,0,0,100,0,{{1,90},{2,90}},99,99,1,seilas::Vaer::Stille);
		for (int dag=2; dag<=8 && !f.turer.empty(); ++dag)
		{
			int stand=f.baater.at(b).stand;
			f.Morgen(dag,seilas::Vaer::Stille,fro,{});
			for (const auto& n : f.nyheter) if (n.slag==Nyhet::Hval && n.hva==2)
			{
				Krev(stand-f.baater.at(b).stand>=12,"hvaljakt skader båten",fro);
				return;
			}
		}
	}
	Krev(false,"ingen hvaljakt på 100 frø");
}

int main()
{
	Hjorne(); Fange(); Megling(); Hval();
	smie::Smie sm; sm.ting.push_back({1}); sm.neste=2;
	smie::Bestilling smelt; smelt.hva=smie::Bestilling::Smelt; smelt.redskap=1;
	Krev(smie::Bestill(sm,smelt) && !smie::Bestill(sm,smelt) && sm.ko.size()==1,"samme øks bestilt smeltet to ganger");

	byplan::Grunnlag grunn; grunn.fro=1; grunn.lever=true; grunn.folk=6; grunn.hus=2;
	auto by=byplan::Lag(grunn,[](int,int){return true;});
	auto barn=byplan::Folk(by,{{1,1,6}},1,4000,false);
	Krev(!barn.empty() && barn.front().gjor!=byplan::Gjor::Leker,"barna er ferdige med leken om kvelden");

	Bygd b; b.Start(16,16);
	int id=b.NyFolk("Bo",8,8);
	b.NyTing(Slag::Baal,7,8);
	b.GiOrdre(id,behov::Ordre::Do); b.Tikk();
	Krev(b.folk.front().plan.gjor==Gjor::Dekk && b.folk.front().plan.behov==int(behov::Slag::Do),"kan gå på do uten trær");

	Bygd j; j.Start(16,16);
	int lager=Juks::Sett(j,Slag::Lager,4,4);
	Krev(lager>=0 && j.Paa(6,5) && j.Paa(6,5)->id==lager,"hele lageret skal oppta plass");

	herjing::Slag s; s.hus.push_back({7,1,1,2,2,herjing::NEDBRENT-1,herjing::NEDBRENT-1,true});
	herjing::Tikk(s);
	Krev(s.hus.front().nede && !s.hus.front().brenner,"huset brant ned på grensen");

	hevn::Hevner h;
	for (int i : {1,2}) h.folk[i].fiender.push_back({{11,1},3,"Bo",hevn::ERKEFIENDE/2});
	Krev(hevn::Erkefienden(h).folk==2,"to deler en erkefiende");
	--h.folk[1].fiender.front().sinne;
	Krev(!hevn::Erkefienden(h).folk,"én under grensen gir ingen erkefiende");

	person::Person p;
	sykdom::Dogn d; d.plass=0; d.kald=true;
	Krev(sykdom::Raad({1},d,p)=="Needs rest","syk på første arbeidsplass");
	d.plass=-1;
	Krev(sykdom::Raad({1},d,p)=="Needs a warm bed","syk og kald hjemme");

	Krev(TrengerVed(tall::LAGER_VED-1),"mangler én ved");
	Krev(!TrengerVed(tall::LAGER_VED),"ber ikke om null ved");
	return feil ? 1 : 0;
}
