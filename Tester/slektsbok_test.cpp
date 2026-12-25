// Prøver slektsboken: slekten i flere ledd, at de døde og de som har dratt blir stående, at livshistorien stemmer med det som skjer, og lagring.
// g++ -std=c++20 -O2 -pthread Tester/slektsbok_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/slektsbok && /tmp/slektsbok
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <set>
using namespace gard; using namespace gard::slekt; using person::Minne;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
template <class T> constexpr bool HarGraver = requires(const T& b) { b.graver; };

static void Gift(Bygd& g, int a, int b) { g.Finn(a)->partner = b; g.Finn(b)->partner = a; }
static void Voksen(Bygd& g, int id) { Folk& f = *g.Finn(id); f.barn = false; f.alder = 40; f.figur = "ida"; }
static int Antall(const Blad& a, int slag) { int n = 0; for (const Linje& l : a.liv) n += l.slag == slag; return n; }
static bool Lik(const Bok& a, const Bok& b) { return a.Alle() == b.Alle() && a.Lagre() == b.Lagre(); }

// Fire ledd, der noen faller fra underveis
static void Slekten()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, 7, 0); for (Folk& f : g.folk) f.mor = f.far = -1; Bok b; b.Start(g); while (g.folk.size() < 6) Juks::NyVoksen(g, g.folk.size() % 2, false, 12, 12); b.Folg(g);
	for (Folk& f : g.folk) { f.partner = -1; f.barn = false; f.alder = std::max(f.alder, 40); } const int mor = g.folk[0].id, far = g.folk[1].id, ny = g.folk[2].id, andre = g.folk[3].id; Gift(g, mor, far); b.Folg(g);
	const int en = Juks::NyttBarn(g, mor, 12, 12), to = Juks::NyttBarn(g, mor, 12, 12); Voksen(g, en); Voksen(g, to); Gift(g, en, ny); b.Folg(g); const int barnebarn = Juks::NyttBarn(g, en, 12, 12); b.Folg(g);
	KREV(en >= 0 && to >= 0 && barnebarn >= 0, "slekten: familien ble ikke laget");
	Tre t = b.Slekten(en); KREV((t.foreldre == std::vector<int>{g.Finn(en)->mor, g.Finn(en)->far}) && std::count(t.sosken.begin(), t.sosken.end(), to) == 1 && std::all_of(t.sosken.begin(), t.sosken.end(), [&](int q) { return b.Hva(en, q) == (q == to ? Baand::Sosken : Baand::Halvsosken); }) && t.partnere == std::vector<int>{ny} && t.barn == std::vector<int>{barnebarn} && t.besteforeldre.empty() && t.barnebarn.empty(), "slekten: treet til den i midten");
	t = b.Slekten(barnebarn); KREV(t.foreldre.size() == 2 && t.besteforeldre.size() == 2 && t.sosken.empty(), "slekten: besteforeldrene"); t = b.Slekten(mor); KREV(t.barn.size() == 2 && t.barnebarn == std::vector<int>{barnebarn}, "slekten: barnebarna");
	// den som er borte, blir stående, også når partneren finner en ny og får flere barn
	const Blad foer = *b.Finn(far); const std::string navn = g.Finn(far)->navn; Juks::Reis(g, far); b.Folg(g); KREV(!g.Finn(far) && b.Finn(far) && b.Finn(far)->skjebne == Skjebne::Dro && b.Finn(far)->navn == navn && b.Finn(far)->utseende == foer.utseende, "slekten: den som dro, er glemt"); KREV(Antall(*b.Finn(far), Linje::Dro) == 1 && b.Borte() == std::vector<int>{far}, "slekten: den som dro, mangler i listen");
	Gift(g, mor, andre); b.Folg(g); const int halv = Juks::NyttBarn(g, mor, 12, 12); b.Folg(g); t = b.Slekten(mor); KREV((t.partnere == std::vector<int>{andre, far}), "slekten: partnerne, den siste først"); KREV(t.barn.size() == 3, "slekten: barna til begge partnerne");
	KREV(b.Hva(en, to) == Baand::Sosken && b.Hva(en, halv) == Baand::Halvsosken && b.Hva(en, far) == Baand::Forelder && b.Hva(far, en) == Baand::Barn && b.Hva(barnebarn, far) == Baand::Besteforelder && b.Hva(far, barnebarn) == Baand::Barnebarn && b.Hva(mor, andre) == Baand::Partner && b.Hva(ny, far) == Baand::Ingen && b.Hva(en, en) == Baand::Selv && b.Hva(en, 99999) == Baand::Ingen, "slekten: hva de er for hverandre");
	for (const auto& [i, x] : b.Alle()) for (const auto& [j, y] : b.Alle()) { const Baand p = b.Hva(i, j), q = b.Hva(j, i); KREV((p == Baand::Forelder) == (q == Baand::Barn) && (p == Baand::Besteforelder) == (q == Baand::Barnebarn) && (p == Baand::Sosken) == (q == Baand::Sosken), "slekten: båndet er ikke likt begge veier"); (void)x; (void)y; }
	KREV(b.Slekten(99999).hvem < 0 && b.Slekten(99999).Alene(), "slekten: en som ikke finnes");
	Bok c; KREV(c.Last(b.Lagre(), g) && Lik(b, c), "slekten: ikke lik etter lagring"); const std::string s = b.Lagre();
	Bygd annen; Juks::Lag(annen, Juks::Oppsett::Liten, 8, 0); KREV(!c.Last(s, annen) && c.Finn(annen.folk[0].id)->navn == annen.folk[0].navn, "slekten: boken til en annen bygd skal ikke brukes"); KREV(!c.Last("", g) && c.Finn(mor), "slekten: uten bok begynner den på nytt");
	// ødelagte filer skal aldri henge eller krasje, og boken skal alltid passe til bygda etterpå
	std::mt19937 r(5); for (int k = 0; k < 400; ++k) { std::string u = s; const int hva = k % 3; const size_t hvor = r() % u.size(); if (hva == 0) u.resize(hvor); else if (hva == 1) u[hvor] = char('0' + r() % 10); else u.insert(hvor, " -99999999999 "); c.Last(u, g); for (const Folk& f : g.folk) { KREV(c.Finn(f.id) && c.Finn(f.id)->navn == f.navn, "ødelagt: noen mangler"); c.Slekten(f.id); } c.Folg(g); }
}

