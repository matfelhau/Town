// Prøver alliansene: hva som skal til, hva de gir, at de tar slutt med en grunn bygda først får vite når noen har vært der, avstemningen, og lagring. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Saker.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace gard; using namespace gard::allianse;
using nabo::Nyhet; using nabo::Aerend; using byskjerm::Svar;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// Tre byer på rad: 0 er vennen vår, 1 er fienden dens, 2 er en god venn av den
static Verden Tre()
{
	Verden v; v.byer.resize(3); v.vet.resize(3); const char* navn[] = {"Oakrest", "Dunby", "Larkfield"};
	for (int i = 0; i < 3; ++i) { nabo::By& b = v.byer[size_t(i)]; b.navn = navn[i]; b.lever = b.kjenner = true; b.tillit = 50; b.x = i * 300; for (int j = 0; j < 20; ++j) b.folk.push_back({uint32_t(i + 1), j + 1, 30, Biom::Skog}); for (int j = 0; j < 3; ++j) if (j != i) b.naboer.push_back(j); nabo::Vet& k = v.vet[size_t(i)]; k.dag = 1; k.sett = k.lever = k.kjenner = true; k.tillit = 50; k.folk = 20; }
	v.Venn(0, 1) = -50; v.Venn(0, 2) = 60; return v;
}
static krigsfolk::Krigsfolk Kjente(int tall) { krigsfolk::Krigsfolk k; k.venner.push_back({7, {1u, 1}, 0, "Ada", tall}); return k; }
static std::string Alt(const Allianser& a) { std::ostringstream o; Skriv(o, a); return o.str(); }

