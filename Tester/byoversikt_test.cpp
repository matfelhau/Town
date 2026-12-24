// Prøver byoversikten: at tallene er de samme som i bygda, at sakene og rådene kommer og går når de skal, og at teksten er riktig. Kjør fra roten av repoet
#include "../Source/Gardsspill/Kjerne/Byoversikt.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
using namespace gard; using namespace gard::byoversikt;
static long long sjekker = 0; static int feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static Forraad Rolig(const Bygd& b) { Forraad f; f.vinter = b.Tid() == Aarstid::Vinter; f.tilVinter = b.DagerTilVinter(); f.dager = b.Vinterdager(); f.mat = f.ved = 1000; f.matPerDag = 30; f.vedPerNatt = 10; return f; } // nok av alt
static const Kort* Finn(const Oversikt& o, Trykk g) { for (const Kort& k : o.kort) if (k.gjor == g) return &k; return nullptr; }
static const Raad* Raadet(const Oversikt& o, const char* ord) { for (const Raad& r : o.raad) if (r.tittel.find(ord) != std::string::npos) return &r; return nullptr; }
static bool Engelsk(const std::string& s) { return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return c >= 32 && c < 127; }); }

// Et bud og to som bærer en gave. De bor her fortsatt, men er ikke med i gruppene hjemme.
static void Reise()
{
	Bygd b; Juks::Lag(b, Juks::Oppsett::Stor, 4567, 41);
	while (b.folk.size() < 42 && Juks::NyVoksen(b, true, false, b.folk[0].x, b.folk[0].y) >= 0) {}
	auto tell = [](const Bygd& g, int ute) {
		const auto o = Lag(g, Rolig(g), true);
		KREV(o.folk == 42 - ute && o.paaReise == ute && o.folk + o.paaReise == g.TilTrinn().folk, "hjemme og på reise gir bytrinnets folketall");
		KREV(int(o.grupper[0].folk.size() + o.grupper[1].folk.size() + o.grupper[2].folk.size()) == o.folk && o.humor[0] + o.humor[1] + o.humor[2] == o.folk, "grupper og humør gjelder de hjemme");
		for (const auto& gruppe : o.grupper) for (const auto& h : gruppe.folk) KREV(!g.Borte(h.id), "ingen på reise står også hjemme");
	};
	tell(b, 0);
	for (int i : {0, 1})
	{
		nabo::Se(b.utland, i, b.Dag());
		byskjerm::Svar s; s.hva = byskjerm::Svar::Sendt; s.by = i; s.folk = i + 1; s.flokk = b.utland.nesteFlokk; s.tar[nabo::Ved] = i;
		const bool sendt = i ? nabo::Gave(b.utland, b.Vi(), i, s.tar, s.folk) : nabo::Bud(b.utland, b.Vi(), i);
		KREV(sendt, "reisen må kunne starte"); if (!sendt) return;
		b.Gjennomfor(s); tell(b, i ? 3 : 1);
	}
	Bygd lest; const bool ok = lest.Last(b.Lagre()); KREV(ok, "last mens begge flokkene er ute"); if (ok) tell(lest, 3);
}