// Hele slekten på en gang: alle er med, ingen står oppå hverandre, og foreldrene står over barna
static void Sjekkdynasti(const Bok& b, const std::string& hvor)
{
	std::set<int> stamfedre; for (const auto& [id, a] : b.Alle()) { const int s = b.Stamfar(id); KREV(b.Finn(s) && s == b.Stamfar(id), hvor + ": stamfaren"); if (stamfedre.insert(s).second) KREV(b.Finn(s)->mor < 0 || !b.Finn(b.Finn(s)->mor), hvor + ": stamfaren har foreldre"); KREV(b.Slekta(s).Finn(id) >= 0, hvor + ": en mangler i sin egen slekt"); }
	for (int s : stamfedre)
	{
		const Dynasti d = b.Slekta(s); std::set<int> fodt, etter{s}; for (bool mer = true; mer;) { mer = false; for (const auto& [id, a] : b.Alle()) if ((etter.count(a.mor) || etter.count(a.far)) && etter.insert(id).second) mer = true; }
		std::map<int, std::vector<int>> rader; for (const Dynasti::Plass& p : d.folk) { KREV(p.ledd >= 0 && p.ledd < d.ledd && p.x - Dynasti::KORT / 2 >= d.venstre && p.x + Dynasti::KORT / 2 <= d.hoyre, hvor + ": utenfor kantene"); rader[p.ledd].push_back(p.x); if (p.make < 0) KREV(fodt.insert(p.id).second, hvor + ": født to ganger"); else KREV(d.folk[size_t(p.make)].ledd == p.ledd && d.folk[size_t(p.make)].make < 0, hvor + ": den man er gift med"); }
		KREV(fodt == etter, hvor + ": ikke alle etterkommerne er med"); for (auto& [l, x] : rader) { std::sort(x.begin(), x.end()); for (size_t i = 1; i < x.size(); ++i) KREV(x[i] - x[i - 1] >= Dynasti::PAR, hvor + ": to kort oppå hverandre"); }
		std::map<int, std::pair<int, int>> under; for (const Dynasti::Strek& q : d.barn) { const auto &f = d.folk[size_t(q.fra)], &c = d.folk[size_t(q.til)]; const Blad& a = *b.Finn(c.id); KREV(c.ledd == f.ledd + 1 && (a.mor == f.id || a.far == f.id) && (q.med < 0 || ((a.mor == d.folk[size_t(q.med)].id || a.far == d.folk[size_t(q.med)].id) && d.folk[size_t(q.med)].make == q.fra)), hvor + ": en strek til feil barn"); auto& u = under.try_emplace(q.fra, std::pair(c.x, c.x)).first->second; u = {std::min(u.first, c.x), std::max(u.second, c.x)}; }
		KREV(d.barn.size() + 1 == fodt.size(), hvor + ": en strek for hvert barn"); for (const auto& [f, u] : under) KREV(u.first <= d.folk[size_t(f)].x + Dynasti::PAR && u.second >= d.folk[size_t(f)].x, hvor + ": foreldrene står ikke over barna");
	}
}
static void Dynastier()
{
	std::set<std::string> skjold; size_t storst = 0; int ledd = 0; double verst = 0.0; for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		// en slekt som vokser uten regler: søskenbarn gifter seg, noen gifter seg igjen, og noen drar
		const std::string hvor = "dynasti " + std::to_string(fro); std::mt19937 r(fro); Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, fro, 0); Bok b; b.Start(g); for (Folk& f : g.folk) { f.partner = -1; f.barn = false; f.alder = 40; } b.Folg(g); Sjekkdynasti(b, hvor + " uten barn");
		const int runder = fro < 5 ? 60 : 420; for (int k = 0; k < runder; ++k)
		{
			std::vector<int> ledige, modre; for (Folk& f : g.folk) if (f.partner < 0) ledige.push_back(f.id); if (ledige.size() > 1 && r() % 2) { const int a = ledige[r() % ledige.size()], c = r() % 3 ? Juks::NyVoksen(g, r() % 2, false, 12, 12) : ledige[r() % ledige.size()]; const Folk *x = g.Finn(a), *y = g.Finn(c); if (a != c && x && y && x->mor != c && x->far != c && y->mor != a && y->far != a && (x->mor < 0 || x->mor != y->mor)) Gift(g, a, c); } b.Folg(g);
			for (const Folk& f : g.folk) if (f.partner >= 0) modre.push_back(f.id); if (!modre.empty()) if (const int barn = Juks::NyttBarn(g, modre[r() % modre.size()], 12, 12); barn >= 0) Voksen(g, barn); b.Folg(g); if (r() % 9 == 0 && g.folk.size() > 8) { const int id = g.folk[r() % g.folk.size()].id; if (Folk* p = g.Finn(g.Finn(id)->partner)) p->partner = -1; Juks::Reis(g, id); b.Folg(g); }
		}
		Sjekkdynasti(b, hvor); Bok c; KREV(c.Last(b.Lagre(), g), hvor + ": lagring"); for (const auto& [id, a] : b.Alle()) { const int s = b.Stamfar(id); KREV(c.Stamfar(id) == s && Vaapen(*c.Finn(s)) == Vaapen(*b.Finn(s)), hvor + ": annet skjold etter lasting"); const Skjold v = Vaapen(a); KREV(v.farge[0] != v.farge[1] && v.tegn[0] != v.tegn[1] && v.deling < Skjold::DELINGER, hvor + ": skjoldet"); skjold.insert(std::to_string(v.deling) + std::to_string(v.farge[0]) + std::to_string(v.farge[1]) + std::to_string(v.tegn[0]) + std::to_string(v.tegn[1])); }
		for (const auto& [id, a] : b.Alle()) { const auto t0 = std::chrono::steady_clock::now(); const Dynasti d = b.Slekta(b.Stamfar(id)); verst = std::max(verst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); storst = std::max(storst, d.folk.size()); ledd = std::max(ledd, d.ledd); }
	}
	KREV(skjold.size() > 200 && storst > 150, "dynastier: for like skjold eller for små slekter"); printf("  dynastier: %zu kort i det største, %d ledd, %.2f ms, %zu ulike skjold\n", storst, ledd, verst, skjold.size());
}