static void Reglene()
{
	{
		Allianser a; Verden v = Tre(); const auto k = Kjente(VENNSKAP); KREV(Hindrer(a, v, k, 0, 1) == Hinder::Ingen, "alt er i orden"); KREV(Hindrer(a, v, Kjente(VENNSKAP - 1), 0, 1) == Hinder::Venn, "to må kjenne hverandre"); KREV(Hindrer(a, v, k, 1, 1) == Hinder::Venn, "vennskapet gjelder bare den ene byen");
		v.vet[0].tillit = TILLIT - 1; KREV(Hindrer(a, v, k, 0, 1) == Hinder::Tillit, "for lite tillit"); v.vet[0].kjenner = false; KREV(Hindrer(a, v, k, 0, 1) == Hinder::Ukjent, "de kjenner oss ikke"); v.vet[0].lever = false; KREV(Hindrer(a, v, k, 0, 1) == Hinder::Tom, "ingen bor der");
		KREV(Uvenner(v, 0) == std::vector<int>{1}, "fienden er kjent"); v.vet[1].dag = -1; KREV(Uvenner(v, 0).empty(), "en by ingen har hørt om, vises ikke");
	}
	{
		Allianser a; Verden v = Tre(); v.vet[0].dag = 5; Nytt n = Svaret(a, v, 0, 6); KREV(n.slag == Nytt::Sagt_ja && Gjelder(a, 0) && Tror(a, 0) && v.byer[0].alliert && v.vet[0].alliert && !v.byer[1].alliert, "de sa ja"); KREV(a.pakter[0].siden == 5, "den gjelder fra budet var der");
		Allianser b; v = Tre(); v.vet[0].tillit = 20; n = Svaret(b, v, 0, 6); KREV(n.slag == Nytt::Sagt_nei && b.Tom(), "de stolte ikke nok på oss"); v.vet[0].lever = false; n = Svaret(b, v, 0, 6); KREV(n.slag == Nytt::Sagt_nei && n.slutt == Slutt::Tom && b.Tom(), "ingen svarte"); KREV(Tekst(v, n).find("no one") != std::string::npos, Tekst(v, n));
	}
	// hver måte den kan ta slutt på. Bygda får ikke vite det før noen har vært der
	for (const Slutt hvorfor : {Slutt::Tillit, Slutt::Handel, Slutt::Angrep, Slutt::Tom}) for (const bool selv : {false, true})
	{
		Allianser a; Verden v = Tre(); Inngaa(a, v, 0, 1); int slutt = -1; const auto dag = [&](int d) { const auto l = NyMorgen(a, v, d); if (slutt < 0 && !Gjelder(a, 0)) slutt = d; return l; };
		for (int d = 2; d < 5; ++d) KREV(dag(d).empty() && Gjelder(a, 0), "ingenting skjer uten grunn");
		if (hvorfor == Slutt::Tillit) v.byer[0].tillit = TILLIT - 1; if (hvorfor == Slutt::Tom) v.byer[0].lever = false;
		if (hvorfor == Slutt::Angrep) { nabo::Flokk f; f.id = 1; f.aerend = Aerend::Angrep; f.fra = nabo::VI; f.til = selv ? 0 : 2; f.hjem = true; v.flokker.push_back(f); }
		if (hvorfor == Slutt::Handel) { for (int d = 5; d < 5 + BYTTER; ++d) { Handlet(a, v, 1, d); if (selv) Handlet(a, v, 2, d); } KREV(int(a.pakter[0].bytter.size()) == BYTTER, "bare bytter med fienden teller"); }
		for (int d = 5; d < 5 + LAVT + 3; ++d) KREV(dag(d).empty(), "bygda får vite om bruddet for tidlig"); KREV(slutt > 0 && Tror(a, 0) && v.vet[0].alliert && !v.byer[0].alliert, "den er over der, men ikke for bygda"); if (hvorfor == Slutt::Tillit) KREV(slutt == 5 + LAVT - 1, "tilliten må være lav en stund");
		v.vet[0].dag = 5 + LAVT + 3; const auto l = dag(5 + LAVT + 3); KREV(l.size() == 1 && l[0].slag == Nytt::Brutt && l[0].slutt == hvorfor && l[0].dag == slutt && !Tror(a, 0) && !v.vet[0].alliert, "nyheten skal si hvorfor"); if (l.empty()) continue;
		const std::string t = Tekst(v, l[0]); KREV(t.find("Oakrest") != std::string::npos && t.find('%') == std::string::npos && t.find('&') == std::string::npos && t.size() > 40, t); const bool svik = hvorfor == Slutt::Handel || hvorfor == Slutt::Angrep; if (selv) printf("  %s\n", t.c_str());
		KREV(Krever(a, v, 0, 20) == TILLIT + (svik ? SVIKET : 0) && Krever(a, v, 2, 20) == Krever(a, v, 0, 20), "brutte løfter huskes, også av naboene"); KREV(Krever(a, v, 0, 20 + HUSKES) == TILLIT, "men ikke for alltid"); if (svik) KREV(v.byer[0].tillit == 50 - STRAFF, "vi mister tillit når vi svikter");
	}
	{
		Allianser a; Verden v = Tre(); Inngaa(a, v, 0, 1); for (int d = 2; d < 2 + BYTTER * BYTTETID; ++d) { if (d % (BYTTETID / 2) == 0) Handlet(a, v, 1, d); KREV(NyMorgen(a, v, d).empty() && Gjelder(a, 0), "noen få bytter med lang tid mellom er greit"); }
		for (int d = 100; d < 130; ++d) { v.byer[0].tillit = d % LAVT ? TILLIT - 1 : TILLIT; NyMorgen(a, v, d); KREV(Gjelder(a, 0), "en dårlig uke er ikke nok"); }
	}
	{
		// en løper sier fra
		Allianser a; Verden v = Tre(); nabo::Flokk f; f.id = 3; f.aerend = Aerend::Angrep; f.fra = 1; f.til = nabo::VI; f.folk = 5; f.framme = 9; v.flokker.push_back(f); KREV(NyMorgen(a, v, 7).empty() && !v.flokker[0].sett, "ingen allierte, ingen varsel");
		Inngaa(a, v, 0, 7); auto l = NyMorgen(a, v, 7); KREV(l.size() == 1 && l[0].slag == Nytt::Varsler && l[0].annen == 1 && l[0].tall == 2 && v.flokker[0].sett, "de varsler"); if (!l.empty()) { printf("  %s\n", Tekst(v, l[0]).c_str()); v.vet[1].dag = -1; KREV(Tekst(v, l[0]).find("Dunby") == std::string::npos, "navnet på en ukjent by"); } KREV(NyMorgen(a, v, 8).empty(), "bare én gang");
	}
	{
		// de spør når noen truer dem
		Allianser a; Verden v = Tre(); const auto k = Kjente(30); KREV(!Spurt(a, v, k, 2, 5), "ingen venn der"); v.Venn(0, 1) = 0; KREV(!Spurt(a, v, k, 0, 5), "ingen truer dem"); v.Venn(0, 1) = -50; KREV(Spurt(a, v, k, 0, 5) && a.tilbud == 0, "de spør"); KREV(!Spurt(a, v, k, 0, 5), "bare én gang"); nabo::Bygda vi; vi.dag = 5;
		auto s = saker::Venter(v, vi, a.tilbud, a.frist); KREV(s.size() == 1 && s[0].ark == byskjerm::Ark::Allianse && s[0].by == 0 && s[0].dager == VENTER, "det står en lapp under dagen"); for (int d = 6; d <= 5 + VENTER; ++d) { NyMorgen(a, v, d); KREV(a.tilbud == 0, "de venter"); } NyMorgen(a, v, 6 + VENTER); KREV(a.tilbud < 0 && !Spurt(a, v, k, 0, 8) && Spurt(a, v, k, 0, 5 + SPOR_IGJEN), "og spør ikke igjen med en gang");
		Inngaa(a, v, 0, 12); KREV(a.tilbud < 0 && !Spurt(a, v, k, 0, 40), "en alliert spør ikke");
	}
	{
		Allianser a; Verden v = Tre(); Inngaa(a, v, 0, 1); Handlet(a, v, 1, 3); Inngaa(a, v, 2, 4); a.pakter[2].slutt = Slutt::Handel; a.pakter[2].skyld = 1; a.svik.push_back({2, 5}); a.tilbud = 1; a.frist = 9; a.spurt[1] = 7; const std::string s = Alt(a); std::istringstream i(s); Allianser b; KREV(Les(i, b, 3) && a == b && Alt(b) == s, "lagringen er lik");
		{ std::istringstream j(s); Allianser c; KREV(!Les(j, c, 2) && c.Tom(), "en by som ikke finnes"); } for (size_t n = 0; n + 2 < s.size(); ++n) { std::istringstream j(s.substr(0, n)); Allianser c; if (!Les(j, c, 3)) KREV(c.Tom(), "en ødelagt lagring skal ikke endre noe"); }
	}
}

