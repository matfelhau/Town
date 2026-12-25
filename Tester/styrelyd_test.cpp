// Lyden til den som styrer byen (Kjerne/Styrelyd): hver hendelse i Styre.* gir lyden sin én gang, og ingenting annet gjør det.
// g++ -std=c++20 -O2 -pthread Tester/styrelyd_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/styrelyd && /tmp/styrelyd
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Kailyd.h"
#include "../Source/Gardsspill/Kjerne/Styrelyd.h"

#include <algorithm>
#include <cstdio>
#include <string>

using namespace gard; using klang::Effekt; using styre::Form; using H = styre::Hendelse;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }
using Lyder = std::vector<klang::Lytter::Hendelse>;
static bool Har(const Lyder& l, Effekt e) { return std::any_of(l.begin(), l.end(), [&](const auto& h) { return h.lyd == e; }); }

// Det som høres, skal være det samme som reglene sier hendte. a er styret før morgenen
static void Sammenlign(const styre::Tilstand& a, const styre::Tilstand& b, const styre::Dagen& d, const std::string& hvor, int* sett)
{
	const auto hendte = [&](H::Slag s) { return std::any_of(d.hendt.begin(), d.hendt.end(), [&](const H& h) { return h.slag == s; }); }; for (const H& h : d.hendt) ++sett[h.slag];
	const Lyder l = klang::Styrelyd(a, b); const bool oppror = hendte(H::Oppror) || hendte(H::OpprorSlatt), stort = oppror || hendte(H::Byttet) || hendte(H::NyLeder) || hendte(H::Gjenvalgt) || hendte(H::Avvist);
	Krev(Har(l, Effekt::Oppror) == oppror, hvor + ": opprør"); Krev(Har(l, Effekt::Styreform) == hendte(H::Byttet), hvor + ": ny styreform"); Krev(Har(l, Effekt::Leder) == hendte(H::NyLeder), hvor + ": ny leder");
	if (hendte(H::Gjenvalgt) || (hendte(H::Avvist) && !hendte(H::Byttet))) Krev(Har(l, Effekt::Stemt), hvor + ": et valg er avgjort"); if (!stort) Krev(!Har(l, Effekt::Stemt) || b.form == Form::Raad, hvor + ": et valg som ikke var der"); // rådet kan bli valgt på nytt uten at noen er nye
	Krev(Har(l, Effekt::Protest) == (hendte(H::Protest) && !stort && !Har(l, Effekt::Stemt)), hvor + ": protest"); if (hendte(H::Protest)) Krev(!l.empty(), hvor + ": protesten ble borte"); for (size_t i = 0; i < l.size(); ++i) for (size_t j = 0; j < i; ++j) Krev(l[i].lyd != l[j].lyd, hvor + ": to like");
	Krev(klang::Styrelyd(b, b).empty(), hvor + ": samme dag"); for (const H& h : d.hendt) if (klang::HarLyd(h.slag)) Krev(!l.empty(), hvor + ": verken lyd eller feillyd");
}

