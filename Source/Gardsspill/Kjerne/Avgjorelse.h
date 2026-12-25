#pragma once
// Hvordan folk blir enige: et spørsmål med to eller flere valg, og hver voksen gir valgene poeng med en grunn. Så telles det, eller hver gjør som han vil.
// Hva folk mener, er skilt fra hvem som bestemmer. Kjenner ikke Bygd. Ingenting er tilfeldig: samme spørsmål samme dag gir samme svar, så skjermen kan vise hvem som er for og imot på forhånd.
#include "Holdning.h"

namespace gard::avgjorelse
{
using minner::Hvem;

// Et nytt slag er én linje i tabellen i Avgjorelse.cpp, med valgene og funksjonen som gir poeng. Det første valget er det som skjer når ingen vinner
enum class Slag : int { Krig /* gå til krig mot en by */, Fred /* slutte fred med den */, Flyktninger /* la folk derfra flytte inn */, Allianse /* bli alliert med den, se Allianse.h */, Handel /* en fast avtale om varer, se Byhandel.h */, Bistand /* gå til en alliert og slåss for den, se Bistand.h. Hver bestemmer for seg selv */, Angrep /* gå til den og angripe, se Krigstog.h. Krig er bare om hvem som tør å forsvare bygda */, Skatt /* om en by skal fortsette å betale så mye, se Skatt.h */, Lovmat, Lovkrig, Lovekteskap, Lovdrap /* lovene, se Lov.h */, Antall };
constexpr int OM_BYER = int(Slag::Lovmat);        // slagene før lovene gjelder en annen by. Tegnene kan bare handle om dem
enum class Bestemmer : int { Alle /* flest stemmer av dem som blir spurt */, Enige /* alle må svare det samme */, Flertall /* over halvparten må svare det samme */, Alene /* den første i listen */, Antall }; // hvem som blir spurt, sier Styre.h
constexpr int VALG = 4;                         // det meste ett spørsmål kan ha
constexpr int LITEN_MAT = 4, SULT = 2;          // dager med mat som gjør folk forsiktige, og redde

struct Spm { Slag slag = Slag::Krig; Hvem gjelder; std::string navn; int dag = 1; int naa = 0; /* valget som gjelder i dag. Det blir stående når ingen vinner */ int forslag = -1; /* stemmes det for eller mot ett valg, svarer alle bare det eller naa */ };
struct Byen { int matdager = 0, senger = 0 /* ledige */, styrke = 0 /* -100 til 100, vi mot dem */, uvenner = 0 /* byer de ligger i strid med */; bool skatt = false; /* krigen er for at de skal betale oss, ikke for å ta varene deres */ int trinn = 0, uro = 0; /* det en by gir i skatt nå, og uroen der, slik bygda vet det. Se Skatt.h */ }; // slik byen har det, regnet ut av den som spør
struct Velger { int id = -1; const person::Person* hvem = nullptr; bool barn = false /* har egne barn her */, gammel = false, venn = false /* har en venn der spørsmålet gjelder */; int sint = 0; /* på fienden deres, 0 til 100 */
	const holdning::Syn* syn = nullptr;         // bare lovene spør om resten
	bool samme = false /* er eller kan bli glad i en av samme kjønn */, naerSamme = false /* står nær en som er det */, naerDrapsmann = false /* står nær en som er dømt for drap */;
}; // bare voksne

enum class Grunn : int { Magefolelse, Hevn, Takk, Modig, Redd, Barna, Sterke, Svake, Sult, Rikelig, Gavmild, Senger, Fullt, Selskap, Rolig, Slitne, Raad, Handel, Venn, Uvenner, Loftet, Fienden, Farlig,
	Kulde, Vinter, Lager, Nysgjerrig, Vane, Forvokst, Sterk, Lei, Kjenner, Familie, Lofte, Brutt, Ledet,
	Som_foer, Nok_til_alle, Like_mye, Fri, Bidra, Trygghet, Kjaerlighet, Naer_noen, Skikken, Leve, Streng, Mild, Drept, Uskyldig, Dommeren, En_venn, Urett, Skatten, For_mye, Opproer, Antall };
struct Raad { int valg = -1, poeng = 0; Grunn grunn = Grunn::Raad; }; // det spilleren rår til, eller en venn. Folk har det siste ordet
struct Svar { int id = -1, valg = 0, poeng = 0 /* så mye mer enn det nest beste */; Grunn grunn = Grunn::Magefolelse; int minne = 0; /* nummeret på hendelsen som veide tyngst, eller 0 */ };
struct Utfall { int valg = 0; int stemmer[VALG] = {}; std::vector<Svar> svar; };

Svar Mener(const Spm& s, const Velger& v, const minner::Minnebok& b, const Byen& byen, const Raad& r = {}); // hva én svarer. Brukes alene når hver bestemmer for seg selv
Utfall Avgjor(const Spm& s, const std::vector<Velger>& voksne, const minner::Minnebok& b, const Byen& byen, const Raad& r = {}, Bestemmer hvem = Bestemmer::Alle);
Utfall Tell(std::vector<Svar> svar, Bestemmer hvem = Bestemmer::Alle, int naa = 0 /* det som gjelder i dag, og blir stående når ingen vinner */); // når hver har fått sitt eget råd, se Tegn.h

int Valgene(Slag s); const char* Valget(Slag s, int valg); // engelsk
std::string Sporsmaal(const Spm& s); const char* Hvorfor(Grunn g); // engelsk

// ------------------------------------------------ det byen har bestemt
// Alle som trenger en regel, leser den her. Tallet lagres, så nye legges til sist
enum class Regel : int { Porsjon /* rasjon::Porsjon */, Krig /* hvem som må dra */, Ekteskap, Drap /* straffen */, Antall };
struct Vedtak { int valg = 0, dag = 0, mot = 0, med = 0; bool operator==(const Vedtak&) const = default; }; // mot og med er 0 når spilleren bestemte
struct Vedtakene { std::map<int, Vedtak> regler; bool operator==(const Vedtakene&) const = default; };
int Gjelder(const Vedtakene& v, Regel r);       // 0 når det aldri er bestemt noe
void Vedta(Vedtakene& v, Regel r, int valg, int dag, const Utfall* u = nullptr);
void Skriv(std::ostream& o, const Vedtakene& v); bool Les(std::istream& i, Vedtakene& v); // egen del med eget versjonstall
}
