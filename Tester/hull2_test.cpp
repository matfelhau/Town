#include "../Source/Gardsspill/Kjerne/Byplan.h"
#include "../Source/Gardsspill/Kjerne/Byskjerm.h"
#include "../Source/Gardsspill/Kjerne/Drakt.h"
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Feide.h"
#include "../Source/Gardsspill/Kjerne/Folkelag.h"
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Kart.h"
#include "../Source/Gardsspill/Kjerne/Livslop.h"
#include "../Source/Gardsspill/Kjerne/Nabo.h"
#include "../Source/Gardsspill/Kjerne/Utseende.h"
#include "../Source/Gardsspill/Kjerne/Veiledning.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace gard;
static int feil;
static void Krev(bool ok, const char* hva, int fro=1)
{
	if (!ok) { std::cerr << "Frø " << fro << " " << hva << "\n"; ++feil; }
}

static void Grend()
{
	Bygd g; g.Start(26,20);
	g.NyTing(Slag::Sankerhytte,10,10,3,2);
	for (int i=0; i<tall::SANK_MINST; ++i) g.NyTing(Slag::Tre,6+i%10,5+2*(i/10));
	int id = g.NyFolk("Bo",10,13);
	g.GiOppgave(id,10,10); g.Tikk();
	Krev(g.folk[0].plan.jobb == Jobb::Sank, "sanking ved minste skog");
	Juks::Fram(g,1); Krev(g.Dag()==2,"hopp frem én dag");
	Bygd p; p.Start(12,12);
	int a = p.NyFolk("Bo",4,4), b = p.NyFolk("Ida",4,5);
	p.NyFolk("Liv",5,4);
	Krev(Juks::FinnPartner(p,a)==b, "første av to like nære partnere");
	auto barn = familie::NyttBarn({},1,2,1);
	Krev(barn.navn.find_first_of("0123456789")==std::string::npos,"første barn uten nummer");

	Bygd h; h.Start(16,16);
	int l = h.NyTing(Slag::Lager,1,1,3,2);
	h.GiVarer(l,STEIN,husbygg::HUS_STEIN);
	h.Bygg(Slag::Hus,7,7); h.GiJobb(h.NyFolk("Bo",5,5),Jobb::Bygg);
	veiledning::Veileder v;
	bool ved = false;
	for (int i=0; i<400 && !ved; ++i)
	{
		h.Tikk(); v.Folg(h,0.25);
		if (const auto* t=v.Naa()) { if (t->tips==veiledning::Tips::TomtVarer) ved=t->tekst.find("wood")!=std::string::npos; v.Lukk(); }
	}
	Krev(ved,"mangler bare ved");
}

static void Byer()
{
	auto k = LagKart(1);
	auto hav = LagFelt(k,-301,-301), fjell = LagFelt(k,-248,-203);
	// Kyst med åpent hav og en tundrarute ved høydegrensen for vulkaner.
	Krev(std::count(hav.vann.begin(),hav.vann.end(),1)>500,"hav utenfor stranden");
	Krev(fjell.Paa(34,13)==Biom::Tundra,"vulkan ved høyde 500");
	byplan::Grunnlag grunn; grunn.fro=1; grunn.lever=true; grunn.folk=6; grunn.hus=2;
	auto p = byplan::Lag(grunn,[](int,int){return true;});
	auto barn = byplan::Folk(p,{{1,1,6}},1,2300,false);
	Krev(!barn.empty() && barn.front().gjor!=byplan::Gjor::Leker,"matpause midt på dagen");

	using namespace byskjerm;
	Bygda vi; vi.x=k.sx; vi.y=k.sy; vi.dag=1; vi.folk=vi.voksne=8;
	auto verden = NyeByer(k,1,vi); Se(verden,0,1); Se(verden,1,1);
	Valg q; Apne(verden,vi,q,Ark::Byer,1); Omgivelser o;
	o.maal=[](const std::string& s){return 6.0*s.size();}; o.navn=[](const Innbygger&){return "Bo";};
	auto skjerm = Lag(verden,vi,{},q,o);
	for (auto& knapp : skjerm.knapper) if (knapp.nr==100)
	{
		o.musx=knapp.x+1; o.musy=knapp.y+1; Klikk(verden,vi,{},q,o);
	}
	Krev(q.by==0,"velg første by");
	auto& by=verden.byer.at(0); by.kjenner=true; by.tillit=90;
	bool blekner=false; // én av fire dager, så et år er nok uansett hva terningen viser
	for (int i=0; i<4*tall::AARSDAGER; ++i) { ++vi.dag; vi.tid=(vi.dag/tall::AARSDAGER)%4; const int foer=verden.byer[0].tillit; NyMorgen(verden,vi); blekner|=verden.byer[0].tillit==foer-1; }
	Krev(blekner,"takk blekner");
}

