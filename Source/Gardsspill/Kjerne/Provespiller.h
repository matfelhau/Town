#pragma once
// En tenkt spiller som følger målene og rådet på skjermen, med de samme grepene som i spillet og uten gratis varer.
// Den brukes av Tester/spiller_test.cpp og av utviklerverktøyet. Reglene kaller aldri noe herfra. Den bruker ikke tilfeldighet, så bygda spiller likt hver gang.
#include "Bygd.h"
#include <cmath>
#include <functional>
#include <queue>

namespace gard
{
// Målene er de samme som i ASkog::Mal i Flate.cpp. Endres de der, må de endres her
struct Provespiller
{
	int mal = 0, neste = 0, naadd[11] = {};
	bool glemmer = false;                      // tenker aldri på vinteren: flytter hoggerne når det er nok ved akkurat nå
	bool varsler = true;                       // svarer på det bygda sier fra om, se Varslene
	std::vector<std::pair<int, Jobb>> laant;  // de som gjør noe annet til rottene eller brannen er borte, og jobben de hadde
	int skogdag = 0;                           // sist den så etter skogen
	std::string siste;                         // det siste den gjorde, på engelsk
	static constexpr int NAER = 60, LANGT = 200, LAGER_PER_FOLK = 8; // så langt fra bålet den leter. Verden kan være enorm, så den går aldri over hele

	static bool Spredt(Slag s) { return s == Slag::Tre || s == Slag::Berg; } // dem fører ikke bygda noen liste over
	static const Ting* Naer(const Bygd& g, Slag s, int x, int y) { const Ting* b = nullptr; int d = 1 << 30; const auto se = [&](const Ting& t) { const int a = (t.x - x) * (t.x - x) + (t.y - y) * (t.y - y); if (a < d && g.Kjent(t.x, t.y)) { d = a; b = &t; } }; if (Spredt(s)) { for (auto& [i, t] : g.ting) if (t.slag == s) se(t); } else for (const int i : g.Alle(s)) se(g.ting.at(i)); return b; }
	static int Tell(const Bygd& g, Slag s) { if (!Spredt(s)) return int(g.Alle(s).size()); int n = 0; for (auto& [i, t] : g.ting) n += t.slag == s; return n; }
	static int Med(const Bygd& g, Jobb j) { int n = 0; for (auto& f : g.folk) n += f.jobb == j && !f.barn; return n; }
	// De fire første målene har hver sin person. Heter ingen det, for folk får tilfeldige navn, tas den voksne med det nummeret, så ikke én gjør alt
	// De fire som får de første målene, alltid fire ulike når det er så mange voksne. Heter noen Bo, Ned, Ada eller Ida, får de sitt eget mål, og resten går etter tur
	static std::vector<Folk*> DeFire(Bygd& g)
	{
		std::vector<Folk*> v, ut(4, nullptr); for (Folk& f : g.folk) if (!f.barn) v.push_back(&f); if (v.empty()) return {};
		const char* navn[] = {"Bo", "Ned", "Ada", "Ida"}; const auto brukt = [&](Folk* f) { return std::find(ut.begin(), ut.end(), f) != ut.end(); };
		for (size_t i = 0; i < 4; ++i) for (Folk* f : v) if (!ut[i] && f->navn == navn[i]) ut[i] = f;
		for (size_t i = 0; i < 4; ++i) for (Folk* f : v) if (!ut[i] && !brukt(f)) ut[i] = f;
		for (size_t i = 0; i < 4; ++i) if (!ut[i]) ut[i] = v[i % v.size()];
		return ut;
	}
	static bool Staar(const Folk& f) { return f.jobb == Jobb::Ingen || f.grunn == Grunn::ForKaldt || f.grunn == Grunn::IngenTomt || f.grunn == Grunn::IngenVann || f.grunn == Grunn::IngenTraer || f.grunn == Grunn::IngenStein || f.grunn == Grunn::FulltLager; }

