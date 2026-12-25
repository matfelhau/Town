#pragma once
// Endringer i bygda som bare utviklerverktøyet og prøvene får gjøre. Regnskapet for varer stemmer etter hver av dem, og bygda kan alltid lagres og lastes.
// Vanlige regler skal aldri kalle noe herfra. Ny oppgave med nye regler? Legg til en funksjon her og en knapp i Utvikler.cpp.
#include "Bygd.h"
#include "Kartlapp.h"

namespace gard
{
struct Juks
{
	enum class Behov : int { Mett, Sulten, Utsultet, Varm, Kald, Forfrossen };
	enum class Klokke : int { Morgen, Middag, Kveld, Natt };
	enum class Oppsett : int { Liten, Stor, HardVinter };
	enum class Kjensle : int { Fremmed, NaerVenn, Venn, Uvenn, Fiende, Dodsfiende /* har hatet så lenge at det er farlig */ };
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

	// For å komme rett til en tilstand det ellers tar lang tid å spille seg fram til
	static void Behovet(Bygd& g, int id, behov::Slag s, int prosent);
	static void Traerne(Bygd& g);                            // tynner ut trærne slik de står i det biomet som er der nå. Til prøver som bytter biom uten å lage landet på nytt
	static int Humor(Bygd& g, int id, int maal);              // alt som plager personen selv, blir borte, og savnet etter en gammel venn drar humøret ned til maal. Gir det humøret ble, for høyere enn det livet tilsier, går ikke
	static int Foler(Bygd& g, int id, int med, Kjensle k);    // begge veier. med er -1 for alle. Foreldre og barn er ikke med. Gir hvor mange det gjaldt
	static void Helse(Bygd& g, int id, int prosent);
	static void Saar(Bygd& g, int id, int skade); // et sår som tar så mye helse. 0 gjør hen hel igjen
	static int Nesten(Bygd& g, int id);                       // dagen før personen blir voksen, gammel eller skrøpelig. Gir alderen, eller -1 for den som alt er skrøpelig
	static bool Do(Bygd& g, int id, person::Dodsfall av);     // dør nå, med grav, beskjed og sorg som ellers. Den siste kan ikke dø
	static bool Fare(Bygd& g, int id, person::Dodsfall av, int trinn); // alder, sult eller kulde. 0 er trygt, og livslop::KRITISK dør neste morgen hvis døgnet ikke blir bedre. Alder gjør personen skrøpelig med en gang
	static bool Porsjon(Bygd& g, rasjon::Porsjon p);          // uten å vente til dagen etter. false når det er valgt fra før

	static int Mat(Bygd& g, int dager);                       // akkurat nok på lager til så mange dager. Gir det som ligger der etterpå
	static int Ved(Bygd& g, int netter);                      // akkurat nok til så mange vinternetter

	static void Kjenn(Bygd& g, int id, int grad);             // hvor godt den kjenner alle andre voksne uten partner. 0 er fremmede, og PAR_KJENT - 1 er nesten et par

	// Ting som ellers skjer av seg selv, med beskjeden spilleren får da. -1 eller false betyr at det ikke gikk
	static int Fodsel(Bygd& g, int id);                       // barnet til id, eller til det første paret når id er -1
	static int Innflytter(Bygd& g);
	static int Angrep(Bygd& g, int antall, bool sett); // byen de kommer fra, eller -1
	static int Krigsferd(Bygd& g, int antall, int helst = -1); // så mange herfra drar i krig sammen med den nærmeste byen. Tidlig om morgenen tar de farvel først. Nummeret på flokken, eller -1. Send dem hjem igjen med Vend før de er framme
	static int Slagute(Bygd& g, int by, int antall); // så mange herfra er framme i byen nå og begynner å slåss der. Nummeret på flokken, eller -1
	static bool Vend(Bygd& g, int flokk);        // de er hjemme i morgen tidlig
	static void Avskjedstikk(Bygd& g) { g.Avskjedstikk(); }
	static bool Byvenn(Bygd& g, int by, int tillit);          // den første voksne får en god venn der, og byen stoler så mye på oss
	static bool Fange(Bygd& g, int by, int helse, int trives, bool hjulpet); // en voksen fra byen er fange her

	// Andre byer, slag og brann, se Jukshendelser.cpp. Et slag peker på folk og hus, så det som tar bort noen av dem, spiller slaget ferdig først
	static int NaermesteBy(const Bygd& g);                    // en som lever, eller -1
	static int Besok(Bygd& g, nabo::Aerend a, int antall, bool underveis = false); // folk fra den nærmeste byen som har nok, er her nå, eller går hjemmefra nå. Angrep, Handel eller Hjelp. Byen, eller -1
	static void Foerhopp(Bygd& g);                            // før klokka flyttes: slaget spilles ferdig, og de som tar farvel, går. Dør noen, venter følget som ellers
	static bool Avslutt(Bygd& g);                             // spiller slaget til det er over, også når det er våre som angriper en by. false når det er fred
	static int FinnBy(Bygd& g);                               // gjør landet ved den nærmeste byen kjent. Ruten midt i den, eller -1
	static int Tillit(Bygd& g, int tillit);                   // det den nærmeste byen synes om bygda, og hatet er glemt. Byen, eller -1
	static int NaermesteHus(const Bygd& g, int x, int y);     // eller -1
	static bool Tenn(Bygd& g, int hus);                       // bare under et slag, for ellers finnes det ikke brann i reglene
	static bool Brenn(Bygd& g, int hus);                      // brent ned nå, som etter et angrep. Ingen blir skadet
	static bool Slit(Bygd& g, int hus, int prosent);          // 0 er som nytt, og 100 er helt utslitt
	static int Graver(Bygd& g, int antall, person::Dodsfall av); // folk som kommer til og dør med en gang, så ingen i bygda blir borte. Gir hvor mange det ble
	static bool KanDra(const Bygd& g, int id);               // false når bygda ville blitt tom
	static bool Reis(Bygd& g, int id);

