// Prøver koblingen mellom bygda og de andre byene, se Naboskap.cpp: varer og folk som reiser, handelsfolk som kommer, landet under byene, og lagring.
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace gard;
using nabo::Nyhet; using byskjerm::Svar;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static uint32_t terning = 1; static int Kast(int n) { terning = terning * 1664525u + 1013904223u; return int((terning >> 8) % uint32_t(n)); }
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": en vare forsvant eller ble doblet");
	std::set<int> id; for (const Folk& f : g.folk) KREV(id.insert(f.id).second, hvor + ": en person finnes to ganger"); int ute = 0;
	for (const Bygd::Ferd& q : g.ferder) { int n = -1; for (const nabo::Flokk& f : g.utland.flokker) if (f.id == q.flokk) n = f.folk; KREV(n == int(q.folk.size()), hvor + ": flokken har ikke like mange som er borte herfra"); for (const Folk& f : q.folk) { ++ute; KREV(id.insert(f.id).second && !f.barn && !f.antall, hvor + ": en på reise er også hjemme, er et barn eller bærer noe"); } }
	KREV(ute == g.Ute(), hvor + ": feil antall ute");
	for (const Folk& f : g.folk) if (f.partner >= 0) KREV(id.count(f.partner), hvor + ": partneren finnes ikke");
}
// Et klikk i panelet, uten panelet
static bool Send(Bygd& g, int by, int slag, const int gods[nabo::GODS], int folk, nabo::Gods vil)
{
	const nabo::Bygda vi = g.Vi(); Svar s; s.hva = Svar::Sendt; s.by = by; s.flokk = g.utland.nesteFlokk; s.folk = folk; std::copy_n(gods, int(nabo::GODS), s.tar);
	if (!(slag == 0 ? nabo::Handle(g.utland, vi, by, gods, folk, vil) : slag == 1 ? nabo::Gave(g.utland, vi, by, gods, folk) : nabo::SluttFred(g.utland, vi, by, gods, folk))) return false;
	g.Gjennomfor(s); return true;
}
static bool Bytt(Bygd& g) { const nabo::Tilbud t = g.utland.tilbud; if (t.by < 0 || !nabo::TaImot(g.utland, g.Vi())) return false; Svar s; s.hva = Svar::Byttet; s.tar[t.gir] = t.girAntall; s.faar[t.faar] = t.faarAntall; g.Gjennomfor(s); return true; }

static void VentPaaBud()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, 2, 41);
	KREV(g.utland.byer.size() >= 2, "trenger to byer"); if (g.utland.byer.size() < 2) return;
	for (int by : {0, 1}) nabo::Se(g.utland, by, g.Dag());
	Svar bud; bud.hva = Svar::Sendt; bud.by = 0; bud.folk = 1; bud.flokk = g.utland.nesteFlokk;
	KREV(nabo::Bud(g.utland, g.Vi(), 0), "send bud til den første byen"); g.Gjennomfor(bud);
	const auto gave = [](Bygd& b, int by)
	{
		byskjerm::Valg q; byskjerm::Omgivelser o; const auto vi = b.Vi();
		byskjerm::Apne(b.utland, vi, q, byskjerm::Ark::Gave, by); q.folk = 2; q.gods[nabo::Mat] = 8;
		for (const auto& k : byskjerm::Lag(b.utland, vi, b.dagbok, q, o).knapper)
			if (k.nr == 10 && k.kan) { o.musx = k.x + 3; o.musy = k.y + 3; }
		const auto s = byskjerm::Klikk(b.utland, vi, b.dagbok, q, o);
		KREV(s.hva == Svar::Sendt && s.tar[nabo::Mat] == 8, "klikket la gaven i utland"); b.Gjennomfor(s);
	};
	const auto stanset = [&](Bygd& b)
	{
		const auto fil = b.Lagre(); const auto n = b.hendelser.size();
		gave(b, 0);
		KREV(b.hendelser.size() == n + 1 && b.hendelser.back().slag == Hendelse::Nytt && b.hendelser.back().tekst.find("messenger") != std::string::npos &&
			b.hendelser.back().tekst.find(b.utland.byer[0].navn) != std::string::npos, "svaret forteller hvilket bud vi venter på");
		KREV(b.Ute() == 1 && b.Lagre() == fil, "bare budet er ute, ingen mat, flokknummer eller annen tilstand er endret"); Regnskap(b, "gaven ble hjemme");
	};
	stanset(g);
	Bygd last; if (!last.Last(g.Lagre())) { KREV(false, "last med bud ute"); return; } stanset(last);
	const int mat = g.Mat(); gave(g, 1);
	KREV(g.Ute() == 3 && g.Mat() == mat - 8, "en annen by kan få gave"); Regnskap(g, "gave til den andre byen");
	bool paaRetur = false;
	for (int i = 0; i < 20 * DOGN && last.Ute(); ++i)
	{
		last.Tikk();
		if (!paaRetur && last.tikk % DOGN == 0 && std::any_of(last.utland.flokker.begin(), last.utland.flokker.end(), [&](const nabo::Flokk& f) { return f.id == bud.flokk && f.hjem; }))
		{ stanset(last); paaRetur = true; }
	}
	KREV(paaRetur, "budet ble også prøvd på vei tilbake med svaret");
	KREV(last.Ute() == 0, "budet kom hjem"); const int igjen = last.Mat(); gave(last, 0);
	KREV(last.Ute() == 2 && last.Mat() == igjen - 8, "nå kan den første byen også få gave"); Regnskap(last, "gave etter svaret");
}