// Det man er kjent for, og hva som skjedde med de andre etterpå
static void Ettermaelet()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, 11, 0); Bok b; b.Start(g); while (g.folk.size() < 6) Juks::NyVoksen(g, g.folk.size() % 2, false, 12, 12); b.Folg(g); const int en = g.folk[0].id, to = g.folk[1].id, tre = g.folk[2].id; const std::string navn = g.Finn(en)->navn;
	b.Gjort(en, Linje::Felt, 100000); person::Husk(g.Finn(en)->person, Minne::Talent, g.Dag(), "", 2); person::Husk(g.Finn(en)->person, Minne::Mester, g.Dag(), "", 2); person::Husk(g.Finn(en)->person, Minne::Drepte, g.Dag(), g.Finn(to)->navn); b.Folg(g); const auto har = [&](int id, int slag) { int n = 0; for (const Linje& l : b.Bragder(id)) n += l.slag == slag; return n; };
	KREV(b.Bragder(en)[0].slag == Minne::Mester && har(en, Minne::Talent) == 0, "bragder: mesteren står først, og ikke som talent også"); KREV(har(en, Linje::Felt) <= 1, "bragder: samme telling to ganger"); KREV(Antall(*b.Finn(en), Minne::Drepte) == 1 && har(en, Minne::Drepte) == 0, "bragder: et drap ingen vet om");
	person::Husk(g.Finn(en)->person, Minne::Dom, g.Dag(), g.Finn(to)->navn, 1); b.Folg(g); KREV(har(en, Minne::Drepte) == 1, "bragder: et drap bygda har dømt for"); KREV(b.Bragder(99999).empty() && b.Siden(99999).empty() && b.Siden(en).empty(), "ettermælet: den som lever, har ikke noe");
	Juks::Reis(g, en); person::Husk(g.Finn(to)->person, Minne::Mistet, g.Dag(), navn); person::Husk(g.Finn(tre)->person, Minne::Mistet, g.Dag(), navn); b.Folg(g); const auto s = b.Siden(en); KREV(!s.empty() && s.back().slag == Minne::Mistet && s.back().hvem.size() >= 2, "ettermælet: de som tok farvel");
}

