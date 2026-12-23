#pragma once
// Endringer i bygda som bare utviklerverktøyet og prøvene får gjøre. Regnskapet for varer stemmer etter hver av dem, og bygda kan alltid lagres og lastes.
// Vanlige regler skal aldri kalle noe herfra. Ny oppgave med nye regler? Legg til en funksjon her og en knapp i Utvikler.cpp.
#include "Bygd.h"

namespace gard
{
struct Juks
{
	enum class Behov : int { Mett, Sulten, Utsultet, Varm, Kald, Forfrossen };
	enum class Klokke : int { Morgen, Middag, Kveld, Natt };
	enum class Oppsett : int { Liten, Stor, HardVinter };
	static constexpr int FLEST = 200; // så mange folk kan verktøyet lage

	// Folk. Nye folk havner på nærmeste rute det er mulig å gå til fra bålet. -1 betyr at det ikke gikk
	static int NyVoksen(Bygd& g, bool kvinne, bool gammel, int x, int y);
	static int NyttBarn(Bygd& g, int forelder, int x, int y); // forelder er id eller -1. Har den en partner, er begge foreldre
	static bool Fjern(Bygd& g, int id);                       // barn uten andre foreldre følger med. Den siste kan ikke fjernes
	static int FinnPartner(Bygd& g, int id);                  // blir par med den nærmeste som kan. Gir id-en til den andre
	static bool Skill(Bygd& g, int id);
	static void Eldre(Bygd& g, int id, int dager);            // barn som er gamle nok, blir voksne med en gang
	static void Evner(Bygd& g, int id, int prosent);
	static void Sett(Bygd& g, int id, Behov b);

	// Varer
	static long long Avvik(const Bygd& g, Vare v);            // det som finnes, minus det regnskapet sier. Skal alltid være 0
	static int Gi(Bygd& g, Vare v, int n);                    // legges i lagrene. Gir hvor mye det var plass til
	static int Ta(Bygd& g, Vare v, int n);

	// Tid. Hopper alltid framover, uten at dagene imellom blir spilt
	static void Til(Bygd& g, Klokke k);
	static bool Til(Bygd& g, Aarstid a);                      // første morgen i årstiden. false når den er nå

	// Bygninger og land
	static bool KanSette(const Bygd& g, Slag s, int x, int y);
	static int Sett(Bygd& g, Slag s, int x, int y);           // ferdig med en gang og uten kostnad: Hus, Lager, Aaker, en arbeidsplass, Tre, Plante eller Berg
	static bool Rydd(Bygd& g, int x, int y);                  // alt unntatt bålet. Varene som lå der, blir liggende på bakken
	static int Ferdigstill(Bygd& g);                          // alle tomter
	static int Modne(Bygd& g);                                // alle jorder
	static void Avdekk(Bygd& g, int x, int y, int langt);     // gjør landet rundt kjent, og lager det som mangler. Gjør ingenting når alt er kjent fra før

	static void Lag(Bygd& g, Oppsett o, uint32_t fro);        // en ferdig bygd å prøve ting i

private:
	static int Sted(const Bygd& g, int x, int y);
	static bool Nabolag(Bygd& g, Slag s, int b, int h);
};
}