// En egen reise som kom hjem med byttevarer, er et bytte. Det som kom usolgt hjem, er verken solgt eller kjøpt
static void Egenreise()
{
	for (const int hva : {0, 1, 2}) // et bytte, en by som ikke har noe å gi, og en gave til en by som er tom
	{
		const std::string hvor = "egen reise " + std::to_string(hva); Bygd g; Juks::Lag(g, Juks::Oppsett::Liten, 2, 41); Juks::Gi(g, STEIN, 40); nabo::Se(g.utland, 0, g.Dag()); nabo::By& b = g.utland.byer[0]; b.tillit = 40; b.lager[nabo::Mat] += 900; g.utland.laget[nabo::Mat] += 900;
		if (hva == 1) { g.utland.brukt[nabo::Mat] += b.lager[nabo::Mat]; b.lager[nabo::Mat] = 0; } if (hva == 2) { g.utland.dro += b.Folk(); b.folk.clear(); b.lever = false; b.forlatt = 0; }
		stat::Statistikk s; s.Start(g, g.teller); const Tellere foer = g.teller; const long long stein = g.brukt[STEIN], laget = g.laget[STEIN]; const int gir[nabo::GODS] = {0, 0, 8}; KREV(Send(g, 0, hva == 2, gir, 1, nabo::Mat), hvor + ": kunne ikke dra"); KREV(g.teller.solgt[STEIN] == foer.solgt[STEIN] + 8, hvor + ": salget føres når de drar");
		for (int i = 0; i < 20 * DOGN && g.Ute(); ++i) { if (hva == 1) { g.utland.brukt[nabo::Mat] += b.lager[nabo::Mat]; b.lager[nabo::Mat] = 0; } g.Tikk(); s.Folg(g, g.teller); } KREV(!g.Ute(), hvor + ": kom ikke hjem");
		const auto mat = [](const Tellere& t) { return t.kjopt[KAAL] + t.kjopt[FISK]; };
		KREV(g.teller.handler == foer.handler + (hva == 0) && (mat(g.teller) > mat(foer)) == (hva == 0) && g.teller.kjopt[STEIN] == foer.kjopt[STEIN], hvor + ": bytter eller kjøpte varer er feil"); KREV(g.teller.solgt[STEIN] == foer.solgt[STEIN] + (hva ? 0 : 8) && (!hva || g.brukt[STEIN] == stein), hvor + ": solgt stein er feil");
		KREV(s.Alt(stat::R_SOLGT + int(STEIN)) == (hva ? 0 : 8) && s.Alt(stat::R_KJOPT + int(STEIN)) == 0 && s.Alt(stat::R_HANDLER) == (hva == 0) && s.Alt(stat::R_LAGET + int(STEIN)) == g.laget[STEIN] - laget && s.Alt(stat::R_BRUKT + int(STEIN)) == g.brukt[STEIN] - stein - (hva ? 0 : 8), hvor + ": statistikken stemmer ikke"); Regnskap(g, hvor);
	}
}

