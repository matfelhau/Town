// Prøver at tegnene teller litt når byen blir truet og når folk på flukt vil inn, og aldri mer enn det. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
using namespace gard; using Emne = avgjorelse::Slag; using person::Akse; using krigsfolk::Nektsjanse;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static int Kast(uint32_t& r, int n) { r = r * 1664525u + 1013904223u; return int((r >> 8) % uint32_t(n)); }
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) KREV(!Juks::Avvik(g, Vare(v)), hvor + ": regnskapet for varene"); }

static void Husk(Bygd& g) { g.minnebok = {}; minner::FraHevn(g.minnebok, g.hevner, g.Dag()); } // sinnet blir til det de husker

// En bygd med ti voksne og blandede minner, som kjenner by 0 og by 1
static Bygd Klar(uint32_t fro)
{
	Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 9; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 60);
	Juks::Byvenn(g, 0, 60); Juks::Byvenn(g, 1, 60); uint32_t r = fro * 977u + 5u; for (const Folk& f : g.folk) if (Kast(r, 4) == 0) g.hevner.folk[f.id].by[Kast(r, 2)] = Kast(r, 2) ? hevn::FAMILIE : hevn::NAER_VENN; Husk(g);
	return g;
}
static void Gi(Bygd& g, Emne s, int by, tegn::Tanke t) { g.tegnbok.l.clear(); for (const Folk& f : g.folk) if (!f.barn) { tegn::Tolkning q; q.folk = f.id; q.tanke = t; q.sak = s; q.gjelder.by = by; q.dag = g.Dag(); q.poeng = tegn::MEST; g.tegnbok.l.push_back(q); } } // det sterkeste tegnet som finnes, til alle
static tegn::Tanke Tanken(Emne s, int valg) { for (int t = 0; t < int(tegn::Tanke::Antall); ++t) if (tegn::Peker(tegn::Tanke(t), s) == valg) return tegn::Tanke(t); KREV(false, "ingen tanke peker dit"); return tegn::Tanke(0); }

// Et råd kan gjøre frykten halvparten så stor, eller halvannen gang så stor. Den modige blir aldri redd av det, og den redde aldri helt trygg
static void Sjansen()
{
	krigsfolk::Krigsfolk k; hevn::Hevner h; for (const int mot : {-1, 0, 1}) for (const bool hjemme : {false, true})
	{
		person::Person p; p.trekk[int(Akse::Mot)] = mot; const int uten = Nektsjanse(k, p, 1, h, 0, hjemme); int sist = 1000;
		for (int r = -100; r <= 100; ++r) { const int n = Nektsjanse(k, p, 1, h, 0, hjemme, r); KREV(n * 2 + 2 >= uten && n * 2 <= uten * 3 + 2, "rådet veier for mye"); KREV(n <= sist, "et råd om å bli med skal ikke gjøre noen reddere"); sist = n; if (mot > 0) KREV(!n, "den modige blir ikke redd av et tegn"); if (mot < 0) KREV(n > 0, "den redde blir ikke helt trygg av et tegn"); }
		h.folk[1].by[0] = hevn::HEVN; KREV(!Nektsjanse(k, p, 1, h, 0, hjemme, -100), "den som vil ha hevn, går uansett"); h = {};
	}
}

static void Sakene()
{
	for (uint32_t fro = 1; fro <= 4; ++fro)
	{
		Bygd g = Klar(fro); const std::string hvor = "saker " + std::to_string(fro); const auto har = [&](Emne s, int by) { for (const auto& q : g.Tegnsaker()) if (q.slag == s && q.gjelder.by == by) return true; return false; };
		g.utland.vet[0].forraad = 1; KREV(har(Emne::Allianse, 0) && !har(Emne::Krig, 0) && !har(Emne::Flyktninger, 0), hvor + ": bare alliansen"); g.utland.vet[0].forraad = 0; KREV(har(Emne::Flyktninger, 0), hvor + ": en sulten by kan folk flykte fra"); g.utland.vet[0].kjenner = false; KREV(!har(Emne::Flyktninger, 0), hvor + ": de vet ikke om oss"); g.utland.vet[0].kjenner = true;
		const int skjult = Juks::Angrep(g, 3, false); KREV(skjult >= 0 && !har(Emne::Krig, skjult), hvor + ": ingen har sett dem ennå"); g.utland.flokker.back().sett = true; KREV(har(Emne::Krig, skjult) && g.Tegnsaker()[0].slag == Emne::Krig, hvor + ": angrepet haster mest");
		int klare[3]; for (const int v : {-1, 0, 1}) { g.tegnbok.l.clear(); if (v >= 0) Gi(g, Emne::Krig, skjult, Tanken(Emne::Krig, v)); const auto u = g.Stemmer(Emne::Krig, skjult); klare[v + 1] = u.stemmer[1]; KREV(u.stemmer[0] + u.stemmer[1] == int(u.svar.size()) && u.svar.size() > 5, hvor + ": alle voksne er enten klare eller nøler"); }
		KREV(klare[1] <= klare[0] && klare[0] <= klare[2], hvor + ": tegnet virker feil vei");
	}
}