	static bool Ulver(Bygd& g);                               // hopper til natten, og ulvene kommer nå. false når de ikke finner et mørkt sted å komme fra

	// Feber, drap og allianser, se Jukssaker.cpp
	enum class Drap : int { Kjent /* noen så det */, Ukjent, Skjult /* ingen vet at personen er død */, Overlever, Antall };
	static bool Feber(Bygd& g, int id, sykdom::Trinn t, bool immun = false); // Frisk gjør personen frisk igjen, med eller uten vern mot ny smitte
	static int Offer(const Bygd& g, int id);                  // den voksne som er nærmest og ikke er forelder eller barn, eller -1
	static bool Farlig(Bygd& g, int id, int mot);             // hater så mye at det kan skje i natt, hvis de to er nær hverandre
	static bool Drep(Bygd& g, int id, int mot, Drap d);       // etter reglene i Feide, som prøves til det går slik. false når bygda er for liten, eller alt leter etter en morder
	static bool Allier(Bygd& g, int by);                      // byen stoler på oss, noen her har en venn der, og alliansen gjelder
	static bool Spor(Bygd& g, int by);                        // de ber oss om en allianse
	static bool Bryt(Bygd& g, int by);                        // de vil ikke være allierte lenger

	// Varer
	static long long Avvik(const Bygd& g, Vare v);            // det som finnes, minus det regnskapet sier. Skal alltid være 0
	static int Gi(Bygd& g, Vare v, int n);                    // legges i lagrene. Gir hvor mye det var plass til
	static int Ta(Bygd& g, Vare v, int n);

	// Tid. Hopper alltid framover, uten at dagene imellom blir spilt
	static void Til(Bygd& g, Klokke k);
	static void Fram(Bygd& g, int dager);                     // til morgenen så mange dager fram
	static bool Til(Bygd& g, Aarstid a);                      // første morgen i årstiden. false når den er nå

	// Bygninger og land
	static bool KanSette(const Bygd& g, Slag s, int x, int y);
	static void Baatdag(Bygd& g) { g.Baatmorgen(); } // en morgen til for handelsbåten alene
	static bool Baat(Bygd& g);                 // en handelsbåt ligger ved brygga nå. false når ingen by kan sende en
	static int Sett(Bygd& g, Slag s, int x, int y);           // ferdig med en gang og uten kostnad: Hus, Lager, Aaker, en arbeidsplass, Tre, Plante eller Berg
	static bool Rydd(Bygd& g, int x, int y);                  // alt unntatt bålet. Varene som lå der, blir liggende på bakken
	static int Ferdigstill(Bygd& g);                          // alle tomter
	static int Veiene(Bygd& g);                               // alt som er bestilt av veier og bruer, og som kan legges. Gir antallet ruter
	static int Modne(Bygd& g);                                // alle jorder
	static int Finn(Bygd& g, Biom b, int x, int y, int saaLangt = 60); // ruten midt i det nærmeste området med biomet, minst saaLangt unna, og gjør landet der kjent. -1 når det ikke finnes, eller når landet ikke vokser
	static int Finn(Bygd& g, steder::Slag s, int x, int y);   // det nærmeste sjeldne stedet av det slaget som ingen har sett. Det blir sett nå, med beskjeden som ellers. Ruten foran det, eller -1
	static bool Flytt(Bygd& g, int id, int x, int y);         // setter personen på nærmeste ledige rute, også der ingen kan gå hjem fra. Det den bar, blir liggende igjen
	static kartlapp::Lapp Lapp(const Bygd& g, int x, int y, const std::string& versjon); // hvilket kart dette er, og hvor. fro er 0 når kartet ikke har noe frø
	static bool FraLapp(Bygd& g, const kartlapp::Lapp& l);    // en ny bygd på det samme kartet, der stedet på lappen er kjent. false, og g er urørt, når kartet ikke kan lages
	static void Avdekk(Bygd& g, int x, int y, int langt);     // gjør landet rundt kjent, og lager det som mangler. Gjør ingenting når alt er kjent fra før
	static bool Henger(const Bygd& b, int x0, int y0, int x1, int y1) { const int o = b.Omraade(y0 * b.B + x0); return o >= 0 && o == b.Omraade(y1 * b.B + x1); } // om det går an å gå fra det ene stedet til det andre

	// Hver rute fra x0,y0 til og med x1,y1: 0 er ukjent eller opptatt, 1 kan nås til fots, og 2 er ledig, men stengt av. Det regnes fra personen, eller fra bålet når id er -1
	static std::vector<uint8_t> Rekker(const Bygd& g, int id, int x0, int y0, int x1, int y1);

	static void Lag(Bygd& g, Oppsett o, uint32_t fro, int felt = 41); // en ferdig bygd å prøve ting i, i samme slags verden som et nytt spill. 0 felt gir den lille dalen

private:
	static int Sted(const Bygd& g, int x, int y); static int Settes(Bygd& g, int x, int y);
	static bool Nabolag(Bygd& g, Slag s, int b, int h);
};
}
