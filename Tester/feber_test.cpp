// Prøver feberen inne i bygda: hvem som holder sengen, varsler før noen dør, varene, tempoet og lagring midt i det hele. Reglene for selve feberen prøves i sykdom_test.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v];
	for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke");
}
static Bygd Dal(uint32_t fro)
{
	Bygd g; g.NyDal(fro); const int x = g.folk[0].x, y = g.folk[0].y; for (int i = 0; i < 4; ++i) g.NyFolk("G" + std::to_string(i), x, y);
	for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { g.GiVarer(id, KAAL, 100); g.GiVarer(id, VED, 100); break; }
	for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Hogg);
	return g;
}

// Veden brennes, så lageret aldri er fullt og det alltid er noe å gjøre
static void Steg(Bygd& g) { if (g.tikk % 250 == 0) for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager && t.varer[VED] > 40) { g.brukt[VED] += t.varer[VED] - 40; t.varer[VED] = 40; } g.Tikk(); }

// Den syke går til sengs, legger fra seg det hen bærer, og arbeider igjen når feberen er over
static void Sengen()
{
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g = Dal(fro); for (int t = 0; t < 900; ++t) Steg(g);
		const int id = g.folk[0].id; { Folk& f = *g.Finn(id); f.syk.tyngde = 60; if (!f.antall) { f.vare = VED; f.antall = 2; g.laget[VED] += 2; } f.plan = Plan(); f.bane.clear(); f.neste = 0; }
		KREV(g.Feber(*g.Finn(id)).rfind("Very ill", 0) == 0 && g.Feber(g.folk[1]).empty(), "sengen: kortet skal si hvor syk hen er");
		int seng = 0, arbeid = 0, n = 0; const int dag = g.Dag();
		while (g.Dag() == dag) { Steg(g); const Folk& f = *g.Finn(id); if (g.Natt()) continue; ++n; seng += g.Gjoremaal(f) == "Sick in bed"; arbeid += f.plan.gjor == Gjor::Arbeid; if (g.tikk % 500 == 0) Regnskap(g, "sengen"); }
		KREV(!arbeid && !g.Finn(id)->antall, "sengen: den syke skal ikke arbeide eller bære"); KREV(seng * 10 > n * 6, "sengen: den syke skal ligge det meste av dagen, lå " + std::to_string(seng) + " av " + std::to_string(n));
		g.Finn(id)->syk = {}; int igjen = 0; for (int t = 0; t < 2 * DOGN; ++t) { Steg(g); if (const Folk* f = g.Finn(id)) igjen += f->plan.gjor == Gjor::Arbeid; } KREV(igjen > 0, "sengen: den friske skal arbeide igjen"); Regnskap(g, "frisk igjen");
	}
}

static void Arbeider()
{
	Bygd g = Dal(3); g.sykvalg = sykdom::Valg::Arbeid; for (int t = 0; t < 900; ++t) Steg(g); const int a = g.folk[0].id, b = g.folk[1].id; g.Finn(a)->syk.tyngde = 50; g.Finn(b)->syk.tyngde = 90; g.Finn(b)->syk.ligger = true; for (int id : {a, b}) { Folk& f = *g.Finn(id); f.plan = Plan(); f.bane.clear(); f.neste = 0; }
	int na = 0, nb = 0; const int dag = g.Dag(); while (g.Dag() == dag) { Steg(g); na += g.Finn(a)->plan.gjor == Gjor::Arbeid; nb += g.Finn(b)->plan.gjor == Gjor::Arbeid; }
	KREV(na > 0, "arbeid: den syke skal arbeide når bygda ber om det"); KREV(!nb, "arbeid: den som er kritisk, ligger uansett"); Regnskap(g, "arbeid");
}

