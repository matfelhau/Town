// Prøver at snakkeboblene sier det som er sant. g++ -std=c++20 -O2 -pthread Tester/replikk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/replikk && /tmp/replikk
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Replikk.h"
#include <cstdio>
using namespace gard; using replikk::Emne; using replikk::Ord;

static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil <= 20) printf("FEIL: %s\n", hva.c_str()); }
static bool Har(const Bygd& g, const Folk& f, const Folk& m, Emne e) { for (const auto& s : replikk::Saker(g, f, m)) if (s.emne == e) return true; return false; }
static bool Ny(const Folk& f, person::Minne::Slag s, int dag, int dager) { for (const auto& h : f.person.historie) if (h.slag == s && dag - h.dag < dager) return true; return false; }

// To som står og prater, mette og fornøyde
static void Prater(Folk& a, Folk& b)
{
	for (Folk* f : {&a, &b}) { f->plan = {}; f->bane.clear(); f->steg = 0; f->fritid = Fritid::Prat; f->sult = tall::METT; f->frost = f->kulde = 0; for (int& n : f->behov.tall) n = behov::FULLT; f->utfall = {}; }
	a.med = b.id; b.med = a.id; b.x = b.tx = a.x + 1; b.y = b.ty = a.y;
}

static void Tekstene()
{
	std::set<std::pair<int, bool>> uten, med; for (const auto& l : replikk::Alle())
	{
		const std::string t = l.tekst; const bool navn = t.find('@') != std::string::npos; Krev(!t.empty() && int(t.size()) <= replikk::LENGDE, "for lang eller tom: " + t); med.insert({int(l.emne), l.svar}); if (!navn) uten.insert({int(l.emne), l.svar});
	}
	for (int e = 0; e < int(Emne::Antall); ++e) if (e != int(Emne::Rival)) /* handler alltid om noen */ Krev(uten.count({e, false}) != 0, "mangler en linje uten navn i emne " + std::to_string(e));
	for (int e = 0; e < int(Emne::Antall); ++e) if (e < int(Emne::KrangelSulten) || (e > int(Emne::KrangelKald) && e != int(Emne::Smaaprat))) Krev(uten.count({e, true}) != 0, "mangler et svar uten navn i emne " + std::to_string(e));
}

static void Hendelsene()
{
	Bygd g; g.NyDal(3); Folk &a = g.folk[0], &b = g.folk[1]; replikk::Taler t; int tur = 0;
	const auto begge = [&](int n) { std::vector<Ord> l; for (int i = 0; i < n; ++i, ++tur) if (const Ord* o = t.Si(g, tur % 2 ? b : a, tur)) l.push_back(*o); return l; };
	const std::pair<int, Emne> UTFALL[] = {{Hendelse::Krangel, Emne::Krangel}, {Hendelse::Uvenner, Emne::Uvenner}, {Hendelse::Forsonet, Emne::Forsonet}, {Hendelse::Venner, Emne::Venner}, {Hendelse::Par, Emne::Par}};
	for (const auto& [slag, emne] : UTFALL) for (int n = 0; n < 40; ++n)
	{
		Prater(a, b); a.utfall = {slag, b.id, g.tikk}; b.utfall = {slag, a.id, g.tikk}; t.Nullstill(); tur += n % 3; const auto l = begge(2);
		Krev(l.size() == 2 && l[0].emne == emne && !l[0].svar && l[1].emne == emne && l[1].svar, "samtalen endte med noe annet enn det som ble sagt");
		a.fritid = b.fritid = Fritid::Rusle; Krev(begge(1).size() == 1, "de som går fra hverandre etter en krangel, blir stille med en gang");
		a.utfall.tikk = b.utfall.tikk = g.tikk - replikk::UTFALL_TIKK - 1; Krev(begge(2).empty(), "gammel krangel høres ennå");
	}
	// en sulten krangel sier hvorfor
	Prater(a, b); a.sult = tall::SULT_SPISER - 1; a.utfall = {Hendelse::Krangel, b.id, g.tikk}; Krev(replikk::Saker(g, a, b)[0].emne == Emne::KrangelSulten, "krangelen sier ikke at det var sulten");
	// teksten står stille til turen er over
	Prater(a, b); t.Nullstill(); const std::string foer = t.Si(g, a, 50)->tekst; a.sult = 0; Krev(t.Si(g, a, 50)->tekst == foer, "teksten skifter midt i en tur"); Krev(t.Si(g, a, 52)->emne == Emne::Sulter, "den som sulter, sier det ikke"); Krev(t.Si(g, b, 53)->svar, "ingen svarer den som sulter");
	// uten mat er ikke rådet å gå og spise
	for (auto& [id, x] : g.ting) for (Vare v : {KAAL, FISK, BAER}) x.varer[v] = 0;
	for (int n = 60; n < 160; n += 2) { t.Nullstill(); t.Si(g, a, n); const Ord* s = t.Si(g, b, n + 1); Krev(s && s->svar && s->tekst.find("Go and eat") == std::string::npos, "ber noen spise når det ikke finnes mat"); }
	a.plan.gjor = Gjor::Sov; Krev(!t.Si(g, a, 200) && !t.Si(g, b, 201), "noen snakker i søvne");
}

