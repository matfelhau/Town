#include "Veiledning.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::veiledning
{
namespace
{
// Sekunder det må ha vært slik før tipset kommer. Rekkefølgen er hva som går foran når flere passer
struct Regel { Tips tips; double vent; bool feil; /* noe er galt, så det kan komme igjen */ int tilDag; /* den som er kommet lenger enn dette, kan det nok */ };
constexpr int ALLTID = 1 << 30;
constexpr Regel REGLER[TIPSENE] = {
	{Tips::Velg, 12, false, 2}, {Tips::GiJobb, 10, false, 2}, {Tips::Mat, 120, true, ALLTID}, {Tips::Kaal, 60, true, ALLTID}, {Tips::Vann, 8, true, ALLTID}, {Tips::ForKaldt, 15, true, ALLTID}, {Tips::Bygge, 35, false, 3},
	{Tips::Bonde, 25, true, ALLTID}, {Tips::Byggmester, 25, true, ALLTID}, {Tips::TomtVarer, 40, true, ALLTID}, {Tips::FulltLager, 15, true, ALLTID}, {Tips::Ledig, 60, true, ALLTID}, {Tips::Hauger, 60, true, ALLTID}, {Tips::Bud, 30, true, ALLTID},
	{Tips::Natt, 4, false, 4}, {Tips::Kamera, 75, false, 2}, {Tips::Vinter, 20, false, ALLTID}, {Tips::Seng, 45, false, ALLTID}, {Tips::Sankerhytte, 45, false, ALLTID}, {Tips::Kart, 45, false, ALLTID}, {Tips::Utforsk, 60, false, ALLTID}};
constexpr bool AlleEnGang() { for (int t = 0; t < TIPSENE; ++t) { int n = 0; for (const Regel& r : REGLER) n += int(r.tips) == t; if (n != 1) return false; } return true; }
static_assert(AlleEnGang(), "hvert tips skal ha nøyaktig én regel");
bool SierMaalet(const Bygd& b, Tips t) { return (b.maalnr == 1 && t == Tips::Bygge) || (b.maalnr == 2 && t == Tips::Bonde) || (b.maalnr == 4 && t == Tips::Byggmester); } // står alt øverst på skjermen, så tipset er bare for den som står fast
const Regel& Regelen(Tips t) { for (const Regel& r : REGLER) if (r.tips == t) return r; return REGLER[0]; }

int Med(const Bygd& b, Jobb j) { return int(std::count_if(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return !f.barn && f.jobb == j; })); }
const Folk* Med(const Bygd& b, Grunn g) { for (const Folk& f : b.folk) if (!f.barn && f.grunn == g) return &f; return nullptr; }
const Folk* Fri(const Bygd& b) { for (const Folk& f : b.folk) if (!f.barn && f.jobb == Jobb::Ingen) return &f; return nullptr; }
int Matfolk(const Bygd& b) { return Med(b, Jobb::Fiske) + Med(b, Jobb::Dyrk) + Med(b, Jobb::Sank); }
std::string Tall(int n, const char* en, const char* flere) { return std::to_string(n) + ' ' + (n == 1 ? en : flere); }
}

int Veileder::Ganger(Tips t) { return Regelen(t).feil ? IGJEN : 1; }

bool Veileder::Kan(Tips t, const Bygd& b) const
{
	const auto har = [&](Handling h) { return (gjort >> int(h) & 1u) != 0; };
	switch (t)
	{
	case Tips::Velg: return har(Handling::ValgteFolk) || Med(b, Jobb::Ingen) < int(b.folk.size());
	case Tips::GiJobb: return std::any_of(b.folk.begin(), b.folk.end(), [](const Folk& f) { return f.jobb != Jobb::Ingen; });
	case Tips::Kamera: return har(Handling::FlyttetKamera);
	case Tips::Bygge: return !b.Alle(Slag::Aaker).empty() || !b.Alle(Slag::Tomt).empty() || !b.Alle(Slag::Hus).empty();
	case Tips::Natt: return har(Handling::ByttetFart);
	case Tips::Seng: return b.Alle(Slag::Hus).size() > 1;
	case Tips::Sankerhytte: return !b.Alle(Slag::Sankerhytte).empty();
	case Tips::Kart: return har(Handling::AapnetKart);
	case Tips::Utforsk: return Med(b, Jobb::Utforsk) > 0;
	default: return false;
	}
}

