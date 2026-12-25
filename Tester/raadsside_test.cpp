// Prøver siden «Council»: at det som står der, er det samme som reglene sier, under hver styreform og i en ekte bygd.
// g++ -std=c++20 -O2 Tester/raadsside_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/raadsside && /tmp/raadsside
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Raadsside.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <set>
using namespace gard; using raadsside::Grunnlag; using raadsside::Side; using raadsside::Syn;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 30) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)

struct Regler { styre::Tilstand styre; lov::Lovbok bok; avgjorelse::Vedtakene vedtatt; operator raadsside::Regler() { return {&styre, &bok, &vedtatt}; } }; // prøvens egne, så lovene kan prøves uten en bygd

// En morgen, i den rekkefølgen reglene skal kobles til i
static std::vector<lov::Hendelse> Morgen(Regler& r, Grunnlag& g, uint32_t slump)
{
	for (const lov::Misnoye& q : lov::Misfornoyde(r.bok, r.vedtatt, g.velgere, *g.minner, g.sted, g.dag)) for (styre::Borger& b : g.borgere) if (b.id == q.id) b.urett = q.tall;
	styre::Morgen(r.styre, g.borgere, g.byen, g.dag, slump); return lov::NyMorgen(r.bok, r.vedtatt, g.velgere, *g.minner, g.sted, raadsside::Styret(r, g), g.dag);
}

// Det som alltid skal stemme, uansett hva som skjer i byen
static void Sjekk(Regler& r, const Grunnlag& g)
{
	const Regler foer = r; const Side s = raadsside::Lag(r, g); KREV(foer.styre == r.styre && foer.bok == r.bok && foer.vedtatt == r.vedtatt, "siden endret noe"); KREV(s.voksne == int(g.borgere.size()), "antallet voksne");
	KREV(s.saker.size() == r.bok.saker.size() + (r.styre.forslag.til != styre::Form::Antall), "sakene"); KREV(int(s.lover.size()) == lov::LOVER && int(s.former.size()) == styre::FORMER, "lovene og styreformene");
	for (const raadsside::Sak& q : s.saker)
	{
		int n = 0; for (const int a : q.antall) n += a; KREV(n == int(q.stemmer.size()), "stemmene er ikke talt riktig"); KREV(!q.sporsmaal.empty() && !q.forslag.empty() && !q.naa.empty() && !q.av.empty() && !q.regel.empty() && q.forslag != q.naa, "en sak mangler tekst"); for (size_t i = 1; i < q.stemmer.size(); ++i) KREV(q.stemmer[i - 1].syn <= q.stemmer[i].syn, "de som er for, skal stå først");
		std::set<int> hvem; for (const auto& a : q.stemmer) { hvem.insert(a.id); KREV(!a.hvorfor.empty(), "en stemme uten grunn"); } KREV(hvem.size() == q.stemmer.size(), "noen står der to ganger");
		const lov::Styret styret = raadsside::Styret(r, g); if (!q.styreform) for (const auto& a : q.stemmer) for (const int valg : {r.bok.saker[0].valg, lov::Gjelder(r.vedtatt, r.bok.saker[0].lov)}) { lov::Lovbok prov = r.bok; KREV(lov::Hvisk(prov, r.vedtatt, g.velgere, *g.minner, g.sted, styret, a.id, valg, g.dag) == q.KanHviske(a.id), "knappen for å hviske sier noe annet enn regelen"); }
	}
	for (const auto& l : s.lover) { int gjelder = 0, liker = 0; bool kan = false; for (int i = 0; i < int(l.valg.size()); ++i) { gjelder += l.valg[size_t(i)].gjelder; liker += l.valg[size_t(i)].liker; kan |= l.valg[size_t(i)].kan; lov::Lovbok prov = r.bok; KREV(lov::Foreslaa(prov, r.vedtatt, l.lov, i, g.sted, g.dag) == l.valg[size_t(i)].kan, "knappen for å foreslå en lov sier noe annet enn regelen"); } KREV(gjelder == 1 && liker == s.voksne && kan == l.hvorfor.empty(), "en lov " + l.navn + ": " + l.hvorfor); }
	for (const auto& f : s.former) { styre::Tilstand prov = r.styre; KREV(styre::Foresla(prov, f.form, g.dag) == f.kan, "knappen for å foreslå en styreform sier noe annet enn regelen"); KREV(f.gjelder == (f.form == r.styre.form) && (f.gjelder || f.kan || !f.hvorfor.empty()), "styreformen mangler en grunn"); }
	for (const auto& a : s.akser) { size_t n = 0; for (const auto& f : a.felt) n += f.size(); size_t med = 0; for (const auto& b : g.velgere) med += r.bok.syn.count(b.v.id); KREV(n == med && !a.venstre.empty() && !a.hoyre.empty() && !a.hvorfor.empty(), "hver voksen er én prikk"); }
	KREV(s.leder.hvem == r.styre.ledere && s.leder.stoler <= s.leder.av && s.leder.av <= s.voksne && int(s.andre.size()) <= raadsside::ANDRE, "makten"); for (size_t i = 0; i < s.andre.size(); ++i) KREV(!styre::Leder(r.styre, s.andre[i].id) && s.andre[i].tall > 0 && (!i || s.andre[i - 1].tall >= s.andre[i].tall) && !s.andre[i].linje.empty(), "de andre folk hører på");
}