// Et helt utbrudd fra fem syke: ingen dør uten å ha vært kritisk morgenen før, høyst én om dagen, og alle varslene kommer
static void Utbrudd()
{
	int doede = 0, smittet = 0, friske = 0; for (uint32_t fro = 1; fro <= 16; ++fro)
	{
		Bygd g = Dal(fro); g.sykvalg = sykdom::Valg::Arbeid; for (int i = 0; i < 5; ++i) g.folk[size_t(i)].syk = {60, 1, 0, 0, false}; g.folk[0].alder = g.folk[1].alder = person::Skropelig(g.folk[0].person) + 2 * AARSDAGER; // de gamle er for svake uten lege, og de som arbeider, blir verre
		std::map<int, sykdom::Trinn> foer; std::map<int, int> kritisk; size_t graver = 0;
		for (int d = 0; d < 24; ++d)
		{
			for (int t = 0; t < DOGN; ++t) { if (t % 100 == 0) for (Folk& f : g.folk) { f.sult = std::max(f.sult, 9000); f.liv = {}; } if (g.tikk % DOGN == DOGN - 1) for (Folk& f : g.folk) foer[f.id] = sykdom::Trinnet(f.syk); g.Tikk(); }
			for (Folk& f : g.folk) { smittet += foer[f.id] == sykdom::Trinn::Frisk && f.syk.tyngde > 0; friske += foer[f.id] != sykdom::Trinn::Frisk && !f.syk.tyngde; }
			int naa = 0; for (; graver < g.graver.size(); ++graver) if (g.graver[graver].av == person::Dodsfall::Sykdom) { ++naa; KREV(foer[g.graver[graver].hvem.id] == sykdom::Trinn::Kritisk, "utbrudd: døde uten å være kritisk først"); const std::string navn = g.graver[graver].hvem.navn; bool sagt = false; for (auto& x : g.hendelser) sagt |= x.slag == Hendelse::Nytt && x.alvor == 2 && x.tekst.find(navn) != std::string::npos; KREV(sagt, "utbrudd: spilleren skal ha fått et alvorlig varsel"); }
			KREV(naa <= 1, "utbrudd: høyst én om dagen"); doede += naa; Regnskap(g, "utbrudd");
			if (d == 3 || d == 7) { const std::string s = g.Lagre(); Bygd k, m; KREV(k.Last(s) && k.Lagre() == s, "lagring: noe ble borte"); m.Last(s); for (int t = 0; t < DOGN; ++t) { k.Tikk(); m.Tikk(); } KREV(k.Lagre() == m.Lagre(), "lagring: samme bygd skal gå likt"); KREV(k.sykvalg == sykdom::Valg::Arbeid, "lagring: valget"); }
		}
		int voksne = 0; for (auto& f : g.folk) voksne += !f.barn; KREV(voksne >= tall::MINST_FOLK, "utbrudd: for få igjen");
	}
	printf("  utbrudd: %d smittet, %d ble friske, %d døde\n", smittet, friske, doede); KREV(smittet > 0 && friske > 0 && doede > 0, "utbrudd: noen skal smittes, bli friske og dø");
}

// En syk midt på dagen blir den samme etter lasting, og en lagring med ugyldig valg avvises
static void Lagringen()
{
	Bygd g = Dal(2); g.folk[0].syk.tyngde = 60; for (int t = 0; t < 2500; ++t) g.Tikk(); const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s), "lagring: skal kunne lastes"); for (int t = 0; t < 2 * DOGN; ++t) { g.Tikk(); k.Tikk(); } KREV(g.Lagre() == k.Lagre(), "lagring: den som spilte videre og den som lastet, skal være like");
	for (sykdom::Syk f : {sykdom::Syk{101, 1, 0, 0, false}, sykdom::Syk{-1, 0, 0, 0, false}}) { Bygd q = Dal(2); q.folk[0].syk = f; Bygd l; KREV(!l.Last(q.Lagre()), "lagring: umulig feber skal avvises"); }
	{ Bygd q = Dal(2); q.sykvalg = sykdom::Valg(7); Bygd l; KREV(!l.Last(q.Lagre()), "lagring: umulig valg skal avvises"); }
}

// Den som ligger syk om dagen, står opp for å spise like tidlig som de friske, og legger seg igjen. Er lageret tomt, blir hen liggende
static void Maten()
{
	for (uint32_t fro = 1; fro <= 6; ++fro) for (bool mat : {true, false})
	{
		Bygd g = Dal(fro); while (g.tikk % DOGN != 1200) Steg(g);
		const int id = g.folk[0].id; { Folk& f = *g.Finn(id); f.syk.tyngde = 60; f.sult = 12000; f.plan = Plan(); f.bane.clear(); f.neste = 0; } int laa = 0; for (int t = 0; t < 500; ++t) { Steg(g); const Folk& f = *g.Finn(id); laa += f.plan.gjor == Gjor::Sov && f.bane.empty(); } KREV(laa > 0, "maten: den syke ligger");
		if (!mat) for (auto& [i, t] : g.ting) for (int v : {int(KAAL), int(FISK), int(BAER)}) { g.brukt[v] += t.varer[v]; t.varer[v] = 0; }
		for (Folk& f : g.folk) f.sult = std::max(f.sult, 12000); g.Finn(id)->sult = tall::SULT_SPISER + 50; int lavest = tall::METT, igjen = 0, oppe = 0; bool spiste = false;
		for (int t = 0; t < 1500; ++t) { Steg(g); const Folk& f = *g.Finn(id); lavest = std::min(lavest, f.sult); spiste |= f.plan.gjor == Gjor::Spis && f.plan.begynt; igjen += spiste && f.plan.gjor == Gjor::Sov; oppe += f.plan.gjor != Gjor::Sov; }
		const std::string hvor = "maten: frø " + std::to_string(fro) + ", lavest " + std::to_string(lavest) + ", oppe " + std::to_string(oppe); if (mat) KREV(spiste && igjen > 0 && lavest > tall::SULT_SPISER * 3 / 4, hvor + ". Den syke skal spise i tide og legge seg igjen"); else KREV(!spiste && oppe < 300, hvor + ". Uten mat skal den syke bli liggende");
		Regnskap(g, "maten");
	}
}