static void Forhold()
{
	Bygd g; g.NyDal(5); Folk &a = g.folk[0], &b = g.folk[1]; Prater(a, b); a.kjent.clear(); b.kjent.clear();
	for (auto [f, m] : {std::pair{&a, &b}, std::pair{&b, &a}}) { person::Bekjent k; k.tall = 60; k.nivaa = person::Forhold::Venn; k.navn = m->navn; f->person.kjente[m->id] = k; f->partner = -1; }
	Krev(Har(g, a, b, Emne::Flort), "to som liker hverandre, flørter ikke");
	b.barn = true; Krev(!Har(g, a, b, Emne::Flort) && !Har(g, b, a, Emne::Flort), "flørter med et barn"); b.barn = false;
	b.mor = a.id; Krev(!Har(g, a, b, Emne::Flort) && !Har(g, b, a, Emne::Flort), "flørter i familien"); b.mor = -1;
	b.partner = 99; Krev(!Har(g, a, b, Emne::Flort), "flørter med en som har noen"); b.partner = -1;
	a.partner = b.id; b.partner = a.id; Krev(Har(g, a, b, Emne::Kjaereste) && !Har(g, a, b, Emne::Flort), "paret sier ikke at de er glade i hverandre");
	a.person.tap = 24; a.person.tapDag = g.Dag(); a.person.tapNavn = "Tor"; a.person.tapDod = true; Krev(Har(g, a, b, Emne::Sorg) && !Har(g, b, a, Emne::Sorg), "sorgen er borte, eller hos feil person");
	Krev(!Har(g, a, b, Emne::Drap), "snakker om et drap som ikke har hendt"); person::Husk(a.person, person::Minne::Dode, g.Dag(), "Tor", int(person::Dodsfall::Drap)); Krev(Har(g, a, b, Emne::Drap), "ingen snakker om drapet");
}

