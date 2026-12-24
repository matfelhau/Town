// Prøver tipsene til nye spillere: at de kommer når de trengs, aldri maser, og at den som bare gjør det tipsene sier, får bygda gjennom de første dagene.
// g++ -std=c++20 -O2 -pthread Tester/veiledning_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/veiledning && /tmp/veiledning
#include "../Source/Gardsspill/Kjerne/Veiledning.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <sstream>
using namespace gard; using namespace gard::veiledning;
static int feil = 0;
static void Krev(bool b, const std::string& s) { if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }
static const char* NAVN[] = {"Velg", "GiJobb", "Kamera", "Bygge", "Bonde", "Byggmester", "TomtVarer", "Vann", "Mat", "Kaal", "Ledig", "Hauger", "FulltLager", "Natt", "Seng", "Sankerhytte", "Bud", "Kart", "Utforsk", "Vinter", "ForKaldt"};
static_assert(sizeof(NAVN) / sizeof(*NAVN) == size_t(TIPSENE));

struct Vist { Tips t; double fra, til; bool haster; std::string tekst; };
struct Spill
{
	Bygd b; Veileder v; double tid = 0; std::vector<Vist> alle;
	explicit Spill(uint32_t fro) { b.NyVerden(fro * 7919u); }
	void Kjor(double sekunder, const std::function<void(Spill&)>& gjor = {})
	{
		for (int n = 0; n < int(sekunder * 10); ++n)
		{
			b.Tikk(); b.hendelser.clear(); v.Folg(b, 0.1); tid += 0.1; const Linje* l = v.Naa();
			if (!l) { if (gjor) gjor(*this); continue; }
			if (alle.empty() || alle.back().t != l->tips || alle.back().til < tid - 0.15) alle.push_back({l->tips, tid, tid, l->haster, l->tekst});
			alle.back().til = tid; Krev(!l->tekst.empty() && l->tekst.size() <= 64, "for lang eller tom tekst: " + l->tekst); Krev(l->folk < 0 || b.Finn(l->folk), "peker på noen som ikke finnes"); Krev(l->ting < 0 || b.ting.count(l->ting), "peker på noe som ikke finnes");
			if (gjor) gjor(*this);
		}
	}
	int Antall(Tips t) const { int n = 0; for (const Vist& q : alle) n += q.t == t; return n; }
	void Skriv(const char* navn) const { printf("  %s:\n", navn); for (const Vist& q : alle) printf("    %5.1f min  %-11s %s%s\n", q.fra / 60, NAVN[int(q.t)], q.tekst.c_str(), q.haster ? "  (haster)" : ""); }
	void Rolig(const std::string& hvem) const
	{
		int sagt[TIPSENE] = {}; double synlig = 0; for (size_t i = 0; i < alle.size(); ++i) { const Vist& q = alle[i]; ++sagt[int(q.t)]; synlig += q.til - q.fra; Krev(q.til - q.fra <= VIS + 1, hvem + ": et tips står for lenge"); if (i && !q.haster) Krev(q.fra - alle[i - 1].til >= PUST - 0.5, hvem + ": tipsene kommer for tett"); }
		for (int t = 0; t < TIPSENE; ++t) Krev(sagt[t] <= IGJEN, hvem + ": " + NAVN[t] + " maser");
		Krev(tid < 15 * 60 || synlig < tid * 0.35, hvem + ": tipsene står på skjermen for mye av tiden");
	}
};

static int Nermest(const Bygd& b, Slag s, const Folk& f) { int best = -1; double d = 1e9; for (const auto& [id, t] : b.ting) if (t.slag == s && b.Kjent(t.x, t.y)) if (const double a = std::hypot(t.x - f.x, t.y - f.y); a < d) { d = a; best = id; } return best; }
static bool Sett(Bygd& b, Slag s) { int x0 = 0, y0 = 0; for (const int id : b.Alle(Slag::Baal)) { x0 = b.ting.at(id).x; y0 = b.ting.at(id).y; } for (int r = 3; r < 16; ++r) for (int y = y0 - r; y <= y0 + r; ++y) for (int x = x0 - r; x <= x0 + r; ++x) if (std::max(std::abs(x - x0), std::abs(y - y0)) == r && b.Kjent(x, y) && b.KanBygge(s, x, y)) return b.Bygg(s, x, y) >= 0; return false; }

