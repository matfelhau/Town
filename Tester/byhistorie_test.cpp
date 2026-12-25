// Prøver krøniken om bygda: at det som står der, stemmer med det som har hendt, at skjulte drap ikke røpes, at ingenting lagres eller endres, og at den er lik etter lasting.
// g++ -std=c++20 -O2 -pthread Tester/byhistorie_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/byhistorie && /tmp/byhistorie
#include "../Source/Gardsspill/Kjerne/Byhistorie.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
using namespace gard; using namespace gard::byhistorie; using person::Dodsfall; using stat::Statistikk;
using BySlag = byhistorie::Slag; using TingSlag = gard::Slag;
static long long sjekker = 0; static int feil = 0; static const bool SKRIV = std::getenv("SKRIV") != nullptr;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static const byhistorie::Hendelse* Finn(const Historie& h, const std::string& ord) { for (const byhistorie::Aar& a : h.aar) for (const byhistorie::Hendelse& q : a.hendt) if (q.tekst.find(ord) != std::string::npos) return &q; return nullptr; }
static bool Lik(const Historie& a, const Historie& b) { return a.trinn == b.trinn && a.neste == b.neste && a.morgener == b.morgener && a.dager == b.dager && a.aar == b.aar && a.kjent == b.kjent && a.familier == b.familier && a.vaapen == b.vaapen; }
static void Vis(const Historie& h) { if (!SKRIV) return; static const char* const T[] = {"Spring", "Summer", "Autumn", "Winter"}; for (const byhistorie::Aar& a : h.aar) { printf("Year %d  %s\n", a.aar, a.tittel.c_str()); for (const byhistorie::Hendelse& q : a.hendt) printf("   %-7s %s (%zu)\n", T[q.tid], q.tekst.c_str(), q.hvem.size()); } for (const byhistorie::Kjent& k : h.kjent) printf("* %s\n", k.tekst.c_str()); for (const byhistorie::Familie& f : h.familier) printf("- %s's family, %zu\n", f.navn.c_str(), f.her.size()); }

// Det som alltid skal gjelde
static void Hel(const Bygd& b, const Statistikk& s, const Historie& h, const std::string& hvor)
{
	KREV(int(h.aar.size()) == b.Aar() && h.dager == b.Dag(), hvor + ": ett kapittel for hvert år"); KREV(h.kjent.size() <= size_t(KJENT), hvor + ": for mye å være kjent for"); std::string forrige;
	for (size_t i = 0; i < h.aar.size(); ++i)
	{
		const byhistorie::Aar& a = h.aar[i]; KREV(a.aar == int(i) + 1 && !a.tittel.empty(), hvor + ": året mangler overskrift"); KREV(a.hendt.size() <= size_t(LINJER_I_AARET), hvor + ": for mange linjer"); if (a.tittel != "A quiet year" && a.tittel != "Another year") KREV(a.tittel != forrige, hvor + ": samme overskrift to år på rad"); forrige = a.tittel; int tid = 0;
		for (const byhistorie::Hendelse& q : a.hendt)
		{
			KREV(q.tid >= tid && q.tid < 4, hvor + ": årstidene står ikke i rekkefølge"); tid = q.tid; KREV(q.dag <= b.Dag() && std::max(1, b.Aar(q.dag)) == a.aar, hvor + ": feil år: " + q.tekst); KREV(!q.tekst.empty() && std::all_of(q.tekst.begin(), q.tekst.end(), [](char c) { return c >= 32 && c < 127; }) && q.tekst.find("  ") == std::string::npos, hvor + ": rar tekst: " + q.tekst);
			std::set<int> sett; for (int id : q.hvem) KREV(s.bok.Finn(id) && sett.insert(id).second, hvor + ": en ukjent eller to like i: " + q.tekst); if (!q.hvem.empty() && q.slag != BySlag::Grunnlagt) KREV(q.tekst.find(s.bok.Finn(q.hvem[0])->navn) != std::string::npos, hvor + ": navnet mangler: " + q.tekst);
		}
	}
	std::set<int> sett; size_t sist = 1u << 30; for (const byhistorie::Familie& f : h.familier) { KREV(f.her.size() > 1 && f.her.size() <= sist && s.bok.Finn(f.stamfar), hvor + ": slektene"); sist = f.her.size(); for (int id : f.her) KREV(sett.insert(id).second && s.bok.Finn(id)->skjebne == slekt::Skjebne::Her, hvor + ": en person i to slekter, eller en som er borte"); }
	// alle som er drept, og som bygda vet om, står der. Ingen andre er nevnt som drept
	int drept = 0, nevnt = 0; for (const auto& [id, a] : s.bok.Alle()) drept += a.skjebne == slekt::Skjebne::Dod && a.av == int(Dodsfall::Drap); for (const byhistorie::Aar& a : h.aar) for (const byhistorie::Hendelse& q : a.hendt) nevnt += q.slag == BySlag::Drept; KREV(nevnt <= drept && (drept > LINJER_I_AARET || nevnt == drept), hvor + ": drapene");
	// veien til neste trinn: tallene er de samme som reglene bruker
	{ const bytrinn::By m = bytrinn::Neste(b.bytrinnet.trinn, b.TilTrinn()); int mangler = 0; for (const byhistorie::Krav& k : h.neste) { KREV(k.av > 0 && k.har >= 0 && k.har <= k.av, hvor + ": et krav er feil"); mangler += k.av - k.har; } KREV(h.trinn == int(b.bytrinnet.trinn) && mangler == m.folk + m.senger + m.hus + m.matdager, hvor + ": det som mangler til neste trinn"); KREV(h.neste.empty() == (h.trinn + 1 == int(bytrinn::Trinn::Antall)) && (h.morgener > 0) == (!mangler && !h.neste.empty()) && h.morgener <= bytrinn::DAGER, hvor + ": morgenene som er igjen"); }
	KREV(Lik(h, Lag(b, s)), hvor + ": ikke lik når den lages en gang til");
}