// En bygd med en god venn i den nærmeste byen
static bool Klar(Bygd& g, uint32_t fro, int tillit = 60)
{
	g.NyVerden(fro, 41); if (g.utland.byer.empty()) return false; for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); { const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 12 && n < 4; ++r) for (int x = -r; x <= r && n < 4; x += 5) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0) ++n; }
	return Juks::Byvenn(g, 0, tillit);
}
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": en vare forsvant eller ble doblet"); }
static void Dag(Bygd& g) { for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 15); const int til = (g.tikk / DOGN + 1) * DOGN + 40; while (g.tikk < til) g.Tikk(); g.hendelser.clear(); }

// Fra forslaget til svaret, gjennom siden på skjermen
static void Budet()
{
	int ja = 0, nei = 0, ventet = 0;
	for (uint32_t fro = 1; fro <= 8; ++fro)
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd g; if (!Klar(g, fro, fro % 4 ? 60 : 42)) { KREV(false, hvor + ": ingen byer"); continue; }
		const byskjerm::Paktside p = g.Pakten(0); int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn; KREV(p.ja + p.nei == voksne && int(p.stemmer.size()) == voksne, hvor + ": alle voksne skal si noe"); for (const auto& s : p.stemmer) KREV(!s.navn.empty() && !s.hvorfor.empty(), hvor + ": en stemme uten grunn"); KREV(p.vaar == g.folk[0].navn && !p.deres.empty(), hvor + ": de to vennene");
		KREV(g.Lagre().find("ALLIANSE") == std::string::npos, hvor + ": delen er bare med når det er noe å lagre"); if (!p.hvorfor.empty()) { KREV(p.nei >= p.ja, hvor + ": " + p.hvorfor); ++nei; continue; }
		// klikker på knappen
		nabo::Bygda vi = g.Vi(); byskjerm::Omgivelser o; o.pakt = [&](int by) { return g.Pakten(by); }; byskjerm::Valg q; q.side = byskjerm::Ark::Allianse; q.by = 0; Svar u; for (const auto& k : byskjerm::Lag(g.utland, vi, g.dagbok, q, o).knapper) if (k.b == 100) { o.musx = k.x + 5; o.musy = k.y + 5; } u = byskjerm::Klikk(g.utland, vi, g.dagbok, q, o); KREV(u.hva == Svar::Sendt && u.folk == 1, hvor + ": budet ble ikke sendt"); const int venn = g.folk[0].id; g.Gjennomfor(u);
		KREV(g.Ute() == 1 && !g.Finn(venn) && g.Borte(venn), hvor + ": den som har en venn der, skal gå"); KREV(!g.Pakten(0).hvorfor.empty(), hvor + ": bare ett bud om gangen"); if (fro % 4 == 0) g.utland.byer[0].tillit = 10;
		Bygd to; const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s, hvor + ": lagringen er ikke lik mens budet er ute"); for (int d = 0; d < 6 && g.Ute(); ++d) { Dag(g); Dag(to); ++ventet; Regnskap(g, hvor); } KREV(g.Lagre() == to.Lagre(), hvor + ": en lagret bygd går ikke likt videre");
		int svar = 0, hjem = 0; for (const auto& l : g.bynytt) { svar += l.slag == Nyhet::Alliert || l.slag == Nyhet::Brutt; hjem += l.slag == Nyhet::Hjem; } KREV(g.Finn(venn) && svar == 1 && hjem == 0, hvor + ": svaret kommer med budet, én gang"); KREV(Gjelder(g.allianser, 0) == (fro % 4 != 0), hvor + ": feil svar"); ja += Gjelder(g.allianser, 0);
		if (Gjelder(g.allianser, 0)) { KREV(g.Pakten(0).alliert && std::string(byskjerm::Forholdet(g.utland, 0).navn) == "Allies", hvor + ": skjermen skal si det"); Bygd c; const std::string t = g.Lagre(); KREV(t.find("DEL ALLIANSE 1 ") != std::string::npos && c.Last(t) && c.Lagre() == t && c.utland.byer[0].alliert && c.utland.vet[0].alliert, hvor + ": alliansen skal være med i lagringen"); }
	}
	printf("  %d allianser, %d ganger sa de voksne nei, %d dager med bud på vei\n", ja, nei, ventet); KREV(ja >= 4, "for få allianser");
}

