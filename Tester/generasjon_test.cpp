// Kjør fra prosjektroten. Vi hopper fra morgen til morgen, men lar bygda bestemme alle fødslene.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include "provefro.h"
#include <vector>
using namespace gard;

static bool SettHus(Bygd& g)
{
	for (int y = 1; y < g.H; ++y) for (int x = 1; x < g.B; ++x)
		if (Juks::Sett(g, Slag::Hus, x, y) >= 0) return true;
	return false;
}

// Prøven gjelder slekt, ikke plass, og dalen er liten. Er den full, ryddes trær og steiner til huset får plass
static void Hus(Bygd& g)
{
	if (SettHus(g)) return;
	std::vector<int> natur; for (const auto& [id, t] : g.ting) if (t.slag == Slag::Tre || t.slag == Slag::Berg) natur.push_back(id);
	std::sort(natur.begin(), natur.end());
	for (int id : natur) { const Ting t = g.ting.at(id); if (Juks::Rydd(g, t.x, t.y) && SettHus(g)) return; }
	throw std::runtime_error("tomt for husplasser");
}

static void Arv(const Folk& k, const Folk& m, const Folk& f)
{
	const auto& a = k.utseende.g;
	for (int i : {0,1})
	{
		const auto& p = (i ? f : m).utseende.g;
		auto sjekk = [&](int verdi, const int* par) {
			if (verdi != par[0] && verdi != par[1]) throw std::runtime_error("feil utseende " + k.navn);
		};
		sjekk(a.haar[i], p.haar); sjekk(a.oye[i], p.oye); sjekk(a.krus[i], p.krus);
		sjekk(a.fregner[i], p.fregner); sjekk(a.smilehull[i], p.smilehull);
	}
	for (int j = 1; j < int(Jobb::Antall); ++j)
	{
		// Hver forelder bidrar med mellom en firedel og tre firedeler før øvelse halveres.
		auto grense = [&](int x, int y) { return familie::EVNE_VANLIG + ((3*x+y)/4 - familie::EVNE_VANLIG)/2; };
		const auto [lav,hoy] = std::minmax(m.evne[j], f.evne[j]);
		if (k.evne[j] < grense(lav,hoy)-familie::EVNE_AVVIK || k.evne[j] > grense(hoy,lav)+familie::EVNE_AVVIK)
			throw std::runtime_error("feil evne " + k.navn);
	}
}

static void Dal(Bygd& g)
{
	std::map<int,int> ledd;
	std::map<int,std::set<int>> foreldre;
	const int lager = g.Alle(Slag::Lager).at(0);
	int dybde = 0;
	for (int d = 0; d < 120 && dybde < 3; ++d)
	{
		while (int(g.folk.size()) >= g.Sengene()) Hus(g);
		for (auto v : {KAAL,FISK,VED}) g.GiVarer(lager,v,Bygd::Rom()-g.Antall(v));
		for (const Folk& f : g.folk) if (f.partner < 0) Juks::FinnPartner(g,f.id);
		Juks::Fram(g,1);
		for (const Folk& k : g.folk) if (k.mor >= 0 && !ledd.count(k.id))
		{
			const Folk *m = g.Finn(k.mor), *f = g.Finn(k.far);
			if (!k.barn || !m || !f || m->barn || f->barn) throw std::runtime_error("feil ved fødsel");
			if ((m->mor >= 0 && !ledd.count(m->id)) || (f->mor >= 0 && !ledd.count(f->id))) throw std::runtime_error("ukjent slektsledd");
			Arv(k,*m,*f);
			foreldre[k.id] = {m->id,f->id};
			ledd[k.id] = 1 + std::max(ledd[m->id],ledd[f->id]);
			dybde = std::max(dybde,ledd[k.id]);
		}
		// Behold slektsbåndene også når noen flytter.
		for (const Folk& f : g.folk) if (f.partner >= 0)
		{
			const Folk* p = g.Finn(f.partner);
			if (f.barn || !p || p->partner != f.id) throw std::runtime_error("ulovlig par " + f.navn);
			for (int id : foreldre[f.id])
				if (id == p->id || foreldre[p->id].count(id) || foreldre[id].count(p->id))
					throw std::runtime_error("par i nær slekt " + f.navn);
		}
		g.hendelser.clear();
	}
	if (dybde < 3) throw std::runtime_error("mangler tredje slektsledd");
	std::cout << "Dag " << g.Dag() << ", " << g.folk.size() << " folk, " << dybde << " slektsledd født\n";
}

int main(int argc, char** argv)
{
	Provefro valg{1,5};
	if (!valg.Les(argc, argv)) return 2;
	std::ifstream fil("Content/Bilder/folk.txt",std::ios::binary);
	auto k = std::make_shared<katalog::Katalog>();
	if (!k->Les(std::string(std::istreambuf_iterator<char>(fil),{}))) return 1;
	Bygd::Deler = k;
	int feil = 0;
	for (int nr = 0; nr < valg.antall; ++nr)
	{
		const int fro = valg.forste + nr;
		Bygd g; g.NyDal(fro);
		try { Dal(g); }
		catch (const std::exception& e) { std::cerr << "Frø " << fro << " dag " << g.Dag() << " " << e.what() << "\n"; if (argc == 1) return 1; ++feil; }
	}
	return feil ? 1 : 0;
}
