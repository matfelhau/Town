#pragma once
// Det folk husker: én liste over det som virkelig skjedde, og for hver person en liste over det han tror. Alle som vil vite hvem som så noe, eller hva noen mener om en by, spør her.
// Kjenner verken Bygd, Nabo eller Feide. Ingenting er tilfeldig, og ingenting regnes hver tikk: hvor sterkt et minne er, regnes ut fra dagen når noen spør.
#include "Hevn.h"
#include <functional>

namespace gard::minner
{
using hevn::Fremmed;

constexpr int PLASS = 16;                       // så mange minner har én person. Er det fullt, går det svakeste ut
constexpr int STORE = 500;                      // så mange store hendelser spares når ingen husker dem lenger, til historien om byen
constexpr int HOERT = 80;                       // prosent av tiltroen som er igjen når noe fortelles videre
constexpr int ALLTID = 0;                       // varighet for det som aldri blekner

// Nye slag legges alltid til sist, for tallet lagres. Hvor sterkt og hvor lenge hvert av dem huskes, står i tabellen i Minner.cpp
enum class Slag : int
{
	Drap, Angrep, Slagsmaal, Brann, Forsvarslos /* drepte noen som ikke kunne forsvare seg */, Reddet, Mat /* ga mat til en som sultet */, Sultevinter,
	AvtaleHoldt, AvtaleBrutt, Gave, Tyveri, FangeGodt, FangeIlle, Lik /* noen ble funnet død */, Tilstaaelse, Dom, Frikjent, Megling,
	Gammelt /* sinne fra en lagring før minnene kom */, Antall
};

// En som bor her, en i en annen by, eller en hel by. En fremmed kan ha by i tillegg. Alt tomt er ukjent
struct Hvem
{
	int id = -1; Fremmed fremmed; int by = -1;
	bool Kjent() const { return id >= 0 || fremmed.nr != 0 || by >= 0; } bool Vaar() const { return id >= 0; }
	bool operator==(const Hvem&) const = default;
};
struct Hendelse                                 // sannheten. Skjermen skal aldri vise den før saken er løst, se Sannhet
{
	int nr = 0; Slag slag = Slag::Drap; int dag = 0, x = 0, y = 0; Hvem av, mot; std::string avNavn, motNavn; // navnene står her fordi folk dør og drar
	bool skjult = false;                        // går ikke fra munn til munn av seg selv, bare med Fortell
	bool fortalt = false;                       // alle har hørt det
	bool oppdiktet = false;                     // har aldri skjedd. Alltid usann til løgnene kommer
	bool operator==(const Hendelse&) const = default;
};

enum class Kilde : int { Gjorde, Rammet, Saa, Hoerte, Antall };
enum class Naer : int { Selv, Familie, Venn, Andre, Antall }; // hvor nær man sto den det gikk ut over
struct Minne                                    // det én person tror. Et vitne kan ta feil av hvem, men aldri av at det skjedde
{
	int nr = 0; Kilde kilde = Kilde::Saa; int fra = -1; // hvem man har det fra
	int dag = 0, styrke = 0, varer = ALLTID;    // dagen man fikk vite det, styrken da, og dager til det er borte
	int tiltro = 100; Hvem tror;                // hvem man tror gjorde det, og hvor sikker man er
	bool tier = false;                          // vet det, men sier det ikke videre
	bool operator==(const Minne&) const = default;
};
struct Minnebok { int neste = 1; std::map<int, Hendelse> hendt; std::map<int, std::vector<Minne>> folk; bool operator==(const Minnebok&) const = default; }; // det bygda må lagre

// ------------------------------------------------ det bygda melder
struct Vitne { int id = -1; Kilde kilde = Kilde::Saa; Naer naer = Naer::Andre; bool barn = false; bool feil = false; Hvem tror; int tiltro = 100; }; // feil: tar feil av hvem, og tror det var en annen eller ikke vet
int Skjedde(Minnebok& b, Hendelse h, const std::vector<Vitne>& vitner); // gir nummeret. Den som ikke lever eller ikke er her, skal ikke være med
bool Fortell(Minnebok& b, int fra, int til, int nr, Naer naer, int dag); // fra sier det han tror. Usann når han ikke vet det, eller tier
// Det alle kan vite, når alle voksne neste morgen, og det som er glemt, ryddes bort. naer sier hvor nær en person sto den det gikk ut over
void NyMorgen(Minnebok& b, const std::vector<int>& voksne, const std::function<Naer(int, const Hendelse&)>& naer, int dag);
void Borte(Minnebok& b, int id);                // den som døde eller flyttet
Naer Naerhet(const hevn::En& e, int offer);

// ------------------------------------------------ det andre kan spørre om
int Styrke(const Minne& m, int dag);            // 0 til 100
const Minne* Vet(const Minnebok& b, int id, int nr);
struct Kjenner { int id; Kilde kilde; int tiltro, styrke; Hvem tror; };
std::vector<Kjenner> HvemVet(const Minnebok& b, int nr, int dag); // de sikreste først
struct Sok { int slag = -1; Hvem hvem; int siden = -1; }; // -1 og ukjent betyr alt
std::vector<const Minne*> Om(const Minnebok& b, int id, const Sok& s, int dag); // det sterkeste først
struct Mening { int tall = 0; int nr = 0, dag = 0; Slag slag = Slag::Drap; }; // -100 til 100, og det som veier tyngst. nr er 0 når man ikke mener noe
Mening Mener(const Minnebok& b, int id, const Hvem& hvem, int dag); // om en by eller en fremmed. For folk som bor her, er svaret person::kjente
struct Stemning { int godt = 0, vondt = 0, snitt = 0; }; // hvor mange som husker noe godt og noe vondt
Stemning Folkets(const Minnebok& b, const std::vector<int>& voksne, const Hvem& hvem, int dag);
const Hendelse* Sannhet(const Minnebok& b, int nr); // bare for reglene
const Hendelse* Hva(const Minnebok& b, int id, int nr); // det samme, men bare når id vet om det. Hvem det var, står i Minne::tror

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Minnebok& b); bool Les(std::istream& i, Minnebok& b); // egen del med eget versjonstall
void FraHevn(Minnebok& b, const hevn::Hevner& h, int dag); // gamle lagringer: sinnet blir minner som blekner like fort som før. Løftene blir i Hevn
const char* Navn(Slag s);                       // engelsk, som "a killing"
}