// Et menneskes liv: jobber, hvor lenge de varte, og det minnene sier
static void Livet()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, 3, 0); Bok b; b.Start(g); const int id = g.folk[0].id; const auto gaa = [&](int dager) { const int til = g.Dag() + dager; while (g.Dag() < til) { for (Folk& f : g.folk) { f.sult = tall::METT; f.sultet = 0; } g.Tikk(); b.Folg(g); } }; const auto jobb = [&](Jobb j) { g.GiJobb(id, j); b.Folg(g); };
	const auto jobber = [&] { std::vector<Linje> l; for (const Linje& q : b.Finn(id)->liv) if (q.slag == Linje::Jobb) l.push_back(q); return l; };
	const int kom = Antall(*b.Finn(id), Minne::Kom); jobb(Jobb::Ingen); gaa(1); const size_t for1 = jobber().size(); jobb(Jobb::Dyrk); const int d0 = g.Dag(); gaa(3); KREV(jobber().size() == for1 + 1 && jobber().back().tall == int(Jobb::Dyrk) && jobber().back().dag == d0 && jobber().back().til < 0, "livet: den nye jobben mangler");
	jobb(Jobb::Hogg); jobb(Jobb::Dyrk); gaa(2); KREV(jobber().size() == for1 + 1 && jobber().back().til < 0, "livet: en kort tur innom en annen jobb skal ikke stå der"); jobb(Jobb::Fiske); const int d1 = g.Dag(); gaa(2);
	KREV(jobber().size() == for1 + 2 && jobber()[for1].til == d1 && Tekst(jobber()[for1]) == "Farming for " + std::to_string(d1 - d0) + " days", "livet: hvor lenge jobben varte");
	person::Husk(g.Finn(id)->person, Minne::Venn, g.Dag(), g.folk[1].navn); b.Folg(g); const Linje l = b.Finn(id)->liv.back(); KREV(l.slag == Minne::Venn && l.hvem == g.folk[1].id && Tekst(l) == "Became friends with " + g.folk[1].navn, "livet: vennen"); const size_t n = b.Finn(id)->liv.size(); for (int k = 0; k < 50; ++k) b.Folg(g); KREV(b.Finn(id)->liv.size() == n, "livet: samme minne to ganger");
	// alle jobbene har navn i boken, og hver av dem tåler lagring og lasting. Læreren står utenfor tabellen over jobber
	const std::pair<Jobb, const char*> navn[] = {{Jobb::Hogg, "Took up woodcutting"}, {Jobb::Vakt, "Took up guarding"}, {Jobb::Lege, "Took up healing"}, {Jobb::Laerer, "Took up teaching"}}; for (const auto& [j, t] : navn) { Linje q; q.slag = Linje::Jobb; q.tall = int(j); KREV(Tekst(q) == t, "livet: " + Tekst(q)); }
	{ Bygd h; KREV(h.Last(g.Lagre()), "livet: bygda"); h.GiJobb(id, Jobb::Laerer); Bok q = b; q.Folg(h); Bok m; KREV(h.Finn(id)->jobb == Jobb::Laerer && m.Last(q.Lagre(), h) && m.Lagre() == q.Lagre() && m.Alle().size() == q.Alle().size(), "livet: en bygd med lærer mister boken ved lasting"); }
	// reglene glemmer etter 20 linjer. Boken husker flere, men ikke uten grense, og aldri færre av de viktige
	for (int k = 0; k < 60; ++k) { person::Husk(g.Finn(id)->person, k == 5 ? Minne::Mester : Minne::Uvenn, g.Dag(), k == 5 ? "" : "Navn" + std::to_string(k), 1); b.Folg(g); } KREV(int(b.Finn(id)->liv.size()) == LINJER && int(b.Finn(id)->liv.size()) > person::MINNER, "livet: taket"); KREV(Antall(*b.Finn(id), Minne::Mester) == 1 && Antall(*b.Finn(id), Minne::Kom) == kom, "livet: det viktige ble glemt");
	KREV(std::is_sorted(b.Finn(id)->liv.begin(), b.Finn(id)->liv.end(), [](const Linje& x, const Linje& y) { return x.dag < y.dag; }), "livet: rekkefølgen");
	b.Gjort(id, Linje::Laget, 99); KREV(!Antall(*b.Finn(id), Linje::Laget), "livet: bragden kom for tidlig"); b.Gjort(id, Linje::Laget, 120); b.Gjort(id, Linje::Laget, 130); b.Gjort(id, Linje::Laget, 700); KREV(Antall(*b.Finn(id), Linje::Laget) == 1 && std::any_of(b.Finn(id)->liv.begin(), b.Finn(id)->liv.end(), [](const Linje& q) { return q.slag == Linje::Laget && q.tall == 500; }), "livet: bare den største bragden skal stå");
	for (int s = 0; s < Linje::Slutt; ++s) if (s < Minne::Antall || s >= Linje::Jobb) { Linje q; q.slag = s; q.tall = 1; q.navn = "Bo"; KREV(!Tekst(q).empty(), "livet: slaget " + std::to_string(s) + " mangler tekst"); }
}

