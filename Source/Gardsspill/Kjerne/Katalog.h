#pragma once
// Delene folk settes sammen av, og reglene for hva som passer sammen: stiler, farger, frisyrer, klær, arbeidstøy, navn og bakgrunn. Alt står i Content/Bilder/folk.txt.
// Les den én gang når spillet starter, og send den med til Utseende og Folkelag. Kjenner verken bygda eller Unreal.
#include "Drakt.h"
#include "Kart.h"
#include "Person.h"
#include <cstdint>
#include <string>
#include <vector>

namespace gard::katalog
{
using drakt::Monster; using person::Fag;

enum Hvem : unsigned { Kvinne = 1, Mann = 2, Jente = 4, Gutt = 8, Alle = 15 };
constexpr int BLIKK = 3;                         // så mye kan et antrekk dra til seg blikket til sammen
constexpr int UTEN = -1;                         // ingen fast farge
constexpr int MERKE = -2;                        // fargen til bygda eller byen man hører til

struct Trekk { person::Akse akse = person::Akse::Flid; int side = 1; };
struct Valg
{
	std::string navn; int vekt = 2, blikk = 0; unsigned hvem = Alle;
	std::vector<std::string> stil;               // tomt passer til alle stiler
};
struct Stil { std::string navn; std::vector<Biom> biom; std::vector<Trekk> trekk; bool bare = false; }; // bare: bare for folk fra biomene som står der
struct Fargevalg { int farge = 0; std::vector<int> til, bunn, ikke; }; // ikke: farger den skjærer mot
struct Opphav { std::string navn; std::vector<int> hud, haar, oye, krus; int fregner = 0, rod = 0; };
struct Kropp { std::string navn; int til = 100; char kvinne = 'k', mann = 'm'; };
struct Haar { std::string bak, foran, bakHatt, foranHatt; };
struct Frisyre : Valg { Haar haar; int fra = 0, til = 3; bool gammel = false; }; // gammel: bare for gamle
struct Topp : Valg { std::vector<std::string> krage{""}; std::vector<Monster> monster{Monster::Ingen}; std::vector<char> erme{'l'}; };
struct Under : Valg { std::string bein = "bukse"; bool kjole = false, tunika = false; int bord = 0; bool Skjort() const { return bein == "kort" || bein == "lang"; } };
struct Over : Valg { std::string lag; std::vector<int> farge; bool bukse = false, skjort = false, hel = false; }; // hel: beina er i samme stoff
struct Sko : Valg { int farge = 0; };
struct Ting : Valg { std::string lag, plass, gruppe; std::vector<int> farge; int sjanse = 0, gammel = -1; bool skjort = false; }; // skjort: det på livet passer også til skjørt
// Tøyet til et fag eller en rolle. Har en rolle flere linjer, trekkes én for hver person, så ikke alle krigere er like
struct Yrke : Valg
{
	Fag fag = Fag::Ingen; std::string hatt, over, sko, selv, pynt, hals, rygg; std::vector<std::string> lag; int hattfarge = 0, farge = 0, skofarge = 0, halsfarge = UTEN, hansker = UTEN, topp = UTEN, bunn = UTEN; bool fastHatt = false, kappe = false;
};
struct Navn { std::string navn; std::vector<std::string> kvinner, menn; };
struct Tekst { std::string slag, tekst; std::vector<Biom> biom; std::vector<Fag> fag; std::vector<Trekk> trekk; };
struct Fast // en med helt bestemt utseende
{
	std::string figur; int gener[12] = {}; int kropp = 45, farge = 0, farge2 = 0; Haar haar; std::string skjegg; bool tenner = false;
	std::string krage; char erme = 'l'; Monster monster = Monster::Ingen; std::string over; int lag = 0; std::string bein = "bukse"; int bunn = 0, sko = 0, pyntfarge = 0; bool bord = false, belte = false, tunika = false;
	std::string venstre = "ned", hoyre = "ned", hatt, hals; int hattfarge = 0, halsfarge = 0, topp = UTEN; std::vector<std::string> pynt;
};

struct Katalog
{
	std::vector<Stil> stiler; std::vector<Fargevalg> farger; std::vector<Opphav> opphav; std::vector<Kropp> kropper; std::vector<Frisyre> frisyrer; std::vector<Valg> skjegg;
	std::vector<Topp> topper; std::vector<Under> under; std::vector<Over> over; std::vector<Sko> sko; std::vector<Ting> ting; std::vector<Yrke> yrker, roller; std::vector<Navn> navn; std::vector<Tekst> tekster;
	std::vector<int> ansikt[5];                  // hvor vanlig hver utgave er, i rekkefølgen Form, Oye, Bryn, Nese, Munn i Utseende.h
	std::vector<Fast> faste, barn;               // de 24, og de åtte barnefigurene, fra gamle lagringer
	std::string feil;                            // hva som er galt, og på hvilken linje

	bool Les(const std::string& tekst);          // hele filen. false når noe er galt, og da kan den ikke brukes
	const Fast* FinnFast(const std::string& figur) const;
	const Fast* FinnBarn(const std::string& figur) const;
	const Stil* FinnStil(const std::string& navn) const;
	const Yrke* FinnYrke(Fag f, bool kvinne) const;
	const Yrke* FinnRolle(const std::string& navn, unsigned hvem, uint32_t fro) const;
	bool Skjaerer(int a, int b) const;           // to farger som ikke skal være ved siden av hverandre
	const Fargevalg& Farge(int farge) const;     // den første når fargen ikke er en yndlingsfarge
};

// Terningen som brukes til alt om utseende og folk. Samme tall gir samme kast på alle maskiner
struct Terning
{
	uint32_t s;
	uint32_t Neste() { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; return z ^ (z >> 16); }
	int Kast(int n) { return int(Neste() % uint32_t(n)); }
	bool Prosent(int p) { return Kast(100) < p; }
	template <class T> const T& Av(const std::vector<T>& l) { return l[size_t(Kast(int(l.size())))]; }
};
uint32_t Tall(const std::string& s);
uint32_t Bland(uint32_t a, uint32_t b);          // ett tall av to, der rekkefølgen betyr noe

// Hvert valg får sitt eget lodd ut fra frøet og navnet, og det høyeste vinner. Kommer det nye valg i filen, bytter derfor bare de som får et av de nye
uint32_t Lodd(uint32_t fro, const std::string& navn, int vekt);
bool Passer(const Valg& v, unsigned hvem, const std::string& stil);
template <class T, class F> const T* Loddtrekk(const std::vector<T>& l, uint32_t fro, unsigned hvem, const std::string& stil, F&& ok)
{
	const T* best = nullptr; uint32_t hoyest = 0;
	for (const T& v : l) if (Passer(v, hvem, stil) && ok(v)) { const uint32_t n = Lodd(fro, v.navn, v.vekt * (v.stil.empty() ? 1 : 2)); if (!best || n > hoyest) { best = &v; hoyest = n; } } // det som hører til stilen, er vanligere
	return best;
}
}
