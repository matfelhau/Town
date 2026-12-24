// Prøver de reisende: hvem som kommer når, hva hvert svar gjør, at et løfte gjøres opp, at regnskapet går opp i en ekte bygd, og lagringen. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Saker.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <sstream>
using namespace gard; using namespace gard::reisende;
using Reiseslag = reisende::Slag;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// Dag 1 er den første vårdagen, og de tre siste av tolv dager er vinter
static reisende::Bygda Vi(int dag, int folk = 12)
{
	reisende::Bygda b; b.dag = dag; const int d = (dag - 1) % 12; b.aarstid = d / 3; b.tilVinter = std::max(0, 9 - d); b.vinterIgjen = d >= 9 ? 12 - d : 0; b.folk = b.voksne = folk; b.ledige = 2; b.by = 1; b.byer = {"", "Oakrest"}; for (int& n : b.lager) n = 200; b.fag = int(person::Fag::Fiske); b.elever = {{1, "Ada"}, {2, "Bo Berg"}, {3, "Ned"}}; return b;
}
static std::string Alt(const Tilstand& t) { std::ostringstream o; Skriv(o, t); return o.str(); }
static Tilstand Med(Reiseslag s, int dag, const reisende::Bygda& b) // trekker til det riktige slaget kommer
{
	for (uint32_t n = 0; n < 5000; ++n) { Tilstand t; t.neste = dag; NyMorgen(t, b, n * 7919u); if (t.saker.size() == 1 && t.saker[0].slag == s) return t; }
	KREV(false, "slaget kommer aldri: " + std::to_string(int(s))); return {};
}

static void Hvem()
{
	std::map<int, int> n[4]; int stille = 0;
	for (uint32_t f = 0; f < 40; ++f)
	{
		Tilstand t; uint32_t s = f * 104729u + 1; int sist = -1, sak = 0, dag = 0;
		for (int d = 1; d <= 120; ++d)
		{
			s = s * 1664525u + 1013904223u; const reisende::Bygda b = Vi(d); NyMorgen(t, b, (s >> 8) & 0xffffff); KREV(int(t.saker.size() + t.avtaler.size()) <= 3, "for mange på en gang");
			for (const Sak& q : t.saker) if (q.dag == d && !q.gjor) { ++n[b.aarstid][int(q.slag)]; KREV(d >= FORSTE, "for tidlig"); if (q.slag != Reiseslag::Blir) { KREV(int(q.slag) != sist || d - dag >= MELLOM, "det samme to ganger på rad"); KREV(sak == 0 || d - dag >= MELLOM, "for tett"); sist = int(q.slag); dag = d; ++sak; } }
			Tilstand u; std::istringstream i(Alt(t)); KREV(Les(i, u, d, 2) && u == t && Alt(u) == Alt(t), "lik etter lagring");
			if (!t.saker.empty() && d % 3) { const Sak q = t.saker[0]; Utfall x; KREV(Svar(t, b, q.nr, int(s >> 28) % Svarene(q), x), "et svar som går"); KREV(!Svar(t, b, q.nr, 0, x), "svarte to ganger"); }
		}
		stille += sak < 20; KREV(sak >= 15 && sak <= 40, "saker på ti år: " + std::to_string(sak));
	}
	KREV(n[3][int(Reiseslag::Vaerfast)] > 40 && !n[0][int(Reiseslag::Vaerfast)] && !n[1][int(Reiseslag::Vaerfast)] && !n[2][int(Reiseslag::Vaerfast)], "værfaste bare om vinteren"); KREV(!n[3][int(Reiseslag::Bestilling)] && !n[3][int(Reiseslag::Krita)] && !n[2][int(Reiseslag::Krita)], "ingen løfter som ikke kan holdes"); KREV(n[0][int(Reiseslag::Mester)] && n[3][int(Reiseslag::Mester)] && n[3][int(Reiseslag::Blir)], "mestere hele året, og noen vil bli"); KREV(n[0][int(Reiseslag::Bytte)] > 10 && !n[2][int(Reiseslag::Bytte)] && !n[3][int(Reiseslag::Bytte)], "en by låner bare ut byggere tidlig på året");
	const char* navn[] = {"mester", "bestilling", "krita", "værfast", "vil bli", "bytte"}; for (int s = 0; s < SLAG; ++s) printf("  %-11s vår %3d, sommer %3d, høst %3d, vinter %3d\n", navn[s], n[0][s], n[1][s], n[2][s], n[3][s]);
	for (int k = 0; k < 3; ++k) { reisende::Bygda b = Vi(5); if (k == 0) b.uro = true; else if (k == 1) b.folk = MIN_FOLK - 1; else b.dag = FORSTE - 1; for (uint32_t f = 0; f < 300; ++f) { Tilstand t; KREV(NyMorgen(t, b, f * 7919u).empty(), "ingen kommer nå"); } }
}

