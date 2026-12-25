#include "Byoversikt.h"
#include <algorithm>
#include <map>

namespace gard::byoversikt
{
static const char* const AARSTIDER[] = {"Spring", "Summer", "Autumn", "Winter"};
static const struct { Vare vare; const char *tittel, *ikon; } FULLE[] = {{VED, "Storage is full of wood", "i_0"}, {STEIN, "Storage is full of stone", "i_1"}, {FISK, "Storage is full of fish", "i_2"}, {KAAL, "Storage is full of crops", "i_3"}, {BAER, "Storage is full of berries", "i_4"}, {JERN, "Storage is full of iron", "i_jern"}, {KULL, "Storage is full of coal", "i_kull"}, {KRYSTALL, "Storage is full of crystals", "i_krystall"}};

static std::string Tall(int n, const char* en, const char* mange) { return std::to_string(n) + " " + (n == 1 ? en : mange); }
static int Ledige(const Bygd& b) { return int(std::count_if(b.folk.begin(), b.folk.end(), [](const Folk& f) { return !f.barn && f.jobb == Jobb::Ingen; })); }
int Humortrinn(int humor) { return humor >= GLAD ? 2 : humor >= GREIT ? 1 : 0; }

// ------------------------------------------------ sakene som venter på et valg
static void FraByene(const Bygd& b, std::vector<Kort>& ut) // de samme som i Saker.cpp
{
	for (const saker::Sak& s : saker::Venter(b.utland, b.Vi(), b.allianser.tilbud, b.allianser.frist, nullptr, b.Reisesider(), b.Bistandssak(), b.Krigssak(), b.Oppsigelsessak()))
	{
		Kort k; k.gjor = Trykk::Svar; k.ark = s.ark; k.by = s.by; k.fare = s.fare; k.tittel = s.tittel; k.ikon = s.ikon; k.frist = s.dager <= 0 ? "Last day" : s.frist + " left";
		k.tekst = s.fare ? "They demand " + s.linje + ". If we refuse, they may attack. If we pay, they may come back for more." : "They offer " + s.linje + ". They leave when the time is up."; if (s.ark == byskjerm::Ark::Allianse) k.tekst = "They want to stand with us. See what the adults think before you answer."; if (s.ark == byskjerm::Ark::Reisende) k.tekst = s.linje + ". They leave when the time is up."; if (s.ark == byskjerm::Ark::Hjelp) k.tekst = s.linje + ". Everyone decides for themselves, but a sign from you can change minds."; if (s.slutt) k.tekst = "Our town may end this alliance when the time is up. A sign from you can change minds."; if (s.ark == byskjerm::Ark::Krig) k.tekst = s.linje + ". They go if most still want to when the time is up. A sign from you can change minds."; k.knapp = s.ark == byskjerm::Ark::Hjelp || s.ark == byskjerm::Ark::Krig ? "See who will go" : s.fare ? "Answer them" : s.ark == byskjerm::Ark::Allianse ? "Hear what people say" : "See the offer"; ut.push_back(std::move(k));
	}
}
static void ForLite(const Bygd& b, const Forraad& f, bool liste, std::vector<Kort>& ut)
{
	// så mange som trengs i tillegg til dem som alt er i gang. Er de ledige for få til begge deler, deles de, så ingen regnes med to ganger
	const int ledige = Ledige(b), dager = std::max(1, f.vinter ? f.dager : f.tilVinter), fisk = f.vinter ? FISK_PER_VINTERDAG * b.Vinterfisk() / tall::GIR_FISK : FISK_PER_DAG;
	const auto igang = [&](bool ved) { return int(std::count_if(b.folk.begin(), b.folk.end(), [&](const Folk& p) { return !p.barn && (ved ? p.jobb == Jobb::Hogg || p.jobb == Jobb::Skog : p.jobb == Jobb::Fiske || p.jobb == Jobb::Dyrk || p.jobb == Jobb::Sank); })); };
	const auto trengs = [&](bool ved, int mangler) // er det tomt nå, må det også skaffes nok til i dag
	{
		const int gir = std::max(1, ved ? VED_PER_DAG : fisk), idag = !ved || f.vinter ? std::max(0, (ved ? f.vedPerNatt : f.matPerDag) - (ved ? f.ved : f.mat)) : 0;
		return std::max(0, std::max((mangler + gir * dager - 1) / (gir * dager), (idag + gir - 1) / gir) - igang(ved));
	};
	const auto legg = [&](bool ved, int send, bool nok, const char* tittel, std::string frist, std::string tekst)
	{
		Kort k; k.fare = true; k.ikon = ved ? "i_0" : "r_kurv"; k.tittel = tittel; k.frist = std::move(frist);
		k.tekst = tekst + (nok ? Tall(igang(ved), "person is already on it.", "people are already on it.") : ledige ? Tall(ledige, "person has no job.", "people have no job.") : liste ? "Everyone has a job, so someone must switch." : "Everyone has a job. Click a person to give them another one.");
		if (send) { k.gjor = ved ? Trykk::Hogg : Trykk::Fisk; k.antall = send; k.knapp = "Send " + std::to_string(send) + (ved ? " to cut wood" : " to fish"); } else if (liste) { k.gjor = Trykk::Folk; k.knapp = "See who does what"; }
		ut.push_back(std::move(k));
	};
	if (!f.vinter && f.tilVinter > AARSDAGER) { if (f.mat < f.matPerDag) { const int n = trengs(false, f.matPerDag * f.tilVinter); legg(false, std::min(n, ledige), !n, "Almost no food", "Less than a day left", "People will go hungry today. "); } return; } // det er lenge til vinteren
	const std::string frist = f.vinter ? "Winter, " + Tall(f.dager, "day", "days") + " left" : "Winter in " + Tall(f.tilVinter, "day", "days");
	const bool vedFoerst = (long long)(f.ved) * f.matPerDag <= (long long)(f.mat) * f.vedPerNatt; // det som rekker kortest, kommer først
	const int hogge = f.manglerVed ? trengs(true, f.manglerVed) : 0, skaffe = f.manglerMat ? trengs(false, f.manglerMat + (f.vinter ? 0 : f.matPerDag * f.tilVinter)) : 0 /* fram til vinteren spises det også */, foerst = vedFoerst ? hogge : skaffe, sist = hogge + skaffe - foerst;
	const int send = hogge + skaffe <= ledige ? foerst : (ledige * foerst + hogge + skaffe - 1) / (hogge + skaffe); // det som haster mest, får den siste
	for (const bool ved : {vedFoerst, !vedFoerst}) if (const int m = ved ? f.manglerVed : f.manglerMat) legg(ved, ved == vedFoerst ? send : std::min(sist, ledige - send), !(ved ? hogge : skaffe), ved ? "Too little firewood" : "Too little food", frist, "We need " + std::to_string(m) + (ved ? " more wood to stay warm until spring. " : " more food to eat until spring. "));
}

// ------------------------------------------------ det som kunne vært bedre, det viktigste først
static void Raadene(const Bygd& b, const Oversikt& o, bool liste, std::vector<Raad>& ut)
{
	// de som er for såret til å bli friske av seg selv, og ingen steller dem. Et lett sår gror alltid
	const int saaret = int(std::count_if(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return b.Holdersengen(f) || lege::Trinnet(f.saar) >= lege::Trinn::Dypt; })); const bool hytte = !b.Alle(Slag::Legehytte).empty();
	if (saaret && std::none_of(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return f.jobb == Jobb::Lege && b.ting.count(f.hytte) && !b.Sengeliggende(f); })) ut.push_back({!hytte ? Trykk::Bygg : liste ? Trykk::Folk : Trykk::Ingen, -1, Tall(saaret, "person is badly wounded", "people are badly wounded"), hytte ? "Nobody works as a healer" : "Build a healer's hut", "legehytte"});
	if (const int ute = o.folk - o.senger; ute > 0) ut.push_back({Trykk::Bygg, -1, Tall(ute, "person has no bed", "people have no bed"), "Build a house for them", "hus"});
	// de misfornøyde, og det som plager flest av dem
	std::map<std::string, int> grunner; int trist = -1, lavest = 101, antall = 0;
	for (const Folk& f : b.folk)
	{
		const std::vector<person::Grunn> g = b.Grunner(f); const int h = person::Humor(g); if (Humortrinn(h)) continue;
		++antall; if (h < lavest) { lavest = h; trist = f.id; }
		const person::Grunn* verst = nullptr; for (const person::Grunn& q : g) if (q.poeng < 0 && (!verst || q.poeng < verst->poeng)) verst = &q; if (verst) ++grunner[verst->tekst];
	}
	if (antall) { const auto flest = std::max_element(grunner.begin(), grunner.end(), [](const auto& a, const auto& c) { return a.second < c.second; }); ut.push_back({Trykk::Person, trist, Tall(antall, "person is unhappy", "people are unhappy"), flest == grunner.end() ? "Click to see why" : "Most of all: " + flest->first, ""}); }
	if (!b.Alle(Slag::Tomt).empty() && std::none_of(b.folk.begin(), b.folk.end(), [](const Folk& f) { return f.jobb == Jobb::Bygg; })) ut.push_back({liste ? Trykk::Folk : Trykk::Ingen, -1, Tall(int(b.Alle(Slag::Tomt).size()), "building waits", "buildings wait"), "Nobody works as a builder", "r_hammer"});
	if (const int lagre = int(b.Alle(Slag::Lager).size())) for (const auto& v : FULLE) if (b.Antall(v.vare) >= lagre * Bygd::Rom()) { ut.push_back({Trykk::Bygg, -1, v.tittel, "Nothing more fits. Build another storage", v.ikon}); break; }
	if (const int n = Ledige(b); n && std::none_of(o.kort.begin(), o.kort.end(), [](const Kort& k) { return k.gjor == Trykk::Hogg || k.gjor == Trykk::Fisk; })) 
	{
		const auto foerst = std::find_if(b.folk.begin(), b.folk.end(), [](const Folk& f) { return !f.barn && f.jobb == Jobb::Ingen; }); // uten liste åpnes kortet til den første av dem
		if (liste || foerst == b.folk.end()) ut.push_back({liste ? Trykk::Folk : Trykk::Ingen, -1, Tall(n, "person has no job", "people have no job"), "Find something for them to do", "r_oks"});
		else ut.push_back({Trykk::Person, foerst->id, Tall(n, "person has no job", "people have no job"), "Pick a job for " + foerst->navn, "r_oks"});
	}
	if (int(ut.size()) > RAAD) ut.resize(size_t(RAAD));
}

