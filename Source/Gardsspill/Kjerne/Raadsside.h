#pragma once
// Siden «Council» i byoversikten: saken som avgjøres, lovene, hvem som har makt, og hva de voksne mener. Skjermen tegner den i Raadsflate.cpp.
// Her er det ingen egne regler. Alt spørres det om i Lov.h, Styre.h og Holdning.h, så siden viser det samme som når det stemmes. Lag endrer ingenting. All tekst er på engelsk.
#include "Lov.h"
#include "Styre.h"

namespace gard { class Bygd; }

namespace gard::raadsside
{
struct Regler { styre::Tilstand* styre = nullptr; lov::Lovbok* bok = nullptr; avgjorelse::Vedtakene* vedtatt = nullptr; bool Lover() const { return bok && vedtatt; } }; // peker på det bygda lagrer, så det aldri er to av dem. Uten lover viser siden bare den som styrer
struct Grunnlag // det reglene vil vite om bygda i dag. Peker inn i Bygd, så det må lages på nytt når den har endret seg
{
	std::vector<styre::Borger> borgere; std::vector<lov::Borger> velgere; std::map<int, std::string> navn; styre::Byen byen; lov::Sted sted; int dag = 1; const minner::Minnebok* minner = nullptr;
};
Grunnlag Les(const Bygd& b);         // de samme borgerne og den samme byen som Bygd::Styremorgen bruker. Uretten og dommeren fylles ut av den som kobler lovene til
lov::Styret Styret(const Regler& r, const Grunnlag& g); // hvem som avgjør en lov nå

enum class Syn : int { For, Usikker, Imot, Antall };
struct Stemme { int id = -1; Syn syn = Syn::Usikker; std::string hvorfor; bool hvisket = false; };
struct Sak
{
	bool styreform = false;          // ellers en lov
	std::string kort, hvem, frist, sporsmaal, forslag, naa, av /* hvem som tok det opp, og hvorfor */, regel /* hva som skal til */;
	std::vector<Stemme> stemmer;     // de som er for, først
	int antall[int(Syn::Antall)] = {}; bool ja = false /* slik det går hvis det stemmes i dag */, haster = false /* i morgen */; int hvisket = -1; bool hviskja = false;
	bool KanHviske(int id) const { if (styreform || hvisket >= 0) return false; for (const Stemme& s : stemmer) if (s.id == id) return s.syn == Syn::Usikker; return false; }
};
struct Lovvalg { std::string navn; int liker = 0 /* voksne som helst vil ha dette i dag */; bool gjelder = false, kan = false /* kan foreslås */; };
struct Lovkort { lov::Lov lov = lov::Lov::Mat; std::string navn, sporsmaal, hvorfor /* den ikke kan tas opp nå, ellers tomt */; std::vector<Lovvalg> valg; };
struct Formkort { styre::Form form = styre::Form::Eldste; std::string navn, linje, folket /* hva de som avgjør, synes i dag */, hvorfor; bool gjelder = false, aapen = false, kan = false; };
struct Leder { std::vector<int> hvem; std::string navn, tittel, siden, linje /* løftet, arvingen eller neste valg */; int stoler = 0, av = 0, protest = 0 /* åpent */; };
struct Paavirker { int id = -1, tall = 0; std::string linje; };
constexpr int FELT = 5, ANDRE = 3;   // så mange felt fra den ene ytterkanten til den andre, og så mange det lyttes til
struct Akse { std::string venstre, hoyre, hvorfor; std::vector<int> felt[FELT]; };
struct Side { std::vector<Sak> saker; std::vector<Lovkort> lover; std::vector<Formkort> former; Leder leder; std::vector<Paavirker> andre; Akse akser[holdning::SLAG]; int voksne = 0; };

Side Lag(const Regler& r, const Grunnlag& g);

struct Vekst { int inn = 0 /* poeng i morgen tidlig, hvis alt blir som nå */, voksne = 0, fornoyde = 0, sultne = 0, dode = 0; };
Vekst Innflytelsen(const Bygd& b);
}