// Hele bygder i flere år: alt som sies, må stemme med bygda i det øyeblikket
static void Bygdene()
{
	std::map<int, int> hvor; std::set<std::string> ulike; int sagt = 0, svar = 0; std::string forst;
	for (int runde = 0; runde < 7; ++runde)
	{
		const int fro = runde == 6 ? 1 : runde + 1; Bygd g, stum; g.NyDal(uint32_t(fro)); stum.NyDal(uint32_t(fro)); replikk::Taler t; std::string alt; std::map<int, std::string> foer;
		for (int i = 0; i < 14 * DOGN; ++i)
		{
			// de første dagene får folk jobber, og siden går det som det går, så det blir både sult, kulde og nød
			if (i % DOGN == 100 && i / DOGN < 6 + fro) for (Bygd* x : {&g, &stum}) { int n = 0; for (Folk& f : x->folk) if (!f.barn) x->GiJobb(f.id, n++ % 3 ? Jobb::Hogg : Jobb::Fiske); }
			g.Tikk(); stum.Tikk(); g.hendelser.clear(); stum.hendelser.clear(); if (i % 24) continue; const int tur = i / 24;
			for (const Folk& f : g.folk)
			{
				const Folk* m = replikk::Snakker(g, f); if (!m || (tur + (f.id < m->id ? 1 : 0)) % 2) continue;
				const Ord* o = t.Si(g, f, tur); Krev(o != nullptr, "den som snakker, sier ingenting"); if (!o) continue;
				int tegn = 0; for (const char c : o->tekst) tegn += (c & 0xC0) != 0x80; Krev(tegn > 0 && tegn <= replikk::LENGDE && o->tekst.find('@') == std::string::npos, "passer ikke i boblen: " + o->tekst);
				++sagt; svar += o->svar; ++hvor[int(o->emne)]; ulike.insert(o->tekst); alt += o->tekst + "\n"; if (o->svar) continue;
				Krev(foer[f.id] != o->tekst || (o->emne >= Emne::StaarFast && o->emne <= Emne::VilHa) || o->emne == Emne::Rival || o->emne == Emne::Smaaprat || o->vekt >= replikk::VIKTIG, "sier det samme to ganger på rad: " + o->tekst); foer[f.id] = o->tekst;
				switch (o->emne)
				{
				case Emne::Sulter: Krev(f.sult < tall::SULT_SVAK, "sulter ikke"); break;
				case Emne::Sulten: Krev(f.sult < tall::SULT_SPISER, "er ikke sulten"); break;
				case Emne::Fryser: Krev(f.kald(), "fryser ikke"); break;
				case Emne::Trett: Krev(behov::Verdi(f.behov, behov::Slag::Sovn, 0) <= behov::LAVT + 1, "er ikke trøtt"); break;
				case Emne::TomtMat: Krev(!g.Mat(), "det finnes mat"); break;
				case Emne::TomtVed: Krev(!g.Antall(VED) && g.Tid() == Aarstid::Vinter, "det finnes ved"); break;
				case Emne::Vaar: Krev(g.Tid() == Aarstid::Vaar && g.Tid(g.Dag() - 1) == Aarstid::Vinter, "det er ikke vår"); break;
				case Emne::VinterKlar: case Emne::VinterMat: case Emne::VinterVed: Krev(g.DagerTilVinter() > 0 && g.DagerTilVinter() <= 2, "vinteren er langt unna"); break;
				case Emne::Nykommer: Krev(Ny(*m, person::Minne::Kom, g.Dag(), replikk::NYTT), "den andre er ikke ny"); break;
				case Emne::Baby: Krev(Ny(f, person::Minne::Barn, g.Dag(), replikk::NYTT), "har ikke fått barn"); break;
				case Emne::Kjaereste: Krev(f.partner == m->id, "er ikke et par"); break;
				case Emne::Flort: Krev(!f.barn && !m->barn && f.partner < 0 && m->partner < 0 && !g.Familie(f, *m), "flørter med feil person"); break;
				case Emne::Sorg: case Emne::Savn: Krev(person::Sorger(f.person, g.Dag()), "savner ingen"); break;
				case Emne::Venn: Krev(person::Til(f.person, m->id) >= person::Forhold::Venn, "er ikke venner"); break;
				case Emne::Uvenn: Krev(person::Til(f.person, m->id) <= person::Forhold::Uvenn, "er ikke uvenner"); break;
				case Emne::LikerJobb: Krev(f.jobb != Jobb::Ingen, "liker en jobb hen ikke har"); break;
				default: break;
				}
			}
		}
		Krev(g.Lagre() == stum.Lagre(), "snakkeboblene endrer bygda"); if (runde == 0) forst = alt; if (runde == 6) Krev(alt == forst, "samme bygd sier ikke det samme hver gang");
	}
	printf("%d replikker, %d svar, %d ulike. Per emne:", sagt, svar, int(ulike.size())); for (const auto& [e, n] : hvor) printf(" %d:%d", e, n); printf("\n");
	Krev(sagt > 500 && svar > sagt / 5, "for få replikker eller svar"); Krev(hvor[int(Emne::Smaaprat)] < sagt / 3, "for mye småprat"); Krev(ulike.size() > 100, "for få ulike replikker");
}

int main() { Tekstene(); Hendelsene(); Forhold(); Bygdene(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
