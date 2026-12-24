#pragma once
// Statistikken: alt som skjer i bygda, talt opp og husket over tid. Leser bare: Folg kalles etter hvert Bygd::Tikk og sammenligner med tikket før, så reglene vet ikke om den.
// Hver rekke har fem historier med PUNKTER punkter: et døgn, en årstid, et år, ti år og alt. Verken minnet eller filen vokser med tiden.
// En ny rekke er én linje i LagRekker og ett kall til Tell (noe skjedde) eller Sett (slik er det nå). Er rekken ny i en gammel fil, begynner den på null.
#include "Analyse.h"
#include "Bybok.h"
#include "Bygd.h"
#include "Slektsbok.h"
#include "Tellere.h"
#include <array>
#include <string_view>

namespace gard::stat
{
constexpr int PUNKTER = 120, PR_DOGN = 120, STEG = DOGN / PR_DOGN; // en prøve er 1/120 døgn
static_assert(DOGN % PR_DOGN == 0, "prøvene må gå opp i døgnet");
enum Tidsrom : int { DOGNET, AARSTIDEN, AARET, TI_AAR, ALT, TIDSROM };
constexpr int JOBBER = int(Jobb::Antall), DODSFALL = int(person::Dodsfall::Antall);

enum class Type : int { Nivaa /* slik er det nå, lagret i tideler */, Strom /* vises som antall per dag */, Sum /* sjelden, vises som antall så langt i tidsrommet */ };
enum class Kort : int { Skjult, Laget, Brukt, Lager, Rekker, Folket, Kommer, Velferd, Noed, Jobber, Tiden, Bygg, Utfoert, Hverdag, Uhell, Land, Hyttene, Hyttelager, Forhold, Dode, Vennskap, Strid, Kjopt, Solgt, Tapt, Krig, Vaeret, Handel, Syke, Helse, Ulver, Smidd, Redskap, Skolen, Skolegang, Antall }; // rutene på skjermen
// Det en person bruker et tikk til. Hver voksen gjør én av dem hele tiden, så delene i Kort::Tiden blir til sammen 100 prosent av dagen
enum Bruk : int { ARBEIDER, GAAR, FRAKTER, SPISER, STELLER /* vask, dobesøk og hvile */, PRATER, SOVER, LEDIG, BRUK };

// Rekkene. De første er én per vare eller jobb, så en ny vare eller jobb får sine av seg selv
enum : int
{
	R_LAGET = 0, R_BRUKT = R_LAGET + VARER, R_LAGER = R_BRUKT + VARER, R_JOBB = R_LAGER + VARER, R_VINTER = R_JOBB + JOBBER, R_NATT,
	R_MATDAGER, R_VEDNETTER, R_FOLK, R_VOKSNE, R_BARN, R_GAMLE, R_KVINNER, R_MENN, R_PAR,
	R_FODT, R_KOM, R_VOKSEN, R_NYTTPAR, R_DRO, R_METTHET, R_HUMOR, R_BEHOV, R_ERFARING = R_BEHOV + behov::SLAG - 1 /* ett for hvert behov uten mat, som er mettheten */, R_ALDER, R_SULTNE, R_KALDE, R_UTENSENG, R_LAVT, R_SULTET, R_FROS, R_UHELL, R_SOVNET,
	R_TID, R_HUS = R_TID + BRUK, R_LAGRE, R_JORDER, R_TOMTER, R_HAUGER,
	R_FELT, R_STEINFJERNET, R_FANGST, R_SAADD, R_VANNET, R_HOSTET, R_BYGDHUS, R_BYGDLAGER,
	R_MAALTID, R_LEVERT, R_PRAT, R_BRENT, R_SKRITT,
	R_HYTTER, R_BYGDHYTTE, R_KJENTLAND, R_BIOMER, R_NYTTLAND, R_LENGST, R_PLANTET, R_VOKST, R_UNGE,
	R_HYTTEBAER, R_HYTTEVED, R_HYTTEHENT, R_VENTBAER, R_VENTVED, R_FULLHYTTE, R_HYTTEFOLK, R_VENNEPAR, R_NAERPAR, R_UVENNPAR, R_FIENDEPAR,
	// fra Tellere
	R_DODE, R_KJOPT = R_DODE + DODSFALL, R_SOLGT = R_KJOPT + VARER, R_TAPT = R_SOLGT + VARER, R_VAER = R_TAPT + VARER, R_VENNER = R_VAER + int(Vaer::Antall), R_UVENNER, R_FORSONT, R_DRAPSFORSOK, R_OPPKLART, R_UOPPKLART,
	R_HANDLER, R_ANGREP, R_VUNNET, R_FIENDER, R_HUSBRENT, R_LYN, R_SYKE, R_REISER, R_HJELPERE,
	// fra Virketall.cpp
	R_SAARET, R_TILSENGS, R_BLESYK, R_BLESAARET, R_STELT, R_BLEFRISK, R_ULVENETTER, R_ULVEMAT, R_ULVEBITT, R_ULVEFELT, R_SMIDD, R_VAAPEN, R_LAPPET, R_SLIPT, R_BRAKK, R_REDSKAPER, R_BEVAEPNET, R_SLOVE, R_SKRAP, R_GRUVEUT, R_VENTGRUVE,
	R_ELEVER, R_BARNEHJELP, R_LAERERE, R_SKOLEDAGER, R_UTLAERT, REKKER
};
struct Rekke { std::string noekkel, navn; Kort kort = Kort::Skjult; Type type = Type::Nivaa; bool av = false; /* skjult til spilleren slår den på */ bool desimal = false; bool sent = false; /* vises først når det har skjedd */ bool dagen = false; /* en del av dagen: jevnes ut over et døgn, og Verdi er snittet i tidsrommet */ };
const std::vector<Rekke>& Rekker();
struct Virkerekke { int nr; const char *noekkel, *navn; Kort kort; Type type; }; const std::vector<Virkerekke>& Virkerekker(); // de som telles i Virketall.cpp. Alle vises først når det har skjedd
const char* Varenavn(int v); inline bool Mat(int v) { return v == FISK || v == KAAL || v == BAER; }

// Dagboken til hver person: tallene for de siste dagene. D_TIKK er hvor lenge dagen har vart, D_METT er hvor mett man var, lagt sammen for hvert tikk
constexpr int DAGBOK = 24; enum Dagtall : int { D_TIKK, D_ARBEID, D_SKRITT, D_LAGET, D_LEVERT, D_MAALTID, D_PRAT, D_METT, D_FRI, DAGTALL };
using Dag = std::array<long long, DAGTALL>;

// Det én person har gjort siden statistikken begynte å følge med
struct Ferd
{
	std::string navn; int fra = 1; long long laget[VARER] = {}; // fra: dagen man begynte å telle
	long long skritt = 0, levert = 0, maaltid = 0, prat = 0, felt = 0, kalde = 0, plantet = 0, lengst = 0; // felt og plantet er trær, lengst er ruter fra bålet
	long long arbeid = 0, gaar = 0, spiser = 0, sover = 0, fri = 0, frakter = 0, steller = 0, prater = 0; // tikk, se Bruk
	long long sulten = 0, kald = 0, syk = 0, mett = 0; // tikk. mett er prosent lagt sammen for hvert tikk
	long long ersyk = 0, venner = 0, uvenner = 0;       // slik det er nå. Vennene er de som bor her
	long long spist[VARER] = {}, jobbtid[JOBBER] = {};  // måltider av hver vare, og tikk i arbeid i hver jobb
	std::vector<Dag> dager; Dag fradag{};               // de siste hele dagene, den eldste først, og hvor tallene sto da dagen i dag begynte
	long long Laget() const { long long n = 0; for (long long v : laget) n += v; return n; }
	long long Tid() const { return arbeid + gaar + spiser + sover + fri + frakter + steller + prater; } // tikk man er fulgt
	Dag Hittil() const { return {Tid(), arbeid, skritt, Laget(), levert, maaltid, prat, mett, fri}; }
	std::vector<double> Dagene(int tall) const; // ett tall for hver dag, og det siste er dagen i dag så langt. Arbeid, ledig tid og metthet er i prosent
	bool operator==(const Ferd&) const = default;
};
struct Sted { long long inn = 0, ut = 0, netter = 0, hostet = 0; bool operator==(const Sted&) const = default; }; // et lager, en hytte, et hus, et bål eller et jorde

// Rekordene blir stående også når den som satte dem, har dratt
enum : int { REK_DAG = 0 /* mest laget på én dag, per vare */, REK_MEST = REK_DAG + VARER /* mest laget av én person */, REK_FOLK = REK_MEST + VARER, REK_MAT, REK_VED, REK_DAGSKRITT, REK_SKRITT, REK_LEVERT, REK_ARBEID, REK_MAALTID, REK_PRAT, REK_FELT, REK_KALDE, REK_PLANTET, REK_LENGST, REK_LAND /* mest nytt land på én dag */, REK_VENNER, REK_LEDIG, REKORDER };
struct Rekord { long long tall = 0; int dag = 0; std::string navn; int hvem = 0; bool operator==(const Rekord&) const = default; }; // navn er tomt når rekorden er bygdas. hvem er nummeret i slektsboken, 0 når det ikke er kjent
std::string Rekordnavn(int nr); const char* Rekordenhet(int nr, long long tall = 2); // enheten er tom for varer. REK_ARBEID og REK_LEDIG er i tikk

class Statistikk
{
public:
	void Start(const Bygd& b, const Tellere& t = {});                   // glemmer alt og begynner å følge denne bygda
	void Folg(const Bygd& b, const Tellere& t = {});                   // etter hvert Tikk
	std::string Lagre() const;                   // legges bak lagringen av bygda, som ikke leser lenger enn til SLUTT
	bool Last(std::string_view fil, const Bygd& b, const Tellere& t = {}); // hele filen. Uten statistikk, eller når den ikke kan leses, begynner den på nytt og svarer false

