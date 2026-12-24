#pragma once
// Det statistikken husker for å svare på hvorfor: hva som sinker arbeidet de siste dagene, og hvordan hver dag i året var, så et år kan sammenlignes med året før.
// Leser bare, som Statistikk, som eier begge og kaller dem. Ingen av dem vokser med tiden.
// En ny linje i sammenligningen er ett tall i Aarstall, én linje i Aarslinjer og ett tall i Statistikk::Prove.
#include "Slektsbok.h"
#include <array>
#include <string_view>

namespace gard::stat
{
constexpr int SINKEDAGER = 3, GRUNNER = int(Grunn::SparerVed) + 1, AARET_ER = 4 * tall::AARSDAGER, AARSDAGER_HUSKET = 20 * AARET_ER; // hele dager som teller med, dager i et år, og så mange dager boken husker

inline bool Hjelper(const Folk& f) { return !f.barn && f.plan.gjor == Gjor::Arbeid && f.plan.jobb != Jobb::Ingen && f.plan.jobb != f.jobb; } // gjør noe annet enn sin egen jobb, se Paafunn.cpp

// Hvor arbeidstiden blir av. Den som hjelper til med noe annet enn sin egen jobb, står under Jobb::Ingen. Bare voksne, om dagen, mens de er i gang med jobben eller vil være det. Behovene deres er ikke med
class Sinke
{
public:
	enum Tid : int { JOBBET, GIKK, BAR, VENTET, TIDER };
	struct Vei { long long tid = 0, turer = 0; bool operator==(const Vei&) const = default; }; // tikk brukt på å gå til et sted, og hvor mange ganger noen gikk dit
	struct Dag { int dag = 0; std::array<std::array<long long, TIDER>, size_t(Jobb::Antall)> jobb{}; std::array<long long, GRUNNER> grunn{}; std::map<int, Vei> sted; bool operator==(const Dag&) const = default; };

	void Start(const Bygd& b); void Folg(const Bygd& b); // etter hvert Tikk
	Dag Sum() const;             // de siste hele dagene og dagen i dag, lagt sammen. dag er hvor mange dager det er
	std::string Lagre() const; bool Last(std::string_view fil, const Bygd& b); // hele filen. Uten denne delen begynner den på nytt og svarer false
private:
	std::vector<Dag> dager; std::map<int, int> sist; // den eldste først, og stedet hver av dem var på vei til i forrige tikk
};

enum Aarstall : int { A_FOLK, A_FODT, A_KOM, A_DRO, A_DODE, A_MAT, A_SPIST, A_MATMINST, A_VED, A_BRENT, A_VEDMINST, A_STEIN, A_HUS, A_SULTNE, A_KALDE, A_HUMOR, A_JOBBER, A_GAAR, AARSTALL };
struct Aarslinje { enum Slags : int { Sum, Snitt, Minst, Sist } slag; const char* navn; int godt; /* 1 når mer er bra, -1 når mindre er det, og ellers 0 */ bool desimal, sent; /* vises først når det har skjedd */ };
extern const Aarslinje Aarslinjer[AARSTALL];

// Hver dag for seg, så «vinteren hittil» kan sammenlignes med like mange dager av vinteren i fjor
class Aarbok
{
public:
	struct Dag { int dag = 0, n = 0; std::array<long long, AARSTALL> tall{}; bool operator==(const Dag&) const = default; }; // n er antall prøver, og Snitt er lagt sammen for hver av dem
	void Legg(int dag, const std::array<long long, AARSTALL>& t); // hver prøve
	bool Tallet(int linje, int fra, int til, double& ut) const;   // for dagene fra og med til og med. false når ingen av dem er husket
	const std::vector<Dag>& Dager() const { return dager; }
	std::string Lagre() const; bool Last(std::string_view fil);
private:
	std::vector<Dag> dager;
};

// Dagene en årstid har i et bestemt år av bygda. aarstid -1 er hele året
struct Dager { int fra = 0, til = 0; }; Dager Aarstiden(const Bygd& b, int aar, int aarstid);
// Det nyeste året der årstiden har begynt, og dagene som skal sammenlignes: er den ikke ferdig, bare like langt inn i den. i_fjor er tom (til < fra) i det første året
struct Sammenligning { int aar = 1; Dager naa, i_fjor; bool ferdig = true; }; Sammenligning Sammenlign(const Bygd& b, int aarstid);

// Hva folk her har dødd av. Telles på nytt fra slektsboken hver gang, så det finnes bare ett sted å huske det
struct Doeden
{
	enum Hvem : int { BARN, VOKSNE, GAMLE, HVEM }; static constexpr int SLAG = int(person::Dodsfall::Antall);
	struct Slag { int antall = 0, sist = 0; long long alder = 0; /* dager, lagt sammen */ }; std::array<Slag, size_t(SLAG)> av{};
	int antall = 0; std::array<int, 4> tid{}; std::array<int, size_t(HVEM)> hvem{}; std::map<int, std::array<int, size_t(SLAG)>> aar; // for hver årstid, og for hvert år noen døde
	int Mest() const; // det flest har dødd av, eller -1 når det er likt eller ingen er døde
};
Doeden Doedsfallene(const Bygd& b, const slekt::Bok& bok);
}