static void Personer()
{
	katalog::Katalog k;
	std::ifstream fil("Content/Bilder/folk.txt");
	if (!k.Les(std::string(std::istreambuf_iterator<char>(fil),{}))) { Krev(false,"folk.txt"); return; }
	katalog::Katalog fag;
	fag.tekster.push_back({"laert","Wood",{}, {person::Fag::Hogg}, {}});
	Krev(folkelag::Bakgrunn(fag,{},person::Fag::Hogg,0,false,1)=="Wood","bakgrunn med yrke");
	// Stripene skal slutte innenfor den mørke kanten på ermet.
	std::ifstream inn("Content/Bilder/deler.bin",std::ios::binary);
	std::vector<uint8_t> data(std::istreambuf_iterator<char>(inn),{});
	drakt::Lager lag;
	if (!lag.Les(data.data(),data.size())) { Krev(false,"deler.bin"); return; }
	auto plagg=utseende::Kle(k,utseende::Fremmed(k,1),{true});
	plagg.monster=drakt::Monster::Ingen;
	auto enkel=lag.Tegn(plagg,drakt::Stilling::Vanlig);
	plagg.monster=drakt::Monster::Stripe;
	auto striper=lag.Tegn(plagg,drakt::Stilling::Vanlig);
	for (int x : {13,24})
	{
		size_t p=size_t(36*enkel.b+x)*4;
		Krev(enkel.b==striper.b && enkel.h==striper.h && enkel.rgba.at(p+3) &&
			std::equal(enkel.rgba.begin()+p,enkel.rgba.begin()+p+4,striper.rgba.begin()+p),"stripe over kanten");
	}
	bool kjole=false;
	for (uint32_t i=1; i<=500; ++i)
	{
		auto d=utseende::Kle(k,utseende::Fremmed(k,i),{true});
		if (d.monster==drakt::Monster::Prikk && d.farge[int(drakt::Plass::Topp)]==d.farge[int(drakt::Plass::Bunn)])
		{
			kjole=true; Krev(d.monsterBunn==d.monster,"prikkete kjole",i); break;
		}
	}
	Krev(kjole,"fant kjole");
}

static void Fare()
{
	herjing::Slag s; s.B=40; s.H=8; s.alarm=true;
	s.flate.resize(320,herjing::Flate::Fri); s.mur.resize(320);
	herjing::Kar a; a.id=1; a.x=1; a.y=3; a.mot=10;
	auto b=a; b.id=2; b.x=26; b.rolle=herjing::Rolle::Barn; b.vent=2;
	auto c=b; c.id=3; c.x=36; c.angriper=true; c.rolle=herjing::Rolle::Voksen;
	s.folk={a,b,c}; herjing::Tikk(s);
	Krev(s.folk[0].gjor!=herjing::Gjor::Berger,"løper ikke 25 ruter");

	int ro=0;
	for (int i=1;i<=200;++i)
	{
		person::Person folk[3]; std::vector<feide::En> alle(3);
		for (int j=0;j<3;++j) { alle[j].id=j+1; alle[j].hvem=&folk[j]; }
		person::Endre(folk[0],2,"Bo",-55,person::Aarsak::Sjalusi,1);
		person::Endre(folk[0],3,"Ida",85,person::Aarsak::Hjelp,1);
		feide::Feider f; f.feider.push_back({1,2,person::Trussel::Nag});
		feide::NyMorgen(f,alle,2,{},i);
		ro+=folk[0].kjente.at(2).tall>-55;
	}
	Krev(ro>0,"en venn kan dempe nag, frø 1 til 200");
}

static int Dodsfall(int dager)
{
	livslop::Liv liv[3]; person::Person folk[3];
	liv[0].skropelig=dager; liv[1].skropelig=livslop::ALDER_FRED+10;
	std::vector<livslop::En> alle;
	for (int i=0;i<3;++i) alle.push_back({i+1,&liv[i],&folk[i],{false,200}});
	return livslop::NyMorgen(alle,8).dod;
}

int main()
{
	// Ingen trekning for den som fortsatt er fredet. Den neste får samme sjanse.
	Krev(Dodsfall(livslop::ALDER_FRED-1)==Dodsfall(0),"siste fredede dag påvirket neste person",8);
	Fare(); Grend(); Byer(); Personer();
	return feil ? 1 : 0;
}