static void Svarer()
{
	{ // mesteren
		const reisende::Bygda b = Vi(5); Tilstand t = Med(Reiseslag::Mester, 5, b); const Sak s = t.saker[0]; KREV(Svarene(s) == 3 && s.fag == b.fag && s.elever[1].navn == "Bo Berg", "to å velge mellom"); reisende::Bygda c = b; c.lager[FISK] = c.lager[KAAL] = 0; c.lager[BAER] = MESTER_MAT - 1; Utfall u; KREV(!Svar(t, c, s.nr, 1, u) && !Hindrer(s, c, 0).empty() && Hindrer(s, c, 2).empty(), "ikke nok mat"); c = b; c.elever = {{1, "Ada"}}; KREV(!Svar(t, c, s.nr, 1, u) && Hindrer(s, c, 0).empty(), "den som skulle lære, er borte");
		KREV(Svar(t, b, s.nr, 1, u) && u.elev == 2 && u.fag == b.fag && u.ut[FISK] + u.ut[KAAL] + u.ut[BAER] == MESTER_MAT && t.saker.empty() && t.neste == 5 + MELLOM, "Bo lærer faget"); c = b; c.elever.clear(); for (uint32_t f = 0; f < 500; ++f) { Tilstand q; q.neste = 5; NyMorgen(q, c, f * 7919u); KREV(q.saker.empty() || q.saker[0].slag != Reiseslag::Mester, "ingen å lære bort til"); }
	}
	for (const Reiseslag slag : {Reiseslag::Bestilling, Reiseslag::Krita}) for (int hvordan = 0; hvordan < 3; ++hvordan) // betaler, sier nei, og svarer ikke
	{
		const reisende::Bygda b = Vi(2); Tilstand t = Med(slag, 2, b); const Sak s = t.saker[0]; Utfall u; KREV(Svar(t, b, s.nr, 0, u) && t.avtaler.size() == 1 && t.avtaler[0].frist == 9, "avtalen gjelder til den siste høstdagen"); int inn = 0; for (int n : u.inn) inn += n; KREV(slag == Reiseslag::Krita ? inn == s.faarAntall : inn == 0, "varene på krita kommer med en gang");
		for (int d = 3; d < 8; ++d) { NyMorgen(t, Vi(d), 99); KREV(t.avtaler.size() == 1, "for tidlig tilbake"); if (!t.saker.empty()) { Utfall x; Svar(t, Vi(d), t.saker[0].nr, Svarene(t.saker[0]) - 1, x); } } if (t.avtaler.size() != 1) continue;
		auto n = NyMorgen(t, Vi(8), 99); KREV(t.avtaler.empty() && t.saker.size() == 1 && t.saker[0].gjor && n.size() == 1 && !n[0].tekst.empty(), "tilbake dagen før fristen"); const Sak g = t.saker[0]; reisende::Bygda tom = Vi(8); for (int& v : tom.lager) v = 0; KREV(!Svar(t, tom, g.nr, 0, u) && t.saker.size() == 1, "kan ikke betale med det vi ikke har");
		if (hvordan == 0) { KREV(Svar(t, Vi(8), g.nr, 0, u), "betaler"); int ut = 0, faar = 0; for (int v = 0; v < VARER; ++v) { ut += u.ut[v]; faar += u.inn[v]; } KREV(ut == s.antall && faar == (slag == Reiseslag::Bestilling ? s.faarAntall : 0) && !t.borte[int(slag)], "oppgjøret"); }
		else { if (hvordan == 1) KREV(Svar(t, Vi(8), g.nr, 1, u) && u.alvor == 1, "sier nei"); else { NyMorgen(t, Vi(9), 99); KREV(t.saker.size() == 1, "venter til fristen"); n = NyMorgen(t, Vi(10), 1); KREV(!n.empty() && n[0].alvor == 1, "glemte det"); } KREV(slag == Reiseslag::Krita ? t.borte[int(slag)] == ALDRI : t.borte[int(slag)] >= 20 && t.borte[int(slag)] <= 22, "de husker det"); }
	}
	{ // værfast
		const reisende::Bygda b = Vi(10); bool ville = false, gikk = false;
		for (uint32_t f = 0; f < 40; ++f)
		{
			Tilstand t = Med(Reiseslag::Vaerfast, 10, b); const Sak s = t.saker[0]; Utfall u; KREV(Svar(t, b, s.nr, 0, u) && t.gjester == s.antall, "de slipper inn"); int d = 11, mat = 0, ved = 0; for (; t.gjester && d < 20; ++d) for (const Utfall& x : NyMorgen(t, Vi(d), f * 7919u + 13u * uint32_t(d))) { mat += x.ut[FISK] + x.ut[KAAL] + x.ut[BAER]; ved += x.inn[VED]; }
			KREV(d - 11 == s.faarAntall && mat == s.antall * s.faarAntall * GJEST_MAT && ved == s.antall * s.faarAntall * GJEST_VED, "de spiser og hugger hver dag");
			if (t.saker.empty()) gikk = true; else { ville = true; const Sak q = t.saker[0]; reisende::Bygda full = Vi(d); full.ledige = 0; KREV(q.slag == Reiseslag::Blir && !Svar(t, full, q.nr, 0, u) && Svar(t, Vi(d), q.nr, 0, u) && u.flytter, "en av dem blir"); }
		}
		KREV(ville && gikk, "noen vil bli, og noen går"); Tilstand t = Med(Reiseslag::Vaerfast, 10, b); Utfall u; Svar(t, b, t.saker[0].nr, 0, u); reisende::Bygda tom = Vi(11); for (int& v : tom.lager) v = 0; tom.lager[KAAL] = 1; const auto n = NyMorgen(t, tom, 5); KREV(!t.gjester && n[0].ut[KAAL] == 1 && n[0].ut[FISK] == 0 && t.saker.empty(), "uten mat går de");
	}
	{ // en by låner oss byggere
		const reisende::Bygda b = Vi(2); Utfall u; for (int hva = 0; hva < 4; ++hva)
		{
			Tilstand t = Med(Reiseslag::Bytte, 2, b); const Sak s = t.saker[0]; reisende::Bygda borte = b; borte.byer[1].clear(); KREV(!Svar(t, borte, s.nr, 0, u) && Svar(t, b, s.nr, 0, u) && u.laaner == 1 && u.sender < 0 && t.avtaler.size() == 1 && t.avtaler[0].by == 1, "byggerne kommer"); t.neste = 100; for (int d = 3; d < 6; ++d) { NyMorgen(t, Vi(d), 1); KREV(t.saker.empty(), "for tidlig"); }
			reisende::Bygda c = Vi(7); if (hva == 3) c.byer[1].clear(); for (int d = 6; d < 8 && t.saker.empty(); ++d) { c.dag = d; NyMorgen(t, c, 1); } KREV(t.avtaler.empty() && t.saker.size() == size_t(hva != 3), "de spør om våre, om de fortsatt finnes"); if (hva == 3) continue;
			const int nr = t.saker[0].nr; c.voksne = 3; KREV(!Svar(t, c, nr, 0, u), "for få voksne"); c.voksne = 12; if (hva == 2) { c.dag = t.saker[0].frist + 1; const auto n = NyMorgen(t, c, 1); KREV(!n.empty() && n[0].svikter == 1, "glemte det"); } else KREV(Svar(t, c, nr, hva, u) && (hva ? u.svikter == 1 && u.sender < 0 : u.sender == 1 && u.svikter < 0), "svaret"); KREV((t.borte[int(Reiseslag::Bytte)] > 0) == (hva > 0), "de husker det");
		}
	}
	for (int s = 0; s < SLAG; ++s) for (const bool gjor : {false, true}) if (!gjor || s == 1 || s == 2 || s == int(Reiseslag::Bytte)) { Sak k; k.slag = Reiseslag(s); k.gjor = gjor; k.antall = 2; k.by = 1; if (!s) k.elever = {{1, "Ada"}}; const Side v = Vis(k, Vi(5)); KREV(!v.tittel.empty() && !v.kort.empty() && v.linjer.size() == 2 && int(v.knapper.size()) == Svarene(k) && v.knapper.back().kan, "teksten til " + std::to_string(s)); }
	for (const char* s : {"", "4 1 -1 0 0 9", "4 0 -1 0 0 0 0 0", "4 1 9 0 0 0 0 0", "4 1 -1 0 0 0 1 9 0 1 1 2 0 1 0 0 0 -1 0", "4 1 -1 0 0 0 1 1 0 1 1 2 99 1 0 0 0 -1 0", "4 1 -1 0 0 0 1 5 0 1 1 2 0 1 0 0 0 7 0 0"}) { std::istringstream i(s); Tilstand t; t.neste = 77; KREV(!Les(i, t, 5, 2) && t.neste == 77, std::string("ble lest: ") + s); }
}

