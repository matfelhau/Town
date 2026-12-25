#pragma once
// Klipperen velger hva bildet skal vise når folkene styrer alt selv («Film»). Her er bare valget og roen: hvor lenge et bilde står, når det byttes, og hvordan det glir.
// Kjenner ikke Bygd, og trekker aldri noe tilfeldig, så dalen er den samme med og uten. Hva som er verdt å vise, og at ingenting hemmelig er med, står i Klipperkobling.
#include <deque>
#include <functional>
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace gard::klipper
{
// Sekunder på skjermen, uansett hvor fort spillet går
constexpr double MINST = 8.0, VANLIG = 14.0, ROLIG = 17.0, LENGST = 30.0; // et bilde står minst så lenge, en hendelse står så lenge, en rolig stund, og en samling eller en krangel som fortsetter
constexpr double HASTER_ETTER = 5.0, FERSK = 20.0, RO = 40.0;             // så fort kan noe mye viktigere bryte inn, så lenge er en hendelse verdt å vise, og så lenge går det før bildet er tilbake hos de samme
constexpr int HASTER = 75, MYE = 25, STORT = 80;                          // så viktig må det være for å bryte inn, så mye viktigere enn det som vises, og for å ta bildet fra familien man følger
constexpr int TRAAD = 20, TRAADDAGER = 3;                                 // det som fortsetter noe bildet har vist, går foran i så mange dager

struct Scene
{
	int slag = 0, vekt = 0;            // slag er en Hendelse::Slag eller et av de rolige slagene i Klipperkobling
	std::vector<int> folk;             // den viktigste først. Tom når det gjelder et sted
	int x = -1, y = -1;                // stedet, når ingen av dem er å se
	std::string navn, tekst;           // engelsk: hvem, og hva som står på spill. navn er tom når teksten sier det selv
	bool stille = false, varer = false; // en vanlig stund, og noe som pågår
	bool operator==(const Scene&) const = default;
};

class Film
{
public:
	// noe har hendt som alle kan vite
	void Hendt(Scene s);
	// Ett bilde på skjermen. lever sier om det fortsatt er noe å se i en scene, og stille finner en rolig stund. Svarer sann når bildet skal bytte
	bool Steg(double dt, int dag, const std::vector<int>& familie, const std::function<bool(const Scene&)>& lever, const std::function<Scene()>& stille);
	const Scene* Naa() const { return har ? &naa : nullptr; }
	double Vist() const { return vist; } // sekunder bildet har stått
	double Siden(int folk) const;        // sekunder siden personen sist var i bildet, og mye for en som ikke har vært det
	double SidenSlag(int slag) const;
	bool Traad(const std::vector<int>& folk, int dag) const; // bildet har vist noe som hendte disse, for ikke lenge siden
	void Frisk(const std::function<void(Scene&)>& f) { if (har) f(naa); } // linjen under bildet følger det som skjer
	int Nummer() const { return nr; }    // går opp for hvert nye bilde
	void Slipp() { har = false; }        // spilleren har tatt over. Det som er vist, huskes
	void Nullstill() { *this = Film(); }

private:
	struct Ventende { Scene s; double fra; };
	std::deque<Ventende> ko; Scene naa; bool har = false; double tid = 0.0, vist = 0.0, helt = 0.0; int nr = 0;
	std::map<int, double> sett, slagene; std::map<std::vector<int>, int> traader; std::map<std::vector<int>, double> sist; // når hver person og hvert slag sist var i bildet, dagen noe hendte de samme, og når bildet gikk fra dem
	void Vis(Scene s, int dag); int Verdi(const Scene& s, int dag, const std::vector<int>& familie) const;
};
std::vector<int> Nokkel(const Scene& s); // de to det gjelder, i nummerorden. Er det ingen, er det slaget

// Mykt mot et mål, uten rykk og uten å gå forbi. tid er omtrent hvor lenge det tar
void Glid(double& sted, double& fart, double maal, double dt, double tid);

// Familien spilleren har bedt bildet følge. Lagres i delen FILM
struct Familie { int til = 0; std::vector<int> folk; bool Tom() const { return folk.empty(); } bool operator==(const Familie&) const = default; }; // til er den siste dagen. folk[0] er den spilleren pekte på
void Skriv(std::ostream& o, const Familie& f);
bool Les(std::istream& i, Familie& f);
}