	// Den billigste veien fra bålet til elven: det første treet som står i veien, eller -1 når det er åpent. vx, vy er vannet
	static int Vei(const Bygd& g, int& vx, int& vy) { const int tre = Vei(g, vx, vy, NAER); return vx >= 0 || std::max(g.B, g.H) <= NAER ? tre : Vei(g, vx, vy, LANGT); }
	static int Vei(const Bygd& g, int& vx, int& vy, int langt, bool gjennom = true) // gjennom trær som må hogges
	{
		const Ting* b = Naer(g, Slag::Baal, 21, 17); const int x0 = std::max(0, b->x - langt), y0 = std::max(0, b->y - langt), B = std::min(g.B, b->x + langt + 1) - x0, H = std::min(g.H, b->y + langt + 1) - y0;
		std::vector<int> d(size_t(B) * H, 1 << 30), fra(size_t(B) * H, -1); using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> k;
		const int s = (b->y + 1 - y0) * B + b->x - x0; d[s] = 0; k.push({0, s});
		while (!k.empty())
		{
			const auto [c, r] = k.top(); k.pop(); if (c > d[r]) continue;
			const int x = r % B + x0, y = r / B + y0;
			if (g.vann[size_t(y) * g.B + x]) { vx = x; vy = y; int tre = -1; for (int q = fra[r]; q >= 0; q = fra[q]) if (const Ting* t = g.Paa(q % B + x0, q / B + y0); t && t->slag == Slag::Tre) tre = t->id; return tre; }
			for (const auto& [dx, dy] : {P{1, 0}, P{-1, 0}, P{0, 1}, P{0, -1}})
			{
				const int X = x + dx, Y = y + dy, q = (Y - y0) * B + X - x0; if (X < x0 || Y < y0 || X >= x0 + B || Y >= y0 + H || !g.Kjent(X, Y)) continue;
				const Ting* t = g.Paa(X, Y); const bool tre = gjennom && t && t->slag == Slag::Tre; if (!tre && !g.vann[size_t(Y) * g.B + X] && !g.Fri(X, Y)) continue;
				if (const int p = c + (tre ? 7 : 1); p < d[q]) { d[q] = p; fra[q] = r; k.push({p, q}); }
			}
		}
		vx = vy = -1; return -1;
	}
	bool Sett(Bygd& g, Slag s)
	{
		int b, h, bx = -1, by = -1; Bygd::Storrelse(s, b, h); double best = 1e9; const Ting* l = Naer(g, Slag::Baal, 21, 17); const double hx = l->x + (s == Slag::Aaker ? -2 : 4), hy = l->y + (s == Slag::Aaker ? 4 : -4); // jordene sør for bålet, og husene nordøst
		for (int y = std::max(1, l->y - NAER); y < std::min(g.H - h, l->y + NAER); ++y) for (int x = std::max(1, l->x - NAER); x < std::min(g.B - b, l->x + NAER); ++x) { const double mx = x + b * 0.5, my = y + h * 0.5, a = std::hypot(mx - hx, my - hy) + (std::abs(mx - l->x - 0.5) < 3.6 && std::abs(my - l->y - 0.5) < 2.6 ? 20 : 0); if (a < best && g.KanBygge(s, x, y)) { best = a; bx = x; by = y; } }
		if (bx < 0 || g.Bygg(s, bx, by) < 0) return false;
		siste = s == Slag::Hus ? "Planned a house" : s == Slag::Lager ? "Planned a storage" : "Dug a field"; return true;
	}
	// Når ulvene har vært her: en fakkel ved mat som ligger mørkt
	bool Fakkel(Bygd& g)
	{
		if (!g.ulver.netter) return false;
		for (int id : g.Utsatt())
		{
			const Ting t = g.ting.at(id); const int mx = t.x + t.b / 2, my = t.y + t.h / 2; if (t.slag != Slag::Lager) continue; // hauger blir borte av seg selv
			const Ting* l = Naer(g, Slag::Fakkel, mx, my); if (l && std::hypot(l->x - mx, l->y - my) <= ulv::FAKKEL_LYS) continue; // den tennes i skumringen
			for (int d = 1; d < ulv::FAKKEL_LYS; ++d) for (int y = my - d; y <= my + d; ++y) for (int x = mx - d; x <= mx + d; ++x) if (g.KanBygge(Slag::Fakkel, x, y) && g.Bygg(Slag::Fakkel, x, y) >= 0) { siste = "Planned a torch"; return true; }
		}
		return false;
	}
	// Når bygda sier at skogen tar slutt: en skogvokterhytte der det er mest skog og stubber og ingen hytte fra før. Så to skogvoktere til hver, av dem som hogger eller er ledige
	void Skogen(Bygd& g)
	{
		if (g.Dag() != skogdag && g.Tid() != Aarstid::Vinter) // én gang om dagen er nok
		{
			skogdag = g.Dag(); const Ting b = *Naer(g, Slag::Baal, 21, 17); int best = -1, bx = -1, by = -1; const auto& tomter = g.Alle(Slag::Tomt);
			if (std::none_of(tomter.begin(), tomter.end(), [&](int id) { return g.ting.at(id).blir == Slag::Skogvokterhytte; }) && !g.Skogvarsel().empty()) for (int y = b.y - 24; y <= b.y + 24; y += 2) for (int x = b.x - 24; x <= b.x + 24; x += 2) if (g.KanBygge(Slag::Skogvokterhytte, x, y))
			{
				int n = 0; for (int id : g.Alle(Slag::Skogvokterhytte)) { const Ting& q = g.ting.at(id); if (std::abs(q.x - x) < 12 && std::abs(q.y - y) < 12) n -= 400; }
				for (int j = y - 8; j <= y + 8; ++j) for (int i = x - 8; i <= x + 8; ++i) if (const Ting* t = g.Paa(i, j); t && (t->slag == Slag::Tre || t->slag == Slag::Spire)) ++n;
				if (n > best) { best = n; bx = x; by = y; }
			}
			if (bx >= 0 && g.Bygg(Slag::Skogvokterhytte, bx, by) >= 0) siste = "Planned a forester's hut";
		}
		int mangler = 2 * Tell(g, Slag::Skogvokterhytte) - Med(g, Jobb::Skog); for (Folk& f : g.folk) if (mangler > 0 && !f.barn && (f.jobb == Jobb::Ingen || f.jobb == Jobb::Hogg) && g.GiJobb(f.id, Jobb::Skog)) { --mangler; siste = f.navn + ": " + Bygd::Tekst(Jobb::Skog); }
	}
	bool Gi(Bygd& g, Folk& f, int x, int y) { if (!g.GiOppgave(f.id, x, y)) return false; siste = f.navn + ": " + Bygd::Tekst(f.jobb); return true; }
	bool Til(Bygd& g, Folk& f, Slag s) { const Ting* t = Naer(g, s, f.x, f.y); return t && Gi(g, f, t->x, t->y); }
	bool Fisk(Bygd& g, Folk& f) { int x, y; if (Vei(g, x, y) >= 0) return g.GiJobb(f.id, Jobb::Fiske); /* et tre har vokst opp i den korteste veien, så de finner fram selv */ return x >= 0 && Gi(g, f, x, y); }

