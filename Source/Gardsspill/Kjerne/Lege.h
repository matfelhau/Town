#pragma once
// Sår etter slag og ulvebitt, og hvem legen steller først. Kjenner ikke bygda: tar inn enkle verdier og et tall fra Slump. Feberen har sine egne regler i Sykdom.*
// Sårene avgjøres om morgenen. Et lett sår gror alltid. Et dypt kan bli betent hvis ingen steller det, og da kan man dø, men aldri uten et varsel dagen før.
// Den som hviler og blir stelt, blir alltid bedre. En ny Saar{} er hel.
#include "Person.h"

namespace gard::lege
{
constexpr int DYPT = 30, LIVSFARLIG = 70, FULL = 100; // dybden der trinnene begynner, og den noen kan dø av
constexpr int TYNGST = 90;                      // dypere blir ingen sår med en gang
constexpr int ORKER = 50;                       // så dypt sår arbeider de flittige med likevel
constexpr int SENGER = 4, PASIENTER = 4;        // i hver hytte, og så mange rekker én lege om dagen

enum class Trinn : int { Hel, Lett, Dypt, Livsfarlig };
struct Saar
{
	int dybde = 0, dager = 0;                    // 0 er hel. dager er morgener siden siste sår
	int full = 0;                                // morgener på rad med full dybde
	bool betent = false, pleies = false;         // pleies: legen har begynt, og da blir man liggende til man er hel
	bool operator==(const Saar&) const = default;
};
Trinn Trinnet(const Saar& s);
void Saaret(Saar& s, int skade);                 // nytt sår. skade er helsen det tok
bool Ligger(const Saar& s, int flid);            // om den sårede holder sengen. Det velger hen selv: flid er personlighetens akse, fra -1 til 1

struct Dogn { bool barn = false, svak = false, hviler = false, stelt = false, kald = false, sulten = false; }; // det siste døgnet. svak er en skrøpelig gammel
int Endring(const Saar& s, const Dogn& d);       // hvor mye dybden endres til i morgen. Under 0 er bedre
struct En { int id = 0; Saar* saar = nullptr; person::Person* hvem = nullptr; Dogn dogn; };
struct Nytt { enum Slag : int { Hel, Bedre, Betent, Doende } slag; int id; };
struct Morgen { std::vector<Nytt> nytt; int dod = -1; };
// Kalles én gang hver morgen, etter person::NyHelse. Høyst én dør, ingen hvis dodAlt, og aldri når det bare er tall::MINST_FOLK voksne igjen
Morgen NyMorgen(std::vector<En>& alle, bool dodAlt, uint32_t slump);

struct Pasient { int id = 0, behov = 0; bool barn = false, svak = false; }; // behov er 0 til 100: dybden på såret, eller tyngden av en feber
std::vector<int> Forst(std::vector<Pasient> alle, int plasser); // hvem legen velger når det ikke er plass til alle

void Skriv(std::ostream& o, const Saar& s); bool Les(std::istream& i, Saar& s);

// Tekst spilleren ser
const char* Navn(const Saar& s);
std::string Tekst(const std::string& navn, const Nytt& n);
std::string Raad(const Saar& s, const Dogn& d);  // hva som hjelper nå, tomt for en hel
}
