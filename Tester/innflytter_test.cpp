// Innflyttere fra de andre byene: først reglene alene, så bygder over flere år. Ingen skal dobles eller forsvinne, og like mange skal komme som før.
//   g++ -std=c++20 -O2 -pthread Tester/innflytter_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/innflytter && /tmp/innflytter
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
using namespace gard; using namespace gard::innflytter;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }

static void Reglene()
{
	Tilstand t; By b; b.nr = 3; b.folk = 20; b.voksne = 12; b.senger = 24; b.kjenner = true; Krev(Kan(t, b, 5), "en vanlig by");
	for (int i = 0; i < 6; ++i) { By c = b; (i == 0 ? c.kjenner = false : i == 1 ? c.uvenn = true : i == 2 ? (c.hat = 1) != 0 : i == 3 ? (c.tillit = -20) != 0 : i == 4 ? (c.voksne = 5) != 0 : true); if (i < 5) Krev(!Kan(t, c, 5) && Velg(t, {c}, 10, 5, 77).by < 0, "en by som ikke skal gi noen, " + std::to_string(i)); }
	t.sist[3] = 5; Krev(!Kan(t, b, 16) && Kan(t, b, 17), "høyst én i året fra hver by"); t = {};
	Krev(Grunner(b, 10) == std::vector<Hvorfor>{Hvorfor::Eventyr} && Grunner(b, 30).size() == 2, "grunnene"); By v = b; v.nr = 4; v.venn = v.alliert = true; v.folk = 30; Krev(Grunner(v, 40).size() == 5, "alle grunnene");
	std::map<int, int> fra; std::set<Hvorfor> sett; for (uint32_t s = 0; s < 4000; ++s) { const Valg q = Velg(t, {b, v}, 25, 5, s * 7919u); ++fra[q.by]; if (q.by == 3) Krev(q.grunn == Hvorfor::Eventyr || q.grunn == Hvorfor::Arbeid, "grunnen passer ikke med byen"); else sett.insert(q.grunn); } Krev(fra[4] > 3 * fra[3] && fra[3] > 100 && sett.size() == 4, "venner og allierte kommer oftest");
	for (int g = 0; g < int(Hvorfor::Antall); ++g) Krev(Tekst("Ada", "Oakrest", Hvorfor(g)).rfind("Ada moved here from Oakrest", 0) == 0, "teksten");
	t.sist = {{3, 5}, {4, 9}}; t.kom = {{12, {3, 5, Hvorfor::Trangt, "Old Oak rest"}}, {14, {4, 9, Hvorfor::Venn, ""}}}; std::stringstream f; Skriv(f, t); const std::string s = f.str(); Tilstand k; Krev(Les(f, k) && k == t, "lagringen");
	for (const std::string& q : {std::string(), std::string("2 0 0"), std::string("1 1 -1 4 0"), std::string("1 0 1 5 3 2 9 0 "), std::string("1 0 1 5 3 2 1 999 x"), std::string("1 0 1 5 3 2 1 0  ") /* ingen siste dag for byen */, std::string("1 1 3 1 1 5 3 2 1 0  ") /* kom etter den siste */, s.substr(0, s.size() / 2)}) { std::istringstream i(q); Krev(!Les(i, k) && k == t, "en skadd lagring ble lest: " + q); }
}

static void Tusen() // 1000 innflyttere er ulike
{
	const Biom b[] = {Biom::Skog, Biom::Eng, Biom::Fjell, Biom::Kyst}; std::multimap<std::string, utseende::Utseende> alle; std::set<std::string> ord; const auto& k = *Bygd::Deler;
	for (int i = 0; i < 1000; ++i) { const auto m = folkelag::Innbygger(k, {uint32_t(i % 25 + 1) * 7919u, b[i % 4]}, i, 20); const std::string s = folkelag::Bakgrunn(k, m.person, m.yrke, int(m.hjem.biom), false, m.utseende.fro, "Oakrest", Setning(Hvorfor(i % int(Hvorfor::Antall)))); Krev(s.find(Setning(Hvorfor(i % int(Hvorfor::Antall)))) != std::string::npos, "grunnen mangler"); std::string t; for (int e : m.person.ferdighet) t += std::to_string(e) + ' '; for (int e : m.person.trekk) t += std::to_string(e); t = m.navn + s + t; for (auto [a, b2] = alle.equal_range(t); a != b2; ++a) Krev(!(a->second == m.utseende), "to av tusen innflyttere er helt like: " + t); alle.emplace(t, m.utseende); ord.insert(t); }
	Krev(ord.size() >= 990, "for mange har samme navn, bakgrunn og evner, " + std::to_string(ord.size()) + " ulike"); // noen få kan ha det når de ser ulike ut og kommer fra hver sin by
	for (int g = 0; g < int(Hvorfor::Antall); ++g) Krev(Med(Hvorfor(g)).antall > 0 && Med(Hvorfor(g)).gods >= 0 && Med(Hvorfor(g)).gods < nabo::GODS, "det de har med");
}