// Fire uker med tilfeldige reiser og bytter. En lagret bygd skal gå helt likt videre
static void Uker()
{
	int kom = 0, sendt = 0, hjemme = 0, byttet = 0, tidlig = 0, sett = 0;
	for (uint32_t fro = 1; fro <= 24; ++fro) // etter de seks første er det bare det første besøket som telles
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, fro % 3 || (fro > 6 && !std::getenv("GARD_ALLE_FRO")) ? 41 : int(Bygd::STOR)); terning = fro; KREV(g.utland.byer.size() > 1, hvor + ": ingen byer"); int forst = 0;
		for (int i = 0; i < 6; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); { const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 12 && n < 3; ++r) for (int x = -r; x <= r && n < 3; x += 5) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0) ++n; }
		for (Folk& f : g.folk) g.GiJobb(f.id, f.id % 3 == 0 ? Jobb::Hogg : f.id % 3 == 1 ? Jobb::Fiske : Jobb::Dyrk);
		Bygd to; bool har = false; std::string for1;
		for (int dag = 0; dag < (fro > 6 ? 5 : 30); ++dag)
		{
			for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 20); if (Kast(3)) if (Bytt(g)) ++byttet;
			std::vector<int> kjente = byskjerm::Kjente(g.utland, g.Vi()); if (!kjente.empty() && Kast(2)) { const nabo::Bygda vi = g.Vi(); int gods[nabo::GODS] = {}; const int gir = Kast(nabo::GODS); gods[gir] = std::min(vi.lager[gir], 1 + Kast(16)); const int folk = 1 + Kast(3); const int foer = g.Ute(), hjem = int(g.folk.size()); if (Send(g, kjente[size_t(Kast(int(kjente.size())))], Kast(3), gods, folk, nabo::Gods((gir + 1) % nabo::GODS))) { ++sendt; KREV(g.Ute() == foer + folk && int(g.folk.size()) == hjem - folk, hvor + ": feil antall dro"); } }
			Regnskap(g, hvor);
			if (dag % 7 == 3) { for1 = g.Lagre(); har = to.Last(for1); KREV(har && to.Lagre() == for1, hvor + ": en lagret bygd er ikke lik"); if (har) for (int i = 0; i < DOGN / 3; ++i) { g.Tikk(); to.Tikk(); } KREV(har && g.Lagre() == to.Lagre(), hvor + ": en lagret bygd går ikke likt videre"); }
			const int til = (g.tikk / DOGN + 1) * DOGN + 40; while (g.tikk < til) g.Tikk();
			for (const auto& l : g.bynytt) { KREV(!l.ord.empty() && l.dag <= g.Dag() && l.dag >= g.Dag() - 1, hvor + ": en nyhet er tom eller fra feil dag"); if (l.slag == Nyhet::Besok || l.slag == Nyhet::Handler) { ++kom; if (!forst) forst = g.Dag(); } hjemme += l.slag == Nyhet::Hjem || l.slag == Nyhet::Fred; sett += l.slag == Nyhet::Paavei; KREV(l.dag > nabo::RO_START || (l.slag != Nyhet::Krever && l.slag != Nyhet::Truer && l.slag != Nyhet::Angrepet && l.slag != Nyhet::Angriper), hvor + ": ingen truer bygda det første året"); }
			g.bynytt.clear(); g.hendelser.clear(); Regnskap(g, hvor);
		}
		tidlig += forst > 0 && forst <= 5; if (const auto kjente = byskjerm::Kjente(g.utland, g.Vi()); !kjente.empty()) KREV(g.VilAngripe(kjente[0], krigstog::Maal::Varer) || !g.GaaTilKrig(kjente[0], krigstog::Maal::Varer), hvor + ": bygda går ikke til krig når de fleste sier nei");
	}
	printf("  %d besøk (først innen dag 5 i %d av 24 bygder), %d flokker sett på veien, %d bytter, %d reiser ut og %d hjem\n", kom, tidlig, sett, byttet, sendt, hjemme);
	KREV(tidlig >= 20, "handelsfolk skal komme de første dagene"); KREV(kom > 20 && byttet > 10 && sendt > 30 && hjemme > 20 && sett > 15, "for lite skjedde");
}

