#pragma once
// Det folk trenger hver dag: mat, søvn, toalett, vask, selskap og moro. Kjenner ikke bygda: tar inn hva en person gjør akkurat nå, og svarer på hva som haster, og hva det gjør med dem.
// Mat er tallet bygda alltid har hatt (sult i Folk), så det finnes bare ett sted. Alle de andre går fra FULLT til 0. Alt i Behov må lagres; bruk Skriv og Les.
#include "Person.h"

namespace gard::behov
{
enum class Slag : int { Mat, Sovn, Do, Vask, Prat, Moro, Antall }; // nye legges alltid til sist, for tallene lagres
constexpr int SLAG = int(Slag::Antall), FULLT = 1000000;
constexpr int Prosent(int p) { return FULLT / 100 * p; }

// ------------------------------------------------ tallene
// Så mye av hvert behov går med på en lys dag for en som ikke gjør noe spesielt, i prosent
constexpr int PER_DAG[SLAG] = {0, 45, 110, 35, 40, 35};
constexpr int DO_NATT = 15;                     // prosent i løpet av en natt i søvn. De andre står stille
constexpr int TUNGT = 150, SKITTENT = 250;      // prosent: tungt arbeid gjør trøtt, og jord, stein og ved gjør skitten
constexpr int LANGT = 30, LANGT_PRAT = 160, LANGT_VASK = 125; // ruter fra bålet, og hvor mye fortere den som er så langt unna, blir ensom og skitten
constexpr int SELSKAP = 40;                     // prosent: den som arbeider ved siden av noen, blir mye saktere ensom
constexpr int SOSIAL = 140, STILLE = 60;        // prosent: den utadvendte trenger folk oftere enn den stille
constexpr int LIKER = 40, MISLIKER = 160;       // prosent: arbeid man liker, er nesten moro i seg selv
constexpr int NATT_SENG = 80, NATT_BAAL = 65, NATT_BAKKE = 50; // prosent søvn på en hel natt
constexpr int LAVT = 30, KRITISK = 10;          // prosent. Under LAVT gjør folk noe med det selv
constexpr int KVELD = 85, KVELD_LAVT = 60;      // når dagen er kommet så langt, tar folk seg tid til vask, prat og moro litt før det trengs
constexpr int MAALTID_DO = 15;                  // prosent et måltid tar av Do
constexpr int UHELL_VASK = 50;                  // prosent av Vask den som ikke rakk det, mister
constexpr int VAAKNER = 25;                     // prosent søvn før en som sovnet av utmattelse, våkner av seg selv om dagen

// Hvor et behov dekkes. De nederste er bygninger som ikke finnes i spillet ennå
enum class Sted : int { Skog /* bak et tre */, Elv, Baal, Bronn, Vaskeplass, Utedo, Benk, Langbord, Badehus, Vertshus /* bare om kvelden, se Kro.cpp */, Antall };
struct Dekning { Slag slag; int tikk, gir; Slag ogsaa = Slag::Mat; int gir2 = 0; }; // gir og gir2 er prosent når tiden er ute. Mat betyr ingenting mer
Dekning Dekker(Sted s, Slag b, bool vinter);    // tikk 0 når stedet ikke dekker behovet

struct Behov
{
	int tall[SLAG] = {FULLT, FULLT, FULLT, FULLT, FULLT, FULLT}; // Mat brukes ikke
	bool operator==(const Behov&) const = default;
};
Behov Start(uint32_t slump);                     // litt ulikt for hver, så ikke alle må på do samtidig

// Det noen gjør i dette tikket
enum class Leie : int { Vaaken, Seng, Baal, Bakke };
struct Stund
{
	Leie leie = Leie::Vaaken;
	bool arbeider = false, tungt = false, skittent = false;
	int smak = 0;                                // 1 når man liker arbeidet, og -1 når man misliker det
	bool selskap = false; int hjemmefra = 0;     // noen man ikke er uvenn med like ved, og ruter til bålet
};
enum class Skjedde : int { Ingenting, Uhell /* rakk ikke fram */, Sovnet /* av utmattelse */ };
Skjedde Tikk(Behov& b, const person::Person& p, const Stund& s);
void Dekk(Behov& b, const Dekning& d, int tikk); // så mange tikk av d. Summen blir nøyaktig gir når alle tikkene er med
void Spiste(Behov& b);

// ------------------------------------------------ hva som haster
enum class Nivaa : int { Tomt, Kritisk, Lavt, Bra };
int Verdi(const Behov& b, Slag s, int mett);     // 0 til 100
Nivaa Nivaaet(const Behov& b, Slag s, int mett);
// Det som haster mest, eller Antall når ingenting gjør det. Mat er ikke med, den velger bygda selv. klokke er 0 ved soloppgang og 100 ved solnedgang.
// kan er én bit for hvert slag det går an å gjøre noe med. holdUt er sann når spilleren har bedt noen fortsette å arbeide; da må det være kritisk
Slag Haster(const Behov& b, int klokke, uint32_t kan = ~0u, bool holdUt = false);

// ------------------------------------------------ hva det gjør med folk
int Fart(const Behov& b);                        // prosent. Aldri under 60
std::vector<person::Grunn> Grunner(const Behov& b); // legges til dem fra person::Grunner før person::Humor
int Smittefare(const Behov& b);                  // prosent, 100 er vanlig. For sykdom (F3)
int Hyggelig(const Behov& andre);                // prosent av en vanlig prat, etter hvor ren den andre er

// Hvor gjerne p går bort til en annen for å prate: ruter man går ekstra for det. NEI når p holder seg unna
constexpr int NEI = -1000;
int Lyst(const person::Person& p, int id);

// ------------------------------------------------ ordre
// Det spilleren ber én person om. Den går foran jobben og egne valg til den er gjort, og så fortsetter personen der den slapp
enum class Ordre : int { Ingen, Spis, Sov, Do, Vask, Prat, Slapp, Arbeid /* ikke ta pause før det er kritisk */, Gaa, Antall };
Slag Gjelder(Ordre o);                           // behovet ordren dekker, eller Antall

// ------------------------------------------------ tekst spilleren ser
const char* Navn(Slag s);                        // "Hygiene"
const char* Hjelp(Slag s);                       // hva det er, og hvordan det dekkes
const char* Gjor(Slag s);                        // "Washing"
const char* Navn(Ordre o);                       // "Wash up"

void Skriv(std::ostream& o, const Behov& b);
bool Les(std::istream& i, Behov& b);             // false når noe er galt. Tåler at det er kommet flere behov siden
}