/** En som ikke kan noe, og bare gjør det tipset på skjermen sier, noen sekunder etter at det kom. */
static void Lydig(Spill& s)
{
	const Linje* l = s.v.Naa(); if (!l || s.tid - s.alle.back().fra < 5 || s.b.tikk % 20) return;
	Bygd& b = s.b; const Tips t = l->tips; Folk* f = l->folk >= 0 ? b.Finn(l->folk) : nullptr; if (!f) for (Folk& a : b.folk) if (!f && !a.barn && (a.jobb == Jobb::Hogg || a.jobb == Jobb::Ingen)) f = &a;
	const auto til = [&](Slag q) { const int id = f ? Nermest(b, q, *f) : -1; return id >= 0 && b.GiOppgave(f->id, b.ting.at(id).x, b.ting.at(id).y); };
	switch (t)
	{
	case Tips::Velg: s.v.Gjorde(Handling::ValgteFolk); break;
	case Tips::GiJobb: til(Slag::Tre); break;
	case Tips::Kamera: s.v.Gjorde(Handling::FlyttetKamera); break;
	case Tips::Natt: s.v.Gjorde(Handling::ByttetFart); break;
	case Tips::Kart: s.v.Gjorde(Handling::AapnetKart); break;
	case Tips::Bygge: s.v.Gjorde(Handling::AapnetBygg); for (int i = 0; i < 6; ++i) Sett(b, Slag::Aaker); break;
	case Tips::Seng: Sett(b, Slag::Hus); break;
	case Tips::Sankerhytte: Sett(b, Slag::Sankerhytte); break;
	case Tips::Bonde: til(Slag::Aaker); break;
	case Tips::Byggmester: til(Slag::Tomt); break;
	case Tips::TomtVarer: til(l->tekst.find("stone") != std::string::npos ? Slag::Berg : Slag::Tre); break;
	case Tips::Mat: case Tips::Kaal: case Tips::FulltLager: case Tips::ForKaldt: if (f) b.GiJobb(f->id, Jobb::Fiske); break;
	case Tips::Ledig: til(b.Alle(Slag::Tomt).empty() ? Slag::Tre : Slag::Tomt); break;
	case Tips::Hauger: case Tips::Bud: if (f) b.GiJobb(f->id, Jobb::Baer); break;
	case Tips::Utforsk: if (f) b.GiJobb(f->id, Jobb::Utforsk); break;
	default: break;
	}
}

// Rådet før vinteren skal regne med så mange dager som vinteren varer i denne bygda
static void Vinterlengden()
{
	for (int n = 0; n < int(Vanskelighet::Antall); ++n)
	{
		Bygd b; b.Start(24, 16); b.vanskelighet = Vanskelighet(n); const int l = b.NyTing(Slag::Lager, 2, 2, 3, 2); b.NyTing(Slag::Baal, 10, 8); b.NyFolk("Bo", 8, 8); b.NyFolk("Ida", 9, 9);
		b.tikk = (4 * AARSDAGER - b.Vinterdager() - 1) * DOGN + 100; const int mat = b.Vinterdager() * b.MatPerDag(), ved = b.Vinterdager() * b.VedPerNatt(); b.GiVarer(l, KAAL, mat - 1); b.GiVarer(l, VED, ved - 1);
		const auto raad = [&] { Veileder v; for (int i = 0; i < 3000; ++i) { v.Folg(b, 1.0); if (const Linje* q = v.Naa(); q && q->tips == Tips::Vinter) return q->tekst; } return std::string(); };
		const std::string r = raad(); Krev(r == "Winter comes in 1 day. Store 1 more food and 1 more wood", "vinterlengden " + std::to_string(n) + ": feil råd, " + r);
		b.GiVarer(l, KAAL, 1); b.GiVarer(l, VED, 1); Krev(raad().empty(), "vinterlengden " + std::to_string(n) + ": maser når det er nok");
	}
}

