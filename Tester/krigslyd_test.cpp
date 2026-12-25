// Lyden når bygda går til krig mot en annen by (Kjerne/Krigslyd): hver ting høres én gang, følget får aldri to lyder, ingen jubler for et tap, og slaget langt borte gir ikke alarm hjemme.
// g++ -std=c++20 -O2 -pthread Tester/krigslyd_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/krigslyd && /tmp/krigslyd
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Kailyd.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace gard; using klang::Effekt; using krigstog::Hinder; using krigstog::Maal;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }

static Bygd Bygda(uint32_t fro, int voksne) { Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < voksne; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); return g; }
static int Byen(const Bygd& g) { int by = -1; long best = 1L << 40; const nabo::Bygda vi = g.Vi(); for (int i = 0; i < int(g.utland.byer.size()); ++i) if (const nabo::By& b = g.utland.byer[size_t(i)]; b.lever && b.Voksne() >= 6) if (const long d = std::max(std::labs(b.x - vi.x), std::labs(b.y - vi.y)); d < best) { best = d; by = i; } return by; }
static void Sint(Bygd& g, int by, int tall) { for (const Folk& f : g.folk) if (!f.barn) g.hevner.folk[f.id].by[by] = tall; }

struct Oret // hører det spilleren hører hjemme ved bålet, og det en som ser på slaget, hører
{
	klang::Lytter l; klang::Kailyd k; klang::Slaglytter hjemme, der; int n[int(Effekt::Antall)] = {}, ute[int(Effekt::Antall)] = {}; double tid = 0.0; bool alarm = false, fare = false, feillyd = false; int slag = 0;
	int S(Effekt e) const { return n[int(e)]; }
	void Hor(Bygd& g)
	{
		std::vector<klang::Lytter::Hendelse> h; const Ting& baal = g.ting.at(g.Alle(Slag::Baal)[0]); const double kx = baal.x, ky = baal.y; tid += 0.1;
		if (g.uteslag.flokk)
		{
			const herjing::Slag& s = g.uteslag.slag; hjemme.Folg(s, kx - g.UteslagX(), ky - g.UteslagY(), 0.1, h, true); alarm |= !h.empty() || hjemme.Fare() || hjemme.Brann() > 0.0f; h.clear();
			double x = s.B * 0.5, y = s.H * 0.5; for (const herjing::Kar& q : s.folk) if (q.gjor == herjing::Gjor::Slaass) { x = q.x; y = q.y; } der.Folg(s, x, y, 0.1, h, true); for (const auto& e : h) ++ute[int(e.lyd)]; fare |= der.Fare(); h.clear();
		}
		l.Folg(g, kx, ky, 0.1, tid, h); k.Folg(g, kx, ky, 0.1, h); for (const auto& e : h) { ++n[int(e.lyd)]; Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke"); }
		for (const byskjerm::Linje& q : g.bynytt) if (byskjerm::Haster(q) && (q.ord.find("want to go to war") != std::string::npos || q.ord.find("Our people have reached") != std::string::npos)) feillyd |= !klang::HarLyd(g, q); g.bynytt.clear();
	}
};

static void Krigene()
{
	int kriger = 0, vant = 0, stille = 0, jubel = 0, avskjed = 0, uten = 0, klinger = 0, tapUtenFalne = 0;
	for (uint32_t fro = 1; fro <= 14; ++fro) for (const int naar : {0, 1}) for (const int voksne : {14, 26}) // om morgenen, så de tar farvel, og midt på dagen, så de går med en gang
	{
		Bygd g = Bygda(fro, voksne); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro) + " med " + std::to_string(voksne) + (naar ? " midt på dagen" : " om morgenen"); nabo::Se(g.utland, by, g.Dag()); for (int t = 0; t < (naar ? DOGN / 2 : 40); ++t) g.Tikk(); Sint(g, by, 90); if (g.Krigshinder(by, Maal::Varer) != Hinder::Ingen) continue;
		Oret o; o.Hor(g); if (!g.GaaTilKrig(by, Maal::Varer)) continue; ++kriger; const bool venter = avskjed::Venter(g.avskjeder); (venter ? avskjed : uten)++; krigstog::Tog tog; int dag = -1; bool falt = false;
		for (int t = 0; t < 16 * DOGN && (dag < 0 || g.tikk - dag * DOGN < DOGN / 2); ++t)
		{
			if (g.tikk % DOGN == 0) for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 20);
			if (!g.krigsbok.tog.empty()) tog = g.krigsbok.tog[0]; const bool ute = !g.krigsbok.tog.empty(); g.Tikk(); if (ute && g.krigsbok.tog.empty()) dag = g.tikk / DOGN;
			if (g.strid.flokk) break; o.Hor(g); if (dag >= 0) falt |= std::any_of(g.graver.begin(), g.graver.end(), [&](const auto& q) { return q.dag == g.Dag() && q.av == person::Dodsfall::Angrep; });
		}
		if (g.strid.flokk || dag < 0) continue; // blir bygda angrepet i mellomtiden, er det alarmen hjemme som gjelder
		Krev(o.S(Effekt::Avmarsj) == 1, hvor + ": følget fikk " + std::to_string(o.S(Effekt::Avmarsj)) + " lyder"); Krev(o.S(Effekt::Fjernkamp) == 1, hvor + ": kampen langt borte"); Krev(!o.alarm && !o.S(Effekt::Horn) && !o.S(Effekt::Trygt), hvor + ": alarm hjemme"); Krev(!o.feillyd, hvor + ": feillyden også");
		Krev(o.fare && o.ute[int(Effekt::Klinge)] > 0 && !o.ute[int(Effekt::Trygt)], hvor + ": slaget når man ser på"); klinger += o.ute[int(Effekt::Klinge)];
		const int j = o.S(Effekt::Jubel), s = o.S(Effekt::Stillehjem); Krev(j + s == 1, hvor + ": hjemkomsten fikk " + std::to_string(j + s) + " lyder"); Krev((s == 1) == (!tog.vant || falt), hvor + ": feil lyd for hvordan det gikk"); vant += tog.vant; jubel += j; stille += s; tapUtenFalne += !tog.vant && !falt;
	}
	printf("  %d kriger, %d med avskjed og %d uten. %d vunnet: %d ganger jubel, %d stille (%d tap uten falne). %d klinger der ute\n", kriger, avskjed, uten, vant, jubel, stille, tapUtenFalne, klinger); Krev(avskjed > 3 && uten > 3 && jubel > 1 && stille > 1, "for få kriger av hvert slag");
}

