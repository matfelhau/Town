// Avskjeden før folk drar i krig, og mottakelsen når de kommer hjem: hvem som kommer, når følget går, lagringen, og at ingen blir stående igjen.
//   g++ -std=c++20 -O2 -pthread Tester/avskjed_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/avskjed && /tmp/avskjed
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Klang.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>
#include <string>
using namespace gard; using samling::Samling;
using Hva = samling::Slag;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 15) printf("  FEIL: %s\n", s.c_str()); }
static bool Likt(const Bygd& g) { Bygd k; const std::string s = g.Lagre(); return k.Last(s) && k.Lagre() == s && k.avskjeder == g.avskjeder; }
static const Samling* Den(const Bygd& g, Hva s) { for (const Samling& a : g.samlinger.liste) if (a.slag == s) return &a; return nullptr; }

static void Reglene()
{
	avskjed::Tilstand t; t.liste = {{4, 7, false, {1, 5}, {2, 3}}, {9, 6, true, {8}, {}}}; std::stringstream f; avskjed::Skriv(f, t); const std::string alt = f.str(); avskjed::Tilstand n; Krev(avskjed::Les(f, n) && n == t, "lagringen");
	for (const std::string& q : {std::string(), std::string("2 0 "), alt.substr(0, alt.size() / 2), std::string("1 1 0 1 0 0 0 "), std::string("1 1 1 1 2 0 0 "), std::string("1 1 1 1 0 2 5 5 0 "), std::string("1 2 1 1 0 0 0 1 1 0 0 0 ")}) { std::istringstream i(q); avskjed::Tilstand u = t; Krev(!avskjed::Les(i, u) && u == t, "en ødelagt lagring ble lest: " + q); }
	Krev(avskjed::Venter(t) && avskjed::Skal(t, 5) && !avskjed::Skal(t, 8) && !avskjed::Skal(t, 2) && avskjed::Finn(t, 9)->gaatt && !avskjed::Finn(t, 3), "hvem som venter");
	Krev(avskjed::Dogn(0.05, 0.1) == 0.0 && avskjed::Dogn(1.0, 0.1) == 1.0 && avskjed::Dogn(0.55, 0.1) > 0.49 && avskjed::Dogn(0.55, 0.1) < 0.51, "flokken er like langt når dagen er over");
}

struct Dagen { std::set<int> farvel, hjem; klang::Lytter l; double tid = 0; int gikk = -1, marsj = 0, jubel = 0, rolig = 0, andre = 0; bool stille = false; std::string meldt; };
static void Tikk(Bygd& g, Dagen& d, const std::string& hvor)
{
	const int ute = g.Ute(); g.Tikk(); if (g.Ute() > ute) d.gikk = g.tikk % DOGN;
	for (const Folk& f : g.folk) if (const Samling* s = g.Samlingen(f)) { if (s->slag == Hva::Avreise) { d.farvel.insert(f.id); Krev(g.Gjoremaal(f) == std::string("Saying goodbye"), hvor + ": teksten"); } if (s->slag == Hva::Hjemkomst) d.hjem.insert(f.id); }
	const Ting& baal = g.ting.at(g.Alle(Slag::Baal)[0]); std::vector<klang::Lytter::Hendelse> lyd; d.l.Folg(g, baal.x, baal.y, 0.1, d.tid += 0.1, lyd); d.stille |= d.l.Avskjed() > 0.3f;
	for (const auto& e : lyd) { if (e.lyd == klang::Effekt::Avmarsj) { ++d.marsj; Krev(g.tikk % DOGN == d.gikk && e.styrke > 0.6f && e.styrke <= 1, hvor + ": trommen"); } d.jubel += e.lyd == klang::Effekt::Jubel; d.rolig += e.lyd == klang::Effekt::Stillehjem; d.andre += e.lyd == klang::Effekt::Sorgklokke || e.lyd == klang::Effekt::Handel || e.lyd == klang::Effekt::Horn; }
	for (const auto& h : g.hendelser) if (h.slag == Hendelse::Nytt && h.tekst.rfind("People gather at the campfire", 0) == 0) d.meldt += h.tekst + "|"; g.hendelser.clear();
}
static void TilMorgen(Bygd& g, Dagen& d, const std::string& hvor) { do Tikk(g, d, hvor); while (g.tikk % DOGN); }