// Mange byer med ulike styreformer, og folk som blir lei
static void Reglene()
{
	int sett[H::Antall] = {}; for (int fro = 1; fro <= 60; ++fro)
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u, 41); for (int i = 0; i < 30; ++i) Juks::NyVoksen(g, i % 2 != 0, i % 6 == 0, 0, 0); auto folk = g.Borgerne(); styre::Byen b = g.Styrebyen(); b.folkene.fill(true); styre::Tilstand t; t.mest = 60; t.krig = true; t.form = Form(fro % styre::FORMER);
		for (int dag = 1; dag <= 200; ++dag)
		{
			const int sinte = fro % 3; b.sultet = sinte && dag % 40 > 20; b.angrepet = dag % 53 == 0; if (sinte && dag % 17 == 0) for (int f = 0; f < styre::FORMER; ++f) if (styre::Foresla(t, Form((f + fro + dag) % styre::FORMER), dag)) break;
			if (sinte && dag % 60 > 45) for (auto& [id, h] : t.folk) if (!styre::Leder(t, id)) { const bool mot = sinte == 1 || (id + fro) % 2; h.tillit = mot ? -90 : 80; h.dager = mot ? std::max(h.dager, 12) : 0; } if (sinte && dag % 31 == 0 && !t.ledere.empty() && folk.size() > 12) std::erase_if(folk, [&](const auto& p) { return p.id == t.ledere[0]; });
			const styre::Tilstand foer = t; const auto d = styre::Morgen(t, folk, b, dag, uint32_t(dag * 7919 + fro)); Sammenlign(foer, t, d, "by " + std::to_string(fro) + " dag " + std::to_string(dag), sett);
		}
	}
	// en høvding som de fleste liker, mot de modige som ikke gjør det
	for (int fro = 1; fro <= 12; ++fro)
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u, 41); for (int i = 0; i < 30; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); int nr = 0; for (Folk& f : g.folk) f.person.trekk[int(person::Akse::Mot)] = nr++ % 5 < 2 ? 1 : 0; const auto folk = g.Borgerne(); styre::Byen b = g.Styrebyen(); styre::Tilstand t; t.form = Form::Hovding; styre::Morgen(t, folk, b, 1, 1);
		for (const auto& p : folk) if (!styre::Leder(t, p.id)) { const bool mot = p.hvem->trekk[int(person::Akse::Mot)] > 0; t.folk[p.id] = {mot ? -100 : 100, mot ? 30 : 0, mot ? 100 : 0, mot ? styre::Motstand::Oppror : styre::Motstand::Ingen}; }
		const styre::Tilstand foer = t; const auto d = styre::Morgen(t, folk, b, 2, uint32_t(fro)); Sammenlign(foer, t, d, "høvding " + std::to_string(fro), sett);
	}
	printf("  reglene: %d ledere, %d gjenvalgt, %d byttet, %d avvist, %d protester, %d avsatt, %d opprør og %d slått ned\n", sett[H::NyLeder], sett[H::Gjenvalgt], sett[H::Byttet], sett[H::Avvist], sett[H::Protest], sett[H::Avsatt], sett[H::Oppror], sett[H::OpprorSlatt]);
	for (const auto s : {H::NyLeder, H::Gjenvalgt, H::Byttet, H::Avvist, H::Protest, H::Avsatt, H::Oppror, H::OpprorSlatt}) Krev(sett[s] > 2, "noe hendte for sjelden til å prøves: " + std::to_string(int(s)));
}

// I en ekte bygd: gjennom køen, etter hverandre, og uten feillyden
static void Bygda()
{
	Bygd g; g.NyVerden(3, 41); for (int i = 0; i < 12; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); klang::Kailyd l; Lyder h; double tid = 0, sist = -100; int antall[int(Effekt::Antall)] = {}, dager = 0;
	const auto morgen = [&] { g.hendelser.clear(); std::fill(std::begin(antall), std::end(antall), 0); do { g.Tikk(); h.clear(); l.Folg(g, 0, 0, 0.05, h); tid += 0.05; for (const auto& e : h) { ++antall[int(e.lyd)]; Krev(tid - sist > 4.4, "to nyheter på en gang"); sist = tid; } if (g.tikk % 400 == 0) { Juks::Mat(g, 5); Juks::Ved(g, 3); } } while (g.tikk % DOGN != DOGN - 1); ++dager; };
	const auto S = [&](Effekt e) { return antall[int(e)]; }; l.Folg(g, 0, 0, 0.05, h); for (int i = 0; i < 4 && !S(Effekt::Leder); ++i) morgen(); Krev(S(Effekt::Leder) == 1 && !g.styret.ledere.empty(), "den første lederen"); morgen(); Krev(!S(Effekt::Leder), "den samme lederen høres igjen");
	{ klang::Kailyd ny; Bygd k; k.Last(g.Lagre()); h.clear(); for (int i = 0; i < 900; ++i) { k.Tikk(); ny.Folg(k, 0, 0, 0.05, h); } Krev(!Har(h, Effekt::Leder) && !Har(h, Effekt::Stemt), "styret høres på nytt etter lasting"); }
	// et opprør mot en høvding, med mange som har fått nok
	g.styret.form = Form::Hovding; g.styret.uro = -styre::RO; for (auto& f : g.folk) if (!f.barn && !styre::Leder(g.styret, f.id)) { f.person.trekk[int(person::Akse::Mot)] = 1; g.styret.folk[f.id] = {-100, 40, 100, styre::Motstand::Oppror}; } l = klang::Kailyd(); l.Folg(g, 0, 0, 0.05, h); sist = -100; morgen();
	Krev(S(Effekt::Oppror) == 1 && S(Effekt::Leder) + S(Effekt::Styreform) >= 1, "opprøret og det som kom etter"); int sagt = 0; for (const auto& q : g.hendelser) if (q.tekst.find("uprising") != std::string::npos) { ++sagt; Krev(q.lyd && q.alvor == 2, "opprøret får feillyden også"); } Krev(sagt == 1, "opprøret ble ikke sagt");
}

int main()
{
	Reglene(); Bygda(); lov::Lovbok a, b; Krev(!klang::Lovstemt(a, b), "ingen lov er stemt over"); b.stemt[1] = 9; Krev(klang::Lovstemt(a, b), "en lov er stemt over");
	printf("styrelyd: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
