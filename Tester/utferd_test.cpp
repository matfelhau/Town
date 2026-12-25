// Prøver sjeldne steder i bygda: noen får øye på dem, går bort, tar med seg det som er der, og alt er med i lagringen. Se Utferd.cpp.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.vare == v) n += f.antall; Krev(n == g.laget[v] - g.brukt[v], hvor + ": varer er borte eller doblet"); } }

int main()
{
	int sett = 0, undersokt = 0, kart = 0, slag[steder::SLAG] = {}, funnet = 0;
	// Begge retninger langs begge akser. Seks frø dekker hele perioden for %2 og %3.
	const uint32_t land = std::getenv("GARD_ALLE_FRO") ? 10 : 6;
	for (uint32_t fro = 1; fro <= land; ++fro)
	{
		const std::string hvor = "land " + std::to_string(fro); Bygd g; g.NyVerden(fro, Bygd::STOR); Bygd to; bool harTo = false; const int dx = fro % 2 ? 1 : -1, dy = fro % 3 ? 1 : -1; std::map<int, Ting> kjent;
		const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]);
		for (int t = 1; t <= 14 * DOGN; ++t)
		{
			// fire utforskere som holder seg mette, og som sendes hver sin vei hver morgen
			for (Bygd* q : {&g, harTo ? &to : nullptr}) if (q)
			{
				for (Folk& f : q->folk) f.sult = tall::METT;
				if (t % DOGN == 300) for (size_t i = 0; i < 4 && i < q->folk.size(); ++i) q->GiOppgave(q->folk[i].id, b.x + dx * (i < 2 ? 900 : 200) * (i == 3 ? -1 : 1), b.y + dy * (i % 2 ? 900 : 100));
				q->Tikk();
			}
			for (const Hendelse& h : g.hendelser)
			{
				if (h.slag == Hendelse::Sted) { ++sett; ++slag[h.sted]; const Ting* s = g.Paa(h.x, h.y); Krev(s && s->slag == Slag::Sted && int(g.steder.poster.at(s->mengde).sted.slag) == h.sted && g.Finn(h.folk), hvor + ": feil melding om et sted"); }
				if (h.slag == Hendelse::Undersokt) { ++undersokt; Krev(!h.funn.empty() || h.sted == int(steder::Slag::Kilde), hvor + ": fant ingenting"); }
				if (h.slag == Hendelse::Kart) { ++kart; Krev(!h.funn.empty(), hvor + ": kartet mangler retning"); }
			}
			g.hendelser.clear(); to.hendelser.clear();
			if (t % 1700 == 0)
			{
				Regnskap(g, hvor); size_t antall = 0; for (const auto& [nr, p] : g.steder.poster) antall += p.sett >= 0;
				Krev(antall == g.Alle(Slag::Sted).size(), hvor + ": et sted noen har sett, står ikke på kartet");
				for (const int id : g.Alle(Slag::Sted)) { const Ting& s = g.ting.at(id); if (const auto [i, ny] = kjent.emplace(id, s); !ny) Krev(i->second.x == s.x && i->second.y == s.y, hvor + ": stedet flyttet seg"); for (int y = s.y; y < s.y + s.h; ++y) for (int x = s.x; x < s.x + s.b; ++x) Krev(!g.Fri(x, y) && !g.Vann(x, y) && !g.KanBygge(Slag::Aaker, x, y) && g.JobbPaa(x, y) == Jobb::Utforsk, hvor + ": noen kan gå gjennom eller bygge på stedet"); }
			}
			if (t == 6 * DOGN + 777) { const std::string s = g.Lagre(); Krev(to.Last(s) && to.Lagre() == s, hvor + ": lagringen endret bygda"); harTo = true; }
		}
		Krev(harTo && to.Lagre() == g.Lagre(), hvor + ": en lastet bygd spiller annerledes"); for (const int n : g.funnet) funnet += n;
		// en lagring fra før ørkenen kom: den får ørken bare langt unna alt land som er laget, og beholder det etterpå
		{
			std::string s = g.Lagre(), t = s; Krev(s.find("DEL ORKEN 1 ") != std::string::npos && s.find("DEL NYLAND 1 ") != std::string::npos, hvor + ": de nye biomene er ikke lagret");
			const auto uten = [&](std::string& l, const char* fra) { l = "GARD15" + l.substr(6, l.rfind("BYER ") - 6) + l.substr(l.rfind("LIV ")); const size_t n = l.find(fra); l.erase(n, l.find("KNAUS SLUTT") - n); }; uten(s, "DEL "); uten(t, "DEL NYLAND "); // uten kontrollsum, som da
			const size_t orken = size_t(Biom::Orken), regn = size_t(Biom::Regnskog); Bygd c, d, e; Krev(g.Startkart()->landfra[orken] == 0 && c.Last(s) && c.Startkart()->landfra[orken] >= 7, hvor + ": gammel bygd får ørken for nær"); const int ut = c.Startkart()->landfra[orken];
			Krev(c.Startkart()->landfra[regn] == ut && e.Last(t) && e.Startkart()->landfra[orken] == 0 && e.Startkart()->landfra[regn] == ut, hvor + ": en bygd med ørken, men fra før regnskogen, får den for nær");
			for (int y = 0; y < g.H; y += 8) for (int x = 0; x < g.B; x += 8) if (g.Kjent(x, y)) Krev(std::max(std::abs(x / FELTB - g.Starthjorne().x / FELTB - 1), std::abs(y / FELTH - g.Starthjorne().y / FELTH - 1)) + 6 <= ut, hvor + ": ørkenen kan komme inntil land som er laget"); Krev(d.Last(c.Lagre()) && d.Startkart()->landfra == c.Startkart()->landfra && d.Lagre() == c.Lagre(), hvor + ": grensen for ørkenen ble ikke lagret");
		}
		// en lagring fra før stedene kom: samme bygd uten dem
		std::string s = g.Lagre(); Krev(s.find("LANGT ") != std::string::npos, hvor + ": stedene er ikke lagret"); { const size_t byer = s.rfind("BYER "), liv = s.rfind("LIV "); s = "GARD15" + s.substr(6, byer - 6) + s.substr(liv); } // og fra før de andre byene kom, for da var det ingen kontrollsum
		const size_t fra = s.find("LANGT "), til = s.find("KNAUS SLUTT");
		if (g.Alle(Slag::Sted).empty()) { s.erase(fra, til - fra); Bygd c; Krev(c.Last(s) && c.steder.fro == g.steder.fro, hvor + ": en eldre lagring lar seg ikke laste"); }
		else { s.erase(fra, til - fra); Bygd c; Krev(!c.Last(s), hvor + ": et sted uten nummer ble godtatt"); }
	}
	// en liten verden, der mange av stedene rundt ligger utenfor kanten
	int rykter = 0; for (uint32_t fro = 1; fro <= 8; ++fro)
	{
		const std::string hvor = "liten verden " + std::to_string(fro); Bygd g; g.NyVerden(fro, 9); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Utforsk);
		for (int t = 0; t < 2 * DOGN; ++t) { for (Folk& f : g.folk) f.sult = tall::METT; g.Tikk(); for (const Hendelse& h : g.hendelser) rykter += h.slag == Hendelse::Kart; g.hendelser.clear(); if (t % 200 == 0) { const std::string s = g.Lagre(); Bygd c; Krev(c.Last(s) && c.Lagre() == s, hvor + ": lar seg ikke laste"); for (const Folk& f : g.folk) Krev(f.ox >= 0 && f.oy >= 0 && f.ox < g.B && f.oy < g.H, hvor + ": noen er på vei ut av verden"); } }
	}
	Krev(rykter > 0, "ingen gamle kart i de små verdenene");
	Bygd fast; fast.NyVerden(4); for (int t = 0; t < DOGN; ++t) fast.Tikk(); Krev(fast.steder.poster.empty() && fast.Lagre().find("LANGT") == std::string::npos, "det faste kartet skal ikke ha sjeldne steder");
	printf("%d steder sett, %d undersøkt, %d gamle kart, %d sjeldne ting. Slag:", sett, undersokt, kart, funnet); for (const int n : slag) printf(" %d", n); printf("\n");
	Krev(sett >= 5 && undersokt >= 3 && funnet > 0, "det er for lite å oppdage"); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