/** Åtte voksne ved bålet. Partneren og barnet, en venn og en bekjent. */
static Bygd Lag(uint32_t fro, int& a, int& b, int& barn, std::vector<int>& andre)
{
	Bygd g; g.NyVerden(fro * 7919u, 41); g.fare = 0; const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 5; ++i) g.NyFolk("F" + std::to_string(i), x, y); Juks::Mat(g, 20); Juks::Ved(g, 5); Dagen d; TilMorgen(g, d, "før");
	std::vector<int> v; for (const Folk& f : g.folk) if (!f.barn) v.push_back(f.id); a = b = -1; for (const int id : v) { a = id; if ((b = Juks::FinnPartner(g, a)) >= 0) break; } barn = Juks::NyttBarn(g, a, x, y);
	for (const int id : v) if (id != a && id != b) andre.push_back(id);
	for (Folk& f : g.folk) { f.person.kjente.erase(a); if (f.id == andre[0]) { f.person.kjente[a].nivaa = person::Forhold::Venn; f.person.kjente[a].tall = 60; } if (f.id == andre[1]) { f.person.kjente[a].nivaa = person::Forhold::Uvenn; f.person.kjente[a].tall = -60; } }
	return g;
}

static void Ferden(uint32_t fro)
{
	const std::string hvor = "dal " + std::to_string(fro); int a, b, barn; std::vector<int> andre; Bygd g = Lag(fro, a, b, barn, andre); Krev(b >= 0 && barn >= 0 && andre.size() >= 3, hvor + ": folkene"); Krev(!g.utland.byer.empty(), hvor + ": ingen byer"); if (g.utland.byer.empty()) return;
	const size_t alle = g.folk.size(); const int voksne = g.Vi().voksne; const int flokk = Juks::Krigsferd(g, 1, a); Krev(flokk > 0, hvor + ": ingen dro"); const int framme = g.utland.flokker.back().framme;
	Krev(g.folk.size() == alle && !g.Ute() && avskjed::Skal(g.avskjeder, a) && g.Finn(a), hvor + ": de er hjemme til avskjeden er over"); Krev(g.Vi().voksne == voksne - 1, hvor + ": men kan ikke sendes ut på nytt");
	std::vector<int> skal{a, b, barn, andre[0]}; std::sort(skal.begin(), skal.end()); const Samling* s = Den(g, Hva::Avreise); Krev(s && s->kommer == skal && s->hvem == std::vector<int>{a}, hvor + ": familien og vennen skal komme, og ikke uvennen eller de andre");
	const auto stille = [&](const Bygd& q, double dogn) { const auto p = q.Underveis(q.utland.flokker.back(), q.Vi(), dogn), o = q.Underveis(q.utland.flokker.back(), q.Vi(), 0.0); return p.x == o.x && p.y == o.y; }; Krev(stille(g, 0.05) && !stille(g, 0.5), hvor + ": flokken går ikke før avskjeden er over");
	Krev(Likt(g), hvor + ": lagringen om morgenen"); Dagen d, e; Bygd k; bool lastet = false;
	while (g.tikk % DOGN || g.Dag() == 2) { Tikk(g, d, hvor); if (lastet) Tikk(k, e, hvor + ", lastet"); if (!lastet && !d.farvel.empty() && d.gikk < 0) { const std::string l = g.Lagre(); Krev(Likt(g) && k.Last(l), hvor + ": lagringen midt i avskjeden"); lastet = true; } if (g.Dag() > 2) break; }
	Krev(lastet && k.Lagre() == g.Lagre(), hvor + ": går annerledes etter lasting midt i avskjeden"); const int slutt = (samling::Regelen(Hva::Avreise).til * NATT + 99) / 100;
	Krev(d.gikk == slutt, hvor + ": følget gikk på feil tid: " + std::to_string(d.gikk)); Krev(d.farvel.count(a) && d.farvel.size() >= 2, hvor + ": for få tok farvel: " + std::to_string(d.farvel.size())); for (const int id : d.farvel) Krev(std::binary_search(skal.begin(), skal.end(), id), hvor + ": en som ikke bryr seg, kom");
	Krev(d.meldt == "People gather at the campfire to see off " + g.Borte(a)->navn + "|", hvor + ": beskjeden: " + d.meldt); Krev(!g.Finn(a) && g.Ute() == 1 && g.folk.size() == alle - 1 && !avskjed::Venter(g.avskjeder), hvor + ": noen ble stående igjen"); for (const auto& f : g.utland.flokker) if (f.id == flokk) Krev(f.framme == framme && f.folk == 1, hvor + ": krigen ble forsinket");
	Krev(d.marsj == 1 && d.stille && !d.jubel && !d.andre, hvor + ": lyden av avskjeden");
	std::set<int> kom(g.avskjeder.liste[0].kom.begin(), g.avskjeder.liste[0].kom.end()); std::set<int> sa = d.farvel; sa.erase(a); Krev(kom == sa, hvor + ": de som tok farvel, skal huskes"); for (const Folk& f : g.folk) Krev(!g.Samlingen(f), hvor + ": avskjeden varer for lenge");
	// hjem igjen. Vennen er blitt en bekjent, men tok farvel, og kommer likevel
	Folk* venn = g.Finn(andre[0]); venn->person.kjente[a].nivaa = person::Forhold::Bekjent; Krev(Juks::Vend(g, flokk), hvor + ": hjem"); Dagen m; TilMorgen(g, m, hvor); Krev(g.Finn(a) && !g.Ute() && g.avskjeder.Tom(), hvor + ": ingen kom hjem"); s = Den(g, Hva::Hjemkomst);
	Krev(s && std::binary_search(s->kommer.begin(), s->kommer.end(), a) && (!kom.count(andre[0]) || std::binary_search(s->kommer.begin(), s->kommer.end(), andre[0])), hvor + ": de som tok farvel, tar imot"); Dagen h; Krev(Likt(g), hvor + ": lagringen ved hjemkomsten"); TilMorgen(g, h, hvor); Krev(h.jubel == 1 && !h.rolig && !h.marsj && !h.andre && !h.stille, hvor + ": lyden når de kommer hjem"); Krev(h.hjem.size() >= 2 && h.farvel.empty() && h.meldt == "People gather at the campfire to welcome " + g.Finn(a)->navn + " home|", hvor + ": mottakelsen: " + h.meldt + std::to_string(h.hjem.size())); Krev(g.samlinger.liste.empty() || !Den(g, Hva::Hjemkomst), hvor + ": den er over");
}

