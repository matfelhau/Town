#include "Styre.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::styre
{
using avgjorelse::Svar; using avgjorelse::Utfall; using person::Akse; using Folk = std::vector<Borger>;

namespace
{
constexpr int ROLIG = 15, VANE = 6;             // så mye må til før noen vil gjøre noe annet enn i dag, og før de ombestemmer seg
constexpr int LOVET = 15;                       // en ordfører husker det hen lovte
constexpr int NAG = 4 * person::AAR;            // så mange dager husker den som mistet makten, og familien, det. Så mye trekker det også fra tilliten
constexpr int KRAV = 3;                         // morgener på rad før noen tar opp et bytte
constexpr int ANGREP = 40, DRAP = 10;           // frykt. Den går ned med to om dagen
constexpr int FORKASTET = 15;                   // tillit det koster å si nei til en stokk full av merker
constexpr int SULT = 12, FORST = 8, BRUDD = 15; // tillit det koster at noen sulter, at høvdingen spiser først, og at et løfte brytes

int Trekk(const Borger& b, Akse a) { return b.hvem ? b.hvem->trekk[int(a)] : 0; }
uint32_t Bland(uint32_t h, uint32_t k) { h ^= k * 2654435761u + 0x9e3779b9u + (h << 6) + (h >> 2); h ^= h >> 15; h *= 2246822519u; return h ^ (h >> 13); }
int Mage(const Borger& b, int hva, int mest) { return int(Bland(Bland(b.hvem ? b.hvem->saer : 0u, uint32_t(b.id)), uint32_t(hva) + 77u) % uint32_t(2 * mest + 1)) - mest; } // alltid det samme for den samme
const Borger* Finn(const Folk& v, int id) { const auto i = std::lower_bound(v.begin(), v.end(), id, [](const Borger& b, int n) { return b.id < n; }); return i != v.end() && i->id == id ? &*i : nullptr; }
int Foler(const Borger& b, int id) { if (!b.hvem) return 0; const auto i = b.hvem->kjente.find(id); return i == b.hvem->kjente.end() ? 0 : std::clamp(i->second.tall, -100, 100); }
bool Slekt(const Borger& a, const Borger& b) { return a.partner == b.id || b.partner == a.id || a.mor == b.id || a.far == b.id || b.mor == a.id || b.far == a.id || (a.mor >= 0 && a.mor == b.mor) || (a.far >= 0 && a.far == b.far); }

// Hva de andre føler for hver enkelt. Regnes ut én gang om morgenen
std::map<int, int> Anseelser(const Folk& v)
{
	std::map<int, int> ut; for (const Borger& b : v) ut[b.id] = 0;
	for (const Borger& b : v) if (b.hvem) for (const auto& [id, k] : b.hvem->kjente) if (const auto i = ut.find(id); id != b.id && i != ut.end()) i->second += std::clamp(k.tall, -100, 100);
	for (auto& [id, n] : ut) n /= std::max(1, int(v.size()) - 1);
	return ut;
}

// Poengene én person gir valgene, med grunnen til hvert av dem
struct Tavle
{
	int sum[avgjorelse::VALG] = {}, tyngst[avgjorelse::VALG] = {}; Grunn grunn[avgjorelse::VALG] = {};
	void Gi(int valg, int poeng, Grunn g) { sum[valg] += poeng; if (poeng > tyngst[valg]) { tyngst[valg] = poeng; grunn[valg] = g; } }
	Svar Ut(int id, int antall) const
	{
		Svar s; s.id = id; for (int i = 1; i < antall; ++i) if (sum[i] > sum[s.valg]) s.valg = i;
		int nest = INT_MIN; for (int i = 0; i < antall; ++i) if (i != s.valg) nest = std::max(nest, sum[i]);
		s.poeng = antall > 1 ? sum[s.valg] - nest : 0; s.grunn = grunn[s.valg]; return s;
	}
};

struct Rad { const char* navn; int antall; const char* valg[avgjorelse::VALG]; };
constexpr Rad T[] =
{
	{"Jobs", 4, {"As we do now", "Food first", "Firewood first", "Building first"}},
	{"Building", 4, {"Only what we need", "More homes", "More storage", "Better defences"}},
	{"Food", 2, {"Eat as usual", "Save food"}},
	{"Trade", 3, {"Keep what we have", "Trade for food", "Sell what we can spare"}},
	{"Defence", 3, {"As we do now", "More guards", "Fewer guards"}},
	{"Exploring", 2, {"Stay close to home", "Send someone out"}},
};
static_assert(std::size(T) == size_t(OMRAADER));

// ------------------------------------------------ ønsker om styreform
int Onske(const Tilstand& t, const Borger& p, const Byen& b, Form f, Grunn* hvorfor = nullptr)
{
	const auto h = t.folk.find(p.id); const int tillit = h == t.folk.end() ? 0 : h->second.tillit; Tavle v; const auto gi = [&](int n, Grunn g) { v.Gi(0, n, g); };
	const int mange = std::clamp(b.folk - AAPNER[int(Form::Ordforer)], 0, 30);
	switch (f)
	{
	case Form::Eldste: gi(35, Grunn::Vane); gi(-std::max(0, b.folk - AAPNER[int(Form::Hovding)]), Grunn::Forvokst); gi(-t.frykt / 5, Grunn::Redd); if (p.gammel) gi(15, Grunn::Vane); break;
	case Form::Hovding: gi(5, Grunn::Sterk); gi(t.frykt / 2, Grunn::Sterk); gi(Trekk(p, Akse::Mot) * 10, Grunn::Modig); break;
	case Form::Ordforer: gi(15 + mange, Grunn::Forvokst); gi(Trekk(p, Akse::Selskap) * 10, Grunn::Selskap); gi(-t.frykt / 4, Grunn::Redd); break;
	case Form::Raad: gi(15 + mange, Grunn::Forvokst); gi(Trekk(p, Akse::Laere) * 10, Grunn::Magefolelse); if (t.form != Form::Raad) gi(std::max(0, -tillit) / 4, Grunn::Lei); gi(-t.frykt / 4, Grunn::Redd); break;
	case Form::Krone: gi(std::clamp(b.folk - AAPNER[int(Form::Krone)], 0, 60) / 2, Grunn::Forvokst); gi(t.frykt / 4, Grunn::Sterk); if (t.form != Form::Krone && t.form != Form::Raad) gi(std::max(0, tillit) / 2, Grunn::Ledet); break;
	default: break;
	}
	if (f == t.form) { gi(15, Grunn::Vane); gi(tillit / 2, tillit < 0 ? Grunn::Lei : Grunn::Ledet); } // en dårlig leder smitter over på styreformen
	gi(Mage(p, int(f), 10), Grunn::Magefolelse); if (hvorfor) *hvorfor = v.grunn[0]; return v.sum[0];
}
Svar Byttesvar(const Tilstand& t, const Borger& p, const Byen& b, Form til)
{
	Grunn for_ = Grunn::Magefolelse, mot = for_; const int ja = Onske(t, p, b, til, &for_), nei = Onske(t, p, b, t.form, &mot);
	const auto h = t.folk.find(p.id); Svar s; s.id = p.id; s.valg = ja > nei; s.poeng = std::abs(ja - nei); s.grunn = !s.valg ? mot : h != t.folk.end() && h->second.tillit <= MISTRO ? Grunn::Lei : for_; return s;
}
Svar Ledersvar(const Tilstand& t, const Borger& p, int vil /* prosent av de voksne som vil bytte */) // den som har makten alene, gir den bare fra seg når nesten alle vil det, eller når få stoler på hen
{
	Tavle v; v.Gi(0, 40, Grunn::Vane); v.Gi(1, vil / 2, Grunn::Lei); v.Gi(1, -Tillit(t), Grunn::Slitne); v.Gi(1, -Trekk(p, Akse::Mot) * 15, Grunn::Redd); if (p.gammel) v.Gi(1, 10, Grunn::Slitne); v.Gi(1, Mage(p, 90, 10), Grunn::Magefolelse); return v.Ut(p.id, 2);
}

// ------------------------------------------------ hvem som blir leder
int Best(const Folk& v, int ikke, const auto& poeng) { int ut = -1, mest = INT_MIN; for (const Borger& b : v) if (b.id != ikke) if (const int n = poeng(b); n > mest) { mest = n; ut = b.id; } return ut; } // ved likt den med lavest nummer
std::vector<int> Eldsteraad(const Folk& v, int ikke) // de gamle med respekt, eldst først. Er det ingen, den eldste folk liker
{
	const auto a = Anseelser(v); std::vector<const Borger*> l; for (const Borger& b : v) if (b.id != ikke && b.gammel && a.at(b.id) >= 0) l.push_back(&b);
	std::stable_sort(l.begin(), l.end(), [](const Borger* x, const Borger* y) { return x->alder > y->alder; }); std::vector<int> ut; for (const Borger* b : l) if (int(ut.size()) < PLASSER) ut.push_back(b->id);
	if (ut.empty()) if (const int id = Best(v, ikke, [&](const Borger& b) { return b.alder + (a.at(b.id) < 0 ? -100000 : 0); }); id >= 0) ut.push_back(id);
	return ut;
}
int Arving(const Folk& v, int konge) // eldste barn, så søsken, så partneren
{
	const Borger* k = Finn(v, konge); if (!k) return -1;
	return Best(v, konge, [&](const Borger& b) { return b.mor == konge || b.far == konge ? 3000000 + b.alder : (b.mor >= 0 && b.mor == k->mor) || (b.far >= 0 && b.far == k->far) ? 2000000 + b.alder : b.id == k->partner ? 1000000 : INT_MIN; });
}
int Trenger(const Byen& b, Lofte l, int frykt) { return l == Lofte::Mat ? std::max(0, 10 - b.matdager) * 4 : l == Lofte::Hus ? std::clamp((b.folk - b.senger) * 5, 0, 40) : l == Lofte::Trygghet ? std::min(40, b.trussel / 3 + frykt / 3) : 0; }
int Hjertesak(const Borger& p, Lofte l) { return (l == Lofte::Mat ? Trekk(p, Akse::Selskap) : l == Lofte::Hus ? Trekk(p, Akse::Flid) : -Trekk(p, Akse::Mot)) * 8 + Mage(p, 40 + int(l), 8); }

void Velg(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut)
{
	const auto a = Anseelser(v); std::vector<int> l; const int foer = t.ledere.empty() ? -1 : t.ledere[0]; if (foer >= 0) l.push_back(foer);
	while (int(l.size()) < KANDIDATER)
	{
		const int id = Best(v, foer >= 0 ? foer : t.forrige, [&](const Borger& p) { return std::count(l.begin(), l.end(), p.id) ? INT_MIN : a.at(p.id) + Trekk(p, Akse::Selskap) * 15 + Trekk(p, Akse::Mot) * 5 + Mage(p, 30, 10) + (p.id == t.stotte ? t.vekt : 0) - (p.borte ? 200 : 0); });
		if (id < 0) break;
		l.push_back(id);
	}
	if (l.empty() && !v.empty()) l.push_back(v[0].id); // bare den som nettopp ble avsatt, er igjen
	ut.kandidater.clear(); ut.stemmer.clear();
	for (const int id : l) { Kandidat k; k.id = id; int mest = INT_MIN; for (const Lofte x : {Lofte::Mat, Lofte::Hus, Lofte::Trygghet}) if (const int n = Trenger(b, x, t.frykt) + Hjertesak(*Finn(v, id), x); n > mest) { mest = n; k.lofte = x; } ut.kandidater.push_back(k); }
	for (const Borger& p : v)
	{
		Tavle s; const auto h = t.folk.find(p.id);
		for (size_t i = 0; i < l.size(); ++i)
		{
			const Borger& k = *Finn(v, l[i]); const int n = int(i); if (k.id == p.id) { s.Gi(n, 100, Grunn::Magefolelse); continue; }
			s.Gi(n, Foler(p, k.id) / 2, Grunn::Kjenner); if (Slekt(p, k)) s.Gi(n, 25, Grunn::Familie); if (p.hvem && k.hvem) s.Gi(n, person::Kjemi(*p.hvem, *k.hvem) / 5, Grunn::Magefolelse);
			s.Gi(n, Trenger(b, ut.kandidater[i].lofte, t.frykt) + Hjertesak(p, ut.kandidater[i].lofte), Grunn::Lofte); if (k.id == t.stotte) s.Gi(n, t.vekt, Grunn::Raad);
			if (k.id == foer) { s.Gi(n, (h == t.folk.end() ? 0 : h->second.tillit) / 2, Grunn::Ledet); if (t.brutt) s.Gi(n, -25, Grunn::Brutt); }
		}
		ut.stemmer.push_back(s.Ut(p.id, int(l.size())));
	}
	const Utfall u = avgjorelse::Tell(ut.stemmer); for (size_t i = 0; i < l.size(); ++i) ut.kandidater[i].stemmer = u.stemmer[i];
	if (!l.empty()) { t.ledere = {l[size_t(u.valg)]}; t.lofte = ut.kandidater[size_t(u.valg)].lofte; }
	t.brutt = false; t.valgdag = t.dag + PERIODE; t.stotte = -1; t.vekt = 0;
}
void FyllRaadet(Tilstand& t, const Folk& v) // hvert yrke velger sin. Yrkene uten plass kommer først, så de største
{
	const auto a = Anseelser(v);
	while (int(t.ledere.size()) < PLASSER && t.ledere.size() < v.size())
	{
		std::map<int, std::pair<int, int>> yrker; for (const Borger& b : v) { auto& [med, folk] = yrker[int(b.fag)]; if (Leder(t, b.id)) ++med; else ++folk; } // plasser, og hvor mange som kan velges
		int fag = -1; std::pair<int, int> best{}; for (const auto& [f, n] : yrker) if (n.second && (fag < 0 || std::pair(!f, n.first) < std::pair(!fag, best.first) || (!f == !fag && n.first == best.first && n.second > best.second))) { fag = f; best = n; } // de uten arbeid er ikke et yrke, og kommer sist
		std::map<int, int> stemmer; for (const Borger& p : v) if (int(p.fag) == fag) ++stemmer[Best(v, p.id, [&](const Borger& k) { return int(k.fag) != fag || Leder(t, k.id) ? INT_MIN : Foler(p, k.id) + a.at(k.id) / 2 + Mage(k, 31, 8) + (k.id == t.stotte ? t.vekt : 0); })];
		t.ledere.push_back(Best(v, -1, [&](const Borger& k) { return int(k.fag) != fag || Leder(t, k.id) ? INT_MIN : stemmer[k.id] * 1000 + a.at(k.id); }));
	}
}

// Tilliten til den som nettopp tok over, og gamle klager som ikke lenger gjelder
void Tiltredt(Tilstand& t, const Folk& v, const std::vector<int>& mistet)
{
	for (const Borger& p : v)
	{
		Hold& h = t.folk[p.id]; int n = 0; for (const int id : t.ledere) n += id == p.id ? 100 : Foler(p, id); h.dager = 0; h.trinn = Motstand::Ingen; h.tillit = t.ledere.empty() ? 0 : n / int(t.ledere.size()) / 2;
		for (const int id : mistet) if (!Leder(t, p.id)) { const Borger* k = Finn(v, id); if (p.id == id || (k && Slekt(p, *k))) { h.nag = NAG; h.tillit = std::min(h.tillit, -NAG); } }
	}
	t.siden = t.dag;
}
// Setter inn den neste, slik styreformen gjør det. mistet er de som ble tvunget ut
void Ny(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut, const std::vector<int>& mistet, int tar = -1)
{
	const std::vector<int> foer = t.ledere; const int ikke = mistet.empty() ? -1 : mistet[0]; if (v.empty()) return;
	switch (t.form)
	{
	case Form::Eldste: default: if (const auto l = Eldsteraad(v, ikke); !l.empty()) t.ledere = {l[0]}; break;
	case Form::Hovding: t.ledere = {tar >= 0 ? tar : Best(v, ikke, [](const Borger& p) { return Kamp(p) - (p.borte ? 200 : 0); })}; break;
	case Form::Ordforer: if (!mistet.empty()) { t.forrige = ikke; t.ledere.clear(); } Velg(t, v, b, ut); break;
	case Form::Raad: if (!mistet.empty() || t.dag >= t.valgdag) { t.ledere.clear(); t.valgdag = t.dag + PERIODE; } FyllRaadet(t, v); t.stotte = -1; t.vekt = 0; break;
	case Form::Krone: { const auto a = Anseelser(v); const Borger* k = Finn(v, t.arving); const Borger* f = Finn(v, t.forrige); t.ledere = {tar >= 0 ? tar : k ? k->id : f && ikke < 0 && a.at(f->id) >= 0 ? f->id : Best(v, ikke, [&](const Borger& p) { return a.at(p.id) * 10 + Trekk(p, Akse::Mot) * 30; })}; }
	}
	if (!t.ledere.empty() && t.ledere[0] < 0) t.ledere = {v[0].id}; // bare én igjen
	if (t.form != Form::Ordforer) t.lofte = Lofte::Ingen;
	t.arving = t.form == Form::Krone && !t.ledere.empty() ? Arving(v, t.ledere[0]) : -1;
	const bool samme = t.ledere == foer; if (samme && t.form == Form::Ordforer) { ut.hendt.push_back({Hendelse::Gjenvalgt, t.ledere[0], 0, t.form}); for (auto& [id, h] : t.folk) h.dager /= 2; }
	if (samme) return;
	Tiltredt(t, v, mistet); for (const int id : t.ledere) if (!std::count(foer.begin(), foer.end(), id)) ut.hendt.push_back({Hendelse::NyLeder, id, 0, t.form});
}
void Bytt(Tilstand& t, Form til, const Folk& v, Dagen& ut, Grunn hvorfor)
{
	const std::vector<int> foer = t.ledere; t.forrige = foer.empty() ? -1 : foer[0]; t.form = til; t.byttet = t.dag; t.ledigTil = t.dag + LEDIG; t.ledere.clear(); t.forslag = {}; t.krav = 0; t.arving = -1; t.lofte = Lofte::Ingen; t.brutt = false; t.valgdag = 0;
	Tiltredt(t, v, foer); ut.hendt.push_back({Hendelse::Byttet, t.forrige, 0, til, hvorfor});
}

void Folkemening(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut)
{
	const bool slutt = b.sultet && t.lofte == Lofte::Mat, usikkert = b.angrepet && t.lofte == Lofte::Trygghet && b.vakter * 10 < b.folk, trangt = t.lofte == Lofte::Hus && b.senger < b.folk && t.dag - t.siden >= PERIODE / 2;
	const bool brudd = !t.ledere.empty() && !t.brutt && (slutt || usikkert || trangt); if (brudd) { t.brutt = true; ut.hendt.push_back({Hendelse::LofteBrutt, t.ledere[0], int(t.lofte), t.form, Grunn::Brutt}); }
	int protest = 0, foer = 0;
	for (const Borger& p : v)
	{
		Hold& h = t.folk[p.id]; h.nag = std::max(0, h.nag - 1); foer += h.trinn >= Motstand::Protest; if (t.ledere.empty()) { h.dager = 0; h.trinn = Motstand::Ingen; continue; }
		if (Leder(t, p.id)) { h = {100, 0, 0, Motstand::Ingen}; continue; }
		int kjenner = 0, slekt = 0; for (const int id : t.ledere) { kjenner += Foler(p, id); if (const Borger* k = Finn(v, id)) slekt += Slekt(p, *k); }
		const int antall = int(t.ledere.size()); int uenig = 0; for (int o = 0; o < OMRAADER; ++o) if (b.folkene[size_t(o)]) uenig += Synes(t, p, b, Omraade(o)).valg != t.valg[size_t(o)];
		const int maal = std::clamp(p.mening / 2 + kjenner / antall / 2 + slekt * 20 / antall - p.urett / 2 - uenig * 4 - h.nag + (t.form == Form::Eldste ? 10 : 0) /* de eldste får færre krangler */, -100, 100);
		h.tillit += (maal - h.tillit) / 4 + (maal > h.tillit) - (maal < h.tillit); if (b.sultet) h.tillit -= SULT + (t.form == Form::Hovding ? FORST : 0); if (brudd) h.tillit -= BRUDD; h.tillit = std::clamp(h.tillit, -100, 100);
		h.dager = h.tillit <= MISTRO ? std::min(h.dager + (h.tillit <= SINT ? 2 : 1), 4 * FLYTTER) : std::max(0, h.dager - 1);
		const int mot = Trekk(p, Akse::Mot); // den redde holder det for seg selv, og bare den modige samler andre
		h.trinn = h.dager < SKJULT ? Motstand::Ingen : h.dager < PROTEST || mot < 0 ? Motstand::Skjult : h.dager < FLYTTER ? Motstand::Protest : mot > 0 ? Motstand::Oppror : Motstand::Flytte;
		protest += h.trinn >= Motstand::Protest;
	}
	if (protest > foer) ut.hendt.push_back({Hendelse::Protest, -1, protest, t.form, Grunn::Lei});
}

// Når en tredel er med: et opprør mot den som styrer alene, ellers et krav om at en annen tar over
void Uro(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut)
{
	if (t.ledere.empty() || t.dag - t.uro < RO) return;
	std::vector<int> med; const Borger* foran = nullptr; for (const Borger& p : v) if (!p.borte && t.folk[p.id].trinn >= Motstand::Protest) { med.push_back(p.id); if (t.folk[p.id].trinn == Motstand::Oppror && (!foran || Kamp(p) > Kamp(*foran))) foran = &p; }
	if (int(med.size()) * DEL < int(v.size()) || med.empty()) return;
	const std::vector<int> gamle = t.ledere; const bool alene = t.form == Form::Hovding || t.form == Form::Krone;
	if (!alene) // de voksne sier hva de synes, og over halvparten må ha mistet tilliten
	{
		t.uro = t.dag; int mot = 0; for (const Borger& p : v) mot += t.folk[p.id].tillit < 0; if (mot * 2 <= int(v.size())) { for (auto& [id, h] : t.folk) h.dager /= 2; return; }
		ut.hendt.push_back({Hendelse::Avsatt, gamle[0], mot, t.form, Grunn::Lei}); Ny(t, v, b, ut, gamle); return;
	}
	if (!foran) return; // uten noen modige blir det med protestene
	t.uro = t.dag; int styrke = 0, vern = 0; for (const Borger& p : v) if (!p.borte) { const int n = 30 + std::max(0, Kamp(p)); if (std::count(med.begin(), med.end(), p.id)) styrke += n; else if (t.folk[p.id].tillit >= 20) vern += n; }
	ut.hendt.push_back({styrke >= vern ? Hendelse::Oppror : Hendelse::OpprorSlatt, foran->id, int(med.size()), t.form, Grunn::Lei});
	if (styrke < vern) { for (const int id : med) { t.folk[id].dager = SKJULT; t.folk[id].trinn = Motstand::Skjult; } return; }
	std::map<int, int> vil; for (const int id : med) { Form best = t.form; int mest = INT_MIN; for (int f = 0; f < FORMER; ++f) if (Aapen(t, Form(f)) && Form(f) != Form::Krone) if (const int n = Onske(t, *Finn(v, id), b, Form(f)) - (Form(f) == t.form ? 40 : 0); n > mest) { mest = n; best = Form(f); } ++vil[int(best)]; } // ingen gjør opprør for å få en ny konge
	const Form til = Form(std::max_element(vil.begin(), vil.end(), [](const auto& x, const auto& y) { return x.second < y.second; })->first);
	const int leder = foran->id; if (til == t.form) { ut.hendt.push_back({Hendelse::Avsatt, gamle[0], int(med.size()), t.form, Grunn::Lei}); Ny(t, v, b, ut, gamle, leder); } else { Bytt(t, til, v, ut, Grunn::Lei); t.forrige = gamle[0]; }
}
void Utfordring(Tilstand& t, const Folk& v, const Byen& b, uint32_t slump, Dagen& ut)
{
	const Borger* h = t.ledere.empty() ? nullptr : Finn(v, t.ledere[0]); if (!h || h->borte || t.dag - t.utfordret < RO / 2) return;
	const int hvem = Best(v, h->id, [&](const Borger& p) { return p.borte || p.gammel || Trekk(p, Akse::Mot) < 0 || Slekt(p, *h) ? INT_MIN : Kamp(p) - t.folk[p.id].tillit / 3; }); if (hvem < 0) return;
	const Borger& u = *Finn(v, hvem); const int sjanse = 3 + (t.folk[hvem].tillit <= MISTRO ? 12 : 0) + (h->gammel ? 8 : 0) + Trekk(u, Akse::Mot) * 2; if (int(Bland(slump, 1) % 100) >= sjanse) return;
	t.utfordret = t.dag; if (Kamp(u) + int(Bland(slump, 2) % 31) <= Kamp(*h) + int(Bland(slump, 3) % 31)) { ut.hendt.push_back({Hendelse::Utfordret, hvem, 0, t.form, Grunn::Sterk}); return; }
	const std::vector<int> gamle = t.ledere; ut.hendt.push_back({Hendelse::Avsatt, gamle[0], 0, t.form, Grunn::Sterk}); Ny(t, v, b, ut, gamle, hvem);
}
void Krev(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut) // byen kan ta opp et bytte selv
{
	if (t.ledere.empty() || t.forslag.til != Form::Antall || t.dag - t.byttet < PERIODE || t.dag - t.avvist < RO) { t.krav = 0; return; }
	int vil[FORMER] = {}, best[FORMER], hvem[FORMER]; std::fill_n(best, FORMER, 0); std::fill_n(hvem, FORMER, -1);
	for (const Borger& p : v)
	{
		const int naa = Onske(t, p, b, t.form); int f = int(t.form), mest = naa; for (int i = 0; i < FORMER; ++i) if (Aapen(t, Form(i))) if (const int n = Onske(t, p, b, Form(i)); n > mest) { mest = n; f = i; }
		if (f != int(t.form)) { ++vil[f]; if (mest - naa > best[f]) { best[f] = mest - naa; hvem[f] = p.id; } }
	}
	int misnoyde = 0; for (const int n : vil) misnoyde += n;
	const int f = int(std::max_element(vil, vil + FORMER) - vil); if (misnoyde * 2 <= int(v.size())) { t.krav = 0; return; } if (++t.krav < KRAV) return;
	t.krav = 0; if (Foresla(t, Form(f), t.dag, hvem[f])) ut.hendt.push_back({Hendelse::Foreslatt, hvem[f], vil[f], Form(f)});
}
void Avstemning(Tilstand& t, const Folk& v, const Byen& b, Dagen& ut)
{
	if (t.forslag.til == Form::Antall || t.dag < t.forslag.dag) return;
	const Forslag f = t.forslag; const Utfall u = OmBytte(t, v, b, f.til); t.forslag = {}; ut.stemmer = u.svar; int tyngst = 0; Grunn g = Grunn::Magefolelse; for (const Svar& s : u.svar) if (s.valg == u.valg && s.poeng > tyngst) { tyngst = s.poeng; g = s.grunn; }
	if (u.valg) { Bytt(t, f.til, v, ut, g); return; }
	t.avvist = t.dag; ut.hendt.push_back({Hendelse::Avvist, f.av, u.stemmer[1], f.til, g}); // under høvding og krone ser de som ville bytte, hvem som sa nei
	if (t.form == Form::Hovding || t.form == Form::Krone) for (const Borger& p : v) if (!Leder(t, p.id) && Byttesvar(t, p, b, f.til).valg) t.folk[p.id].tillit = std::max(-100, t.folk[p.id].tillit - 10);
}
}

Dagen Morgen(Tilstand& t, Folk v, const Byen& b, int dag, uint32_t slump)
{
	Dagen ut; if (dag <= t.dag) return ut;
	const int hopp = t.dag ? dag - t.dag : 1; t.dag = dag; std::sort(v.begin(), v.end(), [](const Borger& x, const Borger& y) { return x.id < y.id; });
	t.mest = std::max(t.mest, b.folk); t.krig |= b.angrepet; t.frykt = std::clamp(t.frykt - 2 * hopp + (b.angrepet ? ANGREP : 0) + (b.drap ? DRAP : 0), 0, 100);
	std::erase_if(t.folk, [&](const auto& p) { return !Finn(v, p.first); }); if (!Finn(v, t.stotte)) { t.stotte = -1; t.vekt = 0; }
	std::vector<int> borte; std::erase_if(t.ledere, [&](int id) { if (Finn(v, id)) return false; borte.push_back(id); return true; }); for (const int id : borte) { t.forrige = id; ut.hendt.push_back({Hendelse::Borte, id, 0, t.form}); }
	for (const Borger& p : v) t.folk.try_emplace(p.id);
	if (v.empty()) { t.arving = -1; return ut; }
	if (dag < t.ledigTil) { Folkemening(t, v, b, ut); return ut; }
	const bool raad = t.form == Form::Raad, valg = raad || t.form == Form::Ordforer; if (t.ledere.empty() || (raad && !borte.empty()) || (valg && dag >= t.valgdag)) Ny(t, v, b, ut, {});
	if (t.form == Form::Krone && !t.ledere.empty()) t.arving = Arving(v, t.ledere[0]);
	Folkemening(t, v, b, ut); Avstemning(t, v, b, ut); Uro(t, v, b, ut); if (t.form == Form::Hovding && dag >= t.ledigTil) Utfordring(t, v, b, slump, ut); Krev(t, v, b, ut);
	int drar = -1; for (const Borger& p : v) if (const Hold& h = t.folk[p.id]; h.trinn == Motstand::Flytte && h.dager >= FLYTTER * 3 / 2 && h.tillit <= SINT && (drar < 0 || h.dager > t.folk[drar].dager)) drar = p.id;
	if (drar >= 0) { ut.hendt.push_back({Hendelse::VilFlytte, drar, 0, t.form, Grunn::Lei}); t.folk[drar].dager = FLYTTER; } // høyst én om dagen. Bygda avgjør om det kan skje
	const Myndighet m = Hvem(t, v, Emne::Hverdag); for (int o = 0; o < OMRAADER; ++o) { std::vector<Svar> l; for (const int id : m.hvem) if (const Borger& p = *Finn(v, id); !p.borte) l.push_back(Synes(t, p, b, Omraade(o))); t.valg[size_t(o)] = avgjorelse::Tell(std::move(l), m.hvordan, t.valg[size_t(o)]).valg; }
	return ut;
}

// ------------------------------------------------ hvem som bestemmer
bool Leder(const Tilstand& t, int id) { return std::count(t.ledere.begin(), t.ledere.end(), id) > 0; }
bool Aapen(const Tilstand& t, Form f) { return int(f) >= 0 && f < Form::Antall && (t.mest >= AAPNER[int(f)] || (f == Form::Hovding && t.krig)); }
int Tillit(const Tilstand& t) { int sum = 0, n = 0; for (const auto& [id, h] : t.folk) if (!Leder(t, id)) { sum += h.tillit; ++n; } return n ? sum / n : 0; }
int Anseelse(const Folk& voksne, int id) { int sum = 0, n = 0; for (const Borger& b : voksne) if (b.id != id) { sum += Foler(b, id); ++n; } return n ? sum / n : 0; }
int Kamp(const Borger& b) { const int helse = b.hvem ? b.hvem->helse : 100, vakt = b.hvem ? b.hvem->ferdighet[int(person::Fag::Vakt)] : 0; return std::min(b.kamper, 5) * 6 + Trekk(b, Akse::Mot) * 12 + Trekk(b, Akse::Kropp) * 12 + vakt / 300 + helse / 5 - (b.gammel ? 25 : 0); }
Myndighet Hvem(const Tilstand& t, const Folk& voksne, Emne e)
{
	Myndighet m; m.folket = t.form != Form::Hovding && t.form != Form::Krone; const auto alle = [&] { for (const Borger& b : voksne) m.hvem.push_back(b.id); };
	if (t.ledere.empty()) { if (e == Emne::Stort) alle(); m.folket = false; return m; } // noen må svare når det er krig. Resten venter til byen har en leder
	m.hvem = t.ledere; m.hvordan = t.form == Form::Raad ? Bestemmer::Flertall : Bestemmer::Alene;
	if (e == Emne::Hverdag || !m.folket || t.form == Form::Raad) return m;
	m.hvem.clear(); m.hvordan = Bestemmer::Alle; if (e == Emne::Stort || t.form == Form::Ordforer) { alle(); return m; }
	m.hvordan = Bestemmer::Enige; m.hvem = Eldsteraad(voksne, -1); if (!std::count(m.hvem.begin(), m.hvem.end(), t.ledere[0])) m.hvem.insert(m.hvem.begin(), t.ledere[0]);
	return m;
}

// ------------------------------------------------ hverdagen
int Valgene(Omraade o) { return T[int(o)].antall; }
const char* Valget(Omraade o, int valg) { return valg >= 0 && valg < Valgene(o) ? T[int(o)].valg[valg] : ""; }
const char* Navn(Omraade o) { return T[int(o)].navn; }
Svar Synes(const Tilstand& t, const Borger& p, const Byen& b, Omraade o)
{
	Tavle v; const int trangt = std::clamp((b.folk - b.senger) * 6, 0, 40), farlig = std::max(b.trussel, t.frykt) / 2, redd = -Trekk(p, Akse::Mot) * 10; const bool leder = Leder(t, p.id), snart = b.vinterOm <= 4;
	const auto lovet = [&](Lofte l) { return leder && t.lofte == l ? LOVET : 0; };
	v.Gi(0, ROLIG, Grunn::Rolig); v.Gi(t.valg[size_t(o)], VANE, Grunn::Vane);
	switch (o)
	{
	case Omraade::Jobber:
		v.Gi(1, std::max(0, 10 - b.matdager) * 6, Grunn::Sult); v.Gi(1, lovet(Lofte::Mat), Grunn::Lofte); if (snart) v.Gi(2, std::max(0, 12 - b.veddager) * 5, Grunn::Kulde); v.Gi(3, trangt, Grunn::Fullt); v.Gi(3, lovet(Lofte::Hus), Grunn::Lofte); v.Gi(3, Trekk(p, Akse::Flid) * 8, Grunn::Magefolelse); break;
	case Omraade::Bygging:
		if (b.matdager < avgjorelse::LITEN_MAT) v.Gi(0, 30, Grunn::Sult); v.Gi(1, trangt, Grunn::Fullt); v.Gi(1, lovet(Lofte::Hus), Grunn::Lofte); v.Gi(2, std::max(0, b.lager - 60), Grunn::Lager); v.Gi(3, farlig, Grunn::Svake); v.Gi(3, farlig ? redd : 0, Grunn::Redd); v.Gi(3, lovet(Lofte::Trygghet), Grunn::Lofte); break;
	case Omraade::Mat:
		if (b.matdager >= 8) v.Gi(0, 15, Grunn::Rikelig); if (p.hvem && p.hvem->saertrekk == person::Saer::Gavmild) v.Gi(0, 10, Grunn::Gavmild); v.Gi(1, std::max(0, 8 - b.matdager) * 6, Grunn::Sult); if (snart && b.matdager < 15) v.Gi(1, 25, Grunn::Vinter); break;
	case Omraade::Handel:
		v.Gi(0, b.uvenner * 5, Grunn::Uvenner); v.Gi(1, std::max(0, 8 - b.matdager) * 6, Grunn::Sult); v.Gi(1, lovet(Lofte::Mat), Grunn::Lofte); if (b.matdager >= 15) v.Gi(2, std::max(0, b.lager - 50), Grunn::Handel); v.Gi(2, Trekk(p, Akse::Selskap) * 8, Grunn::Selskap); break;
	case Omraade::Forsvar:
		v.Gi(1, farlig, Grunn::Svake); v.Gi(1, farlig ? redd : 0, Grunn::Redd); v.Gi(1, lovet(Lofte::Trygghet), Grunn::Lofte); if (t.form == Form::Hovding) v.Gi(1, 10, Grunn::Sterk); if (!farlig && b.vakter * 8 > b.folk) v.Gi(2, 25, Grunn::Rolig); if (b.vakter && b.matdager < avgjorelse::LITEN_MAT) v.Gi(2, 25, Grunn::Sult); break;
	case Omraade::Utforsking: default:
		v.Gi(1, 30, Grunn::Nysgjerrig); v.Gi(1, Trekk(p, Akse::Ute) * 10, Grunn::Nysgjerrig); v.Gi(0, farlig, Grunn::Redd); if (b.matdager < avgjorelse::LITEN_MAT) v.Gi(0, 25, Grunn::Sult); if (b.vinterOm <= 1) v.Gi(0, 25, Grunn::Vinter);
	}
	for (int i = 0; i < Valgene(o); ++i) v.Gi(i, Mage(p, 50 + int(o) * avgjorelse::VALG + i, 5), Grunn::Magefolelse);
	return v.Ut(p.id, Valgene(o));
}

// ------------------------------------------------ spilleren
bool KanForesla(const Tilstand& t, Form f, int dag) { return f != t.form && Aapen(t, f) && t.forslag.til == Form::Antall && !t.ledere.empty() && dag - t.byttet >= PERIODE && dag - t.avvist >= RO; }
bool Foresla(Tilstand& t, Form f, int dag, int av) { if (!KanForesla(t, f, dag)) return false; t.forslag = {f, dag + BETENKNING, av}; return true; }
bool Stott(Tilstand& t, int id, int vekt) { if (vekt <= 0 || !t.folk.count(id)) return false; t.stotte = id; t.vekt = vekt; return true; }
Utfall OmBytte(const Tilstand& t, const Folk& voksne, const Byen& b, Form til)
{
	std::vector<Svar> l; int ja = 0; for (const Borger& p : voksne) { l.push_back(Byttesvar(t, p, b, til)); ja += l.back().valg; }
	if (t.form == Form::Hovding || t.form == Form::Krone) { const int vil = ja * 100 / std::max(1, int(voksne.size())); l.clear(); for (const Borger& p : voksne) if (Leder(t, p.id)) l.push_back(Ledersvar(t, p, vil)); }
	return avgjorelse::Tell(std::move(l), Bestemmer::Flertall);
}

Svar Vil(const Tilstand& t, const Borger& p, const Byen& b, Form til) { return Byttesvar(t, p, b, til); }

// ------------------------------------------------ merkene på stokken
bool Mistillit(Tilstand& t, Folk v, const Byen& b, int dag, int prosent, Dagen& ut)
{
	if (t.ledere.empty() || v.empty()) return false;
	std::sort(v.begin(), v.end(), [](const Borger& x, const Borger& y) { return x.id < y.id; }); const std::vector<int> gamle = t.ledere; int mot = 0; for (const Borger& p : v) mot += t.folk[p.id].tillit < 0;
	const Borger* l = Finn(v, gamle[0]); if (t.form == Form::Hovding || t.form == Form::Krone ? !l || !Ledersvar(t, *l, prosent).valg : mot * 2 <= int(v.size())) return false;
	t.dag = dag; t.uro = dag; ut.hendt.push_back({Hendelse::Avsatt, gamle[0], mot, t.form, Grunn::Lei}); Ny(t, v, b, ut, gamle); return true;
}
void Forkast(Tilstand& t, const std::vector<int>& hvem) { for (const int id : hvem) if (const auto h = t.folk.find(id); h != t.folk.end() && !Leder(t, id)) { h->second.tillit = std::max(-100, h->second.tillit - FORKASTET); h->second.dager = std::min(h->second.dager + SKJULT, 4 * FLYTTER); } }

// ------------------------------------------------ følger og tekst
int Arbeid(const Tilstand& t, int id, int dag)
{
	if (dag < t.ledigTil) return TREGERE;
	const auto h = t.folk.find(id); return h == t.folk.end() || h->second.trinn == Motstand::Ingen ? 100 : h->second.trinn == Motstand::Skjult ? 90 : 60;
}
const char* Navn(Form f) { constexpr const char* N[] = {"Elders", "Chief", "Mayor", "Council", "Crown"}; static_assert(std::size(N) == size_t(FORMER)); return int(f) >= 0 && f < Form::Antall ? N[int(f)] : ""; }
const char* Tittel(Form f) { constexpr const char* N[] = {"Eldest", "Chief", "Mayor", "Council member", "Ruler"}; static_assert(std::size(N) == size_t(FORMER)); return int(f) >= 0 && f < Form::Antall ? N[int(f)] : ""; }
const char* Tekst(Lofte l) { constexpr const char* N[] = {"", "No one will go hungry", "A bed for everyone", "Guards to keep us safe"}; static_assert(std::size(N) == size_t(Lofte::Antall)); return int(l) >= 0 && l < Lofte::Antall ? N[int(l)] : ""; }
const char* Tekst(Motstand m) { constexpr const char* N[] = {"", "Keeps quiet, but works slower", "Protests in the open", "Wants to leave", "Is gathering people against the leader"}; static_assert(std::size(N) == size_t(Motstand::Antall)); return int(m) >= 0 && m < Motstand::Antall ? N[int(m)] : ""; }
std::string Tekst(const Hendelse& h, const std::string& navn)
{
	const std::string n = navn.empty() ? "Someone" : navn, form = Navn(h.form), tall = std::to_string(h.tall);
	switch (h.slag)
	{
	case Hendelse::NyLeder: return h.form == Form::Eldste ? n + " now leads the elders" : h.form == Form::Raad ? n + " joined the council" : h.form == Form::Krone ? n + " now wears the crown" : h.form == Form::Hovding ? n + " is the new chief" : n + " was elected mayor";
	case Hendelse::Gjenvalgt: return n + " was elected mayor again";
	case Hendelse::Borte: return "We lost our leader " + n;
	case Hendelse::Avsatt: return n + " no longer leads us";
	case Hendelse::Utfordret: return n + " challenged the chief and lost";
	case Hendelse::Foreslatt: return n + " wants a new way to lead: " + form;
	case Hendelse::Byttet: return "We changed how we are led: " + form;
	case Hendelse::Avvist: return "We said no to a new way to lead: " + form;
	case Hendelse::LofteBrutt: return n + " broke a promise: " + Tekst(Lofte(h.tall));
	case Hendelse::Protest: return tall + (h.tall == 1 ? " person is" : " people are") + " protesting in the open";
	case Hendelse::VilFlytte: return n + " wants to leave because of how we are led";
	case Hendelse::Oppror: return n + " led an uprising, and the leader fell";
	case Hendelse::OpprorSlatt: return n + " led an uprising, but the leader held on";
	default: return "";
	}
}

// ------------------------------------------------ lagring
constexpr int VERSJON = 1;
void Skriv(std::ostream& o, const Tilstand& t)
{
	o << VERSJON << ' ' << int(t.form); for (const int n : {t.dag, t.siden, t.mest, t.frykt, int(t.krig), t.byttet, t.avvist, t.ledigTil, t.valgdag, t.uro, t.utfordret, t.krav, t.forrige, t.arving, int(t.lofte), int(t.brutt), t.stotte, t.vekt, int(t.forslag.til), t.forslag.dag, t.forslag.av}) o << ' ' << n;
	for (const int n : t.valg) o << ' ' << n;
	o << ' ' << t.ledere.size(); for (const int id : t.ledere) o << ' ' << id;
	o << ' ' << t.folk.size(); for (const auto& [id, h] : t.folk) o << ' ' << id << ' ' << h.tillit << ' ' << h.dager << ' ' << h.nag << ' ' << int(h.trinn); o << ' ';
}
bool Les(std::istream& i, Tilstand& ut)
{
	const auto mellom = [](int n, int fra, int til) { return n >= fra && n <= til; }; constexpr int MANGE = 100000;
	Tilstand t; int versjon = 0, form = 0, krig = 0, lofte = 0, brutt = 0, til = 0, n = 0; i >> versjon >> form >> t.dag >> t.siden >> t.mest >> t.frykt >> krig >> t.byttet >> t.avvist >> t.ledigTil >> t.valgdag >> t.uro >> t.utfordret >> t.krav >> t.forrige >> t.arving >> lofte >> brutt >> t.stotte >> t.vekt >> til >> t.forslag.dag >> t.forslag.av;
	if (!i || versjon != VERSJON || !mellom(form, 0, FORMER - 1) || !mellom(krig, 0, 1) || !mellom(lofte, 0, int(Lofte::Antall) - 1) || !mellom(brutt, 0, 1) || !mellom(til, 0, FORMER) || til == form || t.dag < 0 || t.mest < 0 || !mellom(t.frykt, 0, 100) || !mellom(t.krav, 0, KRAV) || t.vekt < 0) return false;
	if (t.siden > t.dag || t.byttet > t.dag || t.avvist > t.dag || t.uro > t.dag || t.utfordret > t.dag || t.ledigTil > t.dag + LEDIG || t.valgdag > t.dag + PERIODE || t.forslag.dag > t.dag + BETENKNING) return false; // en dag langt fram i tid ville låst styret for alltid
	t.form = Form(form); t.krig = krig != 0; t.lofte = Lofte(lofte); t.brutt = brutt != 0; t.forslag.til = Form(til); for (int o = 0; o < OMRAADER; ++o) { i >> t.valg[size_t(o)]; if (!i || !mellom(t.valg[size_t(o)], 0, Valgene(Omraade(o)) - 1)) return false; }
	i >> n; if (!i || !mellom(n, 0, t.form == Form::Raad ? PLASSER : 1)) return false;
	while (n--) { int id = -1; i >> id; if (!i || id < 0 || Leder(t, id)) return false; t.ledere.push_back(id); }
	i >> n; if (!i || !mellom(n, 0, MANGE)) return false;
	while (n--) { int id = -1, trinn = 0; Hold h; i >> id >> h.tillit >> h.dager >> h.nag >> trinn; if (!i || id < 0 || !mellom(h.tillit, -100, 100) || !mellom(h.dager, 0, 4 * FLYTTER) || !mellom(h.nag, 0, NAG) || !mellom(trinn, 0, int(Motstand::Antall) - 1)) return false; h.trinn = Motstand(trinn); if (!t.folk.emplace(id, h).second) return false; }
	ut = std::move(t); return true;
}
}