int main()
{
	Reise();
	Bygd b; b.NyVerden(7, Bygd::STOR); Oversikt o = Lag(b, Rolig(b), false);
	KREV(o.tid == "Year 1, Spring. The first day.", "den første dagen: " + o.tid); KREV(o.folk == 4 && o.grupper[1].folk.size() + o.grupper[2].folk.size() == 4 && o.grupper[0].folk.empty(), "fire voksne i starten");
	KREV(o.kort.empty(), "ingen saker når det er nok av alt"); KREV(o.mat.nok && o.ved.nok && o.mat.klarer == o.mat.av && o.mat.tekst == "Enough until spring", "nok til våren: " + o.mat.tekst);
	const Raad* r = Raadet(o, "bed"); KREV(r && r->gjor == Trykk::Bygg && r->tittel == "4 people have no bed", "ingen har seng den første dagen"); r = Raadet(o, "job"); KREV(r && r->gjor == Trykk::Person && r->tittel == "4 people have no job" && b.Finn(r->folk) && b.Finn(r->folk)->jobb == Jobb::Ingen, "i en liten bygd åpnes kortet til en som ikke har jobb");
	r = Raadet(Lag(b, Rolig(b), true), "job"); KREV(r && r->gjor == Trykk::Folk, "i en stor bygd åpnes folkelisten");

	// tomt for mat lenge før vinteren, og så for lite av begge deler like før den
	Forraad f = Rolig(b); f.tilVinter = 8; f.mat = 10; f.ved = 0; f.manglerVed = 30; f.manglerMat = 60; o = Lag(b, f, false);
	KREV(o.kort.size() == 1 && o.kort[0].gjor == Trykk::Fisk && o.kort[0].tittel == "Almost no food" && o.kort[0].knapp == "Send 2 to fish", "veden haster ikke om våren, men det gjør maten");
	f.tilVinter = 2; o = Lag(b, f, false); KREV(o.kort.size() == 2 && o.kort[0].gjor == Trykk::Hogg && o.kort[1].gjor == Trykk::Fisk, "det som rekker kortest, står først");
	if (o.kort.size() == 2) { KREV(o.kort[0].frist == "Winter in 2 days", o.kort[0].frist); KREV(o.kort[0].tekst == "We need 30 more wood to stay warm until spring. 4 people have no job.", o.kort[0].tekst); KREV(o.kort[1].tekst == "We need 60 more food to eat until spring. 4 people have no job.", o.kort[1].tekst); }
	KREV(!Raadet(o, "job"), "de ledige nevnes bare ett sted"); KREV(o.ved.klarer == 0 && !o.ved.nok && o.ved.tekst.find("30 more needed") != std::string::npos, o.ved.tekst);
	f.ved = 25; f.dager = 3; f.vinter = true; f.manglerVed = 5; o = Lag(b, f, false); KREV(o.ved.klarer == 2 && o.ved.av == 3 && o.ved.tekst == "Lasts 2 of 3 nights. 5 more needed" && o.ved.kort == "5 more needed", o.ved.tekst); KREV(!o.kort.empty() && o.kort[0].frist == "Winter, 3 days left", "fristen om vinteren");
	for (Folk& p : b.folk) p.jobb = Jobb::Fiske; o = Lag(b, f, false); KREV(!o.kort.empty() && o.kort[0].knapp.empty() && o.kort[0].gjor == Trykk::Ingen, "uten ledige og uten liste er det ingen knapp"); o = Lag(b, f, true); KREV(Finn(o, Trykk::Folk) && !Raadet(o, "job"), "uten ledige åpnes folkelisten");

	// store og små bygder gjennom et helt år: tallene går alltid opp, og ingenting endres av å se på dem
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd s; s.NyVerden(fro, Bygd::STOR); for (int i = 0; i < int(fro) * 6; ++i) Juks::NyVoksen(s, i % 2, i % 5 == 0, s.folk[0].x, s.folk[0].y); for (int i = 0; i < int(fro); ++i) Juks::NyttBarn(s, s.folk[size_t(i)].id, s.folk[0].x, s.folk[0].y);
		for (size_t i = 0; i < s.folk.size(); ++i) if (!s.folk[i].barn) s.GiJobb(s.folk[i].id, i % 3 ? Jobb::Fiske : Jobb::Hogg);
		for (int t = 0; t < 12 * DOGN; ++t)
		{
			if (t % (DOGN / 3) == 0)
			{
				if (t % (2 * DOGN) == 0) for (int v = 0; v < VARER; ++v) Juks::Gi(s, Vare(v), 200);
				Forraad q = Rolig(s); q.mat = s.Mat(); q.ved = s.Antall(VED); q.manglerMat = std::max(0, q.dager * q.matPerDag - q.mat); q.manglerVed = std::max(0, q.dager * q.vedPerNatt - q.ved);
				const std::string for_ = s.Lagre(); const Oversikt a = Lag(s, q, true); KREV(s.Lagre() == for_, "oversikten endrer ingenting");
				size_t n = 0; int hum[3] = {}; for (const Gruppe& g : a.grupper) { n += g.folk.size(); for (const Hode& h : g.folk) { ++hum[h.humor]; KREV(s.Finn(h.id) && Humortrinn(s.Humor(*s.Finn(h.id))) == h.humor, "humøret er som hos personen"); } }
				KREV(int(n) == a.folk && a.folk == int(s.folk.size()) && a.humor[0] == hum[0] && a.humor[1] == hum[1] && a.humor[2] == hum[2] && hum[0] + hum[1] + hum[2] == a.folk, "alle er med nøyaktig én gang");
				KREV(int(a.kort.size()) <= KORT && int(a.raad.size()) <= RAAD, "aldri for mange"); KREV(std::is_sorted(a.kort.begin(), a.kort.end(), [](const Kort& x, const Kort& y) { return x.fare > y.fare; }), "farene først");
				for (const Kort& k : a.kort) { KREV(Engelsk(k.tittel) && Engelsk(k.tekst) && Engelsk(k.frist), "teksten på sakene: " + k.tittel); KREV(k.knapp.empty() == (k.gjor == Trykk::Ingen), "en knapp gjør alltid noe"); if (k.gjor == Trykk::Svar) KREV(k.by >= 0 && k.ark != byskjerm::Ark::Lukket, "saken åpner noe hos byen"); }
				for (const Raad& k : a.raad) { KREV(Engelsk(k.tittel) && Engelsk(k.linje), "teksten på rådene: " + k.tittel); if (k.gjor == Trykk::Person && k.tittel.find("no job") != std::string::npos) KREV(s.Finn(k.folk) && !s.Finn(k.folk)->barn && s.Finn(k.folk)->jobb == Jobb::Ingen, "den som vises, er uten jobb"); else if (k.gjor == Trykk::Person) KREV(s.Finn(k.folk) && !Humortrinn(s.Humor(*s.Finn(k.folk))), "den som vises, er misfornøyd"); }
				KREV(!!Raadet(a, "unhappy") == (a.humor[0] > 0) || int(a.raad.size()) == RAAD, "de misfornøyde nevnes"); KREV(a.mat.klarer <= a.mat.av && a.ved.klarer <= a.ved.av && a.mat.klarer >= 0, "stolpene holder seg innenfor");
				KREV(a.naboer.size() == byskjerm::Kjente(s.utland, s.Vi()).size(), "alle kjente byer er med"); for (const Naboby& y : a.naboer) KREV(Engelsk(y.navn) && Engelsk(y.sett) && Engelsk(y.forhold), "teksten på naboene");
			}
			s.Tikk(); s.hendelser.clear(); if (s.folk.empty()) break;
		}
	}
	// fulle lagre
	Bygd l; l.NyVerden(3, Bygd::STOR); if (l.Alle(Slag::Lager).empty()) Juks::Sett(l, Slag::Lager, l.folk[0].x + 4, l.folk[0].y + 4); Juks::Gi(l, STEIN, 100000); Juks::Sett(l, Slag::Hus, l.folk[0].x - 6, l.folk[0].y + 4); o = Lag(l, Rolig(l), true); r = Raadet(o, "full of stone"); KREV(r && r->gjor == Trykk::Bygg && r->ikon == "i_1", "et fullt lager gir et råd");
	// en stor bygd uten ved og mat: rådene deler på de ledige, og sender ikke flere enn det trengs
	{
		Bygd s; s.NyVerden(7, Bygd::STOR); for (int i = 0; i < 90; ++i) Juks::NyVoksen(s, i % 2, false, s.folk[0].x, s.folk[0].y); const int alle = int(s.folk.size()); Forraad q = Rolig(s); q.tilVinter = 3; q.dager = 3; q.ved = q.mat = 0; q.vedPerNatt = 60; q.matPerDag = 280; q.manglerVed = 180; q.manglerMat = 840;
		o = Lag(s, q, true); const Kort *v = Finn(o, Trykk::Hogg), *m = Finn(o, Trykk::Fisk); KREV(v && m && v->antall == 2 && m->antall == 32, "så mange som trengs: " + (v && m ? v->knapp + ", " + m->knapp : std::string()));
		for (int i = 0; i < 2; ++i) s.GiJobb(s.folk[size_t(i)].id, Jobb::Hogg); o = Lag(s, q, true); KREV(!Finn(o, Trykk::Hogg) && Finn(o, Trykk::Fisk) && Finn(o, Trykk::Fisk)->antall == 32, "de som er i gang, regnes med"); KREV(std::any_of(o.kort.begin(), o.kort.end(), [](const Kort& k) { return k.tekst.find("2 people are already on it.") != std::string::npos; }), "det står at noen er i gang");
		q.manglerMat = 8400; q.manglerVed = 1800; o = Lag(s, q, true); int sendt = 0; for (const Kort& k : o.kort) { sendt += k.antall; KREV(k.antall > 0 && k.knapp.find(std::to_string(k.antall)) != std::string::npos, "begge får noen: " + k.knapp); } KREV(o.kort.size() == 2 && sendt == alle - 2, "ingen regnes med to ganger");
		q.vinter = true; q.manglerMat = 0; q.manglerVed = 5; q.ved = 0; o = Lag(s, q, true); KREV(o.kort.size() == 1, "bare veden");
	}
	// de hardt sårede, til noen steller dem
	{
		Bygd s; s.NyVerden(7, Bygd::STOR); for (int i = 0; i < 4; ++i) Juks::NyVoksen(s, i % 2, false, s.folk[0].x, s.folk[0].y); lege::Saaret(s.folk[1].saar, 15); KREV(!Raadet(Lag(s, Rolig(s), true), "wounded"), "et lett sår gror av seg selv");
		lege::Saaret(s.folk[2].saar, 60); o = Lag(s, Rolig(s), true); KREV(!o.raad.empty() && o.raad[0].tittel == "1 person is badly wounded" && o.raad[0].gjor == Trykk::Bygg, "uten hytte: bygg en, og det står først");
		int h = -1; for (int q = 0; q < 900 && h <= 0; ++q) h = Juks::Sett(s, Slag::Legehytte, s.folk[0].x - 15 + q % 30, s.folk[0].y - 15 + q / 30); KREV(h > 0, "ikke plass til hytta"); o = Lag(s, Rolig(s), true); KREV(!o.raad.empty() && o.raad[0].gjor == Trykk::Folk && o.raad[0].linje == "Nobody works as a healer", "med hytte: noen må bli lege"); KREV(Lag(s, Rolig(s), false).raad[0].gjor == Trykk::Ingen, "uten liste er det ingenting å åpne");
		const int lege = s.folk[3].id; KREV(h > 0 && s.GiOppgave(lege, s.ting.at(h).x, s.ting.at(h).y) && !Raadet(Lag(s, Rolig(s), true), "wounded"), "med en lege på plass"); lege::Saaret(s.Finn(lege)->saar, 80); KREV(Raadet(Lag(s, Rolig(s), true), "2 people are badly wounded"), "legen er såret selv");
	}
	printf("byoversikt: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
