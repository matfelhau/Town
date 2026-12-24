// Brygga i bygda: stedet, byggingen, fiskerne, opprivningen, handelsbåten og lagringen. Se Brygge.cpp. Båtens egne regler prøves i handelsbaat_test
#include "../Source/Gardsspill/Kjerne/Juks.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace gard;
static void Krev(bool ok, const std::string& hva) { if (!ok) { std::printf("FEIL: %s\n", hva.c_str()); std::exit(1); } }

static void Regnskap(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) { long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) n += f.vare == v ? f.antall : 0; Krev(n == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke"); }
}
// Byene og båten til sammen: det som er i lagrene, hos flokkene og om bord
static long long Ute(const Bygd& g, int v) { long long n = g.utland.inn[v] - g.utland.ut[v] - g.utland.brukt[v] + g.utland.laget[v]; for (const auto& b : g.utland.byer) n -= b.lager[v]; for (const auto& f : g.utland.flokker) n -= f.gods[v]; return n; }

// Land over y 20 og en vik under. Bål og lager står nord for stranda
static Bygd Vik()
{
	Bygd g; g.Start(40, 40); g.fare = 0; for (int y = 20; y < 40; ++y) for (int x = 0; x < 40; ++x) g.vann[size_t(y * 40 + x)] = 1; { const std::string a = g.Lagre(); Krev(g.Last(a), "viken"); }
	g.NyTing(Slag::Baal, 18, 12); const int l = g.NyTing(Slag::Lager, 12, 12, 3, 2); g.GiVarer(l, KAAL, 120); g.GiVarer(l, VED, 60);
	for (int i = 0; i < 5; ++i) g.NyFolk(i % 2 ? "Per" + std::to_string(i) : "Kari" + std::to_string(i), 16 + i, 15); return g;
}
static void Kjor(Bygd& g, int n, const std::string& hvor) { for (int i = 0; i < n; ++i) { g.Tikk(); g.hendelser.clear(); if (i % 97 == 0) Regnskap(g, hvor); } }