// Hele slaget: tegnet når fram til dem som skal kjempe, og resten går som før
static void Angrepet()
{
	int nekter[3] = {}, voksne = 0; for (uint32_t fro = 1; fro <= 400; ++fro) for (const int v : {-1, 0, 1})
	{
		static Bygd mal[4]; static bool laget = false; if (!laget) { for (uint32_t i = 0; i < 4; ++i) { mal[i] = Klar(i + 1); for (Folk& f : mal[i].folk) f.person.trekk[int(Akse::Mot)] = f.id % 3 - 1; } laget = true; }
		Bygd& g = mal[fro % 4]; g.tegnbok.l.clear(); if (v >= 0) Gi(g, Emne::Krig, 0, Tanken(Emne::Krig, v)); krigsfolk::Krigsfolk k; k.rng = fro * 7919u; std::vector<hevn::En> alle; for (Folk& f : g.folk) { hevn::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.voksen = !f.barn; alle.push_back(e); } std::vector<int> hvem, nei; for (const Folk& f : g.folk) if (!f.barn) hvem.push_back(f.id);
		krigsfolk::Kalt(k, alle, g.hevner, hvem, 0, true, g.Dag(), nei, [&](int id) { return g.Tegnraad(Emne::Krig, 0, id); }); nekter[v + 1] += int(nei.size()); voksne += int(hvem.size());
	}
	printf("  av %d som skulle forsvare bygda, nektet %d uten tegn, %d med det sterkeste tegnet mot og %d med det sterkeste for\n", voksne / 3, nekter[0], nekter[1], nekter[2]);
	KREV(nekter[2] > 0 && nekter[2] < nekter[0] && nekter[0] < nekter[1] && nekter[1] * 10 <= nekter[0] * 18, "tegnet skal bare telle litt");
}

// Folk på flukt kommer bare inn når de fleste vil, og varene stemmer uansett
static void Flukten()
{
	int inn = 0, avvist = 0; for (uint32_t fro = 1; fro <= 6; ++fro) for (const bool sinte : {false, true})
	{
		Bygd g = Klar(fro); const std::string hvor = "flukt " + std::to_string(fro); const auto hat = [&] { g.hevner = {}; if (sinte) for (const Folk& f : g.folk) for (int by = 0; by < int(g.utland.byer.size()); ++by) g.hevner.folk[f.id].by[by] = hevn::FAMILIE; Husk(g); };
		for (int i = 0, n = 0; i < 1600 && n < 20; ++i) n += Juks::Sett(g, Slag::Hus, g.folk[0].x - 20 + i % 40, g.folk[0].y - 20 + i / 40) >= 0;
		for (int dag = 0; dag < 20; ++dag)
		{
			hat(); for (nabo::By& b : g.utland.byer) { g.utland.brukt[nabo::Mat] += b.lager[nabo::Mat]; b.lager[nabo::Mat] = 0; } for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 30);
			const auto alle = [&g] { return g.folk.size() + size_t(g.Ute()); }; const size_t foer = alle(); Juks::Fram(g, 1); int kom = 0, nei = 0; for (const auto& l : g.bynytt) if (l.slag == nabo::Nyhet::Flyktninger) ++(l.ord.find("turned away") == std::string::npos ? kom : nei); g.bynytt.clear(); // én linje når de flykter, og én til hvis de blir sendt bort
			KREV(nei <= kom, hvor + ": sendt bort uten å ha kommet"); if (sinte) KREV(nei == kom, hvor + ": ingen ville ha dem"); if (kom && nei == kom) KREV(alle() <= foer + 1, hvor + ": de ble sendt bort, men flyttet inn"); avvist += nei; inn += kom > nei && alle() > foer; Regnskap(g, hvor);
		}
		Bygd to; const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s, hvor + ": lagringen er ikke lik");
	}
	printf("  folk på flukt kom inn %d ganger, og ble sendt bort %d ganger\n", inn, avvist); KREV(inn > 3 && avvist > 3, "for få til å prøve noe");
}

// Folkene har det siste ordet. Ett tegn snur nesten aldri svaret fra dem alle, og ikke ti av det samme på én gang heller
static void Vekten()
{
	int ett = 0, mange = 0, runder = 0, rort = 0; for (uint32_t fro = 1; fro <= 40; ++fro)
	{
		Bygd g = Klar(fro); for (int i = 0; i < DOGN && aand::Hindring(g, aand::Tegn::Fugl, innflytelse::Sak::Flyktninger) != aand::Nei::Ingen; ++i) { g.aand.konto.poeng = innflytelse::TAK; g.Tikk(); }
		for (const Emne s : {Emne::Flyktninger, Emne::Allianse}) for (const int by : {0, 1})
		{
			g.tegnbok.l.clear(); const auto u = g.Stemmer(s, by);
			for (const tegn::Motiv m : {tegn::Motiv::HvitFugl, tegn::Motiv::SvartFugl})
			{
				g.tegnbok.l.clear(); g.aand = {}; for (int n = 0; n < 10; ++n) { g.aand.konto.poeng = innflytelse::TAK; KREV(!g.SendTegn(m, g.Om(s, by)).tanker.empty(), "fuglen ble ikke sendt"); const auto na = g.Stemmer(s, by); if (!n) { ett += na.valg != u.valg; for (size_t i = 0; i < u.svar.size(); ++i) rort += na.svar[i].poeng != u.svar[i].poeng; } else if (n == 9) mange += na.valg != u.valg; }
				++runder;
			}
		}
	}
	printf("  av %d avstemninger snudde %d etter én fugl, og %d etter ti. Den ene fuglen gjorde noen sikrere eller mer i tvil %d ganger\n", runder, ett, mange, rort); KREV(rort > runder / 4, "tegnet skal telle litt"); KREV(ett * 50 <= runder && mange * 10 <= runder, "tegnene skal ikke avgjøre alene");
}

int main() { Sjansen(); Sakene(); Angrepet(); Flukten(); Vekten(); printf("tegnsaker: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