// De som er ute og reiser: feberen går sin gang, følget kan bli smittet, ingen hjemme får vite det før de er tilbake, og lagringen er lik
static void Reisen()
{
	int hjemme = 0, smittet = 0, verre = 0, friske = 0, varslet = 0, reiser = 0;
	for (uint32_t fro = 1; fro <= 12; ++fro)
	{
		const std::string hvor = "reise " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 6; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL}) Juks::Gi(g, v, 40); Juks::Besok(g, nabo::Aerend::Handel, 2); g.Tikk();
		const auto kjente = byskjerm::Kjente(g.utland, g.Vi()); if (kjente.empty()) continue;
		int gods[nabo::GODS] = {}; gods[nabo::Ved] = 5; byskjerm::Svar s; s.hva = byskjerm::Svar::Sendt; s.by = kjente[0]; s.flokk = g.utland.nesteFlokk; s.folk = 3; std::copy_n(gods, int(nabo::GODS), s.tar); if (!nabo::Handle(g.utland, g.Vi(), s.by, gods, 3, nabo::Mat)) continue;
		g.Gjennomfor(s); KREV(g.Ute() == 3, hvor + ": ingen dro"); const auto ute = g.Reisende(); const int id = ute[0]; for (auto& q : g.ferder) for (Folk& f : q.folk) if (f.id == id) f.syk = {25, 0, 0, 0, false}; ++reiser; g.hendelser.clear(); std::set<int> fulgt, alvorlig;
		for (int d = 0; d < 16 && g.Ute(); ++d)
		{
			const auto foer = g.Borte(id)->syk; if (d == 1) { const std::string l = g.Lagre(); Bygd k; KREV(k.Last(l) && k.Lagre() == l, hvor + ": lagringen"); for (int t = 0; t < DOGN; ++t) { k.Tikk(); g.Tikk(); } KREV(k.Lagre() == g.Lagre(), hvor + ": går ikke likt videre"); } else for (int t = 0; t < DOGN; ++t) g.Tikk();
			for (const int q : ute) if (const Folk* f = g.Borte(q)) { if (q == id) KREV(!(f->syk == foer) || !foer.tyngde, hvor + ": feberen sto stille"); KREV(f->syk.full == 0 && sykdom::Trinnet(f->syk) < sykdom::Trinn::Kritisk, hvor + ": døende på reise"); if (f->syk.tyngde && q != id) fulgt.insert(q); if (sykdom::Trinnet(f->syk) == sykdom::Trinn::Verre) alvorlig.insert(q); for (const auto& x : g.hendelser) KREV(x.slag != Hendelse::Nytt || x.tekst.find(f->navn + " ") == std::string::npos || x.tekst.find("fever") == std::string::npos, hvor + ": ingen hjemme kan vite det"); }
		}
		smittet += int(fulgt.size()); verre += int(alvorlig.size()); KREV(!g.Ute(), hvor + ": kom ikke hjem");
		for (const int q : ute) if (const Folk* f = g.Finn(q)) { ++hjemme; if (!f->syk.tyngde) { friske += f->syk.immun > 0; continue; } bool sagt = false; for (const auto& x : g.hendelser) sagt |= x.slag == Hendelse::Nytt && x.tekst.find(f->navn) != std::string::npos; KREV(sagt, hvor + ": ingen sa fra at den som kom hjem, er syk"); varslet += sagt; }
		Regnskap(g, hvor);
	}
	printf("  %d reiser med en syk: %d smittet på veien, %d ble alvorlig syke, %d kom hjem, %d av dem friske igjen og %d fortsatt syke\n", reiser, smittet, verre, hjemme, friske, varslet); KREV(reiser > 5 && smittet > 0 && verre > 0 && hjemme > 10, "reise: for lite skjedde");
}

int main()
{
	Reisen(); Sengen(); Maten(); Arbeider(); Utbrudd(); Lagringen();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