static void Matraad()
{
	Bygd b; b.NyVerden(1);
	for (const int id : b.Alle(Slag::Lager)) for (Vare v : {FISK, KAAL, BAER})
	{
		int& n = b.ting.at(id).varer[v]; b.brukt[v] += n; n = 0;
	}
	b.GiVarer(b.Alle(Slag::Lager).front(), KAAL, 5);
	for (auto& f : b.folk) b.GiJobb(f.id, Jobb::Ingen);
	const int a = b.folk.front().id;
	const auto raad = [&](Tips t)
	{
		Veileder v;
		for (int i = 0; i < 3000; ++i) { v.Folg(b, 1.0); if (const Linje* q = v.Naa(); q && q->tips == t) return q->tekst; }
		return std::string();
	};
	Krev(raad(Tips::Mat) == "Only 5 food left. Let someone fish or farm", "mangler vårrådet");
	b.GiJobb(a, Jobb::Dyrk);
	Krev(raad(Tips::Mat).empty() && !raad(Tips::Kaal).empty(), "bonden må få råd om ventetiden på kål om våren");
	b.tikk = (4 * AARSDAGER - b.Vinterdager()) * DOGN;
	Krev(b.Tid() == Aarstid::Vinter, "skulle vært vinter");
	Veileder v; b.GiJobb(a, Jobb::Ingen);
	for (int i = 0; i < 3000 && (!v.Naa() || v.Naa()->tips != Tips::Mat); ++i) v.Folg(b, 1.0);
	for (Jobb j : {Jobb::Ingen, Jobb::Dyrk, Jobb::Sank})
	{
		b.GiJobb(a, j); v.Folg(b, 0.5);
		Krev(v.Naa() && v.Naa()->tips == Tips::Mat && v.Naa()->tekst == "Only 5 food left. Let someone fish", "fem mat om vinteren skal gi råd om fiske");
		Krev(raad(Tips::Kaal).empty(), "kål vokser ikke om vinteren");
	}
	b.GiJobb(a, Jobb::Fiske); v.Folg(b, 0.5);
	Krev(!v.Naa() || v.Naa()->tips != Tips::Mat, "fiskeren skaffer mat også om vinteren");
}