int main()
{
	int avgjort = 0, bommet = 0, saker = 0, bytter = 0, hvisket = 0, snudd = 0;
	for (int f = 0; f < styre::FORMER; ++f) for (int fro = 0; fro < 3; ++fro)
	{
		uint32_t x = uint32_t(fro * 11 + f + 3) * 2654435761u; const auto kast = [&](int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return int(x % uint32_t(n)); };
		const int N = 8 + 22 * fro; std::vector<person::Person> p(static_cast<size_t>(N)); minner::Minnebok m; Regler r; r.styre.form = styre::Form(f); r.styre.mest = 60; Grunnlag g; g.minner = &m;
		for (int i = 0; i < N; ++i)
		{
			auto& q = p[size_t(i)]; q.saer = uint32_t(kast(1 << 24)); for (int k = 0; k < 3; ++k) q.trekk[kast(person::AKSER)] = kast(2) * 2 - 1; for (int k = 0; k < N; ++k) if (k != i) { q.kjente[k].tall = kast(121) - 45; if (q.kjente[k].tall > 50) q.kjente[k].nivaa = person::Forhold::Venn; }
			styre::Borger b; b.id = i; b.hvem = &q; b.alder = 40 + 2 * i; b.gammel = b.alder >= 84; b.fag = person::Fag(1 + i % 6); b.mening = kast(80) - 20; g.borgere.push_back(b); lov::Borger l; l.v.id = i; l.v.hvem = &q; l.v.gammel = b.gammel; l.v.barn = i % 3 == 0; l.alder = b.alder; g.velgere.push_back(l); g.navn[i] = "P" + std::to_string(i);
		}
		g.byen.folk = g.byen.senger = N; g.byen.veddager = 20;
		for (int dag = 1; dag <= 4 * person::AAR; ++dag)
		{
			g.dag = dag; g.byen.matdager = g.sted.byen.matdager = dag / 15 % 2 ? 2 : 14; g.sted.dommer = dag > 30;
			if (dag == 20) { minner::Hendelse h; h.slag = minner::Slag::Drap; h.dag = dag; h.av.id = 0; h.mot.id = N; h.avNavn = "P0"; h.motNavn = "Noor"; std::vector<minner::Vitne> v; for (int i = 1; i < N; ++i) { minner::Vitne w; w.id = i; w.tror.id = 0; v.push_back(w); } minner::Skjedde(m, h, v); }
			// det siden sa i går om en sak som avgjøres i dag, er det som skjer når ingenting annet hender
			Regler imorgen = r; const auto hendte = Morgen(imorgen, g, uint32_t(kast(1 << 24)));
			if (!r.bok.saker.empty() && r.bok.saker[0].dag <= dag && imorgen.styre.ledere == r.styre.ledere) { const Side s = raadsside::Lag(r, g); for (const auto& h : hendte) if (h.slag == lov::Hendelse::Vedtatt || h.slag == lov::Hendelse::Avslaatt) { ++avgjort; bommet += s.saker[0].ja != (h.slag == lov::Hendelse::Vedtatt); } }
			r = imorgen; Sjekk(r, g); saker += int(r.bok.saker.size()); bytter += r.styre.forslag.til != styre::Form::Antall;
			if (dag % 5 == 0) { lov::Foreslaa(r.bok, r.vedtatt, lov::Lov(kast(lov::LOVER)), kast(3), g.sted, dag); Sjekk(r, g); } if (dag % 13 == 0) { styre::Foresla(r.styre, styre::Form(kast(styre::FORMER)), dag); Sjekk(r, g); }
			if (dag % 3 == 0) if (const Side s = raadsside::Lag(r, g); !s.saker.empty() && !s.saker[0].styreform) for (const auto& a : s.saker[0].stemmer) if (s.saker[0].KanHviske(a.id)) { KREV(lov::Hvisk(r.bok, r.vedtatt, g.velgere, m, g.sted, raadsside::Styret(r, g), a.id, r.bok.saker[0].valg, dag), "hviskingen"); const Side e = raadsside::Lag(r, g); KREV(e.saker[0].hvisket == a.id && e.saker[0].hviskja && !e.saker[0].KanHviske(a.id), "bare én gang for hver sak"); ++hvisket; for (const auto& q : e.saker[0].stemmer) if (q.id == a.id) { KREV(q.hvisket, "merket"); snudd += q.syn == Syn::For; } break; }
			if (dag == 26) KREV(raadsside::Lag(r, g).akser[0].hvorfor == "Stricter since Noor was killed", "drapet skal synes: " + raadsside::Lag(r, g).akser[0].hvorfor);
		}
	}
	printf("  %d dager med en sak og %d med et bytte, %d avgjort, %d hvisket til, %d sa ja etterpå\n", saker, bytter, avgjort, hvisket, snudd); KREV(saker > 50 && bytter > 5 && avgjort > 20 && hvisket > 5 && snudd > 0, "prøven traff for lite"); KREV(bommet == 0, "siden spådde feil " + std::to_string(bommet) + " ganger");

	// et drap ingen vet om, røpes ikke
	{ minner::Minnebok m; minner::Hendelse h; h.slag = minner::Slag::Drap; h.dag = 1; h.motNavn = "Noor"; h.skjult = true; std::vector<minner::Vitne> v(1); v[0].id = 0; minner::Skjedde(m, h, v); person::Person q; Regler r; Grunnlag g; g.minner = &m; styre::Borger b; b.id = 0; b.hvem = &q; g.borgere = {b}; lov::Borger l; l.v.id = 0; l.v.hvem = &q; g.velgere = {l}; g.dag = 5; Morgen(r, g, 1); for (const auto& a : raadsside::Lag(r, g).akser) KREV(a.hvorfor.find("Noor") == std::string::npos, "et skjult drap ble røpet"); }

	// en ekte bygd, også når ingen har tatt over ennå og når den er stor
	Bygd b; b.NyVerden(6, 41); Regler r; KREV(raadsside::Lag(r, raadsside::Les(b)).leder.hvem.empty(), "ingen leder den første dagen"); Sjekk(r, raadsside::Les(b));
	for (int i = 0; i < 8 * DOGN; ++i) { if (i == 2 * DOGN) for (int k = 0; k < 40; ++k) Juks::NyVoksen(b, k % 2 != 0, k % 5 == 0, 0, 0); if (i % (DOGN / 4) == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(b, v, 150); b.Tikk(); if (i % DOGN == DOGN - 1) { Grunnlag g = raadsside::Les(b); Morgen(r, g, uint32_t(i)); Sjekk(r, g); } }
	const Grunnlag g = raadsside::Les(b); KREV(g.borgere.size() == g.velgere.size() && g.borgere.size() > 30 && g.byen.folk == int(g.navn.size()), "alle voksne er med"); for (const auto& v : g.borgere) KREV(v.hvem && g.navn.count(v.id), "en borger mangler"); KREV(raadsside::Lag(r, g).leder.hvem.empty() == (g.dag < r.styre.ledigTil), "en by har en leder, bortsett fra dagene etter et bytte"); // så mange folk vil bort fra de eldste

	// siden leser styret og lovene som bygda selv har, og det går slik den sier
	int byttet = 0, spaadd = 0, feilspaadd = 0, ledet = 0, lover = 0; for (int fro = 1; fro <= 6; ++fro)
	{
		Bygd a; a.NyVerden(fro, 41); const raadsside::Regler egne{&a.styret, &a.lovbok, &a.vedtatt}; a.selvstyre = selvstyre::Oppsett(fro % 3 ? selvstyre::Nivaa::Film : selvstyre::Nivaa::Av); int sistedag = a.Dag(), til = -1; bool ja = false; lov::Sak sak; bool lovja = false, lovsak = false;
		for (int i = 0; i < 24 * DOGN; ++i)
		{
			if (i == 2 * DOGN) for (int k = 0; k < 30; ++k) Juks::NyVoksen(a, k % 2 != 0, k % 5 == 0, 0, 0); if (i % (DOGN / 4) == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(a, v, 150);
			const bool snart = a.tikk % DOGN == DOGN - 1; if (snart) { const Side s = raadsside::Lag(egne, raadsside::Les(a)); til = -1; lovsak = false; for (const auto& q : s.saker) if (q.styreform) { if (a.styret.forslag.dag <= a.Dag() + 1) { til = int(a.styret.forslag.til); ja = q.ja; } } else if (a.lovbok.saker[0].dag <= a.Dag() + 1) { lovsak = true; sak = a.lovbok.saker[0]; lovja = q.ja; } }
			a.Tikk(); a.hendelser.clear(); if (a.Dag() == sistedag) continue; sistedag = a.Dag();
			if (til >= 0 && a.styret.forslag.til == styre::Form::Antall) { ++spaadd; feilspaadd += ja != (int(a.styret.form) == til); }
			if (lovsak && a.lovbok.saker.empty()) { ++lover; ++spaadd; feilspaadd += lovja != (lov::Gjelder(a.vedtatt, sak.lov) == sak.valg); }
			const Grunnlag g = raadsside::Les(a); Regler kopi{a.styret, a.lovbok, a.vedtatt}; Sjekk(kopi, g); const Side s = raadsside::Lag(egne, g); if (!(fro % 3)) for (const auto& l : s.lover) KREV(l.hvorfor == "You decide this yourself", "loven gjelder ikke der spilleren bestemmer: " + l.hvorfor);
			KREV(s.leder.hvem == a.styret.ledere, "lederen er ikke den bygda har"); for (const auto& f : s.former) KREV(f.gjelder == (f.form == a.styret.form), "styreformen er ikke den bygda har"); ledet += !s.leder.hvem.empty();
			if (sistedag % 3 == 0) lov::Foreslaa(*egne.bok, *egne.vedtatt, lov::Lov(sistedag / 3 % lov::LOVER), 1 + sistedag % 2, g.sted, a.Dag());
			for (const auto& f : s.former) if (f.kan && int(f.form) == (fro + sistedag) % styre::FORMER) { KREV(styre::Foresla(*egne.styre, f.form, a.Dag()) && a.styret.forslag.til == f.form, "forslaget nådde ikke bygda"); ++byttet; break; }
		}
	}
	printf("  %d forslag i ekte bygder, %d avgjort, %d spådd feil, ledet %d dager, %d lover avgjort\n", byttet, spaadd, feilspaadd, ledet, lover); KREV(lover >= 4 && byttet >= 6 && spaadd >= 6 && ledet > 60 && feilspaadd * 5 <= spaadd, "styret i bygda ble ikke prøvd"); // natten kan endre hva noen mener

	// innflytelsen i morgen er omtrent det bygda selv kommer fram til
	int netter = 0, vekst = 0, like = 0; for (int fro = 1; fro <= 12; ++fro) // tre bygder var for få: humøret til én person avgjorde
	{
		Bygd a; a.NyVerden(fro, 41); Provespiller spiller; int kveld = a.aand.konto.dag; for (int i = 0; i < 12 * DOGN; ++i)
		{
			spiller.Tikk(a, 100); const int foer = a.aand.konto.poeng; const raadsside::Vekst v = raadsside::Innflytelsen(a); a.Tikk(); a.hendelser.clear(); if (a.aand.konto.dag == kveld) continue;
			kveld = a.aand.konto.dag; ++netter; vekst += v.inn; const int galt = std::abs(a.aand.konto.poeng - foer - v.inn); like += !galt; KREV(galt <= 1, "innflytelsen vokste med " + std::to_string(a.aand.konto.poeng - foer) + ", ikke " + std::to_string(v.inn)); // morgenen selv kan endre humøret til en eller to
		}
	}
	KREV(netter >= 120 && vekst > 0 && like * 5 >= netter * 4, "innflytelsen ble ikke prøvd: " + std::to_string(netter) + " netter, " + std::to_string(vekst)); printf("  innflytelsen er sagt helt riktig %d av %d morgener\n", like, netter);
	const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) raadsside::Lag(r, raadsside::Les(b)); printf("  siden tar %.2f ms med %d voksne\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20, int(g.borgere.size()));
	printf("raadsside_test: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