/** Fire bygder i tre år, med og uten innflyttere fra byene. Hver som kommer, er borte fra byen sin. */
static void Bygder()
{
	long long med = 0, uten = 0, fra = 0, folkMed = 0, folkUten = 0; std::set<std::string> tekster, ulike;
	for (int fro = 1; fro <= 4; ++fro) for (const bool av : {false, true})
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u, 41); Provespiller p; const std::string hvor = "land " + std::to_string(fro);
		for (int t = 0; t < 3 * person::AAR * DOGN; ++t)
		{
			if (av) for (auto& b : g.utland.byer) g.innflyttere.sist[int(&b - g.utland.byer.data())] = g.Dag(); // da får ingen by gi fra seg noen
			const bool morgen = (g.tikk + 1) % DOGN == 0;
			const long long dro = g.utland.dro; p.Tikk(g, 100); g.Tikk();
			for (const auto& h : g.hendelser) if (h.slag == Hendelse::Kom) { ++(av ? uten : med); if (h.tekst.empty()) continue; ++fra; tekster.insert(h.tekst.substr(h.tekst.find(" moved"), h.tekst.find(". Brought") - h.tekst.find(" moved"))); Krev(!av && g.innflyttere.kom.count(h.folk) && h.tekst.rfind(h.navn, 0) == 0 && g.utland.dro > dro, hvor + ": hen er ikke ute av byen"); const Folk* f = g.Finn(h.folk); if (!f) continue; const Kom& q = g.innflyttere.kom.at(h.folk); const std::string b = g.Bakgrunn(*f); // hvor, hva de kan, og hvorfor
				Krev(b.find(q.fra) != std::string::npos && b.find(Setning(q.grunn)) != std::string::npos && f->yrke != person::Fag::Ingen && f->person.ferdighet[int(f->yrke)] > 0, hvor + ": bakgrunnen, " + b); ulike.insert(b); if (ulike.size() < 4) printf("  %s. %s\n", h.tekst.c_str(), b.c_str()); }
			for (int q = 0; q < VARER && morgen; ++q) Krev(Juks::Avvik(g, Vare(q)) == 0, hvor + ": en vare forsvant eller ble doblet");
			if (morgen) for (int q = 0; q < nabo::GODS; ++q) { const auto& v = g.utland; long long n = 0; for (const auto& b : v.byer) n += b.lager[q]; for (const auto& f : v.flokker) n += f.gods[q]; Krev(n == v.laget[q] - v.brukt[q] + v.inn[q] - v.ut[q], hvor + ": varene i byene"); }
			g.hendelser.clear();
			if (morgen) { std::map<std::pair<uint32_t, int>, int> naa; for (const auto& b : g.utland.byer) for (const auto& q : b.folk) Krev(++naa[{q.fro, q.nr}] == 1, hvor + ": en innbygger er doblet"); long long alle = 0; const auto& v = g.utland; for (const auto& b : v.byer) alle += b.Folk(); for (const auto& f : v.flokker) if (f.fra != nabo::VI) { alle += f.folk; for (const auto& q : f.hvem) Krev(++naa[{q.fro, q.nr}] == 1, hvor + ": en innbygger er både hjemme og ute"); } Krev(alle == v.fodt - v.doede + v.kom - v.dro, hvor + ": folketallet"); }
			if (morgen && g.Dag() % 6 == 0) { Bygd k; const std::string s = g.Lagre(); Krev(k.Last(s) && k.Lagre() == s && k.innflyttere == g.innflyttere, hvor + ": lagringen"); if (!g.innflyttere.sist.empty()) { Bygd o = g; o.innflyttere.sist.begin()->second = g.Dag() + 1; Krev(!k.Last(o.Lagre()), hvor + ": en flyttedag i fremtiden ble lest"); } }
		}
		(av ? folkUten : folkMed) += int(g.folk.size());
	}
	printf("  kom %lld med og %lld uten innflyttere fra byene, %lld av dem fra en by. Folk til slutt: %lld og %lld\n", med, uten, fra, folkMed, folkUten); for (const auto& s : tekster) printf("  Ada%s\n", s.c_str());
	Krev(ulike.size() * 4 >= size_t(fra) * 3, "bakgrunnene er for like"); Krev(fra >= 4 && std::llabs(med - uten) * 4 <= uten + 8, "for få fra byene, eller et annet antall enn før");
}

int main()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) Bygd::Deler = k; else Krev(false, "fant ikke folk.txt");
	Reglene(); Tusen(); Bygder(); printf("INNFLYTTER: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
