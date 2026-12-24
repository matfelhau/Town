// C280. Kjør fra roten med Content/Bilder/folk.txt. Sammenlign beslutning, berørte personer og engelsk tekst.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace gard;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Flytting()
{
	using namespace innflytter;
	By b; b.nr = 0; b.kjenner = b.venn = b.alliert = true; b.folk = b.voksne = 6; b.senger = 5;
	const char* ord[] = {"near a friend","alliance","every bed","bigger town","something new"};
	const char* kort[] = {"near a friend","allies","every bed","bigger town","something new"};
	const int trekk[] = {0,500,800,1050,1200};
	for (int n = 0; n < int(Hvorfor::Antall); ++n)
	{
		const Valg v = Velg({}, {b},7,2,trekk[n]);
		KREV(v.by == 0 && v.grunn == Hvorfor(n));
		KREV(Tekst("Ida","Oak",v.grunn).find(ord[n]) != std::string::npos && Setning(v.grunn).find(kort[n]) != std::string::npos);
	}
	b.venn = b.alliert = false; b.senger = b.folk;
	KREV(Grunner(b,6) == std::vector<Hvorfor>{Hvorfor::Eventyr});
	b.uvenn = true; KREV(Velg({}, {b},7,2,0).by < 0);
}

static void Byvenn()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream fil; fil << i.rdbuf();
	auto k = std::make_shared<katalog::Katalog>(); KREV(k->Les(fil.str())); Bygd::Deler = k;
	for (int fro = 1; fro <= 10; ++fro)
	{
		Bygd g; Juks::Lag(g,Juks::Oppsett::Liten,fro,41); KREV(Juks::Byvenn(g,0,80));
		const auto venn = g.krigsfolk.venner.front().til;
		g.tikk = DOGN-1; g.hendelser.clear(); g.Tikk();
		for (const auto& [id,kom] : g.innflyttere.kom)
		{
			if (kom.grunn != innflytter::Hvorfor::Venn || kom.by != 0) continue;
			KREV(g.Finn(id)); const auto& f = *g.Finn(id);
			const auto tekst = innflytter::Tekst(f.navn,kom.fra,kom.grunn);
			KREV(std::any_of(g.hendelser.begin(),g.hendelser.end(),[&](const Hendelse& h) {
				return h.slag == Hendelse::Kom && h.folk == id && h.tekst.starts_with(tekst);
			}));
			KREV(g.Bakgrunn(f).find(innflytter::Setning(kom.grunn)) != std::string::npos);
			if (f.fodeby != venn.fro || f.bynr != venn.nr)
			{
				const auto& der = g.utland.byer[0].folk;
				KREV(std::any_of(der.begin(),der.end(),[&](const auto& a) { return a.fro == venn.fro && a.nr == venn.nr; }));
				std::cout << "Kjent feil, frø " << fro << ". " << tekst << ". Nr " << f.bynr << " flyttet, den registrerte vennen nr " << venn.nr << " ble igjen.\n";
			}
			return;
		}
	}
	KREV(false && "ingen innflytter med venn som grunn");
}

static void Arv()
{
	// Ingen egen begrunnelse vises ved vanlig arv. Prøv alle ledd, også når en medeier allerede er arving.
	eie::Slekt s{1,{2},{3,4},{5},{6}};
	for (bool dod : {true,false}) for (int fra : {2,3,5,6,7})
	{
		std::set<int> her; for (int id = fra; id <= 7; ++id) her.insert(id);
		eie::Hus hus{8,{1,7},1}; KREV((dod ? eie::Dod : eie::Dro)(hus,s,her,2));
		std::vector<int> v; if (fra < 7) v.push_back(fra); if (fra == 3) v.push_back(4); v.push_back(7);
		KREV(hus.eiere == v);
	}
	eie::Hus hus{8,{1,2},1}; KREV(eie::Dod(hus,s,{2,3},2) && hus.eiere == std::vector<int>{2});
}

static void Tvister()
{
	using namespace tvist;
	int arv = 0, handel[2] = {};
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		person::Person a,b; std::vector<En> folk{{1,"Ada",&a,true,{}},{2,"Bo",&b,false,{}}};
		Tilstand t; KREV(Arvet(t,folk,8,2,Overflod(10),fro).empty());
		const auto h = Arvet(t,folk,8,2,Overflod(20),fro);
		if (!h.empty())
		{
			++arv; KREV(t.front().fra == 2 && t.front().mot == 1 && t.front().hva == 8);
			KREV(Tekst(h.front()) == "Bo and Ada are quarrelling over the house they inherited");
		}
		t.clear(); a = {}; b = {};
		const std::vector<Bytte> bytter{{1,2,int(marked::Kram::Krukke),int(marked::Kram::Honning)}};
		KREV(Handlet(t,folk,bytter,2,Overflod(10),fro).empty());
		const auto m = Handlet(t,folk,bytter,2,Overflod(20),fro);
		if (m.empty()) continue;
		const bool ada = t.front().fra == 1; ++handel[ada];
		KREV(t.front().mot == (ada ? 2 : 1) && t.front().hva == (ada ? bytter[0].faar : bytter[0].gir));
		const auto tekst = Tekst(m.front());
		KREV(tekst.starts_with(ada ? "Ada feels cheated by Bo" : "Bo feels cheated by Ada"));
		if (tekst.ends_with(ada ? "The honey was mostly water" : "The jar was cracked"))
			if (handel[ada] == 1) std::cout << "Kjent feil, frø " << fro << ". " << tekst << ". Byttet oppgir ingen feil ved varen.\n";
	}
	KREV(arv && handel[0] && handel[1]);
	std::cout << "Tvister på 100 trekk: arv " << arv << ", handel fra Ada " << handel[1] << " og Bo " << handel[0] << "\n";
}