int main()
{
	Vinterlengden(); Matraad();
	// Den som ikke gjør noe: får det første tipset fort, og beskjed om maten når den tar slutt. Folk fisker litt av seg selv, så her blir maten borte
	const auto tom = [](Spill& s) { for (const int id : s.b.Alle(Slag::Lager)) for (Vare v : {FISK, KAAL, BAER}) { int& n = s.b.ting.at(id).varer[v]; s.b.brukt[v] += n; n = 0; } };
	for (uint32_t fro = 1; fro <= 2; ++fro)
	{
		Spill s(fro); s.Kjor(100); tom(s); s.Kjor(fro == 1 ? 25 * 60 - 100 : 6 * 60 - 100, tom); if (fro == 1) s.Skriv("gjør ingenting"); s.Rolig("gjør ingenting"); Krev(!s.alle.empty() && s.alle[0].t == Tips::Velg && s.alle[0].fra > 8 && s.alle[0].fra < 25, "det første tipset kommer feil");
		Krev(fro > 1 || s.Antall(Tips::Mat) == 2, "maten nevnes ikke to ganger"); bool tidlig = false; for (const Vist& q : s.alle) tidlig |= q.t == Tips::Mat && q.fra < 5 * 60; Krev(tidlig, "tipset om mat kommer for sent");
	}
	// Den som bare følger tipsene: ingen sulter de første 30 minuttene, og det er både mat, folk i arbeid og et jorde
	for (uint32_t fro = 1; fro <= 4; ++fro)
	{
		Spill s(fro); int sultne = 0; s.Kjor(30 * 60, [&](Spill& q) { Lydig(q); for (const Folk& f : q.b.folk) sultne += f.sult <= 0; }); if (fro == 1) s.Skriv("følger bare tipsene"); s.Rolig("følger tipsene");
		int ledige = 0; for (const Folk& f : s.b.folk) ledige += !f.barn && f.jobb == Jobb::Ingen; printf("  frø %u: dag %d, %d folk, %d mat, %d ved, %d jorder, %d ledige, %d tips\n", fro, s.b.Dag(), int(s.b.folk.size()), s.b.Mat(), s.b.Antall(VED), int(s.b.Alle(Slag::Aaker).size()), ledige, int(s.alle.size()));
		Krev(sultne == 0, "noen sultet selv om spilleren fulgte tipsene"); Krev(s.b.Mat() >= s.b.MatPerDag(), "for lite mat etter 30 minutter"); Krev(!s.b.Alle(Slag::Aaker).empty(), "ingen jorder"); Krev(ledige <= 1, "for mange uten jobb"); Krev(s.v.Laert(Tips::Velg) && s.v.Laert(Tips::GiJobb), "det første ble ikke lært");
	}
	// Den som kan spillet, ser ingen av de første tipsene
	{
		Spill s(3); for (int h = 0; h < int(Handling::Antall); ++h) s.v.Gjorde(Handling(h)); for (int i = 0; i < 6; ++i) Sett(s.b, Slag::Aaker); const Jobb j[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve}; for (int i = 0; i < 4; ++i) s.b.GiJobb(s.b.folk[size_t(i)].id, j[i]);
		s.Kjor(8 * 60); s.Skriv("kan spillet"); for (Tips t : {Tips::Velg, Tips::GiJobb, Tips::Kamera, Tips::Bygge, Tips::Bonde, Tips::Natt, Tips::Mat, Tips::Ledig}) Krev(s.Antall(t) == 0, std::string(NAVN[int(t)]) + " vises til en som kan det");
	}
	// Av er av, lukket er lukket, pause teller ikke, og bygda er urørt
	{
		Spill s(2), uten(2); s.v.paa = false; s.Kjor(120); Krev(s.alle.empty(), "tips selv om de er av"); s.v.paa = true; s.Kjor(20); Krev(s.v.Naa() && s.v.Naa()->tips == Tips::Velg, "tipsene kom ikke tilbake");
		for (int i = 0; i < 5000; ++i) s.v.Folg(s.b, 0);
		Krev(s.v.Naa() && s.v.Naa()->tips == Tips::Velg, "tipset forsvant i pausen");
		s.v.Lukk(); Krev(!s.v.Naa() && s.v.Laert(Tips::Velg), "lukket, men ikke borte"); s.Kjor(120); Krev(s.Antall(Tips::Velg) == 1, "et lukket tips kom igjen"); uten.v.paa = false; uten.Kjor(260); Krev(s.b.Lagre() == uten.b.Lagre(), "tipsene endret bygda");
		std::stringstream f; s.v.Skriv(f); Veileder ny; Krev(ny.Les(f) && ny.Laert(Tips::Velg) && !ny.Laert(Tips::Vinter), "det lærte ble ikke husket"); std::stringstream g; ny.Skriv(g); Krev(g.str() == f.str(), "lagringen endrer seg");
		for (const char* d : {"", "TIPS1", "TIPS1 1 0 3 0 0", "TIPS2 1 0 0", "TIPS1 1 0 2 9 0", "TIPS1 7 0 0"}) { std::stringstream q(d); Krev(!ny.Les(q) && ny.Laert(Tips::Velg), std::string("ødelagt fil ble godtatt: ") + d); }
		std::stringstream eldre("TIPS1 0 0 1 1"); Krev(ny.Les(eldre) && !ny.paa && ny.Laert(Tips::Velg) && !ny.Laert(Tips::GiJobb), "en eldre fil kan ikke leses"); ny.Glem(); Krev(!ny.paa && !ny.Laert(Tips::Velg), "Glem virker ikke");
	}
	// Ulike ting som er galt
	{
		Spill s(1); Bygd& b = s.b; for (int h = 0; h < int(Handling::Antall); ++h) s.v.Gjorde(Handling(h)); b.GiJobb(b.folk[0].id, Jobb::Fiske); b.GiJobb(b.folk[1].id, Jobb::Hogg); Krev(Sett(b, Slag::Hus), "fant ikke plass til huset"); s.Kjor(100); s.Skriv("et hus uten byggmester");
		Krev(s.Antall(Tips::Byggmester) == 1, "sier ikke at tomten trenger en byggmester"); for (const Vist& q : s.alle) if (q.t == Tips::Byggmester) Krev(!b.Alle(Slag::Tomt).empty(), "ingen tomt");
	}
	// Målet øverst sier det alt: da venter tipset til spilleren ser ut til å stå fast
	{
		double fra[2] = {}; for (int m = 0; m < 2; ++m) { Spill s(1); s.b.maalnr = m ? 2 : 3; s.b.GiJobb(s.b.folk[0].id, Jobb::Hogg); Sett(s.b, Slag::Aaker); s.Kjor(150); for (const Vist& q : s.alle) if (q.t == Tips::Bonde) { fra[m] = q.fra; break; } }
		printf("  jorde uten bonde: tips etter %.0f s, og etter %.0f s når målet alt sier det\n", fra[0], fra[1]);
		Krev(fra[0] > 20 && fra[1] > fra[0] + 30, "tipset gjentar målet for tidlig");
	}
	printf(feil ? "VEILEDNING: %d feil\n" : "VEILEDNING: 0 feil\n", feil); return feil ? 1 : 0;
}
