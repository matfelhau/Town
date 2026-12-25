// Hva som er verdt å vise på «Film». Se Klipperkobling.h
#include "Klipperkobling.h"
#include "Herjing.h"
#include "Samling.h"
#include "Sykdom.h"
#include <algorithm>
#include <cstdlib>
#include <tuple>

namespace gard::klipper
{
using H = Hendelse;
constexpr int NAER = 7; // ruter

const Folk* Synlig(const Bygd& g, int id)
{
	const auto i = std::find_if(g.folk.begin(), g.folk.end(), [id](const Folk& f) { return f.id == id; }); return i == g.folk.end() || !g.Kjent(i->x, i->y) ? nullptr : &*i; // de som er ute og reiser, står ikke i folk
}
static std::pair<int, int> Baalet(const Bygd& g) { for (const int id : g.Alle(Slag::Baal)) { const Ting& t = g.ting.at(id); return {t.x, t.y + 1}; } return {-1, -1}; }
static bool Sover(const Folk& f) { return f.plan.gjor == Gjor::Sov && f.bane.empty() && !f.steg; }
static bool Prater(const Folk& f) { return f.fritid == Fritid::Prat && f.med >= 0 && (f.plan.gjor == Gjor::Ingenting || f.plan.gjor == Gjor::Dekk); }
static std::string Dager(int n) { return n == 1 ? "1 day" : std::to_string(n) + " days"; }

std::string Innsats(const Bygd& g, const Folk& f)
{
	if (sykdom::Trinnet(f.syk) != sykdom::Trinn::Frisk) return "Fighting a fever";
	if (f.saar.dybde > 0) return "Hurt, and slowly healing";
	if (f.sult < tall::SULT_SPISER / 2) return "Has not eaten in a long while";
	if (f.kulde > 0) return "Nearly froze last night";
	if (g.Tid() != Aarstid::Vinter && g.DagerTilVinter() <= 3 && g.Hjem(f) < 0) return "No home of their own, and winter is " + Dager(g.DagerTilVinter()) + " away";
	// resten er slikt som står på personkortet. Hvilket det blir, skifter med dagen
	std::vector<std::string> l; const auto finnes = [&](int id) { return Synlig(g, id); }; const person::Bekjent *uvenn = nullptr, *venn = nullptr;
	for (const auto& [id, b] : f.person.kjente) if (finnes(id)) { if (b.nivaa <= person::Forhold::Uvenn && (!uvenn || b.tall < uvenn->tall)) uvenn = &b; if (b.nivaa >= person::Forhold::NaerVenn && id != f.partner && (!venn || b.tall > venn->tall)) venn = &b; }
	if (uvenn) l.push_back((uvenn->nivaa == person::Forhold::Fiende ? "Can't stand " : "On bad terms with ") + uvenn->navn);
	if (const Folk* p = f.partner >= 0 ? finnes(f.partner) : nullptr) { int barn = 0; for (const Folk& b : g.folk) barn += b.barn && (b.mor == f.id || b.far == f.id); l.push_back(barn ? "Raising " + std::string(barn == 1 ? "a child" : std::to_string(barn) + " children") + " with " + p->navn : "In love with " + p->navn); }
	if (venn) l.push_back("Close friends with " + venn->navn);
	if (f.barn && f.alder >= familie::NESTEN_VOKSEN && f.alder < familie::VOKSEN_ALDER) l.push_back("Grown up in " + Dager(familie::VOKSEN_ALDER - f.alder));
	if (g.Tid() != Aarstid::Vinter && g.DagerTilVinter() <= 5) l.push_back("Winter is " + Dager(g.DagerTilVinter()) + " away");
	return l.empty() ? std::string() : l[size_t(f.id + g.Dag()) % l.size()];
}

// Hver hendelse spilleren får vite om, med hvor viktig den er. En ny Hendelse::Slag uten linje her vises bare hvis den har egen tekst og et alvor
Scene Fra(const Bygd& g, const Hendelse& h)
{
	Scene s; s.slag = h.slag; const Folk *f = Synlig(g, h.folk), *m = Synlig(g, h.med); const std::string &n = h.navn, &to = h.medNavn;
	const auto Sett = [&](int vekt, std::string tekst) { if (!tekst.empty()) { s.vekt = vekt; s.tekst = std::move(tekst); } };
	switch (h.slag)
	{
	case H::Par: if (f) { const Folk* p = Synlig(g, f->partner); m = p; Sett(75, p ? n + " and " + p->navn + " fell in love" : n + " fell in love"); } break;
	case H::Fodt: if (f) { const Folk *a = Synlig(g, f->mor), *b = Synlig(g, f->far); m = a ? a : b; Sett(80, a && b ? a->navn + " and " + b->navn + " had a child: " + n : n + " was born"); } break;
	case H::Voksen: Sett(55, n + " is all grown up"); break;
	case H::Kom: Sett(55, h.tekst.empty() ? n + " moved in" : h.tekst); break;
	case H::Dro: Sett(60, n + " gave up and left"); break;
	case H::Krangel: if (!to.empty()) Sett(60, n + " and " + to + " are arguing"); break;
	case H::Uvenner: if (!to.empty()) Sett(50, n + " and " + to + " don't get along any more"); break;
	case H::Venner: if (!to.empty()) Sett(45, n + " and " + to + " are friends now"); break;
	case H::Forsonet: if (!to.empty()) Sett(60, n + " and " + to + " made up"); break;
	case H::Sulten: Sett(65, n + " is starving"); break;
	case H::Kaldt: Sett(50, n + " froze last night"); break;
	case H::Sovnet: Sett(35, n + " fell asleep from exhaustion"); break;
	case H::Delte: if (!to.empty()) Sett(55, n + " gave a meal to " + to); break;
	case H::Varsel: Sett(70, h.tekst); break;
	case H::Dod: Sett(85, h.tekst); break;
	case H::Trinn: Sett(85, h.tekst); break;
	case H::Nytt: Sett(h.alvor > 1 ? 75 : h.alvor ? 60 : 40, h.tekst); break;
	case H::Skole: case H::Verksted: Sett(40, h.tekst); break;
	case H::Fordel: Sett(40, h.tekst); break;
	case H::Ulver: { using U = ulv::Hendelse; Sett(h.hva == U::Bitt || h.hva == U::Drept || h.hva == U::Tok ? 80 : h.hva == U::Varsel ? 70 : 45, h.tekst); break; }
	case H::Utbygd: Sett(40, "A building is ready"); break;
	default: break; // årstidene, slitte hus og funn langt ute er ikke noe å se på
	}
	if (!s.vekt) return s;
	if (f) s.folk.push_back(f->id); if (m && m != f) s.folk.push_back(m->id);
	// Er personen ikke her lenger, er stedet bare til å vise når alle vet hva som hendte der. Ellers kunne bildet røpe hvor en som er savnet, sist var
	const bool aapent = h.folk <= 0 || h.slag == H::Dod || h.slag == H::Dro;
	if (s.folk.empty() && aapent && (h.x || h.y) && g.Kjent(h.x, h.y)) { s.x = h.x; s.y = h.y; }
	if (s.folk.empty() && s.x < 0) { if (s.vekt < 60) return {}; std::tie(s.x, s.y) = Baalet(g); if (s.x < 0) return {}; } // nyheten når dem ved bålet
	return s;
}

static Scene Slaget(const Bygd& g)
{
	Scene s; s.slag = Strid; s.vekt = 100; s.varer = true; s.tekst = "The town is under attack"; const auto& l = g.strid.slag.folk; long long best = -1;
	for (const auto& a : l) if (a.angriper && a.stand == herjing::Stand::Oppe) { long long d = 1 << 30; for (const auto& b : l) if (!b.angriper && b.stand == herjing::Stand::Oppe) d = std::min(d, (long long)(std::abs(a.x - b.x) + std::abs(a.y - b.y))); if (best < 0 || d < best) { best = d; s.x = g.StridX() + a.x; s.y = g.StridY() + a.y; } }
	if (s.x < 0) std::tie(s.x, s.y) = Baalet(g); return s;
}
std::vector<Scene> Paagaar(const Bygd& g)
{
	std::vector<Scene> ut; if (g.strid.flokk) { ut.push_back(Slaget(g)); return ut; }
	for (const samling::Samling& a : g.samlinger.liste)
	{
		if (!samling::Naa(a.slag, g.Klokke()) || g.Natt()) continue; int her = 0; for (const int id : a.kommer) if (const Folk* f = Synlig(g, id)) her += samling::Inne(a, f->x, f->y); if (her < 2) continue;
		Scene s; s.slag = Samles; s.vekt = a.slag == samling::Slag::Marked ? 50 : 70; s.varer = true; s.x = a.x; s.y = a.y;
		s.tekst = a.slag == samling::Slag::Begravelse ? "The town says goodbye" : a.slag == samling::Slag::Marked ? "Market day by the storage" : a.slag == samling::Slag::Avreise ? "Goodbye, before they march to war" : "They made it home"; ut.push_back(s);
	}
	return ut;
}

static int Stunden(const Bygd& g, const Folk& f)
{
	if (Prater(f)) return Prat; if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt) return Arbeid;
	if (f.barn && (f.plan.gjor == Gjor::Ingenting || f.plan.gjor == Gjor::Skole)) return Lek;
	if (f.fritid == Fritid::Sitt && f.plan.gjor == Gjor::Ingenting && g.Klokke() >= behov::KVELD) return Kveld; return Annet;
}
static Scene Om(const Bygd& g, const Folk& f)
{
	Scene s; s.stille = true; s.slag = Stunden(g, f); s.vekt = 1; s.folk = {f.id}; s.navn = f.navn;
	if (s.slag == Prat) if (const Folk* m = Synlig(g, f.med)) { s.folk.push_back(m->id); s.navn += " and " + m->navn; }
	const std::string i = Innsats(g, f); s.tekst = s.slag == Prat ? "Talking" : g.Gjoremaal(f); if (!i.empty()) s.tekst += ". " + i; return s;
}
void Oppfrisk(const Bygd& g, Scene& s)
{
	if (s.slag == Strid && g.strid.flokk)
	{
		for (const auto& a : g.strid.slag.folk) if (a.angriper && a.stand == herjing::Stand::Oppe && std::max(std::abs(g.StridX() + a.x - s.x), std::abs(g.StridY() + a.y - s.y)) <= NAER) return; // bildet står så lenge det skjer noe der
		s = Slaget(g); return;
	}
	 if (!s.stille || s.folk.empty()) return;
	const Folk* f = Synlig(g, s.folk[0]); if (!f) return; const Scene ny = Om(g, *f); if (s.slag == Prat && ny.slag != Prat) return; if (ny.slag != Prat) { s.tekst = ny.tekst; s.navn = ny.navn; } // en ny samtale er et nytt bilde
}