// Hvem som stemmer hva: den som har mistet noen til dem, sier nei
static void Avstemning()
{
	int snudd = 0; for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g; if (!Klar(g, fro)) continue; const auto foer = g.Stemmer(0); const auto mistet = [&](std::vector<int> hvem) { minner::Hvem av, mot; av.by = 0; mot.id = 9999; std::vector<minner::Vitne> v; for (const int h : hvem) { minner::Vitne x; x.id = h; x.naer = minner::Naer::Familie; v.push_back(x); } g.Husk(minner::Slag::Drap, av, "Oakrest", mot, "Ada", v); }; KREV(foer.svar[0].valg == 1, "den som har en venn der, sier ja"); const int id = g.folk[2].id; mistet({id}); const auto u = g.Stemmer(0);
		for (size_t i = 0; i < u.svar.size(); ++i) if (u.svar[i].id == id) { KREV(u.svar[i].valg == 0 && u.svar[i].grunn == avgjorelse::Grunn::Hevn, "den som har mistet noen, sier nei"); snudd += foer.svar[i].valg == 1; } else KREV(u.svar[i].valg == foer.svar[i].valg, "de andre mener det samme"); KREV(g.Stemmer(0).valg == u.valg, "samme dag, samme svar");
		{ std::vector<int> alle; for (const Folk& f : g.folk) alle.push_back(f.id); mistet(alle); } KREV(g.Stemmer(0).valg == 0 && !g.Pakten(0).hvorfor.empty(), "da blir det ingen allianse"); g.allianser.tilbud = 0; g.allianser.frist = g.Dag() + 2; Svar s; s.hva = Svar::Enig; s.by = 0; g.Gjennomfor(s); KREV(!Tror(g.allianser, 0), "spilleren kan ikke overstyre de voksne"); g.minnebok = {}; if (g.Stemmer(0).valg == 1) { g.Gjennomfor(s); KREV(Gjelder(g.allianser, 0) && g.allianser.tilbud < 0, "de sa ja til budet deres"); }
	}
	KREV(snudd > 0, "ingen skiftet mening");
	int tegn = 0, vippet = 0, sagt = 0 /* noen har en grunn som veier mer */; for (uint32_t fro = 1; fro <= 6; ++fro) // et tegn i bålet eller en fugl teller med, og siden sier hvilket tegn det var
	{
		Bygd g; if (!Klar(g, fro)) continue; g.aand.konto.poeng = innflytelse::TAK; for (int i = 0; i < DOGN && aand::Hindring(g, aand::Tegn::Fugl, innflytelse::Sak::Allianse) != aand::Nei::Ingen; ++i) g.Tikk(); const auto uten = g.Stemmer(0); const auto t = g.SendTegn(tegn::Motiv::SvartFugl, g.OmAllianse(0)); if (t.tanker.empty()) continue; const auto u = g.Stemmer(0); std::set<int> saa; for (const auto& q : t.tanker) if (q.poeng) saa.insert(q.folk);
		for (size_t i = 0; i < u.svar.size(); ++i) { const bool annet = u.svar[i].valg != uten.svar[i].valg || u.svar[i].poeng != uten.svar[i].poeng; KREV(annet == bool(saa.count(u.svar[i].id)), "tegnet skal bare virke på dem som så det og tror på det"); tegn += annet; vippet += u.svar[i].valg != uten.svar[i].valg; }
		for (const Folk& f : g.folk) if (!f.barn) { tegn::Tolkning q; q.folk = f.id; q.motiv = tegn::Motiv::IldSverd; q.tanke = tegn::Tanke::Uhell; q.sak = avgjorelse::Slag::Allianse; q.gjelder.by = 0; q.dag = g.Dag(); q.poeng = tegn::MEST; g.tegnbok.l.push_back(q); } for (const auto& p : g.Pakten(0).stemmer) sagt += p.hvorfor == "Saw a sword in the fire: It will end badly";
	}
	printf("  %d ble påvirket av fuglen, %d snudde\n", tegn, vippet); KREV(tegn > 0, "ingen brydde seg om fuglen"); KREV(sagt > 0, "siden skal si hvilket tegn det var");
}