static void Ellers()
{
	int a, b, barn; std::vector<int> andre; const Bygd start = Lag(1, a, b, barn, andre);
	{ Bygd g = start; for (Folk& f : g.folk) { f.person.kjente.clear(); if (f.partner == a) f.partner = -1; if (f.mor == a) f.mor = -1; if (f.far == a) f.far = -1; if (f.verge == a) f.verge = -1; } g.Finn(a)->partner = -1; Krev(Juks::Krigsferd(g, 1, a) > 0 && g.Ute() == 1 && !Den(g, Hva::Avreise), "den ingen tar farvel med, går med en gang"); Krev(Likt(g), "lagringen"); }
	{ Bygd g = start; Dagen d; while (g.Klokke() < samling::Regelen(Hva::Avreise).fra) Tikk(g, d, "seint"); Krev(Juks::Krigsferd(g, 1, a) > 0 && g.Ute() == 1 && !Den(g, Hva::Avreise), "midt på dagen går de med en gang"); }
	{ // hele følget, og angrep hjemme midt i avskjeden: de går, og ingen er to steder
		Bygd g = start; Krev(Juks::Krigsferd(g, 3, a) > 0 && !g.Ute(), "tre drar"); Krev(Juks::Krigsferd(g, 2) > 0 && g.avskjeder.liste.size() == 2, "to følger samme dag"); std::set<int> hvem; for (const auto& e : g.avskjeder.liste) for (const int id : e.drar) Krev(hvem.insert(id).second, "en person er med i to følger"); Krev(hvem.size() == 5, "alle fem");
		Dagen d; for (int i = 0; i < 5; ++i) Tikk(g, d, "to følger"); Bygd k = g; k.strid.flokk = 99; Juks::Avskjedstikk(k); k.strid.flokk = 0; Krev(k.Ute() == 5 && !avskjed::Venter(k.avskjeder), "blir det kamp, er avskjeden over"); TilMorgen(g, d, "to følger"); Krev(g.Ute() == 5 && !avskjed::Venter(g.avskjeder), "alle gikk"); std::set<int> id; for (const Folk& f : g.folk) id.insert(f.id); for (const int q : g.Reisende()) Krev(id.insert(q).second, "en person er to steder");
	}
	{ Bygd g = start; Krev(Juks::Krigsferd(g, 2, a) > 0, "to drar"); Krev(Juks::Do(g, a, person::Dodsfall::Alder), "døde ikke"); Dagen d; TilMorgen(g, d, "døde"); Krev(g.Ute() == 1 && !g.Finn(a) && !g.Borte(a), "den som døde, går ikke"); for (const auto& f : g.utland.flokker) if (g.ferder.size() && f.id == g.ferder[0].flokk) Krev(f.folk == 1, "flokken teller den døde"); Krev(Likt(g), "lagringen etterpå"); }
	{ Bygd g = start; g.avskjeder.liste.push_back({77, g.Dag(), true, {a}, {}}); Bygd h; Krev(!h.Last(g.Lagre()), "en avskjed uten ferd ble lest"); }
	{ Bygd g = start; Krev(g.Lagre().find("DEL AVSKJED ") == std::string::npos, "lagrer noe den ikke har"); }
}

