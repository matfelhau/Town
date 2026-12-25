#pragma once
// Bygda går til krig mot en by: hvem som foreslår det, hvem som drar, hva de vil, og hvordan det gikk til de er hjemme og kan fortelle det.
// Hva de voksne mener, står i Avgjorelse, og selve slaget i Herjing. Koblingen til bygda er Krigstog.cpp. Bare bygdas egen bok lagres.
#include "Nabo.h"
#include <iosfwd>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace gard::krigstog
{
// Tallene som kan endres. Mathias har ikke bestemt dem ennå
constexpr int MINST = 3;                         // færre går ikke
constexpr int DEL = 2;                           // høyst én av så mange voksne går
constexpr int FALLNE_DEL = 2;                    // høyst én av så mange av dem som går, dør. Resten blir hardt såret og bæres hjem
constexpr bool FORESLAAR = true;                 // innbyggerne kan foreslå krig selv, ikke bare spilleren
constexpr int SINNE = 30;                        // så sinte må de voksne være i snitt for å foreslå det, 0 til 100. Se Hevn
constexpr int BETENKT = 2, IGJEN = tall::AARSDAGER * 4; // dager fra de foreslår det til de går, og til de foreslår det samme igjen
constexpr int TENKER = 3;                        // så mange dager gjelder tegnene en krig spilleren har åpnet siden om

enum class Maal : int { Varer /* ta med hjem det de kan bære */, Skatt /* byen betaler hver årstid */, Antall };
struct Tog { int flokk = 0, by = -1; Maal maal = Maal::Varer; bool slaatt = false, vant = false; std::vector<int> falt; std::vector<std::pair<int, int>> saaret /* hvem, og helsen de har igjen */; std::vector<std::pair<int, nabo::Innbygger>> av /* den i byen som felte en av våre */; std::vector<std::pair<int, int>> felte /* hvem, og hvor mange de felte */; };
struct Forslag { int by = -1, dag = 0, frist = 0; Maal maal = Maal::Varer; }; // innbyggerne vil i krig. Når fristen er ute, går de hvis flertallet fortsatt vil
struct Bok
{
	std::vector<Tog> tog; Forslag forslag; std::map<int, int> spurt; // dagen det sist ble foreslått, for hver by
	int tenktBy = -1, tenktDag = 0;              // krigen spilleren sist så på, så det kan sendes tegn om den
	bool Tom() const { return tog.empty() && forslag.by < 0 && spurt.empty() && tenktBy < 0; }
};
const Tog* Finn(const Bok& b, int flokk); Tog* Finn(Bok& b, int flokk);
bool Tenkt(const Bok& b, int by, int dag);       // om et tegn kan gjelde krig mot den byen nå
void Skriv(std::ostream& o, const Bok& b); bool Les(std::istream& i, Bok& b, int byer);

// Det skjermen skriver, på engelsk
enum class Hinder : int { Ingen, Ukjent, Tom, Alliert, Betaler, Angrepet, Ute, Flertall, Faa, Antall };
const char* Tekst(Hinder h);
enum class Nytt : int { Foreslaar, Gikk, Blir /* flertallet ville ikke likevel */, Kunneikke, Antall };
std::string Tekst(Nytt n, const std::string& by, Maal maal, const std::vector<std::string>& navn);
}