// Gravene finnes først når reglene om liv og død er med
template <class T> static void Gravene(const T& g, const Bok& b, int dode, const std::string& hvor)
{
	if constexpr (requires { g.graver; })
	{
		KREV(dode == int(g.graver.size()), hvor + ": de døde"); Bok n; n.Start(g);
		for (const auto& v : g.graver) { const Blad *a = b.Finn(v.hvem.id), *c = n.Finn(v.hvem.id); KREV(a && a->slutt == v.dag && a->av == int(v.av) && Antall(*a, Minne::Dod) == 1, hvor + ": graven"); KREV(c && c->skjebne == Skjebne::Dod && c->slutt == v.dag && c->fodt == a->fodt && Antall(*c, Minne::Dod) == 1, hvor + ": en gammel lagring mangler graven"); }
	}
	else KREV(!dode, hvor + ": døde uten graver");
}

// Hele bygder i flere år: boken stemmer med bygda, endrer den aldri, og er lik når den lagres underveis
static void Bygder(uint32_t fro, int aar)
{
	const std::string hvor = "bygd " + std::to_string(fro); Bygd g, uten; Juks::Lag(g, Juks::Oppsett::Stor, fro, 0); for (size_t i = 0; i < 4; ++i) { g.folk[i].alder = 170; g.folk[i].gammel = true; } uten.Last(g.Lagre()); g.Last(g.Lagre()); gard::stat::Statistikk s; s.Start(g); std::mt19937 r(fro); std::set<int> alle; std::map<int, std::pair<int, int>> opp; size_t storst = 0; const int til = g.Dag() + aar * 4 * AARSDAGER;
	while (g.Dag() < til)
	{
		if (r() % 9000 == 0 && g.folk.size() > 6) { const int id = g.folk[r() % g.folk.size()].id; Juks::Reis(g, id); Juks::Reis(uten, id); } g.Tikk(); uten.Tikk(); s.Folg(g); for (const Folk& f : g.folk) { alle.insert(f.id); opp[f.id] = {f.mor, f.far}; }
		if (g.tikk % 1000) continue;
		KREV(s.bok.Alle().size() == alle.size(), hvor + ": noen er glemt"); for (const auto& [id, a] : s.bok.Alle())
		{
			const Folk* f = g.Finn(id); KREV((f != nullptr) == (a.skjebne == Skjebne::Her), hvor + ": hvem som bor her"); KREV(a.mor == opp[id].first && a.far == opp[id].second && int(a.liv.size()) <= LINJER, hvor + ": foreldrene"); if (f) KREV(a.Alder(g.Dag()) == f->alder && a.barn == f->barn && (f->partner < 0 || a.partnere.back() == f->partner), hvor + ": alderen eller partneren");
			for (const Linje& l : a.liv) KREV(l.dag <= g.Dag() && (l.til < 0 || l.til >= l.dag) && (l.hvem < 0 || (alle.count(l.hvem) && s.bok.Finn(l.hvem)->navn == l.navn)), hvor + ": en linje i livshistorien");
			if (f) for (const Minne& m : f->person.historie) if (m.slag == Minne::Barn || m.slag == Minne::Par) KREV(std::any_of(a.liv.begin(), a.liv.end(), [&](const Linje& l) { return l.slag == int(m.slag) && l.dag == m.dag && l.navn == m.navn && l.hvem >= 0; }), hvor + ": et minne mangler");
		}
		if (g.tikk % 27000 == 0) Sjekkdynasti(s.bok, hvor);
		if (g.tikk % 9000 == 0) { const std::string t = s.Lagre(); storst = std::max(storst, s.bok.Lagre().size()); gard::stat::Statistikk q; KREV(q.Last(t, g) && q.Lagre() == t, hvor + ": lagring"); s = q; }
	}
	KREV(g.Lagre() == uten.Lagre(), hvor + ": boken endret bygda"); int dode = 0, dro = 0; for (const auto& [id, a] : s.bok.Alle()) { dode += a.skjebne == Skjebne::Dod; dro += a.skjebne == Skjebne::Dro; }
	if constexpr (HarGraver<Bygd>) KREV(dode > 0, hvor + ": ingen døde, så gravene ble ikke prøvd");
	Gravene(g, s.bok, dode, hvor);
	printf("  %s: %d folk, %d døde, %d dro, boken er på %zu kB\n", hvor.c_str(), int(s.bok.Alle().size()), dode, dro, storst / 1024);
}

int main()
{
	Slekten(); Dynastier(); Ettermaelet(); Livet(); Bygder(1, 3);
	if (std::getenv("GARD_ALLE_FRO")) Bygder(2, 3);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