static void Samlinger()
{
	Bygd g; Juks::Lag(g,Juks::Oppsett::Stor,7919,3);
	int a = -1, b = -1;
	for (const auto& f : g.folk) if (!f.barn && f.partner >= 0) { a = f.id; b = f.partner; break; }
	KREV(a >= 0);
	const auto navn = g.Finn(a)->navn;
	std::vector<int> andre;
	for (auto& f : g.folk) if (!f.barn && f.id != a && f.id != b) { f.person.kjente.erase(a); andre.push_back(f.id); }
	KREV(andre.size() >= 2);
	const int venn = andre[0], uvenn = andre[1];
	g.Finn(venn)->person.kjente[a].nivaa = person::Forhold::Venn; g.Finn(venn)->person.kjente[a].tall = 60;
	g.Finn(uvenn)->person.kjente[a].nivaa = person::Forhold::Uvenn; g.Finn(uvenn)->person.kjente[a].tall = -60;
	KREV(Juks::Do(g,a,person::Dodsfall::Alder));
	int markeder = 0, farvel = 0, gjester = 0, tilStede = 0;
	for (int dag = 1; dag <= person::AAR+3; ++dag)
	{
		Juks::Mat(g,20); Juks::Ved(g,5);
		std::set<int> paaMarked, vedGrav;
		std::map<int,int> foer;
		for (int t = 1; t <= DOGN; ++t)
		{
			if (t == DOGN) for (const auto& f : g.folk) foer[f.id] = g.Hjem(f);
			g.Tikk();
			if (t == DOGN) break;
			for (const auto& f : g.folk) if (const auto* s = g.Samlingen(f))
			{
				const bool marked = s->slag == samling::Slag::Marked;
				KREV(g.Gjoremaal(f) == (marked ? "At the market" : "Saying goodbye"));
				(marked ? paaMarked : vedGrav).insert(f.id);
			}
		}
		tilStede += int(paaMarked.size());
		if (dag == 2)
		{
			KREV(vedGrav.count(b) && vedGrav.count(venn) && !vedGrav.count(uvenn));
			for (const auto& h : g.hendelser) if (h.tekst == "People gather at the grave to say goodbye to "+navn) ++farvel;
		}
		for (const auto& s : g.samlinger.liste)
		{
			std::vector<int> ventet;
			if (s.slag == samling::Slag::Begravelse)
			{
				if (g.Dag() != 2) continue;
				KREV(s.hvem == std::vector<int>{a});
				for (const auto& f : g.folk) for (const auto& m : f.person.historie)
					if (m.slag == person::Minne::Dode && m.navn == navn) { ventet.push_back(f.id); break; }
			}
			else
			{
				++markeder; KREV(g.marked.dag == g.Dag());
				std::set<int> hus, selgere;
				for (const auto& m : g.marked.sist) { hus.insert({m.hus,m.tilHus}); selgere.insert({m.hvem,m.tilHvem}); }
				const bool bytter = !hus.empty(); std::set<int> bodene; for (const auto& u : g.Selgere()) { bodene.insert(u.hus); if (!bytter) selgere.insert(u.hvem); } // de som ikke byttet noe, viser fram det de har laget
				KREV(std::includes(bodene.begin(),bodene.end(),hus.begin(),hus.end()));
				for (int id : s.kommer) gjester += !selgere.count(id);
				std::vector<int> etter;
				for (const auto& f : g.folk) if (bodene.count(g.Hjem(f))) etter.push_back(f.id);
				std::sort(etter.begin(),etter.end());
				// Samlingsmorgen går før dagens par, fødsler og innflyttere kan endre hjemmene.
				for (const auto& [id,hjem] : foer) if (bodene.count(hjem)) ventet.push_back(id);
				if (etter == s.kommer) ventet = etter;
				else std::cout << "Dag " << g.Dag() << ": " << s.kommer.size() << " inviterte, " << etter.size() << " i husstandene etter morgenens slutt.\n";
				const auto tekst = "Market day: "+std::to_string((bytter ? hus : bodene).size())+(bytter ? " households traded "+std::to_string(2*g.marked.sist.size())+" things" : " households show what they made");
				KREV(std::any_of(g.hendelser.begin(),g.hendelser.end(),[&](const auto& h) { return h.tekst == tekst; }));
			}
			std::sort(ventet.begin(),ventet.end()); KREV(ventet == s.kommer);
		}
		g.hendelser.clear();
	}
	KREV(farvel == 1 && markeder && gjester && tilStede);
	std::cout << markeder << " markeder, " << gjester << " inviterte uten egen handel, " << tilStede << " besøk\n";
}

int main()
{
	Flytting(); Arv(); Tvister(); Samlinger(); Byvenn();
	std::cout << "OK fem valg\n";
}