bool Veileder::Gjelder(Tips t, const Bygd& b, Linje& l) const
{
	const int mat = b.Mat(), perDag = std::max(1, b.MatPerDag()); const bool vinter = b.Tid() == Aarstid::Vinter, rolig = mat >= perDag && !Med(b, Grunn::IngenVann);
	const auto si = [&](std::string s, const Folk* f = nullptr, int ting = -1) { l.tekst = std::move(s); l.folk = f ? f->id : -1; l.ting = ting; return true; };
	switch (t)
	{
	case Tips::Velg: return Fri(b) && si("Click a person to see what they can do", Fri(b));
	case Tips::GiJobb: return Laert(Tips::Velg) && Fri(b) && si("Pick a job, or click a tree, a rock or a field", Fri(b));
	case Tips::Kamera: return si("Move with WASD and zoom with the mouse wheel");
	case Tips::Bygge: return Med(b, Jobb::Ingen) < int(b.folk.size()) && si("Open Build and place a field on open ground");
	case Tips::Bonde: return !vinter && !b.Alle(Slag::Aaker).empty() && !Med(b, Jobb::Dyrk) && si("The field needs a farmer. Click someone, then the field", Fri(b), b.Alle(Slag::Aaker).front());
	case Tips::Byggmester: return !b.Alle(Slag::Tomt).empty() && !Med(b, Jobb::Bygg) && si("The site needs a builder. Click someone, then the site", Fri(b), b.Alle(Slag::Tomt).front());
	case Tips::TomtVarer:
		for (const int id : b.Alle(Slag::Tomt))
		{
			const Ting& s = b.ting.at(id); int ved = 0, stein = 0; Bygd::Pris(s.blir, ved, stein); ved -= s.varer[VED] + b.Antall(VED); stein -= s.varer[STEIN] + b.Antall(STEIN);
			if (stein > 0 && !Med(b, Jobb::Gruve)) return si("The site needs " + std::to_string(stein) + " more stone. Click someone, then a rock", Fri(b), id);
			if (ved > 0 && !Med(b, Jobb::Hogg)) return si("The site needs " + std::to_string(ved) + " more wood. Click someone, then a tree", Fri(b), id);
		}
		return false;
	case Tips::Vann: { const Folk* f = Med(b, Grunn::IngenVann); return f && si("Trees block the way to the water. Chop a path for " + f->navn, f); }
	case Tips::Mat: l.haster = mat < perDag; return !Matfolk(b) && mat < perDag * 2 && si(mat ? "Only " + std::to_string(mat) + " food left. Let someone fish or farm" : "No food left. Let someone fish now", Fri(b));
	case Tips::Kaal: l.haster = mat < perDag / 2; return !vinter && Med(b, Jobb::Dyrk) && Matfolk(b) == Med(b, Jobb::Dyrk) && mat < perDag && si("Cabbage takes more than a day. Let someone fish until then", Fri(b));
	case Tips::Ledig: { const Folk* f = Fri(b); return f && Med(b, Jobb::Ingen) < int(b.folk.size()) && f->grunn == Grunn::TrengerOppgave && si(f->navn + " has no job. Click to choose one", f); }
	case Tips::Hauger: return b.Alle(Slag::Haug).size() >= 4 && !Med(b, Jobb::Baer) && si("Goods lie on the ground. A courier brings them in", Fri(b), b.Alle(Slag::Haug).front());
	case Tips::FulltLager:
	{
		const Folk* f = Med(b, Grunn::FulltLager); if (!f) return false;
		const char* vare = f->jobb == Jobb::Hogg ? "wood" : f->jobb == Jobb::Gruve ? "stone" : f->jobb == Jobb::Baer ? nullptr : "food";
		return si((vare ? std::string("No room for more ") + vare : std::string("The storage is full")) + ". Give " + f->navn + " a new job or build storage", f);
	}
	case Tips::Natt: return b.Natt() && si("People sleep at night. Use the arrows by the day to go faster");
	case Tips::Seng: return b.Dag() >= 2 && rolig && !vinter && !b.Alle(Slag::Hus).empty() && b.Alle(Slag::Tomt).empty() && int(b.Alle(Slag::Hus).size()) * Bygd::Senger() <= int(b.folk.size()) && si("New people come when there is a free bed. Build a house");
	case Tips::Sankerhytte: return b.Dag() >= 2 && rolig && !vinter && b.Antall(VED) >= tall::HYTTE_VED && si("A hut in the forest gives berries. Look under Food in Build");
	case Tips::Bud: for (const int id : b.Alle(Slag::Sankerhytte)) if (b.VenterBud(id) && !Med(b, Jobb::Baer)) return si("The hut is full. A courier can bring the berries home", Fri(b), id); return false;
	case Tips::Kart: return b.Dag() >= 3 && rolig && b.Vokser() && si("Press M to see the map");
	case Tips::Utforsk: return b.Dag() >= 3 && mat >= perDag * 2 && !vinter && b.Vokser() && si("Beyond the fog is new land. Send an explorer", Fri(b));
	case Tips::Vinter:
	{
		const int dager = b.DagerTilVinter(), m = b.Vinterdager() * b.MatPerDag() - mat, v = b.Vinterdager() * b.VedPerNatt() - b.Antall(VED); if (vinter || dager > AARSDAGER || (m <= 0 && v <= 0)) return false;
		return si("Winter comes in " + Tall(dager, "day", "days") + ". Store " + (m > 0 ? std::to_string(m) + " more food" : "") + (m > 0 && v > 0 ? " and " : "") + (v > 0 ? std::to_string(v) + " more wood" : ""));
	}
	case Tips::ForKaldt: { const Folk* f = Med(b, Grunn::ForKaldt); return f && si("Nothing grows in winter. " + f->navn + " can fish or chop wood", f); }
	default: return false;
	}
}