static void Hendt()
{
	Bygd b; b.NyVerden(7, Bygd::STOR); Statistikk s; s.Start(b); Historie h = Lag(b, s); Hel(b, s, h, "den første dagen");
	KREV(h.aar.size() == 1 && h.aar[0].tittel == "A new beginning" && h.aar[0].hendt.size() == 1 && h.aar[0].hendt[0].tekst == "Four strangers woke in the forest" && h.aar[0].hendt[0].hvem.size() == 4, "begynnelsen"); KREV(h.kjent.size() == 1 && h.kjent[0].tekst == "Founded by four strangers" && h.familier.empty() && h.vaapen.topp, "det bygda er kjent for den første dagen");
	const auto Folg = [&] { for (int i = 0; i < stat::STEG; ++i) { b.Tikk(); b.hendelser.clear(); s.Folg(b); } h = Lag(b, s); }; const int x = b.folk[0].x, y = b.folk[0].y;
	for (int i = 0; i < 2 * DOGN; ++i) { b.Tikk(); b.hendelser.clear(); s.Folg(b); } // de som er her den første dagen, grunnla bygda
	std::vector<int> nye; for (int i = 0; i < 10; ++i) { nye.push_back(Juks::NyVoksen(b, i % 2, false, x, y)); Folg(); } const auto Navn = [&](int id) { return s.bok.Finn(id)->navn; };
	const byhistorie::Hendelse* q = Finn(h, "moved in"); KREV(q && q->hvem.size() == 10 && q->tekst == Navn(nye[0]) + ", " + Navn(nye[1]) + ", " + Navn(nye[2]) + " and 7 others moved in", "de som flyttet inn sammen: " + (q ? q->tekst : ""));
	const int barn = Juks::NyttBarn(b, nye[0], x, y); Folg(); q = Finn(h, "born"); KREV(q && q->tekst == Navn(barn) + " was born" && q->hvem == std::vector<int>{barn}, "ett barn"); const int to = Juks::NyttBarn(b, nye[1], x, y); Folg(); q = Finn(h, "born"); KREV(q && q->tekst == Navn(barn) + " and " + Navn(to) + " were born", "to barn på en linje"); KREV(h.familier.size() >= 2, "de med barn er en slekt");
	KREV(Juks::Do(b, nye[2], Dodsfall::Alder) && Juks::Do(b, nye[3], Dodsfall::Alder) && Juks::Do(b, nye[4], Dodsfall::Sult), "de dør"); Folg(); q = Finn(h, "old age"); KREV(q && q->hvem.size() == 2 && q->tekst.ends_with(" and " + Navn(q->hvem[1]) + " died of old age"), "to døde av alder: " + (q ? q->tekst : "")); q = Finn(h, "hunger"); KREV(q && q->tekst == Navn(nye[4]) + " died of hunger", "en døde av sult"); KREV(h.aar.back().tittel == "The year of hunger", h.aar.back().tittel);
	if (Juks::KanDra(b, nye[5]) && Juks::Reis(b, nye[5])) { Folg(); q = Finn(h, "moved away"); KREV(q && q->tekst == Navn(nye[5]) + " moved away", "en som dro"); } Hel(b, s, h, "etter dødsfallene"); Vis(h);
	const std::string foer = b.Lagre(), tall = s.Lagre(); h = Lag(b, s); KREV(b.Lagre() == foer && s.Lagre() == tall, "å se på krøniken endrer noe"); Bygd c; Statistikk t; KREV(c.Last(foer) && t.Last(tall, c) && Lik(Lag(c, t), h), "krøniken er ikke lik etter lasting");
}

static void Trinnene()
{
	Bygd b; b.NyVerden(7, Bygd::STOR); Statistikk s; s.Start(b); Historie h = Lag(b, s); KREV(h.trinn == 0 && h.neste.size() == 4 && h.neste[0].har == 4 && h.neste[0].av == 12 && h.neste[1].har == 0 && !h.morgener, "en ny bygd er en leir med fire folk og ingen senger");
	for (int t = 1; t < int(bytrinn::Trinn::Antall); ++t) { b.bytrinnet.trinn = bytrinn::Trinn(t); h = Lag(b, s); Hel(b, s, h, "trinn " + std::to_string(t)); } KREV(h.neste.empty(), "en storby har ikke noe neste trinn");
}