/** En alliert ber om hjelp, og noen går av seg selv (Bistand.cpp). Det samme følget får avskjed ved bålet, og de som overlever, blir tatt imot. */
static void Allierte()
{
	int gikk = 0, avskjeder = 0, hjemme = 0, rolige = 0, falt = 0;
	for (uint32_t fro = 1; fro <= 14; ++fro)
	{
		const std::string hvor = "hjelp fra bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); nabo::Verden& v = g.utland; int by = -1, mot = -1;
		for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever && v.byer[size_t(i)].Voksne() >= 8 && nabo::Reise(v, nabo::VI, i, g.Vi()) <= 2) for (const int j : v.byer[size_t(i)].naboer) if (by < 0 && v.byer[size_t(j)].lever && v.byer[size_t(j)].Voksne() >= 8) { by = i; mot = j; }
		if (by < 0) continue;
		nabo::Se(v, by, g.Dag()); nabo::Se(v, mot, g.Dag()); bool alliert = false; Dagen d; size_t graver = 0; std::vector<int> drar; int flokk = -1; bool farvel = false;
		for (int dag = 0; dag < 74; ++dag)
		{
			if (flokk < 0) { for (nabo::By& b : v.byer) { b.syk = b.sult = 0; b.tillit = std::max(b.tillit, 60); b.lager[nabo::Mat] = std::max(b.lager[nabo::Mat], 500); } nabo::By& m = v.byer[size_t(mot)]; while (m.Voksne() < v.byer[size_t(by)].Voksne() + 2) m.folk.push_back({m.fro, m.nesteNr++, 20, m.biom}); v.Venn(by, mot) = -60; }
			v.sistTrussel = g.Dag() + 1; if (!alliert) { allianse::Inngaa(g.allianser, v, by, g.Dag()); alliert = true; } Juks::Mat(g, 20); Juks::Ved(g, 5); d = {}; TilMorgen(g, d, hvor);
			if (flokk < 0)
			{
				for (const nabo::Flokk& f : v.flokker) if (f.fra == nabo::VI && f.til == by && f.aerend == nabo::Aerend::Vern && !f.hjem) flokk = f.id; if (flokk < 0) continue; ++gikk;
				const avskjed::En* e = avskjed::Finn(g.avskjeder, flokk); Krev(e && !e->drar.empty(), hvor + ": følget er ikke med i avskjedene"); if (!e) break; drar = e->drar; if (e->gaatt) continue; ++avskjeder; farvel = true; Krev(!g.Ute() && Den(g, Hva::Avreise) && Den(g, Hva::Avreise)->hvem == drar, hvor + ": de skal ta farvel ved bålet"); graver = g.graver.size();
				while (g.Klokke() < 9) Tikk(g, d, hvor); Krev(Likt(g), hvor + ": lagringen midt i avskjeden"); while (avskjed::Venter(g.avskjeder)) Tikk(g, d, hvor); Krev(!d.farvel.empty() && g.Ute() == int(drar.size()) && g.Reisende().size() == drar.size(), hvor + ": alle gikk"); for (const int id : drar) Krev(g.Borte(id) && !g.Finn(id), hvor + ": en ble stående igjen");
			}
			else if (!g.Ute())
			{
				std::vector<int> levende; for (const int id : drar) if (g.Finn(id)) levende.push_back(id); falt += int(drar.size() - levende.size()); Krev(g.graver.size() >= graver + drar.size() - levende.size(), hvor + ": de falne har ingen grav"); const Samling* s = Den(g, Hva::Hjemkomst); Krev(s ? s->hvem == levende : levende.empty() || !farvel /* de har ingen her, og ingen tok farvel heller */, hvor + ": de som lever, og bare de, blir tatt imot");
				Krev(g.avskjeder.Tom() && Likt(g), hvor + ": alt er ryddet når de er hjemme"); hjemme += s != nullptr;
				if (s) { const bool noen = levende.size() < drar.size(); Dagen h; TilMorgen(g, h, hvor); Krev(h.jubel == !noen && h.rolig == noen, hvor + (noen ? ": ingen jubler når noen har falt" : ": de jubler når alle kom hjem")); rolige += noen; } break;
			}
		}
	}
	printf("  %d ganger gikk noen for å hjelpe en alliert, %d avskjeder, %d mottakelser, %d av dem uten jubel, %d falt\n", gikk, avskjeder, hjemme, rolige, falt); Krev(gikk >= 4 && avskjeder >= 3 && hjemme >= 3 && rolige >= 1, "for få gikk for å hjelpe");
}

int main()
{
	Reglene(); for (uint32_t fro = 1; fro <= 8; ++fro) Ferden(fro); Ellers(); Allierte();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
