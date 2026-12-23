#pragma once
// Tips til den som er ny i spillet: ett om gangen, bare når det trengs, og aldri om noe spilleren alt har gjort.
// Leser bygda og endrer aldri noe i den. Det spilleren har lært, hører til spilleren og ikke bygda, så det lagres i en egen fil med Skriv og Les.
#include "Bygd.h"

#include <iosfwd>

namespace gard::veiledning
{
// Nye legges alltid til sist, for tallene lagres
enum class Tips : int
{
	Velg, GiJobb, Kamera, Bygge,            // det aller første: klikk på noen, gi en jobb, se deg rundt, sett ned noe
	Bonde, Byggmester, TomtVarer, Vann,     // noe er satt ned, men ingen tar seg av det, eller noe mangler
	Mat, Kaal, Ledig, Hauger, FulltLager,   // bygda trenger noe
	Natt, Seng, Sankerhytte, Bud, Kart, Utforsk, // det neste å prøve, når alt går bra
	Vinter, ForKaldt, Antall
};
constexpr int TIPSENE = int(Tips::Antall);

// Det spilleren har gjort på skjermen. Reglene ser ikke dette selv, så skjermen sier fra med Gjorde
enum class Handling : int { ValgteFolk, FlyttetKamera, ByttetFart, AapnetBygg, AapnetKart, Antall };

constexpr double VIS = 40.0, PUST = 12.0;   // sekunder et tips står, og hvor lenge det minst er stille før det neste
constexpr int IGJEN = 2;                    // så mange ganger kan et tips om noe som er galt, komme. De andre kommer én gang

struct Linje
{
	Tips tips = Tips::Antall; std::string tekst; // engelsk
	bool haster = false;                    // noen kommer til å sulte eller fryse
	int folk = -1, ting = -1;               // hvem eller hva skjermen kan peke på, eller -1
};

class Veileder
{
public:
	bool paa = true;                        // valget i menyen
	/** Kalles hvert bilde med sekunder på klokka. dt er 0 i pause og mens menyen er åpen, så ingen går glipp av et tips. */
	void Folg(const Bygd& b, double dt);
	void Gjorde(Handling h) { gjort |= 1u << int(h); }
	const Linje* Naa() const { return paa && naa.tips != Tips::Antall ? &naa : nullptr; } // det som skal stå på skjermen, eller nullptr
	void Lukk();                            // spilleren har lest det. Det kommer ikke igjen
	void Glem();                            // begynn på nytt, for den som vil se tipsene en gang til
	bool Laert(Tips t) const { return ganger[int(t)] >= Ganger(t); }
	void Skriv(std::ostream& o) const;
	bool Les(std::istream& i);              // false når noe er galt, og da er alt som før. Tåler at det er kommet flere tips siden

private:
	static int Ganger(Tips t);
	bool Kan(Tips t, const Bygd& b) const;  // spilleren har alt vist at dette er kjent
	bool Gjelder(Tips t, const Bygd& b, Linje& l) const; // tipset passer akkurat nå. Fyller ut l
	void Ferdig(bool laert);
	int ganger[TIPSENE] = {}; uint32_t gjort = 0; // lagres
	double varig[TIPSENE] = {}, tid = 0.0, vist = 0.0, neste = 0.0, sjekk = 0.0; int sistDag[TIPSENE] = {}, sistTikk = -1; Linje naa;
};
}
