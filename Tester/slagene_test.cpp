// Prøver angrep på bygda slik de skjer i spillet, se Slagene.cpp: varene stemmer i hvert tikk, folk forsvinner ikke, to voksne overlever, hus brenner ned, og en lagring midt i slaget går helt likt videre.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
using namespace gard;
using nabo::Nyhet;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static Bygd Bygda(uint32_t fro, int voksne, int hus)
{
	Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < voksne; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0);
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 16 && n < hus; ++r) for (int x = -r; x <= r && n < hus; x += 6) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0) ++n;
	for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 90); for (Folk& f : g.folk) g.GiJobb(f.id, f.id % 2 ? Jobb::Fiske : Jobb::Hogg); return g;
}
// En flokk fra den nærmeste byen som er framme i morgen tidlig
static int Send(Bygd& g, int antall, bool sett)
{
	int by = -1; for (int i = 0; i < int(g.utland.byer.size()); ++i) { const nabo::By& q = g.utland.byer[size_t(i)]; if (q.lever && q.Voksne() > antall && (by < 0 || std::hypot(q.x, q.y) < std::hypot(g.utland.byer[size_t(by)].x, g.utland.byer[size_t(by)].y))) by = i; }
	if (by < 0) return -1;
	nabo::By& b = g.utland.byer[size_t(by)]; nabo::Flokk f; f.id = g.utland.nesteFlokk++; f.aerend = nabo::Aerend::Angrep; f.fra = by; f.til = nabo::VI; f.sett = sett; f.gikk = g.Dag(); f.framme = g.Dag() + 1; f.vakter = antall / 2;
	for (size_t i = 0; i < b.folk.size() && f.folk < antall;) if (b.folk[i].alder >= nabo::VOKSEN && b.folk[i].alder < nabo::GAMMEL) { f.hvem.push_back(b.folk[i]); b.folk.erase(b.folk.begin() + long(i)); ++f.folk; } else ++i;
	b.ute += f.folk; b.kjenner = true; g.utland.flokker.push_back(f); return by;
}
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": en vare forsvant eller ble doblet"); }

int main()
{
	int slag = 0, vunnet = 0, doede = 0, fiender = 0, brent = 0, fanger = 0, hevnere = 0, plaget = 0; long long stjaalet = 0, lengst = 0; std::set<int> kanter; std::map<int, int[6]> maal;
	for (uint32_t fro = 1; fro <= 14; ++fro) for (const int antall : {4, 10})
	{
		const std::string hvor = "bygd " + std::to_string(fro) + " mot " + std::to_string(antall); Bygd g = Bygda(fro, 6 + int(fro % 3) * 4, 3 + int(fro % 3)); while (g.tikk % DOGN != DOGN - 30) g.Tikk();
		const int by = Send(g, antall, fro % 2 == 0); if (by < 0) continue;
		while (!g.strid.flokk && g.tikk % DOGN != 5) g.Tikk(); KREV(g.strid.flokk, hvor + ": ingen kom"); if (!g.strid.flokk) continue;
		++slag; const int foer = int(g.folk.size()) + g.Ute(); int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn; const size_t hus = g.Alle(Slag::Hus).size(), graver = g.graver.size(); const int start = g.tikk;
		KREV(g.strid.slag.varslet == (fro % 2 == 0), hvor + ": bare den som er sett på veien, er ventet"); int vaare = 0, dem = 0; for (const auto& k : g.strid.slag.folk) { ++(k.angriper ? dem : vaare); KREV(g.Fri(g.StridX() + k.x, g.StridY() + k.y) || k.angriper, hvor + ": noen står der det ikke går an"); if (k.angriper) kanter.insert(k.x < 5 ? 0 : k.y < 5 ? 1 : k.x > g.strid.slag.B - 6 ? 2 : 3); }
		KREV(dem == antall && vaare > 0, hvor + ": ikke alle er med"); KREV(!g.KanBygge(Slag::Hus, 1, 1) && !g.Vi().voksne, hvor + ": ingen bygger eller drar mens de slåss"); if (fro % 5 == 0) KREV(g.GiOrdre(herjing::Ordre::Kjemp), hvor + ": ordren ble ikke tatt imot");
		Bygd to; bool har = false; while (g.strid.flokk && g.tikk < start + DOGN)
		{
			g.Tikk(); if (har) to.Tikk(); if ((g.tikk - start) % 37 == 0) Regnskap(g, hvor);
			if (g.strid.flokk && (g.tikk - start) == 150) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l, hvor + ": en lagring midt i slaget er ikke lik"); Bygd w; KREV(!w.Last(l.substr(0, l.size() / 2)), hvor + ": en halv fil skal avvises"); }
		}
		KREV(!g.strid.flokk && g.tikk % DOGN, hvor + ": slaget ble ikke ferdig før neste dag"); lengst = std::max(lengst, (long long)(g.tikk) - start); Regnskap(g, hvor); if (har) KREV(to.Lagre() == g.Lagre(), hvor + ": et lagret slag går ikke likt videre");
		const int igjen = int(g.folk.size()) + g.Ute(), falt = int(g.graver.size() - graver); int v = 0; for (const Folk& f : g.folk) v += !f.barn; KREV(foer == igjen + falt, hvor + ": noen forsvant uten grav"); KREV(v >= std::min(voksne, 2), hvor + ": bygda døde ut");
		KREV(g.dagbok.linjer.size() && g.teller.angrep == 1, hvor + ": ingen skrev det ned"); KREV(hus - g.Alle(Slag::Hus).size() == size_t(g.teller.husbrent), hvor + ": feil antall hus");
		{ auto& m = maal[antall]; ++m[0]; m[1] += int(g.folk.size()) + falt; m[2] += falt; m[3] += int(g.teller.fiender); m[4] += int(g.teller.husbrent); m[5] += g.teller.vunnet > 0; } vunnet += g.teller.vunnet > 0; doede += falt; fiender += int(g.teller.fiender); brent += int(g.teller.husbrent); fanger += int(g.fanger.size()); KREV(g.fanger.size() == g.krigsfolk.fanger.size(), hvor + ": fangene stemmer ikke"); for (const long long t : g.teller.tapt) stjaalet += t; hevnere += !g.hevner.folk.empty(); plaget += int(g.krigsfolk.minner.size());
		const std::string e = g.Lagre(); Bygd l; KREV(l.Last(e) && l.Lagre() == e, hvor + ": lagringen etterpå er ikke lik"); for (int i = 0; i < 3 * DOGN; ++i) g.Tikk(); Regnskap(g, hvor + " tre dager etter"); KREV(g.fanger.size() == g.krigsfolk.fanger.size(), hvor + ": fangene stemmer ikke etter tre dager"); g.hendelser.clear();
	}
	printf("  %d slag: %d slått tilbake, %d av våre og %d av dem falt, %d hus brent, %lld varer tatt, %d fanger. Sinne i %d bygder, %d husker det vondt. Lengste varte %lld tikk, fra %zu kanter\n", slag, vunnet, doede, fiender, brent, stjaalet, fanger, hevnere, plaget, lengst, kanter.size());
	for (const auto& [n, m] : maal) printf("    mot %d: av %.1f folk falt %.1f, av dem %.1f, %.1f hus brant, %d av %d slått tilbake\n", n, m[1] / double(m[0]), m[2] / double(m[0]), m[3] / double(m[0]), m[4] / double(m[0]), m[5], m[0]);
	KREV(slag > 20 && vunnet > 2 && vunnet < slag && fiender && doede && brent && stjaalet && kanter.size() > 1, "for lite skjedde");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
