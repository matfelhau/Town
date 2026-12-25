#pragma once
// Bygda kan si opp en allianse, og den som styrer byen, avgjør det: alle voksne, rådet, eller høvdingen eller den som bærer kronen alene. Se Bygd::Avgjort.
// Har de fått nok av en alliert, tar de det opp selv. Det er ikke et løftebrudd, for de andre får vite det først. Koblingen til bygda er Oppsigelse.cpp.
#include "Nabo.h"
#include "Styre.h"
#include <iosfwd>
#include <map>
#include <string>

namespace gard::oppsigelse
{
// Tallene som kan endres. Bestemt av Mathias: byer kan si opp en allianse, og hvem som avgjør, følger styreformen
constexpr int TROFAST = 25;                      // så mye teller det at vi har gitt vårt ord, hos hver av dem som svarer
constexpr int BETENKT[styre::FORMER] = {2, 1, 2, 2, 1}; // dager fra de tar det opp til det er avgjort. Den som bestemmer alene, bruker kortere tid
constexpr int IGJEN = nabo::AAR;                 // dager før de tar opp den samme alliansen på nytt
constexpr int MISTER = 10;                       // tillit vi mister hos dem

// De andre byene har også en styreform. Den følger av hvor mange de er og hvem de er, så den lagres ikke
constexpr int TAALER[styre::FORMER] = {6, 3, 6, 5, 3}; // dager på rad med for lite tillit før de sier takk for seg
constexpr int HERSKER = 60;                      // en by med så mye stridslyst har én som bestemmer
styre::Form Styrt(const nabo::By& b);
std::string Styrer(styre::Form f);               // hvem som avgjør hos dem, til siden om alliansen
const char* Tillitslos(styre::Form f);           // hvorfor de sa den opp

struct Bok { int by = -1, frist = 0; std::map<int, int> spurt; /* dagen den sist ble tatt opp */ bool Tom() const { return by < 0 && spurt.empty(); } bool operator==(const Bok&) const = default; };
void Skriv(std::ostream& o, const Bok& b); bool Les(std::istream& i, Bok& b, int byer);

enum class Nytt : int { Forslag, Blir, Antall }; // at den er sagt opp, sier allianse::Slutt::Selv
std::string Tekst(Nytt n, styre::Form f, const std::string& by); // engelsk
}