	// Punktene i et tidsrom, det eldste først og det siste er nå. Nivåer er i hele enheter, strømmer per dag, summer er summen så langt
	std::vector<double> Kurve(int rekke, int rom) const;
	double Verdi(int rekke, int rom) const;      // nivået nå, eller hvor mye det ble i hele tidsrommet
	double Siden(int rom, int fra_slutten) const; // hvor mange døgn siden et punkt var ferdig, talt fra det siste, som er 0
	bool Hendt(int rekke) const { return !Rekker()[rekke].sent || totalt[rekke] > 0; } // en rekke som ikke har hendt, trenger ingen plass på skjermen
	long long Alt(int rekke) const { return totalt[rekke]; } // siden statistikken begynte
	int Dager() const { return int(prover / PR_DOGN); }       // så mange døgn er fulgt

	std::map<int, Ferd> folk;                    // bare de som bor her
	std::map<int, Sted> steder;
	slekt::Bok bok;                              // alle som har bodd her, også de som er borte. Følger med og lagres sammen med statistikken
	std::array<Rekord, REKORDER> rekorder;
	Bybok bybok;                                 // det bygda har hørt om de andre byene, se Bybok.h. Lagres også her
	Sinke sinke; Aarbok aarbok;                  // hvor arbeidstiden blir av, og hvordan hver dag i årene var, se Analyse.h. Lagres også her

private:
	struct Historie { int hver = 1, k = 0, n = 0; std::vector<int32_t> p; std::vector<long long> sum; }; // hver: prøver per punkt, k: prøver i det punktet som er i gang, n: ferdige punkter, p: n per rekke, eldste først i en ring
	struct Virke { bool syk = false, stelt = false; int saar = 0, skoledager = 0; static Virke Av(const Folk& f) { return {f.syk.tyngde > 0, f.stelt, f.saar.dybde, f.skolegang.dager}; } }; struct Brukt { int id, lapper, sloev; bool brukket; };
	struct Foer { int x = 0, y = 0, vare = -1, antall = 0, partner = -1, kulde = 0, sultet = 0, tilTomt = -1; bool barn = false, sov = false, prat = false; behov::Behov behov; Plan plan; Virke virke; };
	void Virket(const Bygd& b); void Virkenivaa(const Bygd& b); void Festvirket(const Bygd& b); // se Virketall.cpp
	void Fest(const Bygd& b, const Tellere& t); void Prove(const Bygd& b); void NyRekord(int nr, long long tall, int dag, const std::string& navn = "", int hvem = 0); void Personrekorder(int id, const Ferd& f, int dag); static void Nydag(Ferd& f);
	std::map<std::pair<int, int>, int> Parene(const Bygd& b) const; void Forhold(const Bygd& b); void Humoret(const Bygd& b, int fra, int antall);
	void Tell(int r, long long n = 1) { naa[r] += n; totalt[r] += n; } void Sett(int r, long long tideler) { naa[r] = tideler; }
	int32_t& P(Historie& h, int r, int i) { return h.p[size_t(r) * PUNKTER + i]; } int32_t P(const Historie& h, int r, int i) const { return h.p[size_t(r) * PUNKTER + (&h == &hist[ALT] || h.n < PUNKTER ? i : (h.n + i) % PUNKTER)]; }
	static int Antall(const Historie& h) { return std::min(h.n, PUNKTER); }
	void Legg(Historie& h, bool alt); void Tomme();

	std::array<Historie, TIDSROM> hist; std::array<long long, REKKER> naa{}, totalt{}; long long prover = 0;
	long long humor = 0, humorfolk = 0; std::array<long long, BRUK> tid{}; std::array<long long, size_t(Vaer::Antall)> vaer{}; int tidtikk = 0;     // hva de voksne har brukt tiden til siden forrige prøve
	long long dagLaget[VARER] = {}, dagSkritt = 0, dagLand = 0; int dag = 1;
	std::map<std::pair<int, int>, int> par; size_t pratet = 0; // de som er noe mer enn bekjente, og hvor mange som har pratet i dag. Leses av bygda, så det lagres ikke
	ulv::Rapport ulvene; int ulvenetter = 0, nesteRedskap = 1; std::vector<Brukt> redskap; // slik det var sist. Leses av bygda, så det lagres ikke
	std::map<int, Foer> foer; Tellere talt; std::map<int, std::array<int, VARER>> laa; /* varene på hvert lager og i hver hytte */ long long laget[VARER] = {}, brukt[VARER] = {}, sett = 0, lest = -1, byggved = 0; int flokk = 0; /* nummeret den neste flokken får */ int tikk = -1, sistProve = 0, B = 0, H = 0;
};
}