// En ekte bygd, der noen svarer på alt. Varene skal gå opp, og bygda skal gå likt etter lagring
static void Bygden(uint32_t fro)
{
	Bygd g; g.NyVerden(fro, 41); int svart = 0, laert = 0; const auto varene = [&](const char* hvor) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, std::string(hvor) + ": vare " + std::to_string(v)); };
	for (int d = 0; d < 24; ++d)
	{
		if (const auto& l = g.Alle(gard::Slag::Lager); !l.empty()) for (const Vare v : {VED, STEIN, KAAL}) if (g.Antall(v) < 60) g.GiVarer(l[0], v, 60 - g.Antall(v)); for (int t = 0; t < DOGN; ++t) g.Tikk();
		const auto sider = g.Reisesider(); const auto lapper = saker::Venter(g.utland, g.Vi(), -1, 0, nullptr, sider); KREV(sider.size() == g.reisen.saker.size(), "en side for hver"); 
		for (const Side& s : sider)
		{
			KREV(lapper.size() >= size_t(saker::HOYST) || std::any_of(lapper.begin(), lapper.end(), [&](const saker::Sak& q) { return q.ark == byskjerm::Ark::Reisende && q.by == s.nr && q.tittel == s.tittel; }), "lappen");
			// det samme som spilleren gjør: åpner arket og trykker på den første knappen som kan brukes
			byskjerm::Valg q; byskjerm::Dagbok bok; byskjerm::Omgivelser o; o.reisende = [&] { return g.Reisesider(); }; byskjerm::Apne(g.utland, g.Vi(), q, byskjerm::Ark::Reisende, s.nr); const byskjerm::Skjerm ark = byskjerm::Lag(g.utland, g.Vi(), bok, q, o); KREV(ark.knapper.size() == s.knapper.size() + 1, "knappene på arket");
			for (const auto& k : ark.knapper) KREV(k.x >= ark.x && k.y >= ark.y && k.x + k.b <= ark.x + ark.b && k.y + k.h <= ark.y + ark.h, "en knapp utenfor arket"); const auto k = std::find_if(ark.knapper.begin() + 1, ark.knapper.end(), [](const byskjerm::Knapp& n) { return n.kan; }); o.musx = k->x + 5; o.musy = k->y + 5;
			const Sak sak = *std::find_if(g.reisen.saker.begin(), g.reisen.saker.end(), [&](const Sak& n) { return n.nr == s.nr; }); g.Gjennomfor(byskjerm::Klikk(g.utland, g.Vi(), bok, q, o)); KREV(q.side == byskjerm::Ark::Lukket && std::none_of(g.reisen.saker.begin(), g.reisen.saker.end(), [&](const Sak& n) { return n.nr == s.nr; }), "svaret ble borte"); ++svart;
			if (sak.slag == Reiseslag::Mester && k == ark.knapper.begin() + 1) { const Folk* f = g.Finn(sak.elever[0].id); KREV(f && f->person.ferdighet[sak.fag] >= LAERT, "eleven kan faget"); ++laert; }
		}
		varene("etter svaret"); if (d % 6 == 5) { Bygd k; const std::string a = g.Lagre(); KREV(k.Last(a) && k.reisen == g.reisen, "lagringen"); for (int t = 0; t < DOGN / 4; ++t) k.Tikk(); Bygd m; m.Last(a); for (int t = 0; t < DOGN / 4; ++t) m.Tikk(); KREV(k.Lagre() == m.Lagre(), "samme dal etter lagring"); }
	}
	KREV(svart >= 3, "for få saker på to år: " + std::to_string(svart)); printf("  bygd %u: %d svar på to år, %d lærte et fag, %zu folk\n", fro, svart, laert, g.folk.size());
}

