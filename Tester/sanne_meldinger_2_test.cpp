// Les verden i samme tikk som meldingen. En taus kontroll skal heller ikke få en melding.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace gard;
static int sjekker = 0;
static void Krev(bool ok, const std::string& hva)
{
	++sjekker; if (!ok) throw std::runtime_error(hva);
}

static int Antall(const Bygd& g, const std::string& del)
{
	return int(std::count_if(g.hendelser.begin(), g.hendelser.end(), [&](const Hendelse& h) { return h.tekst.find(del) != std::string::npos; }));
}

static Bygd Grend()
{
	Bygd g; g.Start(60, 40); g.NyTing(Slag::Baal, 30, 20);
	const int l = g.NyTing(Slag::Lager, 24, 16, 3, 2); g.GiVarer(l, KAAL, 120); g.GiVarer(l, VED, 24);
	for (int i = 0; i < 4; ++i) g.NyFolk("F" + std::to_string(i), 28 + i, 23);
	g.fare = 0; return g;
}

static void Morgen(Bygd& g)
{
	g.hendelser.clear(); g.tikk = g.Dag() * DOGN - 1; g.Tikk();
}

static void Marked(bool bytte)
{
	Bygd g = Grend();
	const int a = g.NyTing(Slag::Hus, 18, 16, 4, 3), b = g.NyTing(Slag::Hus, 34, 16, 4, 3);
	g.NyFolk("F4", 32, 23); g.NyFolk("F5", 33, 23);
	for (int i = 0; i < 6; ++i) g.folk[i].partner = g.folk[i ^ 1].id;
	// To hus med overskudd av hver sin ting. To bytter teller fremdeles bare to husstander.
	g.marked.skap[a][0] = g.marked.laget[0] = 4;
	if (bytte) g.marked.skap[b][1] = g.marked.laget[1] = 6;
	Morgen(g);
	Krev(g.Markedsdag() && g.marked.dag == g.Dag() && !marked::Avvik(g.marked, marked::Kram(0)) && !marked::Avvik(g.marked, marked::Kram(1)), "markedsdag og regnskap");
	Krev(g.marked.sist.size() == (bytte ? 2u : 0u), "antall bytter i bygda");
	Krev(Antall(g, "households traded") == int(bytte), "bytte meldes én gang og bare når noen har byttet");
	Krev(Antall(g, "Market day") == int(bytte || !g.Selgere().empty()), "marked meldes én gang, og bare når noen har noe å vise");
	if (!bytte) Krev(Antall(g, "Market day: "+std::to_string(g.Selgere().size())+" households show what they made") == int(!g.Selgere().empty()), "meldingen teller dem som har bod");
	if (bytte)
	{
		Krev(g.marked.skap.at(a)[1] >= 2 && g.marked.skap.at(b)[0] >= 2, "begge hus fikk varene");
		Krev(Antall(g, "Market day: 2 households traded 4 things") == 1, "husstander og ting");
	}
}

// Den eneste arvebeskjeden kommer ved en tvist. Sjekk navnene mot de nye eierne, også når arven går stille for seg.
static void ArvOgTvist()
{
	bool meldt = false;
	for (int n = 0; n < 24 && !meldt; ++n)
	{
		Bygd g = Grend(); const int hus = g.NyTing(Slag::Hus, 18, 16, 4, 3);
		const int mor = g.folk[0].id, a = g.folk[1].id, b = g.folk[2].id;
		g.folk[1].mor = g.folk[2].mor = mor; g.eiere[hus] = {hus, {mor}, 0};
		for (int i = 0; i < n; ++i) g.NyFolk("N" + std::to_string(i), 18 + i, 27);
		for (const bool mat : {false, true})
		{
			Bygd k = g; Juks::Mat(k, mat ? 20 : 0); k.hendelser.clear();
			Krev(Juks::Do(k, mor, person::Dodsfall::Alder), "arvefall");
			Krev(k.eiere.at(hus).eiere == std::vector<int>{a, b} && !k.Finn(mor), "søsknene har arvet");
			Krev(Antall(k, "inherited") == int(k.tvister.size()) && (mat || k.tvister.empty()), "arv og tvist");
			for (const auto& t : k.tvister)
			{
				Krev(t.slag == tvist::Slag::Arv && t.hva == hus && t.dag == k.Dag(), "rett hus og dag");
				Krev((t.fra == a && t.mot == b) || (t.fra == b && t.mot == a), "begge er arvinger");
				const auto tekst = k.Finn(t.fra)->navn + " and " + k.Finn(t.mot)->navn + " are quarrelling over the house they inherited";
				Krev(Antall(k, tekst) == 1, tekst); meldt = true;
			}
		}
	}
	Krev(meldt, "ingen arvestrid ble prøvd");
}

static void Begravelse()
{
	Bygd g = Grend(); const int id = g.folk[0].id, igjen = g.folk[1].id;
	g.folk[0].partner = igjen; g.folk[1].partner = id;
	Krev(Juks::Do(g, id, person::Dodsfall::Alder) && g.graver.size() == 1, "grav");
	Morgen(g); Krev(Antall(g, "say goodbye") == 0, "for tidlig ved daggry");
	int meldt = 0;
	while (!g.Natt())
	{
		g.hendelser.clear(); g.Tikk();
		for (const auto& h : g.hendelser) if (h.tekst.find("say goodbye") != std::string::npos)
		{
			const auto& grav = g.graver.front(); const auto* s = g.Samlingen(*g.Finn(igjen));
			Krev(grav.hvem.id == id && h.x == grav.x && h.y == grav.y, "meldingen peker på graven");
			Krev(s && s->slag == samling::Slag::Begravelse && s->hvem == std::vector<int>{id}, "partneren er framme");
			Krev(h.slag == Hendelse::Nytt && h.tekst == "People gather at the grave to say goodbye to " + grav.hvem.navn, "den dødes navn");
			++meldt;
		}
	}
	Krev(meldt == 1, "én avskjed");
}