static Lagerlinje Linje(int har, int perDag, int dager, int mangler, const char* en, const char* mange)
{
	Lagerlinje l; l.av = dager; l.nok = !mangler; l.klarer = l.nok ? dager : std::min(dager, har / std::max(1, perDag));
	l.kort = l.nok ? "Enough until spring" : std::to_string(mangler) + " more needed"; l.tekst = l.nok ? l.kort : "Lasts " + std::to_string(l.klarer) + " of " + Tall(dager, en, mange) + ". " + l.kort; return l;
}

static void Naboene(const Bygd& b, std::vector<Naboby>& ut)
{
	const nabo::Verden& v = b.utland;
	for (const int i : byskjerm::Kjente(v, b.Vi()))
	{
		const nabo::Vet& k = v.vet[size_t(i)]; const byskjerm::Forhold f = byskjerm::Forholdet(v, i); const int d = std::max(0, b.Dag() - k.dag);
		ut.push_back({i, f.farge, v.byer[size_t(i)].navn, std::string(k.sett ? "Seen " : "Heard of ") + (d == 0 ? "today" : d == 1 ? "yesterday" : std::to_string(d) + " days ago"), f.navn});
	}
}

Oversikt Lag(const Bygd& b, const Forraad& f, bool liste)
{
	Oversikt o; o.folk = int(b.folk.size()); o.paaReise = b.Ute(); o.hus = int(b.Alle(Slag::Hus).size()); o.senger = b.Sengene(); o.byer = !b.utland.byer.empty(); o.forraad = f;
	const int siden = b.Dag() - 1; o.tid = "Year " + std::to_string(b.Aar()) + ", " + AARSTIDER[int(b.Tid())] + ". " + (siden ? Tall(siden, "day", "days") + " since the first night." : "The first day.");
	o.grupper[0].navn = "Children"; o.grupper[1].navn = "Adults"; o.grupper[2].navn = "Elders";
	for (const Folk& p : b.folk) { const int h = Humortrinn(b.Humor(p)); ++o.humor[h]; o.grupper[p.barn ? 0 : p.gammel ? 2 : 1].folk.push_back({p.id, h}); }
	FraByene(b, o.kort); ForLite(b, f, liste, o.kort); std::stable_sort(o.kort.begin(), o.kort.end(), [](const Kort& a, const Kort& c) { return a.fare > c.fare; }); if (int(o.kort.size()) > KORT) o.kort.resize(size_t(KORT));
	o.mat = Linje(f.mat, f.matPerDag, f.dager, f.manglerMat, "day", "days"); o.ved = Linje(f.ved, f.vedPerNatt, f.dager, f.manglerVed, "night", "nights");
	Raadene(b, o, liste, o.raad); Naboene(b, o.naboer); return o;
}
}