void Veileder::Ferdig(bool laert)
{
	if (naa.tips == Tips::Antall) return;
	int& g = ganger[int(naa.tips)]; g = laert ? Ganger(naa.tips) : g + 1; varig[int(naa.tips)] = 0.0; naa = Linje(); neste = tid + PUST;
}

void Veileder::Lukk() { Ferdig(true); }
void Veileder::Glem() { const bool p = paa; *this = Veileder(); paa = p; }

void Veileder::Folg(const Bygd& b, double dt)
{
	if (!paa) { naa = Linje(); return; }
	if (b.tikk < sistTikk) { naa = Linje(); std::fill(std::begin(varig), std::end(varig), 0.0); std::fill(std::begin(sistDag), std::end(sistDag), 0); } // en annen bygd
	sistTikk = b.tikk; if (dt <= 0.0) return;
	tid += dt; vist += dt; sjekk += dt; if (sjekk < 0.25) return; // fire ganger i sekundet er nok
	const double gikk = sjekk; sjekk = 0.0;

	if (naa.tips != Tips::Antall)
	{
		Linje l; l.tips = naa.tips;
		if (Kan(naa.tips, b)) Ferdig(true); // det er lært når spilleren gjør det
		else if (!Gjelder(naa.tips, b, l) || vist > VIS) Ferdig(false);
		else naa = std::move(l); // tallene kan ha endret seg
	}
	const Regel* valgt = nullptr; Linje ny;
	for (const Regel& r : REGLER)
	{
		const int nr = int(r.tips); if (Laert(r.tips) || r.tips == naa.tips) continue;
		if (b.Dag() > r.tilDag || Kan(r.tips, b)) { ganger[nr] = Ganger(r.tips); continue; }
		Linje l; l.tips = r.tips; if (!Gjelder(r.tips, b, l)) { varig[nr] = 0.0; continue; }
		varig[nr] += gikk; if (varig[nr] < r.vent * (l.haster ? 0.25 : SierMaalet(b, r.tips) ? 3.0 : 1.0) || (ganger[nr] && b.Dag() <= sistDag[nr])) continue; // det samme sies ikke to ganger på én dag
		if (!valgt || (l.haster && !ny.haster)) { valgt = &r; ny = std::move(l); }
	}
	if (!valgt || (naa.tips != Tips::Antall ? !ny.haster || naa.haster : tid < neste && !ny.haster)) return; // bare det som haster, avbryter
	naa = std::move(ny); vist = 0.0; sistDag[int(naa.tips)] = b.Dag();
}

void Veileder::Skriv(std::ostream& o) const { o << "TIPS1 " << int(paa) << ' ' << gjort << ' ' << TIPSENE; for (const int g : ganger) o << ' ' << g; o << '\n'; }

bool Veileder::Les(std::istream& i)
{
	std::string merke; int p = 0, n = 0; uint32_t g = 0; if (!(i >> merke >> p >> g >> n) || merke != "TIPS1" || p < 0 || p > 1 || n < 0 || n > 1000) return false;
	Veileder v; v.paa = p != 0; v.gjort = g; for (int k = 0; k < n; ++k) { int x = 0; if (!(i >> x) || x < 0 || x > IGJEN) return false; if (k < TIPSENE) v.ganger[k] = x; }
	*this = std::move(v); return true;
}
}
