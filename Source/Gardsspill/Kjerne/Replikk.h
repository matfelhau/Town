#pragma once
// Det folk sier i snakkeboblene. Leser bare bygda og endrer den aldri, så ingenting her må lagres, og bygda går likt om noen ser på eller ikke.
// Alt som sies, skal være sant akkurat da: hva samtalen endte med, hva personen trenger, hvem man savner, hva bygda mangler, og hva slags arbeid man vil ha. Har ingen noe på hjertet, sier de noe som er typisk for dem.
#include "Bygd.h"

namespace gard::replikk
{
constexpr int LENGDE = 22;                       // tegn, så boblen ikke dekker naboen
constexpr int UTFALL_TIKK = 100, UTFALL_RUTER = 6; // så lenge man hører hva en samtale endte med, og hvor nær de to må være
constexpr int NYTT = 3, DRAP_DAGER = 6;          // dager folk snakker om noe som er nytt, og om et drap
constexpr int HVILE = 14;                        // turer før det samme er like aktuelt igjen
constexpr int VIKTIG = 80;                       // fra denne vekten går det foran alt annet

enum class Emne : int
{
	// det samtalen endte med
	Krangel, KrangelSulten, KrangelTrett, KrangelKald, Uvenner, Forsonet, Venner, Par,
	// kroppen
	Sulter, Fryser, MaaPaaDo, Trett, Sulten, Skitten, Lukter, Kjeder, Ensom,
	// det som har hendt
	Drap, Sorg, Savn, Nykommer, NyHer, Baby, NyttPar, NyVoksen, Vaar,
	// det bygda mangler
	TomtMat, TomtVed, LiteMat, LiteVed, VinterMat, VinterVed, VinterKlar, IngenSeng, StaarFast,
	// arbeidet
	LikerJobb, MislikerJobb, VilHa,
	// den andre, og livet ellers
	Flort, Kjaereste, Venn, Uvenn, Rival, Glad, Trist, Smaaprat,
	Antall
};

struct Ord
{
	Emne emne = Emne::Smaaprat; bool svar = false; // svar på det den andre nettopp sa
	int tur = -1, med = -1, vekt = 0;            // vekt: hvor mye det betyr. Skjermen viser den viktigste først
	std::string tekst;
	bool vondt() const { return emne <= Emne::Uvenner; }
	bool kjaert() const { return emne == Emne::Par || emne == Emne::Flort || emne == Emne::Kjaereste; }
};

struct Sak { Emne emne; int vekt; std::string navn; int tall = 0; }; // navn er den det gjelder, og tall er grunnen eller faget
std::vector<Sak> Saker(const Bygd& b, const Folk& f, const Folk& m); // alt f har å si til m nå, det viktigste først. Småprat er alltid med til slutt
const Folk* Snakker(const Bygd& b, const Folk& f); // den f snakker med, eller nettopp ble ferdig med, eller nullptr

// Husker hva hver av dem sa sist, så den andre kan svare, og så det samme ikke sies om og om igjen
class Taler
{
public:
	// tur øker med én hver gang den andre skal få ordet. Teksten står stille så lenge turen varer. nullptr når f ikke snakker
	const Ord* Si(const Bygd& b, const Folk& f, int tur);
	void Nullstill() { sist.clear(); eget.clear(); tatt.clear(); }
private:
	std::map<int, Ord> sist; std::map<int, std::string> eget; // det siste hver av dem tok opp selv
	std::map<std::pair<int, int>, int> tatt;     // turen hver person, og hele bygda (-1), sist tok opp hvert emne
};

struct Linje { Emne emne; bool svar; const char* tekst; };
std::vector<Linje> Alle(); // alt som kan bli sagt, med @ der det skal stå et navn. For prøvene
}