static void Drap(Juks::Drap valg)
{
	Bygd g = Grend(); for (int n = 4; n < 14; ++n) g.NyFolk("F" + std::to_string(n), 18 + n, 28);
	const int a = g.folk[0].id, b = g.folk[1].id;
	g.hendelser.clear(); Krev(Juks::Drep(g, a, b, valg), "drapet lot seg ikke prøve");
	Krev(!g.Finn(b) && g.uvenner.saker.size() == 1, "ett offer");
	const auto& s = g.uvenner.saker.front();
	Krev(s.offer == b && s.skyldig == a && s.skjult == (valg == Juks::Drap::Skjult), "saken i bygda");
	if (s.skjult)
	{
		Krev(g.graver.empty() && g.savnede.size() == 1 && g.savnede.front().hvem.id == b, "fortsatt savnet");
		Krev(Antall(g, "F1 did not come home last night") == 1 && !Antall(g, "murdered"), "skjult drap røpet");
	}
	else
	{
		Krev(g.graver.size() == 1 && g.graver.front().hvem.id == b && g.graver.front().av == person::Dodsfall::Drap, "dødsårsaken");
		Krev(s.avslort == (valg == Juks::Drap::Kjent), "hvem bygda vet om");
		Krev(Antall(g, "F1 was murdered in year " + std::to_string(g.Aar())) == 1, "dødsbudet");
		Krev(Antall(g, "was murdered by") == int(s.avslort) && Antall(g, "No one knows who did it") == int(!s.avslort), "kjent eller ukjent");
		Krev(Antall(g, s.avslort ? "F1 was murdered by F0" : "F1 was murdered. No one knows who did it") == 1, "navn i drapssaken");
	}
}

// Kallenavnet står i bynavnet i oversikten, uten en egen hendelse.
static void Kallenavn()
{
	Bygd g; g.NyVerden(7919u, 41);
	for (auto& b : g.utland.byer) b.kjenner = true;
	for (int i = 4; i < 80; ++i) g.NyFolk("N" + std::to_string(i), g.folk.front().x, g.folk.front().y);
	g.rykte = {};
	for (int d = 1; d <= 4; ++d)
	{
		Morgen(g); const auto q = g.Ryktet();
		Krev(q.kjent && !q.andre.empty() && q.vi.folk == int(g.folk.size()) + g.Ute(), "kjent bygd");
		for (const auto& b : q.andre) Krev(q.vi.folk > 2 * b.folk, "klart størst");
		Krev(kallenavn::Navn("Oakrest", g.rykte.kjent) == (d == 4 ? "Oakrest the Great" : "Oakrest"), "tilnavn etter fire morgener");
	}
}

static void Innflytter()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf();
	auto k = std::make_shared<katalog::Katalog>(); Krev(k->Les(s.str()), "folk.txt"); Bygd::Deler = k;
	Bygd g; g.NyVerden(7919u, 41); const int x = g.folk.front().x, y = g.folk.front().y;
	for (int dy = -10; dy <= 10 && g.Sengene() < 8; ++dy)
		for (int dx = -10; dx <= 10 && g.Sengene() < 8; ++dx)
			if (g.KanBygge(Slag::Hus, x + dx, y + dy)) Juks::Sett(g, Slag::Hus, x + dx, y + dy);
	Juks::Mat(g, 20); for (auto& b : g.utland.byer) b.kjenner = true;
	const auto foer = g.folk.size(); const auto dro = g.utland.dro;
	const auto mat = [&] { return g.teller.kjopt[KAAL] + g.teller.kjopt[FISK]; }; const auto fikk = mat();
	Morgen(g);
	Krev(g.folk.size() == foer + 1 && g.utland.dro == dro + 1 && g.innflyttere.kom.size() == 1, "én flyttet hit fra en annen by");
	const auto& [id, q] = *g.innflyttere.kom.begin(); const auto& by = g.utland.byer.at(q.by);
	Krev(g.Finn(id) && q.dag == g.Dag() && q.fra == by.navn && q.grunn == innflytter::Hvorfor::Eventyr, "opphav og grunn");
	Krev(mat() > fikk, "hadde med mat");
	const auto tekst = g.Finn(id)->navn + " moved here from " + by.navn + " to see something new. Brought " + std::to_string(mat() - fikk) + " food";
	Krev(Antall(g, " moved here from ") == 1 && std::any_of(g.hendelser.begin(), g.hendelser.end(), [&](const Hendelse& h)
		{ return h.slag == Hendelse::Kom && h.folk == id && h.tekst == tekst; }), tekst);
}

int main()
{
	try
	{
		Marked(false); Marked(true); ArvOgTvist(); Begravelse();
		for (auto d : {Juks::Drap::Kjent, Juks::Drap::Ukjent, Juks::Drap::Skjult}) Drap(d);
		Kallenavn(); Innflytter();
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
	std::cout << sjekker << " sjekker, 0 feil\n";
}
