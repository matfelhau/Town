#include "../Source/Gardsspill/Kjerne/Arkiv.h"
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include "../Source/Gardsspill/Kjerne/Smie.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <iostream>
#include <stdexcept>
using namespace gard;
static void Krev(bool ok, const char* hva) { if (!ok) throw std::runtime_error(hva); }

struct Minne : arkiv::Disk
{
	std::map<std::string,std::string> filer;
	bool Finnes(const std::string& n) override { return filer.count(n) != 0; }
	bool Les(const std::string& n, std::string& s) override { if (!Finnes(n)) return false; s = filer.at(n); return true; }
	bool Skriv(const std::string& n, const std::string& s) override { filer[n] = s; return true; }
	bool Flytt(const std::string& a, const std::string& b) override
	{
		if (!Finnes(a) || Finnes(b)) return false;
		filer[b] = filer.at(a); return Slett(a);
	}
	bool Slett(const std::string& n) override { filer.erase(n); return true; }
	std::vector<std::string> Alle() override { std::vector<std::string> ut; for (auto& [n,s] : filer) ut.push_back(n); return ut; }
};

static void Arkiv()
{
	using namespace arkiv;
	Minne d;
	Fil f, lest; f.hode.navn = "Farm"; f.hode.by = "Town"; f.hode.linje = "1"; f.deler["bygd"] = "a";
	// Strømbrudd etter skriving av ny fil, med en skadet hovedfil.
	d.filer["a.town"] = "x"; d.filer["a.town.new"] = Pakk(f);
	f.deler["bygd"] = "b";
	Krev(Lagre(d,"a",f) && Hent(d,"a",lest) == Svar::Hel && lest.deler.at("bygd") == "b", "ny lagring");
	Krev(d.Slett("a.town") && Hent(d,"a",lest) == Svar::Reserve && lest.deler.at("bygd") == "a", "forrige lagring");
}

static void Senger()
{
	Bygd g; g.Start(24,16);
	int hjem = g.NyTing(Slag::Hus,3,3,4,3), annet = g.NyTing(Slag::Hus,16,3,4,3);
	g.NyFolk("Bo",3,7);
	for (auto n : {"Ida","Ned","Liv","Tor"}) g.NyFolk(n,8,8);
	for (int i : {1,3}) { g.folk[i].partner = g.folk[i+1].id; g.folk[i+1].partner = g.folk[i].id; }
	g.tikk = NATT-1; g.Tikk();
	for (int i = 0; i < 5; ++i)
		Krev(g.folk[i].plan.gjor == Gjor::Sov && g.folk[i].plan.maal == (i ? hjem : annet), "ledig seng til gjesten");
}

static void Brann()
{
	herjing::Slag s;
	s.hus.push_back({7,1,1,2,2,0,20,true});
	herjing::Tikk(s);
	Krev(!s.hus.front().brenner && std::count_if(s.hendelser.begin(),s.hendelser.end(),[](auto& h){
		return h.slag == herjing::Hendelse::Slukket && h.hvem == 7;
	}) == 1, "slukket ved null");
}

static void Levering()
{
	Bygd g; g.Start(12,12); g.NyTing(Slag::Lager,2,2,3,2);
	int id = g.NyFolk("Bo",2,3);
	auto& f = g.folk.front(); f.vare = VED; f.antall = 3; g.laget[VED] = 3;
	gard::stat::Statistikk s; s.Start(g); g.Tikk(); s.Folg(g);
	Krev(g.Antall(VED) == 3 && s.Alt(gard::stat::R_LEVERT) == 3 && s.folk.at(id).levert == 3, "levering på ett tikk");
}

static void Oks()
{
	smie::Smie s;
	for (int id : {1,2}) { smie::Redskap r; r.id = r.passer = id; r.liv = r.helt = 100; s.ting.push_back(r); }
	smie::Redskap fri; fri.id = 3; fri.liv = fri.helt = 100; s.ting.push_back(fri);
	smie::Borte(s,1,-1,"");
	// Den tilpassede øksa gir fortsatt Bo en fordel når en annen flytter.
	Krev(smie::Gi(s,3,2,"Bo"), "vanlig øks");
	int vanlig = smie::Fart(s,2,smie::Fag::Hogg);
	Krev(smie::Gi(s,1,2,"Bo") && smie::Fart(s,2,smie::Fag::Hogg) == vanlig, "frigitt øks");
	Krev(smie::Gi(s,2,2,"Bo") && smie::Fart(s,2,smie::Fag::Hogg) == vanlig + smie::PASSER, "tilpasset øks");
}
int main()
{
	try { Arkiv(); Senger(); Brann(); Levering(); Oks(); }
	catch (const std::exception& e) { std::cerr << "Fast oppsett, frø 1: " << e.what() << "\n"; return 1; }
	std::cout << "Fem hull prøvd\n";
}