Scene Stille(const Bygd& g, const Film& film, const Familie& fam)
{
	if (g.strid.flokk) return Slaget(g);
	const Scene* naa = film.Naa(); int nx = -1, ny = -1; if (naa) { nx = naa->x; ny = naa->y; if (!naa->folk.empty()) if (const Folk* f = Synlig(g, naa->folk[0])) { nx = f->x; ny = f->y; } }
	const auto Variert = [&](int slag) { const double t = film.SidenSlag(slag); return t < 25.0 ? -14 : t < 70.0 ? -6 : 0; };
	const auto Hash = [&](int id) { return int((unsigned(id) * 2654435761u ^ unsigned(film.Nummer()) * 40503u) >> 7 & 7u); };
	Scene best; int hoyest = -1000, vaakne = 0;
	for (const Folk& f : g.folk)
	{
		if (!Synlig(g, f.id)) continue; if (!fam.Tom() && std::find(fam.folk.begin(), fam.folk.end(), f.id) == fam.folk.end()) continue;
		const bool sover = Sover(f); vaakne += !sover; if (sover && fam.Tom()) continue;
		const int slag = Stunden(g, f); const double siden = film.Siden(f.id);
		int v = (sover ? 0 : slag == Prat ? 34 : slag == Lek ? 31 : slag == Kveld ? 33 : slag == Arbeid ? 30 : 12) + Variert(slag) + Hash(f.id) - (siden < 45.0 ? 40 : siden < 120.0 ? 18 : siden < 240.0 ? 8 : 0);
		if (film.Traad({f.id}, g.Dag())) v += 7; // det gikk nettopp hardt for seg: hvordan har de det nå?
		if (nx >= 0) v -= std::min(8, (std::abs(f.x - nx) + std::abs(f.y - ny)) / 8); if (v > hoyest) { hoyest = v; best = Om(g, f); best.vekt = std::max(1, 20 + v / 4); }
	}
	// om natten: takene, der de fleste ligger
	if (g.Natt() && fam.Tom())
	{
		std::vector<int> hus = g.Alle(Slag::Hus); const int v = 28 + Variert(Takene) + (vaakne * 3 < int(g.folk.size()) ? 6 : 0);
		if (!hus.empty() && v > hoyest) { const Ting& t = g.ting.at(hus[size_t(film.Nummer()) % hus.size()]); Scene s; s.stille = true; s.slag = Takene; s.vekt = 20; s.x = t.x + t.b / 2; s.y = t.y + t.h - 1; s.tekst = !vaakne ? "Night over the roofs. Everyone is asleep" : vaakne == 1 ? "Night over the roofs. One is still awake" : "Night over the roofs. " + std::to_string(vaakne) + " are still awake"; return s; }
	}
	if (best.vekt) return best;
	Scene s; std::tie(s.x, s.y) = Baalet(g); if (s.x < 0 || g.folk.empty()) return {}; s.stille = true; s.slag = Kveld; s.vekt = 20; s.tekst = "Quiet by the fire"; return s;
}