// Det samme året med og uten en allianse: flere besøk, bedre bytter og ferskere nytt
static void Nytten()
{
	long long besok[2] = {}, faar[2] = {}, gir[2] = {}, gammelt[2] = {}, kjente[2] = {}, brutt = 0, holdt = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro) for (const int med : {0, 1})
	{
		const std::string hvor = "nytte " + std::to_string(fro); Bygd g; if (!Klar(g, fro, 70)) continue; g.krigsfolk.venner.clear(); if (med) Inngaa(g.allianser, g.utland, 0, g.Dag());
		for (int d = 0; d < 24; ++d)
		{
			Dag(g); Regnskap(g, hvor); for (const auto& l : g.bynytt) { besok[med] += l.by == 0 && (l.slag == Nyhet::Handler || l.slag == Nyhet::Besok); brutt += l.slag == Nyhet::Brutt; } g.bynytt.clear();
			if (const nabo::Tilbud t = g.utland.tilbud; t.by == 0) { const nabo::By& b = g.utland.byer[0]; faar[med] += 1000LL * t.faarAntall * nabo::Verdi(b, nabo::Gods(t.faar)) / (t.girAntall * nabo::Verdi(b, nabo::Gods(t.gir))); ++gir[med]; if (nabo::TaImot(g.utland, g.Vi())) { Svar s; s.hva = Svar::Byttet; s.tar[t.gir] = t.girAntall; s.faar[t.faar] = t.faarAntall; g.Gjennomfor(s); } }
			for (const int i : g.utland.byer[0].naboer) { const nabo::Vet& k = g.utland.vet[size_t(i)]; kjente[med] += k.dag >= 0; gammelt[med] += k.dag >= 0 ? g.Dag() - k.dag : 0; }
		}
		holdt += med && Gjelder(g.allianser, 0);
	}
	printf("  besøk %lld og %lld, vi får %.2f og %.2f for hver vare, nabobyer kjent %lld og %lld dager. %lld av 6 allianser holdt i to år, og bygda hørte om %lld brudd\n", besok[0], besok[1], faar[0] / 1000.0 / std::max(1LL, gir[0]), faar[1] / 1000.0 / std::max(1LL, gir[1]), kjente[0], kjente[1], holdt, brutt);
	KREV(besok[1] > besok[0], "allierte skal komme oftere"); KREV(faar[1] * gir[0] > faar[0] * gir[1] * 11 / 10, "og ta mindre betalt"); KREV(kjente[1] > kjente[0], "og fortelle om byene rundt seg");
}

