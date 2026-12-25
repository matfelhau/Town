#pragma once
// Fire holdninger for hver voksen, og hvordan de endrer seg: med hendelsene i Minner, med årene, og fra foreldre til barn. Alle lover veies mot disse, så ingen lov trenger en egen mening per person.
// Kjenner ikke Bygd. Ingenting er tilfeldig: det folk starter med, følger av lynnet og frøet deres.
#include "Minner.h"

namespace gard::holdning
{
// Hver går fra -100 til 100. Tallene lagres, så nye legges til sist
enum class Slag : int { Straff /* mild til streng */, Fremmede /* åpen til redd */, Deling /* felles til hver for seg */, Skikk /* ny til gammel */, Antall };
constexpr int SLAG = int(Slag::Antall), GRENSE = 100;
constexpr int ARV = 33;                         // prosent av det foreldrene mener den dagen barnet blir voksent
constexpr int BLEKNER = 12;                     // prosent av veien tilbake til det man startet med, for hvert år
constexpr int UNG_TIL = 5 * person::AAR, UNG = 140, GAMMEL = 60; // dager gammel, og hvor lett man lar seg påvirke, i prosent

struct Syn
{
	int utgang[SLAG] = {}, naa[SLAG] = {};      // det man startet med, og det man mener i dag
	int Mener(Slag s) const { return naa[int(s)]; }
	bool operator==(const Syn&) const = default;
};

Syn Start(const person::Person& p, int id, const Syn* mor = nullptr, const Syn* far = nullptr); // den dagen man blir voksen eller flytter hit. Uten foreldre er alt ens eget
void Merk(Syn& s, const minner::Hendelse& h, const minner::Minne& m, int alder, bool gammel); // noe man nettopp fikk vite. Virker mest på den det skjedde med. Brukes én gang for hvert minne
void Aaret(Syn& s);                             // én gang i året. Det som ikke gjentar seg, blekner
const char* Navn(Slag s, int tall);             // engelsk, som "Strict" og "Open to strangers". Tomt når man er midt imellom

void Skriv(std::ostream& o, const Syn& s); bool Les(std::istream& i, Syn& s);
}