// Landet under byene er ryddet, ingen kan bygge der, og byen er funnet når noen kommer fram
static void Stedet()
{
	int funnet = 0, ruter = 0, vegger = 0, dorer = 0;
	for (uint32_t fro = 1; fro <= 12; ++fro)
	{
		const std::string hvor = "land " + std::to_string(fro); Bygd g; g.NyVerden(fro, fro % 2 ? 41 : int(Bygd::STOR)); const nabo::By by = g.utland.byer[0]; const int x = by.x + g.HjorneX(), y = by.y + g.HjorneY();
		KREV(!g.Kjent(x, y) && !g.utland.vet[0].sett, hvor + ": byen er kjent fra starten"); Juks::Avdekk(g, x + (fro % 3 ? 0 : 30), y, 60); g.Tikk();
		const auto plan = [&](const Bygd& q) { return byplan::Lag(byplan::Fra(q.utland.byer[0], q.Dag()), [&](int a, int b) { return q.Tomtegrunn(a + q.HjorneX(), b + q.HjorneY()); }); };
		const auto ryddet = [&](const Bygd& q) { const byplan::Plan p = plan(q); int n = 0; for (int b = p.y0; b <= p.y1; ++b) for (int a = p.x0; a <= p.x1; ++a) if (p.Ryddet(a, b)) { ++ruter; if (const Ting* t = q.Paa(a + q.HjorneX(), b + q.HjorneY())) n += t->slag == Slag::Tre || t->slag == Slag::Berg; } return n; };
		KREV(ryddet(g) == 0, hvor + ": det står trær eller stein i byen"); KREV(!g.utland.vet[0].sett, hvor + ": byen er funnet uten at noen er der"); if (by.lever) KREV(g.Hindring(Slag::Aaker, x, y) == Byggfeil::Opptatt, hvor + ": en åker midt i en annen by");
		int r = -1; for (int d = 0; d < 20 && r < 0; ++d) for (int a = -d; a <= d && r < 0; ++a) if (g.Fri(x + a, y + d)) r = (y + d) * g.B + x + a;
		KREV(r >= 0, hvor + ": kan ikke stå i byen"); if (r < 0) continue;
		Folk& f = g.folk[0]; f.plan = {}; f.bane.clear(); f.x = f.tx = r % g.B; f.y = f.ty = r / g.B; f.steg = 0; for (int i = 0; i < 41; ++i) g.Tikk();
		KREV(g.utland.vet[0].sett, hvor + ": byen ble ikke funnet"); for (const auto& l : g.bynytt) funnet += l.slag == Nyhet::Funnet;
		// byen vokser: neste morgen er det ryddet der det er bygd
		g.utland.byer[0].hus += 6; g.utland.byer[0].lever = true; while (g.tikk % DOGN) g.Tikk(); KREV(ryddet(g) == 0, hvor + ": trær står igjen der byen har vokst"); Regnskap(g, hvor);
		// husene stenger for den som går, men torget og dørene kan alltid nås. Den som sto der huset kom, er flyttet ut
		const auto husene = [&](const Bygd& q, bool vis) { const byplan::Plan p = plan(q); int galt = 0; for (const byplan::Sted& s : p.steder) if (s.slag == byplan::Slag::Hus) { for (int b = 0; b < s.h; ++b) for (int a = 0; a < s.b; ++a) { const int X = s.x + a + q.HjorneX(), Y = s.y + b + q.HjorneY(); if (!q.Kjent(X, Y) || q.Paa(X, Y)) continue; vegger += vis; galt += q.Fri(X, Y) == vis; } if (vis && q.Kjent(s.dor + q.HjorneX(), s.gate + q.HjorneY())) { ++dorer; galt += !Juks::Henger(q, by.x + q.HjorneX(), s.gate + q.HjorneY(), s.dor + q.HjorneX(), s.gate + q.HjorneY()); } } return galt; };
		KREV(husene(g, true) == 0, hvor + ": man kan gå gjennom et hus, eller ikke komme til en dør"); const byplan::Plan p = plan(g); for (const byplan::Sted& s : p.steder) if (s.slag == byplan::Slag::Hus && g.Kjent(s.x + g.HjorneX(), s.y + g.HjorneY())) { Folk& q = g.folk[0]; q.plan = {}; q.bane.clear(); q.x = q.tx = s.x + g.HjorneX(); q.y = q.ty = s.y + g.HjorneY(); q.steg = 0; g.Tikk(); KREV(g.Fri(g.folk[0].tx, g.folk[0].ty), hvor + ": en person står fast i et hus"); break; }
		{ const std::string L = g.Lagre(); Bygd til; KREV(til.Last(L) && husene(til, true) == 0, hvor + ": husene stenger ikke etter lasting"); }
		g.utland.byer[0].lever = false; for (int i = 0; i < DOGN; ++i) g.Tikk(); if (!g.utland.byer[0].lever) KREV(husene(g, false) == 0, hvor + ": husene stenger der ingen bor lenger");
	}
	KREV(funnet == 12, "hver by skal meldes én gang når den blir funnet"); KREV(ruter > 3000, "for få ruter i byene"); KREV(vegger > 1000 && dorer > 50, "for få hus: " + std::to_string(vegger) + " og " + std::to_string(dorer));
}