// Innbyggerne foreslår det selv. Og en by de aldri nevner igjen, gir ingen lyd
static void Forslaget()
{
	int spurt = 0, lengst = 0; for (uint32_t fro = 1; fro <= 10; ++fro)
	{
		Bygd g = Bygda(fro, 14); const int by = Byen(g); if (by < 0) continue; const std::string hvor = "bygd " + std::to_string(fro); nabo::Se(g.utland, by, g.Dag()); Oret o; for (int t = 0; t < 60; ++t) { g.Tikk(); o.Hor(g); } Krev(!o.S(Effekt::Krigstale), hvor + ": ingen har foreslått noe"); Sint(g, by, 90); if (g.Krigshinder(by, Maal::Varer) != Hinder::Ingen) continue;
		const auto kjor = [&](int tikk) { for (int t = 0; t < tikk && !g.strid.flokk; ++t) { g.Tikk(); o.Hor(g); } }; for (int t = 0; t < DOGN && g.krigsbok.forslag.by != by; ++t) kjor(1); if (g.krigsbok.forslag.by != by || g.strid.flokk) continue; ++spurt; int vent = 0; while (vent < 150 && !o.S(Effekt::Krigstale)) { kjor(1); ++vent; } lengst = std::max(lengst, vent); Krev(o.S(Effekt::Krigstale) == 1 && !o.feillyd, hvor + ": forslaget, " + std::to_string(o.S(Effekt::Krigstale)) + " lyder" + (o.feillyd ? " og feillyd" : "")); Oret lastet; for (int t = 0; t < 300; ++t) { g.Tikk(); o.Hor(g); lastet.Hor(g); } Krev(o.S(Effekt::Krigstale) == 1 && !lastet.S(Effekt::Krigstale), hvor + ": forslaget høres på nytt");
	}
	printf("  %d forslag, hørt innen %.1f sekunder\n", spurt, lengst * 0.1); Krev(spurt > 3, "for få forslag");
}

// Et slag i en annen by, sett herfra: brann og ras skal ikke nå hjem, men høres for den som er der. Et angrep på bygda er som før
static void Avstanden()
{
	for (const bool ute : {false, true}) for (const double borte : {0.0, 300.0})
	{
		herjing::Slag s = herjing::NyttSlag(30, 30, 1); herjing::Hus q; q.id = 1; q.x = q.y = 10; q.b = q.h = 4; s.hus.push_back(q); klang::Slaglytter l; std::vector<klang::Lytter::Hendelse> h; l.Folg(s, 12 + borte, 12, 0.1, h, ute); s.tikk = 1; s.alarm = true; s.hus[0].nede = true; l.Folg(s, 12 + borte, 12, 0.1, h, ute);
		const std::string hvor = std::string(ute ? "ute" : "hjemme") + (borte > 0 ? ", langt borte" : ", der det skjer"); Krev(h.size() == (ute && borte > 0 ? 0u : 2u) && l.Fare() == !(ute && borte > 0), hvor); h.clear(); s.tikk = 2; s.snur = true; l.Folg(s, 12 + borte, 12, 0.1, h, ute); Krev(h.size() == (ute ? 0u : 1u) && !l.Fare(), hvor + ": når de snur");
	}
}

int main() { Avstanden(); Forslaget(); Krigene(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