bool Lever(const Bygd& g, const Scene& s)
{
	if (s.slag == Strid) return g.strid.flokk != 0; if (s.slag == Samles) { for (const Scene& a : Paagaar(g)) if (a.x == s.x && a.y == s.y) return true; return false; }
	if (s.slag == Takene) return g.Natt(); if (s.folk.empty()) return true; return Synlig(g, s.folk[0]) != nullptr;
}

void Les(const Bygd& g, Film& f) { for (const Hendelse& h : g.hendelser) f.Hendt(Fra(g, h)); }
bool Steg(const Bygd& g, Film& f, double dt)
{
	for (Scene& s : Paagaar(g)) if (!f.Naa() || Nokkel(*f.Naa()) != Nokkel(s)) f.Hendt(std::move(s));
	const bool nytt = f.Steg(dt, g.Dag(), g.film.folk, [&g](const Scene& s) { return Lever(g, s); }, [&] { return Stille(g, f, g.film); }); f.Frisk([&g](Scene& s) { Oppfrisk(g, s); }); return nytt;
}

Familie Velg(const Bygd& g, int id)
{
	Familie f; const auto i = std::find_if(g.folk.begin(), g.folk.end(), [id](const Folk& a) { return a.id == id; }); if (i == g.folk.end()) return f;
	const auto Med = [&](int n) { if (n > 0 && std::find(f.folk.begin(), f.folk.end(), n) == f.folk.end() && std::any_of(g.folk.begin(), g.folk.end(), [n](const Folk& a) { return a.id == n; })) f.folk.push_back(n); };
	f.til = g.Dag() + 4 * AARSDAGER; Med(id); Med(i->partner); if (i->barn) { Med(i->mor); Med(i->far); } Stell(g, f); return f;
}
bool Stell(const Bygd& g, Familie& f)
{
	if (f.Tom()) return false; if (g.Dag() > f.til) { f = {}; return false; }
	const std::vector<int> reiser = g.Reisende(); const auto Finnes = [&](int id) { return std::any_of(g.folk.begin(), g.folk.end(), [id](const Folk& a) { return a.id == id; }) || std::find(reiser.begin(), reiser.end(), id) != reiser.end(); };
	f.folk.erase(std::remove_if(f.folk.begin(), f.folk.end(), [&](int id) { return !Finnes(id); }), f.folk.end()); if (f.Tom()) { f = {}; return false; }
	const std::vector<int> foer = f.folk; const auto Er = [&](int id) { return id > 0 && std::find(foer.begin(), foer.end(), id) != foer.end(); };
	for (const Folk& a : g.folk) if (!Er(a.id) && (a.barn && (Er(a.mor) || Er(a.far)))) f.folk.push_back(a.id);
	if (const auto i = std::find_if(g.folk.begin(), g.folk.end(), [&](const Folk& a) { return a.id == f.folk[0]; }); i != g.folk.end() && !Er(i->partner) && std::any_of(g.folk.begin(), g.folk.end(), [&](const Folk& a) { return a.id == i->partner; })) f.folk.push_back(i->partner); // en ny partner blir med
	return true;
}
}