// Sulter en by, kommer noen hit. De får bli når det er senger, og barna har en voksen
static void Flukt()
{
	int kom = 0, barn = 0, uten = 0, fremmede = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro) for (const bool senger : {true, false})
	{
		const std::string hvor = "flukt " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); if (senger) { const int bx = g.ting.at(g.Alle(Slag::Baal)[0]).x, by = g.ting.at(g.Alle(Slag::Baal)[0]).y; int n = 0; for (int r = -20; r <= 20; ++r) for (int x = -25; x <= 25; ++x) if (n < 14 && (std::abs(r) > 3 || std::abs(x) > 4)) n += Juks::Sett(g, Slag::Hus, bx + x, by + r) >= 0; }
		for (int dag = 0; dag < 25; ++dag)
		{
			for (nabo::By& b : g.utland.byer) { g.utland.brukt[nabo::Mat] += b.lager[nabo::Mat]; b.lager[nabo::Mat] = 0; } for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 30);
			const size_t foer = g.folk.size(); Juks::Fram(g, 1); bool flukt = false; for (const auto& l : g.bynytt) flukt |= l.slag == Nyhet::Flyktninger; g.bynytt.clear();
			for (size_t i = foer; i < g.folk.size(); ++i) if (const Folk& f = g.folk[i]; f.bynr)
			{
				++fremmede; const nabo::By* by = g.Fodebyen(f); KREV(by != nullptr, hvor + ": fødebyen er borte"); if (!by) continue;
				KREV(f.utseende == folkelag::Innbygger(*Bygd::Deler, {by->fro, by->biom}, f.bynr, f.alder).utseende, hvor + ": en innflytter ser annerledes ut enn i byen"); KREV(f.barn || g.Bakgrunn(f).find(by->navn) != std::string::npos, hvor + ": bakgrunnen nevner ikke byen");
			}
			if (flukt) { if (senger) { kom += int(g.folk.size() - foer); for (size_t i = foer; i < g.folk.size(); ++i) if (g.folk[i].barn) { ++barn; KREV(g.Finn(std::max(g.folk[i].mor, g.folk[i].far)) && g.folk[i].figur.rfind("barn", 0) == 0, hvor + ": et barn uten voksen eller med feil figur"); } } else ++uten; }
			if (!senger) KREV(g.folk.size() <= foer, hvor + ": noen flyttet inn uten senger"); Regnskap(g, hvor); std::set<std::string> navn; for (const Folk& f : g.folk) KREV(navn.insert(f.navn).second, hvor + ": to heter det samme");
		}
		Bygd to; const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s, hvor + ": lagringen er ikke lik"); for (const Folk& f : g.folk) if (const Folk* t = to.Finn(f.id)) KREV(t->fodeby == f.fodeby && t->bynr == f.bynr, hvor + ": fødebyen ble ikke lagret");
	}
	printf("  %d er født i en annen by\n", fremmede); printf("  %d flyktninger flyttet inn, %d av dem barn. %d ganger var det ikke plass\n", kom, barn, uten); KREV(fremmede > 10, "for få fra andre byer til å prøve fødebyen"); KREV(kom > 10 && barn > 0 && uten > 3, "for få flyktninger til å prøve noe");
}

// Bygder fra før byene fantes: får dem når de lastes. Dalen er for liten
static void Gamle()
{
	Bygd dal; dal.NyDal(1); for (int i = 0; i < 2 * DOGN; ++i) dal.Tikk(); KREV(dal.utland.byer.empty() && dal.bynytt.empty(), "dalen har ingen andre byer"); Bygd liten; liten.NyVerden(3, 5); KREV(liten.utland.byer.empty(), "et lite land har ingen andre byer");
	Bygd g; g.NyVerden(5, 41); for (int i = 0; i < DOGN; ++i) g.Tikk(); std::string s = g.Lagre(); const size_t fra = s.find(" " + g.folk[0].navn + " "); KREV(fra != std::string::npos, "fant ikke folket");
	// klipper ut det nye, så den ser ut som en lagring med merket før
	const size_t a = s.rfind("BYER "), l = s.rfind("LIV "), k = s.rfind("SUM "), b = s.rfind("KNAUS"); KREV(a != std::string::npos && l != std::string::npos, "fant ikke byene"); if (a == std::string::npos) return; s = "GARD15" + s.substr(6, a - 6) + s.substr(l, k - l) + s.substr(b);
	Bygd to; KREV(to.Last(s) && to.utland.byer.size() == g.utland.byer.size() && to.folk.size() == g.folk.size(), "en eldre verden skal få byene når den lastes"); for (int i = 0; i < 4 * DOGN; ++i) to.Tikk(); Regnskap(to, "eldre verden"); KREV(!to.dagbok.linjer.empty(), "ingen kom til den eldre verdenen");
}

int main()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) Bygd::Deler = k; else KREV(false, "fant ikke folk.txt. Kjør fra prosjektroten");
	VentPaaBud(); Egenreise(); Uker(); Stedet(); Flukt(); Gamle(); printf("naboskap: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