// Uten juks: folk blir venner av å handle, og byer med fiender spør selv. En lagret bygd går likt videre
static void Vanlig()
{
	int venner = 0, spurt = 0, allierte = 0, klar = 0;
	for (uint32_t fro = 11; fro <= 16; ++fro)
	{
		const std::string hvor = "vanlig " + std::to_string(fro); Bygd g, to; bool har = false; if (!Klar(g, fro, 20)) continue; g.krigsfolk.venner.clear();
		for (int d = 0; d < 40; ++d)
		{
			if (const nabo::Tilbud t = g.utland.tilbud; t.by >= 0 && nabo::TaImot(g.utland, g.Vi())) { Svar s; s.hva = Svar::Byttet; s.tar[t.gir] = t.girAntall; s.faar[t.faar] = t.faarAntall; g.Gjennomfor(s); }
			if (d % 6 == 2) for (const int by : byskjerm::Kjente(g.utland, g.Vi())) { const nabo::Bygda vi = g.Vi(); int gods[nabo::GODS] = {}; gods[nabo::Mat] = std::min(24, vi.lager[nabo::Mat]); Svar s; s.hva = Svar::Sendt; s.by = by; s.folk = 3; s.flokk = g.utland.nesteFlokk; std::copy_n(gods, int(nabo::GODS), s.tar); if (nabo::Gave(g.utland, vi, by, gods, 3)) g.Gjennomfor(s); break; }
			if (g.allianser.tilbud >= 0) { ++spurt; Svar s; s.hva = Svar::Enig; s.by = g.allianser.tilbud; g.Gjennomfor(s); } for (const int by : byskjerm::Kjente(g.utland, g.Vi())) klar += Hindrer(g.allianser, g.utland, g.krigsfolk, by, g.Dag()) == Hinder::Ingen;
			if (d == 30) { const std::string s = g.Lagre(); har = to.Last(s); KREV(har && to.Lagre() == s, hvor + ": lagringen er ikke lik"); if (har) { Dag(g); Dag(to); KREV(g.Lagre() == to.Lagre(), hvor + ": går ikke likt videre"); } } else Dag(g); Regnskap(g, hvor);
		}
		venner += int(g.krigsfolk.venner.size()); for (size_t i = 0; i < g.utland.byer.size(); ++i) allierte += Gjelder(g.allianser, int(i));
	}
	printf("  uten juks: %d vennskap, %d dager der en allianse var mulig, %d bud fra dem og %d allierte etter 40 dager\n", venner, klar, spurt, allierte); KREV(venner > 10 && klar > 10, "ingen blir venner av å handle"); KREV(spurt > 0 && allierte > 0, "ingen spør oss noen gang");
}

int main()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) Bygd::Deler = k; else KREV(false, "fant ikke folk.txt. Kjør fra prosjektroten");
	Reglene(); Budet(); Avstemning(); Nytten(); Vanlig(); printf("allianse: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