// Byggerne kommer fra en ekte by, bygger på det som har varene, og går hjem. Så går to av våre dit og kommer tilbake
static void Bytte(uint32_t fro)
{
	Bygd g; g.NyVerden(fro, 41); const auto& a = g.Alle(gard::Slag::Baal); const Ting baal = g.ting.at(a[0]); const int by = Juks::NaermesteBy(g); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2, false, baal.x, baal.y + 2); KREV(by >= 0, "ingen by"); if (by < 0) return;
	Juks::Tillit(g, 30); { nabo::By& q = g.utland.byer[size_t(by)]; q.kjenner = true; q.syk = q.sult = 0; } if (g.utland.vet[size_t(by)].dag < 0) nabo::Se(g.utland, by, g.Dag()); const auto deres = [&] { const nabo::By& q = g.utland.byer[size_t(by)]; int n = q.Folk(); for (const nabo::Flokk& f : g.utland.flokker) if (f.fra == by) n += f.folk; return n; };
	int tomt = -1; for (int d = 6; d < 20 && tomt < 0; ++d) for (int x = -d; x <= d && tomt < 0; ++x) if (g.KanBygge(gard::Slag::Lager, baal.x + x, baal.y + d)) tomt = g.Bygg(gard::Slag::Lager, baal.x + x, baal.y + d); KREV(tomt >= 0, "ingen plass"); if (tomt < 0) return; const auto k = g.Trengs(g.ting.at(tomt)); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Utforsk);
	const auto legg = [&](gard::Vare v, int n) { g.ting.at(tomt).varer[v] += n; g.laget[v] += n; }; legg(VED, k.ved); legg(STEIN, k.stein); const int foer = 100 * g.ting.at(tomt).arbeid; /* så stort at ingen blir ferdig før de går */ const auto sak = [&](bool gjor) { Sak s; s.slag = Reiseslag::Bytte; s.gjor = gjor; s.nr = g.reisen.nummer++; s.dag = g.Dag(); s.frist = g.Dag() + 1; s.by = by; s.antall = BYTTE_FOLK; g.reisen.saker = {s}; return s.nr; };
	Bygd uten; KREV(uten.Last(g.Lagre()), "bygda uten byggere"); g.ting.at(tomt).arbeid = uten.ting.at(tomt).arbeid = foer;
	const int n0 = deres(); KREV(g.SvarReisende(sak(false), 0) && deres() == n0, "byggerne er med i tellingen"); g.reisen.avtaler.clear(); bool her = false; int t = 0; for (; t < 8 * DOGN; ++t) { g.Tikk(); if (g.folk.empty()) break; g.reisen.neste = 1000; const bool naa = std::any_of(g.utland.flokker.begin(), g.utland.flokker.end(), [&](const nabo::Flokk& f) { return f.aerend == nabo::Aerend::Laan; }); her |= naa; if (her && !naa) break; } for (int q = 0; q < t; ++q) uten.Tikk(); KREV(her && t < 8 * DOGN, "de går hjem igjen");
	const auto igjen = [&](const Bygd& q) { const auto i = q.ting.find(tomt); return i != q.ting.end() && i->second.slag == gard::Slag::Tomt ? i->second.arbeid : 0; }; const int med = igjen(g), alene = igjen(uten); KREV(med < alene - 9000, "de bygget ingenting"); for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, "byttet: vare " + std::to_string(v));
	Juks::Tillit(g, 30); const int folk = int(g.folk.size()); const int nr = sak(true); KREV(g.SvarReisende(nr, 0) && int(g.folk.size()) == folk - BYTTE_FOLK && g.Ute() == BYTTE_FOLK, "to går"); { Bygd m; KREV(m.Last(g.Lagre()) && m.Ute() == BYTTE_FOLK, "lagring mens de er borte"); } for (t = 0; t < 8 * DOGN && g.Ute(); ++t) { g.Tikk(); g.reisen.neste = 1000; } KREV(!g.Ute() && g.utland.byer[size_t(by)].tillit > 30, "de kom hjem, og byen husker det"); const int foerSvik = g.utland.byer[size_t(by)].tillit; KREV(g.SvarReisende(sak(true), 1) && g.utland.byer[size_t(by)].tillit == foerSvik - BYTTE_SVIK, "et brutt løfte");
	printf("  bytte %u: %d av %d arbeid igjen da de gikk, og %d uten dem\n", fro, med, foer, alene);
}

int main() { Hvem(); Svarer(); for (uint32_t f = 1; f <= 3; ++f) Bytte(f); for (uint32_t f = 1; f <= 4; ++f) Bygden(f); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil > 0; }
