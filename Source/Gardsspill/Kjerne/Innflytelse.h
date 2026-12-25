#pragma once
// Byens ånd gir tegn. Folkene tolker dem og tar selv avgjørelsen.
#include <iosfwd>

namespace gard::innflytelse
{
constexpr int TAK = 30, PER_DAG = 3;
constexpr int MAKS_STYRKE = 3, VEKT = 5, MINSTE_VEKT = 1; // fugl, drøm og bål har styrke 1, 2 og 3
enum class Sak : int { Krig, Fred, Allianse, Flyktninger, Antall };

struct Konto { int poeng = 0, dag = 0; bool operator==(const Konto&) const = default; };
struct Dag { int voksne = 0, fornoyde = 0, sultne = 0, dode = 0, dag = 1; }; // fornøyde voksne, sultne og døde i hele bygda

// Dager telles fra 1. Også en morgen uten poeng er gjort opp.
int Morgen(Konto& k, const Dag& d);              // hvor mye som faktisk kom inn
int Pris(Sak sak, int styrke);                  // 0 ved ukjent sak eller ugyldig styrke
bool Kan(const Konto& k, Sak sak, int styrke, int nylig = 0);
// nylig teller tidligere tegn de siste dagene. Gi trekker prisen uansett tolkning og svar.
int Gi(Konto& k, Sak sak, int styrke, int nylig); // vekt uten retning, 0 hvis tegnet ikke ble gitt
void Skriv(std::ostream& o, const Konto& k);
bool Les(std::istream& i, Konto& k);
}