static void Drapene()
{
	for (int k = 0; k < 3; ++k)
	{
		Bygd b; Juks::Lag(b, Juks::Oppsett::Liten, 11, 0); while (b.folk.size() < 14) Juks::NyVoksen(b, b.folk.size() % 2, false, b.folk[0].x, b.folk[0].y); Statistikk s; s.Start(b); const auto d = k == 0 ? Juks::Drap::Kjent : k == 1 ? Juks::Drap::Skjult : Juks::Drap::Ukjent; const int en = b.folk[12].id, offer = b.folk[13].id; const std::string navn = b.folk[13].navn;
		if (!Juks::Drep(b, en, offer, d)) { KREV(k != 1, "drapet lot seg ikke lage"); continue; } s.Folg(b); Historie h = Lag(b, s); Hel(b, s, h, "drap " + std::to_string(k)); Vis(h);
		if (d == Juks::Drap::Skjult) { KREV(!Finn(h, "murder") && Finn(h, navn + " went missing") && std::none_of(h.kjent.begin(), h.kjent.end(), [](const byhistorie::Kjent& q) { return q.slag == BySlag::Drept; }), "et skjult drap er røpet"); }
		else { KREV(Finn(h, navn + " was murdered") && h.aar.back().tittel == "The murder of " + navn, "drapet mangler"); KREV(std::any_of(h.kjent.begin(), h.kjent.end(), [&](const byhistorie::Kjent& q) { return q.tekst == "The murder of " + navn; }), "bygda er kjent for drapet"); for (const byhistorie::Aar& a : h.aar) for (const byhistorie::Hendelse& q : a.hendt) KREV(q.slag == BySlag::Dom || q.tekst.find("illed") == std::string::npos, "morderen er røpet"); }
	}
}

// Hele bygder i mange år, og hvor lang tid det tar når det er mange
static void Aarene()
{
	std::set<int> slag; std::set<std::string> titler; size_t flest = 0; double verst = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd b; if (fro % 2 == 0) b.vanskelighet = Vanskelighet::Hard; b.NyVerden(fro, 41); Statistikk s; s.Start(b); Historie h; std::vector<Aar> foer;
		for (int t = 0; t < 6 * 12 * DOGN; ++t)
		{
			if (t % (2 * DOGN) == 0) { for (Vare v : {KAAL, FISK, VED}) Juks::Gi(b, v, 150); for (size_t i = 0; i < b.folk.size(); ++i) if (!b.folk[i].barn) { const Jobb J[] = {Jobb::Fiske, Jobb::Hogg, Jobb::Utforsk, Jobb::Fiske, Jobb::Vakt}; b.GiJobb(b.folk[i].id, J[i % 5]); } }
			if (t == 5 * DOGN) for (int k = 0, lagd = 0; k < 900 && lagd < 6; ++k) { const int x = b.folk[0].x - 15 + k % 30, y = b.folk[0].y - 15 + k / 30; lagd += Juks::KanSette(b, TingSlag::Hus, x, y) && Juks::Sett(b, TingSlag::Hus, x, y) >= 0; }
			b.Tikk(); b.hendelser.clear(); s.Folg(b); if (t % (3 * DOGN) == DOGN) { h = Lag(b, s); Hel(b, s, h, hvor); for (const byhistorie::Aar& a : h.aar) for (const byhistorie::Hendelse& q : a.hendt) slag.insert(int(q.slag)); if (b.folk.empty()) break; }
		}
		Vis(h); for (const byhistorie::Aar& a : h.aar) titler.insert(a.tittel);
		Bygd c; Statistikk t; KREV(c.Last(b.Lagre()) && t.Last(s.Lagre(), c) && Lik(Lag(c, t), Lag(b, s)), hvor + ": ikke lik etter lasting"); for (int i = 0; i < 190; ++i) { if (i % 3 && !b.folk.empty()) Juks::NyttBarn(b, b.folk[size_t(i) % b.folk.size()].id, b.folk[0].x, b.folk[0].y); else Juks::NyVoksen(b, i % 2, false, b.folk[0].x, b.folk[0].y); } s.Folg(b);
		const auto fra = std::chrono::steady_clock::now(); h = Lag(b, s); verst = std::max(verst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - fra).count()); Hel(b, s, h, hvor + " med mange"); flest = std::max(flest, b.folk.size());
	}
	KREV(slag.size() >= 6, "for få slags hendelser i seks bygder: " + std::to_string(slag.size())); KREV(titler.size() >= 4, "for få overskrifter"); KREV(verst < 100, "krøniken tar for lang tid"); printf("%zu slags hendelser, %zu overskrifter, %.1f ms med %zu folk\n", slag.size(), titler.size(), verst, flest);
}

int main() { Hendt(); Trinnene(); Drapene(); Aarene(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