	void Gjor(Bygd& g)
	{
		const auto fire = DeFire(g); if (fire.empty() || !Naer(g, Slag::Baal, 0, 0)) return;
		Folk &bo = *fire[0], &ned = *fire[1], &ada = *fire[2], &ida = *fire[3]; int x, y;
		if (mal == 0 && bo.jobb != Jobb::Hogg) Til(g, bo, Slag::Tre);
		if (mal == 1) while (Tell(g, Slag::Aaker) < 6 && Sett(g, Slag::Aaker)) {}
		if (mal == 2 && ned.jobb != Jobb::Dyrk) Til(g, ned, Slag::Aaker);
		if (mal == 3 && ada.jobb != Jobb::Gruve) Til(g, ada, Slag::Berg);
		if (mal == 4) { if (!Tell(g, Slag::Tomt)) Sett(g, Slag::Hus); if (ida.jobb != Jobb::Bygg) Til(g, ida, Slag::Tomt); }
		if (mal == 5 && bo.grunn == Grunn::FulltLager && !Tell(g, Slag::Tomt)) Sett(g, Slag::Lager); // rådet på skjermen. Uten plass til mer ved blir treet i veien stående
		if (mal == 5) { if (const int tre = Vei(g, x, y); tre >= 0) { const Ting t = g.ting[tre]; if (bo.ox != t.x || bo.oy != t.y) Gi(g, bo, t.x, t.y); } else if (ada.jobb != Jobb::Fiske) Fisk(g, ada); }
		if (mal >= 6) Styr(g, ida);
	}
	// Rotter og brann: nok bud til det er over. Storm: ledige og fiskere hogger dagen før
	void Varslene(Bygd& g)
	{
		using V = vinterfare::Slag; const int dag = g.Dag(), t = g.tikk % DOGN; int trengs = 0; for (V s : {V::Rotter, V::Brann}) if (vinterfare::Kjent(g.farer, s, dag, t)) trengs = std::max(trengs, vinterfare::Trengs(s, int(g.folk.size())));
		if (!trengs) { for (const auto& [id, j] : laant) if (Folk* f = g.Finn(id); f && f->jobb == Jobb::Baer) g.GiJobb(id, j); laant.clear(); }
		for (Jobb j : {Jobb::Ingen, Jobb::Fiske, Jobb::Dyrk, Jobb::Bygg, Jobb::Hogg}) for (Folk& f : g.folk) if (g.Farehjelp(V::Rotter) < trengs && !f.barn && f.jobb == j && !g.Sengeliggende(f)) { laant.push_back({f.id, j}); g.GiJobb(f.id, Jobb::Baer); siste = f.navn + ": " + Bygd::Tekst(Jobb::Baer); }
		if (vinterfare::Kjent(g.farer, V::Storm, dag, t) && !g.Storm() && g.Antall(VED) < 2 * g.Vinterdager() * g.VedPerNatt()) for (Folk& f : g.folk) if (!f.barn && (f.jobb == Jobb::Ingen || f.jobb == Jobb::Dyrk)) Til(g, f, Slag::Tre);
	}
	// Etter de første målene: ledige folk får det rådet sier, og bygda får hus og jorder til de nye
	void Styr(Bygd& g, Folk& ida)
	{
		const int folk = int(g.folk.size()), M = g.Vinterdager() * g.MatPerDag(), V = (!glemmer ? g.Vinterdager() : g.Tid() == Aarstid::Vinter ? 1 : 0) * g.VedPerNatt(); const bool vinter = g.Tid() == Aarstid::Vinter; if (varsler) { Varslene(g); Skogen(g); }
		int plasser = 0, stein = 0, ved = 0; for (Slag s : {Slag::Tomt, Slag::Hus, Slag::Lager}) for (int id : g.Alle(s)) if (const Ting& t = g.ting.at(id); g.Bygges(t)) { const auto k = g.Trengs(t); ++plasser; ved += k.ved - g.Kommet(t, VED); stein += k.stein - g.Kommet(t, STEIN); }
		if (folk + 1 >= g.Sengene() && !plasser) // én seng til overs, for et par uten barn holder av den siste. Først rom og etasje, så et nytt hus
		{
			bool ny = false; for (int id : std::vector<int>(g.Alle(Slag::Hus))) for (husbygg::Del d : {husbygg::Del::RomHoyre, husbygg::Del::RomVenstre, husbygg::Del::Etasje}) if (!ny && g.ByggUt(id, d)) { ny = true; siste = husbygg::Tekst(d); }
			if (ny || Sett(g, Slag::Hus)) ++plasser;
		}
		if (!plasser) Fakkel(g);
		bool fullt = false; for (const Folk& f : g.folk) fullt |= f.grunn == Grunn::FulltLager; // når alle har en seng, er det tid til større lager
		// blir lageret for lite for så mange, som byoversikten sier fra om, venter det ikke på husene. Først større lager, så et nytt
		const bool trangt = g.Lagerplass() < LAGER_PER_FOLK * folk; bool bygges = false; for (Slag s : {Slag::Tomt, Slag::Lager}) for (int id : g.Alle(s)) if (const Ting& t = g.ting.at(id); g.Bygges(t) && (s == Slag::Lager || t.blir == Slag::Lager)) bygges = true;
		if (fullt && !bygges && (!plasser || trangt))
		{
			bool ny = false; for (int id : g.Alle(Slag::Lager)) if (g.Oppgrader(id)) { ny = true; siste = "Upgraded the storage"; break; }
			if (ny || (trangt && Sett(g, Slag::Lager))) ++plasser;
		}
		if (!vinter) while (Tell(g, Slag::Aaker) < 6 * ((folk + 3) / 4) && Sett(g, Slag::Aaker)) {}
		const auto Trengs = [&](Jobb j)
		{
			switch (j)
			{
			case Jobb::Bygg: return plasser > 0 && Med(g, j) < 1 + folk / 10;
			case Jobb::Gruve: return plasser > 0 && g.Antall(STEIN) < stein && !Med(g, j) && Tell(g, Slag::Berg) > 0;
			case Jobb::Dyrk: return !vinter && Med(g, j) < (Tell(g, Slag::Aaker) + 5) / 6;
			case Jobb::Hogg: return g.Antall(VED) < V + ved && (g.Mat() >= M || g.Antall(VED) * std::max(1, g.MatPerDag()) <= g.Mat() * std::max(1, g.VedPerNatt()));
			default: return g.Mat() < std::max(M, 7 * folk); // nok til at noen flytter inn og får barn
			}
		};
		const auto Sett1 = [&](Folk& f, Jobb j) { if (j == Jobb::Bygg) { siste = f.navn + ": " + Bygd::Tekst(j); return g.GiJobb(f.id, j); } return j == Jobb::Gruve ? Til(g, f, Slag::Berg) : j == Jobb::Dyrk ? Til(g, f, Slag::Aaker) : j == Jobb::Hogg ? Til(g, f, Slag::Tre) : Fisk(g, f); };
		for (Jobb j : {Jobb::Bygg, Jobb::Gruve, Jobb::Dyrk}) if (Trengs(j)) // de som hogger, tas når ingen er ledige
		{
			Folk* f = j == Jobb::Bygg && Staar(ida) ? &ida : nullptr; for (Folk& a : g.folk) if (!f && !a.barn && Staar(a)) f = &a;
			for (Folk& a : g.folk) if (!f && !a.barn && j == Jobb::Gruve && a.jobb == Jobb::Bygg && a.grunn == Grunn::ManglerStein) f = &a; // den som bygger, henter steinen selv når ingen andre gjør det
			for (Folk& a : g.folk) if (!f && !a.barn && j == Jobb::Bygg && a.jobb == Jobb::Gruve && g.Antall(STEIN) >= stein) f = &a; // og bygger videre når det er nok
			for (Folk& a : g.folk) if (!f && !a.barn && a.jobb == Jobb::Hogg) f = &a;
			if (f) Sett1(*f, j);
		}
		if (glemmer && !Trengs(Jobb::Hogg)) for (Folk& f : g.folk) if (!f.barn && f.jobb == Jobb::Hogg) Fisk(g, f);
		for (Folk& f : g.folk) if (!f.barn && Staar(f)) for (Jobb j : {Jobb::Hogg, Jobb::Fiske}) if (f.jobb != j && Trengs(j) && Sett1(f, j)) break;
	}
	bool Naadd(const Bygd& g) const
	{
		const int M = g.Vinterdager() * g.MatPerDag(), V = g.Vinterdager() * g.VedPerNatt(); int saadd = 0; for (auto& [i, t] : g.ting) saadd += t.slag == Slag::Aaker && t.saadd;
		switch (mal)
		{
		case 0: return g.laget[VED] >= tall::START_VED + 12;
		case 1: return Tell(g, Slag::Aaker) >= 6;
		case 2: return std::max<long long>(saadd, g.laget[KAAL] - tall::START_KAAL) >= 6;
		case 3: return g.laget[STEIN] >= 6;
		case 4: return Tell(g, Slag::Hus) >= 1;
		case 5: return g.laget[FISK] >= 6;
		case 6: return g.folk.size() >= 6 || g.Tid() >= Aarstid::Host || g.Aar() > 1;
		case 7: return g.Tid() == Aarstid::Vinter || g.Aar() > 1 || (g.Tid() == Aarstid::Host && g.Mat() >= M && g.Antall(VED) >= V);
		case 8: return g.Aar() > 1;
		case 9: return g.folk.size() >= 12;
		default: return false;
		}
	}
	void Tikk(Bygd& g, int hver) {
		while (Naadd(g)) naadd[mal++] = g.Dag();
		if (g.tikk >= neste || neste - g.tikk > hver + 1) { neste = g.tikk + hver + 1; Gjor(g); } // klokka kan være flyttet tilbake når det er en ny bygd
	}
};
}