int main()
{
	{ // stedet
		Bygd g = Vik(); Krev(g.Bryggeside(18, 20) == Bygd::NORD, "brygga skal kunne ligge ut fra stranda"); Krev(g.Hindring(Slag::Brygge, 18, 20) == Byggfeil::Ingen, "og bygges der");
		Krev(g.Hindring(Slag::Brygge, 18, 14) == Byggfeil::IngenStrand, "ikke på land"); Krev(g.Hindring(Slag::Brygge, 18, 19) == Byggfeil::IngenStrand, "ikke halvveis"); Krev(g.Hindring(Slag::Brygge, 18, 25) == Byggfeil::IngenStrand, "ikke uten land"); Krev(g.Hindring(Slag::Brygge, 18, 37) != Byggfeil::Ingen && g.Hindring(Slag::Brygge, -1, 20) != Byggfeil::Ingen, "ikke utenfor kartet");
		g.NyTing(Slag::Berg, 19, 19); Krev(g.Hindring(Slag::Brygge, 18, 20) == Byggfeil::IngenStrand, "et berg der den begynner, er i veien");
		for (const int side : {Bygd::NORD, Bygd::VEST, Bygd::OST, Bygd::SOR}) // samme vik sett fra alle sider
		{
			Bygd h; h.Start(40, 40); for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) h.vann[size_t(y * 40 + x)] = side == Bygd::NORD ? y >= 20 : side == Bygd::SOR ? y < 20 : side == Bygd::VEST ? x >= 20 : x < 20;
			{ const std::string a = h.Lagre(); Krev(h.Last(a), "viken"); } const int x = side == Bygd::VEST ? 20 : side == Bygd::OST ? 17 : 10, y = side == Bygd::NORD ? 20 : side == Bygd::SOR ? 17 : 10; Krev(h.Bryggeside(x, y) == side, "feil side: " + std::to_string(side)); const int id = Juks::Sett(h, Slag::Brygge, x, y); Krev(id > 0 && h.ting.at(id).mengde == side, "siden huskes ikke"); const auto [a, b] = Bygd::Bryggefot(h.ting.at(id)); Krev(h.Fri(a, b), "foten skal være på land");
		}
	}
	{ // bygges, brukes og rives
		Bygd g = Vik(); const int id = g.Bygg(Slag::Brygge, 18, 20); Krev(id > 0 && g.ting.at(id).slag == Slag::Tomt, "tomten mangler"); Krev(g.JobbPaa(19, 21) == Jobb::Bygg, "et klikk på tomten er bygging"); Krev(g.Hindring(Slag::Brygge, 18, 20) != Byggfeil::Ingen, "to oppå hverandre");
		Krev(g.Hindring(Slag::Smie, 17, 17) == Byggfeil::Stenger, "ingen kan bygge der brygga begynner");
		Bygd angrer = Vik(); const int borte = angrer.Bygg(Slag::Brygge, 18, 20); Krev(angrer.Fjern(borte) && !angrer.ting.count(borte) && angrer.Vann(19, 21) && !angrer.Fri(19, 21), "en tomt kan angres, og vannet er der fortsatt");
		for (int i = 0; i < 2; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Bygg); for (int i = 0; i < 3 * DOGN && g.ting.at(id).slag != Slag::Brygge; ++i) Kjor(g, 1, "bygger");
		const Ting t = g.ting.at(id); int ved, stein; Bygd::Pris(Slag::Brygge, ved, stein); Krev(t.slag == Slag::Brygge && t.mengde == Bygd::NORD, "brygga blir ikke ferdig"); Krev(ved > 0 && g.brukt[VED] >= ved, "den koster ved"); Krev(!g.Fri(19, 21), "reglene går ikke på vannet");
		const int fisker = g.folk[3].id; Krev(g.JobbPaa(19, 21) == Jobb::Fiske && g.GiOppgave(fisker, 19, 21) && g.Finn(fisker)->jobb == Jobb::Fiske && g.Arbeidere(id) == std::vector<int>{fisker}, "et klikk på brygga gir jobben");
		const auto [fx, fy] = Bygd::Bryggefot(t); const long long foer = g.laget[FISK]; bool sto = false; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); g.hendelser.clear(); const Folk* f = g.Finn(fisker); if (f && f->plan.gjor == Gjor::Arbeid && f->plan.maal == id && f->plan.begynt) { sto = true; Krev(f->x == fx && f->y == fy, "fiskeren står der brygga begynner"); Krev(g.Gjoremaal(*f) == "Fishing", "og fisker"); } if (i % 97 == 0) Regnskap(g, "fisker"); }
		Krev(sto && g.laget[FISK] > foer, "det blir ikke fisk av det"); int paa = 0; for (int l : g.Alle(Slag::Lager)) paa += g.ting.at(l).varer[FISK]; Krev(paa > 0 || g.brukt[FISK] > 0, "fisken skal hjem"); Krev(!g.ting.at(id).sum(), "ingenting blir liggende på brygga");
		for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Fiske); for (Folk& f : g.folk) { f.ox = 19; f.oy = 18; } Kjor(g, DOGN, "alle fisker"); Krev(int(g.Arbeidere(id).size()) == g.Folkeplass(id), "ledige plasser skal bli tatt av dem som fisker i nærheten, men ikke flere enn det er plass til");
		{ std::string a = g.Lagre(); Bygd h; Krev(h.Last(a) && h.Lagre() == a, "lagringen"); for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); h.Tikk(); } Krev(g.Lagre() == h.Lagre(), "går annerledes etter lasting"); }
		g.hendelser.clear(); g.GiJobb(g.folk[0].id, Jobb::Bygg); Krev(g.RivBrygge(id) && g.Rives(id) && !g.RivBrygge(id), "den kan rives"); Krev(g.RivBrygge(id, false) && !g.Rives(id), "og det kan angres"); g.RivBrygge(id); { std::string a = g.Lagre(); Bygd h; Krev(h.Last(a) && h.Rives(id), "at den skal rives, må lagres"); }
		const long long lagd = g.laget[VED]; for (int i = 0; i < 2 * DOGN && g.ting.count(id); ++i) Kjor(g, 1, "river"); Krev(!g.ting.count(id) && !g.Rives(id), "den blir ikke revet"); Krev(g.laget[VED] >= lagd + ved / 2, "halve veden blir igjen"); Krev(g.Vann(19, 21) && g.Hindring(Slag::Brygge, 18, 20) == Byggfeil::Ingen, "det er bare vann igjen"); Kjor(g, DOGN, "etter"); Regnskap(g, "etter");
	}
	{ // ønsket: to som fisker uten en plass, og ingenting annet å bygge
		Bygd g = Vik(); Krev(!g.Bryggeforslag().fiskere, "ingen fisker, ingen ønsker"); g.GiOppgave(g.folk[0].id, 19, 20); Krev(!g.Bryggeforslag().fiskere, "én er for lite"); g.GiOppgave(g.folk[1].id, 19, 20);
		const std::string a = g.Lagre(); const auto q = g.Bryggeforslag(); Krev(q.fiskere == 2 && g.KanBygge(Slag::Brygge, q.x, q.y) && std::abs(q.x - 18) <= 1 && q.y == 20, "de ønsker seg en der de fisker"); Krev(g.Lagre() == a, "å spørre endrer ingenting");
		{ Bygd h = g; h.Bygg(Slag::Aaker, 5, 5); Krev(h.Bryggeforslag().fiskere == 2, "et jorde er ikke en byggeplass"); h.Bygg(Slag::Lager, 25, 10); Krev(!h.Bryggeforslag().fiskere, "først bygges det som alt er bestilt"); }
		Krev(Juks::Sett(g, Slag::Brygge, q.x, q.y) > 0 && !g.Bryggeforslag().fiskere, "når den ligger der, er de fornøyde"); for (Folk& f : g.folk) g.GiOppgave(f.id, 5, 20); Kjor(g, 200, "alle fisker"); Krev(g.Bryggeforslag().fiskere == 2, "er den full, ønsker de to siste seg en til: " + std::to_string(g.Bryggeforslag().fiskere));
	}
	{ // en ødelagt lagring
		Bygd g = Vik(); const int id = Juks::Sett(g, Slag::Brygge, 18, 20); g.ting.at(id).mengde = 0; Bygd h; Krev(!h.Last(g.Lagre()), "en brygge uten side skal avvises");
	}
	int anlop = 0, handler = 0, dro = 0; // båten, i ekte daler
	for (int fro = 1; fro <= 6; ++fro)
	{
		const std::string hvor = "dal " + std::to_string(fro); Bygd g; g.NyVerden(uint32_t(fro) * 7u, 41); g.fare = 0; if (g.utland.byer.empty()) continue;
		{ Bygd uten = g; const std::string a = uten.Lagre(); Juks::Baatdag(uten); Krev(uten.Lagre() == a, hvor + ": uten brygge skjer det ingenting"); }
		int id = -1; for (int r = 2; r < 60 && id < 0; ++r) for (int y = -r; y <= r && id < 0; ++y) for (int x = -r; x <= r && id < 0; ++x) if (std::max(std::abs(x), std::abs(y)) == r) id = Juks::Sett(g, Slag::Brygge, g.folk[0].x + x, g.folk[0].y + y); if (id < 0) continue;
		for (nabo::By& b : g.utland.byer) { b.kjenner = true; b.tillit = 20; b.lager[nabo::Stein] += 200; g.utland.laget[nabo::Stein] += 200; } for (nabo::Vet& v : g.utland.vet) v.dag = 0;
		std::array<long long, nabo::GODS> fast; for (int v = 0; v < nabo::GODS; ++v) fast[size_t(v)] = Ute(g, v); const auto stemmer = [&] { for (int v = 0; v < nabo::GODS; ++v) Krev(Ute(g, v) == fast[size_t(v)], hvor + ": en vare forsvant hos byene"); };
		for (int dag = 0; dag < 60; ++dag)
		{
			const handelsbaat::Baat foer = g.baat; const size_t linjer = g.bynytt.size(); Juks::Baatdag(g); stemmer(); anlop += !foer.dager && g.baat.dager; dro += foer.dager && !g.baat.dager; if (!foer.dager != !g.baat.dager) Krev(g.bynytt.size() == linjer + 1, hvor + ": spilleren skal få vite det"); Regnskap(g, hvor);
			if (!g.baat.dager) { Krev(!g.Baatpartier() && !g.Baathandel(1), hvor + ": ingen å handle med"); continue; }
			for (const Vare v : {VED, STEIN, KAAL}) Juks::Gi(g, v, 40); const int kan = g.Baatpartier(); Krev(!g.Baathandel(kan + 1) && !g.Baathandel(0), hvor + ": for mange partier"); if (!kan) continue;
			const auto h = g.baat.handel; const nabo::Bygda a = g.Vi(); Krev(g.Baathandel(1), hvor + ": byttet gikk ikke"); const nabo::Bygda b = g.Vi(); ++handler; Krev(b.lager[h.selger] == a.lager[h.selger] + h.antall && b.lager[h.vil] == a.lager[h.vil] - h.pris, hvor + ": feil varer"); Regnskap(g, hvor); stemmer();
			std::string s = g.Lagre(); Bygd l; Krev(l.Last(s) && l.baat == g.baat && l.Lagre() == s, hvor + ": båten må lagres");
		}
		if (g.baat.dager) { const Ting t = g.ting.at(id); Krev(Juks::Rydd(g, t.x, t.y) && !g.ting.count(id), "ryddes"); Krev(!g.Baatpartier(), hvor + ": uten brygge er det ingen handel"); Juks::Baatdag(g); Krev(!g.baat.dager, hvor + ": båten skal dra når brygga er borte"); stemmer(); }
	}
	Krev(anlop > 10 && handler > 10 && dro > 5, "for få båter til å prøve noe: " + std::to_string(anlop) + ", " + std::to_string(handler)); std::printf("brygge: %d anløp, %d bytter, 0 feil\n", anlop, handler);
}
