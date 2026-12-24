// Den som ikke har noe å gjøre, finner på noe selv: først det bygda trenger, så fritid. Jobben spilleren har gitt, endres aldri,
// og er det igjen arbeid i den, går den foran neste gang personen velger.
#include "Bygd.h"
#include <algorithm>
#include <cstdlib>

namespace gard
{
namespace
{
constexpr int TENK = 60;                       // tikk mellom hver gang en ledig ser seg om etter noe nyttig
constexpr int LIKER = 25;                      // prosent til eller fra for arbeid man liker eller misliker
constexpr int HJELPERE = 3;                    // flere enn dette på hver tomt går bare i veien for hverandre
constexpr int LAERER = 40;                     // tikk man må se på mens den andre arbeider, for å bli litt flinkere. Man ser bare på en liten stund om gangen
constexpr int FLINKERE = 15;                   // så mye flinkere må en være for at det skal være noe å lære
constexpr int NAERT = 110;                     // så langt går man for moro skyld
}

// Hvor mye bygda mangler av det jobben gir, i prosent av det den burde ha. Det andre alt er i gang med, er regnet med. 0: ingenting
int Bygd::Trengs(Jobb j, const Folk& f) const
{
	int gir[VARER] = {}, hjelpere = 0; // det andre har i hendene eller er i gang med
	for (const Folk& a : folk) if (a.id != f.id)
	{
		if (a.antall) gir[a.vare] += a.antall;
		if (a.plan.gjor == Gjor::Arbeid && a.plan.vare >= 0 && a.plan.antall > 0) gir[a.plan.vare] += a.plan.antall;
		hjelpere += a.plan.gjor == Gjor::Arbeid && a.plan.jobb == j && a.jobb != j;
	}
	const auto del = [](int har, int vil) { return har >= vil ? 0 : std::max(1, 100 * (vil - har) / vil); };
	const int mer = hjelpere ? tall::HJELP_MER : 0;
	switch (j)
	{
	case Jobb::Bygg: return hjelpere >= HJELPERE * Byggverk() ? 0 : 100;
	case Jobb::Gruve: // bare stein til en tomt eller en vei som venter på det
	{
		int vil = 0;
		for (int id : Alle(Slag::Tomt)) { const Ting& q = ting.at(id); int pr[VARER] = {}; Pris(q.blir, pr[VED], pr[STEIN]); vil += std::max(0, pr[STEIN] - q.varer[STEIN]); }
		for (const auto& [r, q] : veier.bestilt) if (const auto& k = veinett::Koster(q.slag); k.vare == STEIN) vil += k.antall;
		return del(Antall(STEIN) + gir[STEIN], vil);
	}
	case Jobb::Dyrk: case Jobb::Fiske: // bare vår og sommer. Å samle til vinteren er noe bygda må styres til, så den som ikke har tenkt på den, merker det
		return Tid() >= Aarstid::Host ? 0 : del(Mat() + gir[FISK] + gir[KAAL] + gir[BAER], (tall::HJELP_MATDAGER + mer) * MatPerDag());
	default: return 0;
	}
}

// Nyttig arbeid: det bygda mangler mest, helst noe man er flink til og liker
bool Bygd::FinnPaa(Folk& f)
{
	if ((tikk + f.id * 7) % TENK >= 5 || Alle(Slag::Lager).empty() || Storm()) return false; // folk velger hvert femte tikk, så dette treffer én gang i hver runde
	std::pair<int, Jobb> l[4]; int n = 0;
	for (Jobb j : {Jobb::Bygg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve})
	{
		if (j == f.jobb || (f.barn && !skole::Lett(person::Fag(int(j))))) continue; // barn hjelper bare med lett arbeid
		const int t = Trengs(j, f), k = int(j), smak = f.person.liker[0] == k || f.person.liker[1] == k ? LIKER : f.person.misliker == k ? -LIKER : 0;
		if (t) l[n++] = {t * f.evne[k] / 100 * (100 + smak) / 100, j};
	}
	std::stable_sort(l, l + n, [](const auto& a, const auto& b) { return a.first > b.first; });
	const int ox = f.ox, oy = f.oy; f.ox = f.tx; f.oy = f.ty; // leter der man står, ikke der jobben er
	bool ok = false; for (int i = 0; i < n && !ok; ++i) ok = VelgJobb(f, l[i].second, false);
	if (!ok && !f.barn) ok = VelgVei(f); // veier og bruer kommer sist, så mat og hus går foran
	f.ox = ox; f.oy = oy; return ok;
}

// Fritid: se på en som er flinkere, eller stelle rundt huset sitt. Sier hvilken rute man går til, eller -1
int Bygd::Egentid(Folk& f, bool laere)
{
	const auto fri = [&](int x, int y) { if (!Fri(x, y) || oppslag[y * B + x] || avst[y * B + x] >= NAERT) return false; for (const Folk& a : folk) if (a.id != f.id && a.ty * B + a.tx == y * B + x) return false; return true; };
	int best = -1, bd = NAERT; const auto prov = [&](int x, int y) { if (!fri(x, y) || avst[y * B + x] >= bd) return false; bd = avst[y * B + x]; best = y * B + x; return true; };
	if (laere)
	{
		int hvem = -1; for (const Folk& m : folk)
		{
			if (m.id == f.id || m.plan.gjor != Gjor::Arbeid || !m.plan.begynt || f.unna.count(m.id) || m.evne[int(m.plan.jobb)] < f.evne[int(m.plan.jobb)] + FLINKERE) continue;
			for (int dy = -1; dy <= 1; ++dy) for (int dx : {-2, -1, 1, 2}) if (prov(m.tx + dx, m.ty + dy)) hvem = m.id;
		}
		if (best >= 0) { f.fritid = Fritid::Laer; f.friTid = 150 + Slump(150); f.med = hvem; }
		return best;
	}
	const auto i = ting.find(Hjem(f)); if (i == ting.end()) return -1;
	const Ting& t = i->second; int n = 0; for (int y = t.y; y <= t.y + t.h; ++y) for (int x = t.x - 1; x <= t.x + t.b; ++x) if (fri(x, y) && Slump(++n) == 0) best = y * B + x;
	if (best >= 0) { f.fritid = Fritid::Stell; f.friTid = 90 + Slump(120); }
	return best;
}

// Den som ser på en flinkere, lærer litt så lenge den andre holder på
void Bygd::Laer(Folk& f)
{
	if (!f.bane.empty() || f.steg) return;
	const Folk* m = nullptr; for (const Folk& a : folk) if (a.id == f.med) m = &a;
	if (!m || m->barn || std::abs(m->tx - f.tx) > 4 || std::abs(m->ty - f.ty) > 4) { f.friTid = 0; f.med = -1; return; } // gikk videre
	const int j = int(m->plan.jobb); if (m->plan.gjor == Gjor::Arbeid && f.evne[j] < m->evne[j] && f.friTid % LAERER == 0) Ov(f, m->plan.jobb);
}

const char* Bygd::Tekst(Fritid t)
{
	switch (t)
	{
	case Fritid::Rusle: return "Taking a stroll"; case Fritid::Sitt: return "Sitting by the fire"; case Fritid::Prat: return "Chatting";
	case Fritid::Laer: return "Watching and learning"; case Fritid::Stell: return "Tidying up at home"; default: return "Enjoying some free time";
	}
}
}
