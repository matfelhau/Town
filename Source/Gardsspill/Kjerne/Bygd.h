#pragma once
// Reglene for bygda, uten noe fra Unreal. Folk får en oppgave og løser den selv.
// Hva som er opptatt, regnes alltid ut fra planene folk har akkurat nå. Det lagres aldri for seg, så ingenting kan bli hengende opptatt.
#include "Aand.h"
#include "Allianse.h"
#include "Bistand.h"
#include "Krigstog.h"
#include "Skatt.h"
#include "Oppsigelse.h"
#include "Saker.h"
#include "Avgjorelse.h"
#include "Avling.h"
#include "Sti.h"
#include "Behov.h"
#include "Byplan.h"
#include "Bytrinn.h"
#include "Veivekst.h"
#include "Eie.h"
#include "Kallenavn.h"
#include "Marked.h"
#include "Tvist.h"
#include "Samling.h"
#include "Avskjed.h"
#include "Selvstyre.h"
#include "Byskjerm.h"
#include "Familie.h"
#include "Folkelag.h"
#include "Feide.h"
#include "Ferdsel.h"
#include "Herjing.h"
#include "Hevn.h"
#include "Handelsbaat.h"
#include "Husbygg.h"
#include "Innflytter.h"
#include "Krigsfolk.h"
#include "Kunnenkobling.h"
#include "Skole.h"
#include "Vinterfare.h"
#include "Reisende.h"
#include "Steder.h"
#include "Villmark.h"
#include "Tegn.h"
#include "Flis.h"
#include "Kart.h"
#include "Lege.h"
#include "Livslop.h"
#include "Mening.h"
#include "Rasjon.h"
#include "Smie.h"
#include "Sykdom.h"
#include "Styre.h"
#include "Tall.h"
#include "Ulv.h"
#include "Veinett.h"
#include "Vertshus.h"
#include "Tellere.h"
#include "Vare.h"
#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gard
{
constexpr int AARSDAGER = tall::AARSDAGER; // dager per årstid

enum class Slag : int { Tre, Spire /* stubbe */, Berg, Haug, Lager, Aaker, Tomt, Hus, Baal, Sankerhytte, Skogvokterhytte, Plante /* lite, plantet tre */, Sted /* sjeldent sted, se Utferd.cpp. mengde er nummeret i steder.poster */, Mur /* én rute, og mengde er skaden */, Port /* to ruter. Alle herfra går gjennom, se Mur.cpp */, Skole, Gruvehus, Smie, Vakttaarn, Fakkel, Legehytte, Kro /* se Kro.cpp */, Brygge /* i vannet, se Brygge.cpp. mengde er siden landet er på */, Antall };
enum class Aarstid : int { Vaar, Sommer, Host, Vinter };
enum class Vanskelighet : int { Rolig, Vanlig, Hard, Antall }; // velges når bygda begynner, og bestemmer hvor lang vinteren er
enum class Jobb : int { Ingen, Hogg, Gruve, Fiske, Dyrk, Bygg, Baer, Sank, Skog, Utforsk, Smi, Vakt, Lege, Antall, Laerer = 100 /* har ingen evne og intet person::Fag, så den står utenfor tabellene. Se Gyldig */ }; // Bygd::Faget gir faget. Den som jobber i en gruve, har Jobb::Gruve og gruven i hytte
constexpr bool Gyldig(Jobb j) { return (j >= Jobb::Ingen && j < Jobb::Antall) || j == Jobb::Laerer; }
enum class Gjor : int { Ingenting, Arbeid, Hent, Lever, Spis, Sov, Gaa, Dekk /* tar seg av et behov, se Dagligliv.cpp */, Skole /* underviser eller er elev */ };
enum class Fritid : int { Staa, Rusle, Sitt, Prat, Egen /* noe bare denne personen gjør */, Laer /* ser på en som er flinkere */, Stell /* steller rundt huset sitt */ };
enum class Grunn : int { Ingen, TrengerOppgave, IngenTraer, IngenStein, IngenVann, IngenAaker, Vokser, IngenTomt, ManglerVed, ManglerStein, FulltLager, IngenLager, IngentingAaBaere, Opptatt, ForKaldt, Leker, Innestengt, IngenHytte, VenterBud, FaaTraer, IngenBaer, SkogVokser, AltSett, ForLangt, ForSent, SparerVed, IngenSkole, IngenElever, SkolenUt, GruveTom, ManglerJern, ManglerKull, IngenBestilling, IngenSmie, VenterNatt, IngenSyke, Uvaer };
enum class Byggfeil : int { Ingen, Opptatt, Stenger /* noen eller noe ville blitt stengt inne */, IngenVei /* ingen kan gå dit fra bålet */, Angrep /* ingen bygger mens fienden er her */, IngenBerg /* en gruve må ha fjell i nærheten */, Grav /* noen ligger begravd der */, Vei /* der ligger det en steinvei, og den kan ikke tas bort */, IngenStrand /* en brygge begynner på land og går ut i åpent vann */ };

struct Ting
{
	int id = 0; Slag slag = Slag::Tre; int x = 0, y = 0, b = 1, h = 1;
	int varer[VARER] = {};
	int mengde = 0;      // stein igjen i berget, eller hvor langt en plante eller et plantet tre har vokst
	int arbeid = 0;      // arbeid igjen på en tomt, eller på noe som ble forlatt halvferdig (0: ikke påbegynt)
	int saadd = 0, vaat = 0; // vaat er så mange dager jorda holder seg fuktig, i dag medregnet
	int avling = 0, onske = -1; // på et jorde: nummeret i avling::SLAG på det som vokser eller sist vokste der, og det spilleren vil ha (-1: folk velger). Egen del AVLING i lagringen
	int varme = 0;       // tikk til veden som brenner her, er brent ned
	Slag blir = Slag::Hus;
	int sum() const { int s = 0; for (int v : varer) s += v; return s; }
};

struct Plan
{
	Gjor gjor = Gjor::Ingenting; Jobb jobb = Jobb::Ingen;
	int behov = -1, hvor = -1; // behov::Slag og behov::Sted når noen tar seg av et behov. For en prat er hvor id-en til den andre, og for en lege pasienten
	int maal = -1, rute = -1; // tingen det gjelder, og ruten man står på
	int sted = -1;             // ruten et tre skal plantes på
	int vare = -1, antall = 0; // det man henter, eller det arbeidet kommer til å gi
	int igjen = 0; bool begynt = false;
};

struct Folk
{
	int id = 0; std::string navn;
	int x = 0, y = 0, tx = 0, ty = 0, steg = 0, stegAlt = 0; // går fra x,y til tx,ty når steg > 0
	Jobb jobb = Jobb::Ingen; int ox = 0, oy = 0; bool gaaDit = false;
	int vare = -1, antall = 0, tilTomt = -1;
	int sult = tall::START_METT, plass = 5, neste = 0;
	int evne[int(Jobb::Antall)] = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}; // det skjermen og statistikken viser: 100 og en for hver hundre poeng i person.ferdighet, se Vis
	int sultet = 0;                 // tikk helt uten metthet, går ett ned for hvert tikk med mat i magen
	int frost = 0, kulde = 0;       // tikk uten varme i natt, og kalde netter på rad
	bool kald() const { return kulde > 0 || frost > 0; }
	std::string figur; bool kvinne = false, gammel = false, barn = false; // figur er navnet på bildet, og aldri tom
	int kast = 0;                   // arbeid igjen på et fiskekast som ble avbrutt
	int hytte = -1, kurv = 0;       // arbeidsplassen, og arbeid igjen på en kurv med bær eller et hakk i gruven som ble avbrutt
	int alder = 0, partner = -1, mor = -1, far = -1; // dager, og id eller -1. mor og far huskes også når de har dratt
	std::map<int, std::pair<int, int>> kjent; // hvor godt man kjenner andre med høyere id, og dagen de sist pratet
	Plan plan; Grunn grunn = Grunn::TrengerOppgave;
	// Behov, ordre og forhold, se Dagligliv.cpp. Hva folk føler for hverandre, står i person.kjente
	behov::Behov behov; int behovVent = 0; // når man igjen ser etter et sted, hvis det ikke fantes noe sist
	behov::Ordre ordre = behov::Ordre::Ingen; int ordreMaal = -1, ordreFrist = 0; // hvem eller hvilken rute den gjelder, og når man gir opp
	std::map<int, int> naer;        // tikk man har arbeidet ved siden av hver av de andre siden i går morges
	std::set<int> pratet, unna;     // hvem man har pratet ordentlig med i dag, og hvem spilleren har bedt en holde seg unna
	bool selskap = false; int hjemmefra = 0; // noen like ved, og ruter til bålet. Ses på nå og da
	int fart = 100;                 // prosent: ferdighet, trekk, humør, helse og de rundt en. Uten sult, kulde og behov. Regnes ut når arbeidet begynner, og nå og da
	struct Doegn { int maaltider = 0, sulten = 0, kald = 0, lavest = tall::METT; } doegn; // siden forrige morgen: måltider, tikk uten metthet, tikk uten varme, og den laveste mettheten
	// Hvem personen er, se Innbyggere.cpp. hjem er biomet man kommer fra, HER for dem som er født her, og UKJENT til utseendet er laget
	static constexpr int UKJENT = -2;
	utseende::Utseende utseende; person::Person person; int hjem = UKJENT; person::Fag yrke = person::Fag::Ingen; uint32_t fodeby = 0; int bynr = 0; /* nabo::Innbygger::fro og nr for den som er født i en annen by. bynr er 0 for alle andre */
	Fritid fritid = Fritid::Staa; int friTid = 0, med = -1; // hva man finner på uten arbeid, hvor lenge, og hvem man prater med
	std::vector<int> bane;          // rutene som er igjen, nærmeste sist
	std::map<int, int> unngaa;      // mål som nettopp gikk galt, til hvilket tikk
	// Liv, død og uvennskap, se Livsgang.cpp
	livslop::Liv liv; int verge = -1; // verge er den som passer på et barn uten foreldre
	lege::Saar saar; bool stelt = false; // såret, og om legen har stelt en siden forrige morgen, se Legevakt.cpp
	skole::Skolegang skolegang; struct Skoledag { skole::Gjor gjor = skole::Gjor::Ingenting; int hos = -1 /* læreren */, tid = 0 /* tikk barnet var der */; bool meldte = false /* ble lærer av seg selv */; skole::Vil vil = skole::Vil::Selv; Jobb onske = Jobb::Ingen; /* det spilleren har bestemt for et barn */ skole::Hvorfor hvorfor = skole::Hvorfor::Ingen; } skoledag; // se Skoledag.cpp
	sykdom::Syk syk;                // feberen. Den som ikke skal arbeide, holder sengen, se Velg
	int saaNoen = 0;                // tikket da noen sist var i nærheten
	int saaFra = -1;                // ruten der man sist så seg om. Lagres ikke
	struct Utfall { int slag = -1, med = -1, tikk = 0; } utfall; // hva den siste samtalen endte med: et Hendelse::Slag, hvem og når. Bare for snakkeboblene, så den lagres ikke
};

// En bygning folk har arbeidet sitt i. Alle slag står i én tabell i Arbeidsplass.cpp, så en ny er én linje der og en gren i VelgHytte
struct Arbeidsplass
{
	Slag slag; Jobb jobb; Vare vare; const char* navn;
	int folk, sirkel, rom, gir; // plass til så mange, så mange ruter den rekker, varer den har plass til, og varer for hvert arbeid
	uint32_t ut;               // én bit for hver vare den gir. Det andre som ligger der, er det arbeiderne trenger, se Bygd::Onsker
	bool Gir(int v) const { return v >= 0 && (ut >> v & 1u); }
};
// Lageret og hyttene finnes i flere nivåer, se Oppgradering.cpp. Nivå 1 er det man setter ned
struct Nivaa { const char* navn; int rom, folk; husbygg::Kost kost; }; // varer den har plass til (av hver på et lager, i alt i en hytte), arbeidere, og det nivået koster
struct Trinn { int nivaa = 1; bool bygger = false; int ved = 0, stein = 0, igjen = 0; bool operator==(const Trinn&) const = default; }; // det som er kommet til neste nivå, og arbeidet som er igjen
enum class Oppfeil : int { Ingen, Finnes, Opptatt, Hoyest };

struct Skogtall { int gamle = 0, unge = 0; }; // trær som kan hogges, og plantede som vokser

// En ting som er ny (fra er -1), borte (til er -1) eller blitt noe annet. Den som følger med, husker hvor langt i loggen den har lest, se Bygd::Endret
struct Endring { int id, fra, til, x, y; };

// Noe som nettopp skjedde. Reglene legger til, skjermen tømmer. Lagres ikke
struct Hendelse
{
	enum Slag : int { Par, Fodt, Voksen, Kom, Dro, Vinter, Vaar, Kaldt, Sulten, Land /* et nytt biom er sett */, Venner, Uvenner, Forsonet, Krangel, Uhell /* rakk ikke toalettet */, Sovnet /* av utmattelse */, Varsel /* noen kan dø */, Dod, Nytt /* det tekst sier */, Slitt, Lekk, Utbygd /* et hus, eller et lager eller en hytte som er oppgradert, med folk = -1 og stedet i x og y */, Sted /* fant et sjeldent sted */, Undersokt, Kart /* et gammelt kart viser vei */, Bok /* boken om et biom er full */, Talent, Mester, Delte /* ga måltidet sitt til en som sultet */, Vendte /* en bedagelig ble flittig */, Skole /* tekst sier hva */, Verksted /* fra smien, se tekst */, Ulver /* om natten, se tekst */, Trinn /* leiren er blitt en landsby, eller mer. tekst sier hva */, Fordel /* har valgt en fordel i arbeidet sitt, se tekst */ } slag;
	int folk = -1; std::string navn; int x = 0, y = 0; // folk er -1 når det gjelder hele bygda
	int biom = -1; // for Land og Bok
	int fag = 0;   // person::Fag, bare for Talent og Mester
	int sted = -1; std::string funn; // steder::Slag, og det hen fant på engelsk. For Kart er funn retningen
	int hva = -1, tall = 0; // bare for Verksted og Ulver, men tall er også maten rotter og brann tok. tall er maten som ble tatt eller skaden av et bitt, og hva er smie::Hendelse::Slag eller ulv::Hendelse::Slag
	int med = -1; std::string medNavn; // den andre, når det gjelder to
	std::string tekst; // engelsk, for Varsel, Dod, Nytt, Skole, Verksted, Ulver og Trinn. Tom når bare lyden trengs
	int alvor = 0;     // for dem med tekst: 0 er en vanlig nyhet, 1 er et varsel, og 2 haster eller må ikke gå tapt
};

class Bygd
{
public:
	int B = 0, H = 0, tikk = 0;
	Flis<uint8_t> vann;
	Flis<uint8_t> biom, vad;           // Biom per rute, og 1 på vadesteder. Bare skog og ingen vadesteder i dalen og i gamle lagringer
	std::map<int, Ting> ting;
	std::vector<Folk> folk;
	std::map<int, husbygg::Hus> hus;          // hvert hus med id-en til tingen. En tomt står her bare når den er fra før husene kunne bygges ut, og blir da et hus som før
	std::set<int> stelt;                       // husene spilleren har valgt utseendet på. Endrer ingenting i reglene, men skjermen lar dem være når byens trinn ellers bestemmer hvordan hus ser ut
	std::map<int, Trinn> trinn;               // lagrene og hyttene som er oppgradert eller holder på. Står en ikke her, er den på nivå 1
	std::vector<Hendelse> hendelser;
	long long laget[VARER] = {}, brukt[VARER] = {};
	villmark::Tilstand villmark;               // varene og farene i landene langt ute, se Villmarken.cpp. Tom til noen har vært der
	steder::Verden steder; int funnet[steder::SJELDNE] = {}; // det bygda vet om sjeldne steder, og de sjeldne tingene den har funnet. De er ikke varer ennå
	Vanskelighet vanskelighet = Vanskelighet::Vanlig; // settes rett etter NyVerden, og endres ikke siden
	std::vector<livslop::Grav> graver, savnede; // savnede er drept uten at noen vet det. Ikke vis dem
	struct Gravplass { int x = 0, y = 0, b = 0, h = 0; }; std::vector<Gravplass> gravplasser; bool Gravmark(int x, int y) const; bool Grav(int x, int y, int b = 1, int h = 1) const; // gravplassene er der nye graver legges, se Gravplass.cpp. De sperrer ingenting, men ingen bygger oppå en grav (Grav)
	feide::Feider uvenner;
	// Det folk vet og husker, se Husker.cpp. Husk melder noe som har hendt, Fortell lar a si det viktigste til b, og Husker er tekst til skjermen, det sterkeste først
	minner::Minnebok minnebok; std::set<int> sultet; /* de som har sultet denne vinteren */ std::vector<std::string> Husker(const Folk& f, int hoyst) const; minner::Naer Naerheten(const Folk& f, int offer) const; void Fortell(const Folk& a, const Folk& b);
	int Husk(minner::Slag s, const minner::Hvem& av, const std::string& avNavn, const minner::Hvem& mot, const std::string& motNavn, const std::vector<minner::Vitne>& vitner, bool skjult = false); void Husk(const feide::Morgen& m); void Husk(const nabo::Nyhet& n); void Husk(const allianse::Nytt& n); void Husk(const krigsfolk::Hendelse& h); static constexpr int MINNETID = 40; /* tikk ut i døgnet */ void Minnemorgen();
	std::map<int, std::pair<int, int>> dratt; // mor og far til dem som er født her og har dratt, så slekten huskes
	familie::Folkeliste Foer() const;         // de døde og de som har dratt, til reglene om slekt
	long long dode[int(person::Dodsfall::Antall)] = {}, feider[feide::Hendelse::Antall] = {}; // vokser bare. dode teller gravene, så et skjult mord ikke røpes av statistikken
	sykdom::Valg sykvalg = sykdom::Valg::Hjemme; // om de syke hviler eller arbeider. Endres fritt
	rasjon::Rasjon porsjon;                   // endres med VelgPorsjon
	std::map<int, smie::Gruve> gruver;        // fjellet under hver gruve, etter id. Den lages når noen begynner der
	std::set<std::pair<int, int>> sprukket;   // bestillinger (redskap og hvem det er til) spilleren alt har fått vite sprakk i dag. Bare for beskjedene, så den lagres ikke
	smie::Smie verksted;                      // verktøy, våpen og bestillinger. Én for hele bygda, også når det står flere smier der
	ulv::Ulvene ulver; int fare = 100;        // ulvene rundt bygda, og hvor ofte de kommer i prosent. 0 er aldri
	int maalnr = 0;                           // hvor langt spilleren er kommet i målene. Reglene bare lagrer det

	void Start(int b, int h);                 // tomt land
	void NyDal(uint32_t fro);                 // dag 1: fire folk, bål, et lite lager
	// Størrelsen på den store verdenen er dette ene tallet: ruter til hver kant, 8192, 16384 eller 32768. Med 16384 tar det over fem minutter å dra kartet fra start til kanten.
	// Den kan økes uten annet arbeid, for ukjent land koster nesten ikke noe. Lagrede verdener beholder størrelsen de ble laget med
	static constexpr int STORB = 16384, STOR = STORB / FELTB - 1 + STORB / FELTB % 2;
	void NyVerden(uint32_t fro, int felt = 3); // dag 1 på det store kartet med biomer. Med mer enn 3 felt til hver kant er landet ukjent, og lages når noen kommer dit
	int NyTing(Slag s, int x, int y, int b = 1, int h = 1); // går over hele kartet, så bruk den bare til å sette opp en bygd
	int NyFolk(const std::string& navn, int x, int y); // en voksen
	// Delene folk lages av, fra folk.txt. Settes én gang, før en ny bygd startes eller lastes. Uten dem er alle blant de 24 faste
	static std::shared_ptr<const katalog::Katalog> Deler;
	folkelag::Hjem Hjemsted() const { return {landfro, Biom::Skog}; } // bygda selv, for fargen fra folkelag::Merke
	const nabo::By* Fodebyen(const Folk& f) const; // den andre byen personen er født i, eller nullptr
	std::string Bakgrunn(const Folk& f) const;  // engelsk, tom uten Deler
	drakt::Drakt Klaer(const Folk& f) const;    // det personen har på seg nå. Bare når Deler er satt
	void GiVarer(int id, Vare v, int n);

	// Det spilleren kan gjøre
	Jobb JobbPaa(int x, int y) const;          // hva det betyr å slippe noen her
	bool GiOppgave(int folkId, int x, int y);  // false for barn, de tar ikke jobber, og for en hytte som har folk nok
	bool GiJobb(int folkId, Jobb j);           // jobben alene: finner selv et sted i nærheten, eller den nærmeste hytta med plass
	bool GiOrdre(int folkId, behov::Ordre o, int maal = -1); // går foran jobben til den er gjort. maal er en person for Prat (-1: hvem som helst) og en rute for Gaa. false når det ikke går an nå. Ingen tar ordren tilbake
	selvstyre::Valg selvstyre = selvstyre::Vanlig(); // hvem som bestemmer hva. Spilleren kan endre det når som helst
	bool Folkene(selvstyre::Omraade o) const { return selvstyre[size_t(o)]; } // bestemmer folkene dette selv? Spør om området, aldri om nivået
	bool Selvhjulpen(const Folk& f) const { return Folkene(selvstyre::Omraade::Behov) || f.barn || Sengeliggende(f); } // spiser og legger seg uten å bli bedt. Barn og syke gjør alltid det
	struct Nod { int id = -1; behov::Ordre ordre = behov::Ordre::Ingen; bool haster = false; }; // hva som hjelper, og om det er like før det går galt
	std::vector<Nod> Trenger() const;          // de som må ha beskjed om å ta seg av et behov, det verste først. Høyst én linje for hver, og tom når folk gjør det selv
	bool HarNoeAGjore(const Folk& f) const { return f.ordre != behov::Ordre::Ingen && f.ordre != behov::Ordre::Arbeid; } // følger en ordre nå
	int GiOrdre(const std::vector<int>& folk, behov::Ordre o); // den samme ordren til flere. Gir hvor mange som kunne gjøre det
	bool VelgPorsjon(rasjon::Porsjon p);       // hvor mye alle får spise, høyst ett nytt valg om dagen. Den som får ordre om å spise, spiser uansett
	bool HoldUnna(int a, int b, bool paa);     // de to går ikke bort til hverandre, og sover ikke i samme hus når det finnes andre senger
	bool KanNaas(Slag s, int x, int y) const; // kan noen gå fra bålet og helt fram?
	Byggfeil Hindring(Slag s, int x, int y) const; // hvorfor det ikke kan bygges her
	bool KanBygge(Slag s, int x, int y) const { return Hindring(s, x, y) == Byggfeil::Ingen; }
	int Bygg(Slag s, int x, int y);            // Lager, Hus, Aaker eller en arbeidsplass
	bool Fjern(int id);                       // tomt eller åker
	// Trær og berg spilleren har merket, se Merker.cpp. De som har jobben, tar dem før de velger selv. Merket gjelder jobben, aldri én bestemt person
	std::vector<int> IFirkant(Slag s, int x0, int y0, int x1, int y1) const; // id-ene til det av dette slaget folk har sett i firkanten, begge hjørnene med
	int Marker(const std::vector<int>& hvem, bool paa); // hvor mange som ble endret. Tar bare trær og berg
	bool Markert(int id) const { return merket.count(id) != 0; }
	const std::set<int>& Markerte() const { return merket; }
	void SkrivMerker(std::ostream& o) const; bool LesMerker(std::istream& i); // delen MERKET, se Deler.cpp
	int Bonus(const Folk& f, kunnen::Slag s) const; // prosent, 0 for den som ikke har valgt fordelen
	int Fartsbonus(const Folk& f, const Ting* t) const; int Mer(const Folk& f, kunnen::Slag s, int n); bool Sparer(const Folk& f, kunnen::Slag s); // for arbeidet personen holder på med nå, og for det som blir til
	std::vector<std::string> Bonusene(const Folk& f, person::Fag fag) const; // de valgte fordelene i ett fag, på engelsk
	person::Fag Bestefag(const Folk& f) const; // det faget personen har flest fordeler i, eller Ingen
	void SkrivVaner(std::ostream& o) const; bool LesVaner(std::istream& i); // delen VANER: hvor fort hver person arbeider nå
	int Gevinst(const std::vector<int>& hvem) const; // veden eller steinen de gir til sammen

	// Mur og port, se Mur.cpp. Spilleren drar en rekke ruter, og de som bygger, tar dem én for én
	static bool ErMur(Slag s) { return s == Slag::Mur || s == Slag::Port; }
	std::vector<Byggfeil> HindringMur(const std::vector<std::pair<int, int>>& ruter) const; // svaret for hver rute, når alle settes ned sammen. Den som ville stengt ringen, får Stenger, og der kan det stå en port
	int ByggMur(const std::vector<std::pair<int, int>>& ruter); // setter ned alle som går, og sier hvor mange
	Byggfeil HindringPort(int x, int y, bool opp) const; // x, y er den vestligste ruten, eller den nordligste når muren går nord og sør (opp). Den kan stå på fri mark eller ta plassen til mur
	int ByggPort(int x, int y, bool opp);      // id-en, eller -1
	int RivMur(const std::vector<std::pair<int, int>>& ruter, bool paa = true); // mur og port på rutene skal rives, eller få stå likevel. En tomt blir borte med en gang. Sier hvor mange det gjaldt
	bool Rives(int id) const { return rives.count(id) > 0; }

	// Brygga og handelsbåten, se Brygge.cpp
	enum Side : int { NORD = 1, VEST, OST, SOR }; // siden av brygga der landet er
	static bool ErBrygge(const Ting& t) { return t.slag == Slag::Brygge || (t.slag == Slag::Tomt && t.blir == Slag::Brygge); }
	static std::pair<int, int> Bryggefot(const Ting& t); // ruten på land der den begynner. Alle som skal ut på den, går dit
	int Bryggeside(int x, int y) const;        // siden landet ville vært på, eller 0 når det ikke er plass til en brygge der
	struct Bryggested { int x = -1, y = -1, fiskere = 0; }; Bryggested Bryggeforslag() const; // der de som fisker, ønsker seg en brygge. fiskere er 0 når ingen gjør det
	bool RivBrygge(int id, bool paa = true);   // de som bygger, tar den ned, og halvparten av veden blir igjen
	handelsbaat::Baat baat;                    // den som ligger ved brygga, eller er på vei. dager er 0 når ingen er her
	int Baatpartier() const;                   // så mange partier bygda kan bytte med den nå
	bool Baathandel(int partier);
	bool LesBaat(std::istream& i);             // delen BAAT, se Deler.cpp
	int Murliv(int id, int del = 0) const;     // 0 til tall::MUR_HEL, også midt i et angrep. del er ruten i porten. -1 når det ikke er mur
	bool Portvakt(const Ting& port) const;     // en våken voksen rekker å lukke den
	bool PortStengt(const Ting& port) const;   // for fienden i et angrep. Ellers er den alltid åpen for folk herfra

	// Husene, se Husarbeid.cpp. Rom og etasje bestilles her, og de som har jobben Bygg, bærer materialer og bygger
	const husbygg::Hus& Huset(int id) const;   // bare for et ferdig hus
	husbygg::Feil HindringUt(int id, husbygg::Del d) const; // hvorfor huset ikke kan få delen nå, også om det mangler plass på bakken
	bool ByggUt(int id, husbygg::Del d);       // bestiller arbeidet. Et rom tar plassen sin med en gang
	bool StansUt(int id);                      // angrer. Materialene som er kommet, legges på bakken, og arbeidet som er gjort, er tapt
	bool Stell(int id, husbygg::Tak tak, husbygg::Dor dor, int pynt, bool speilvendt); // bare utseende, og gratis
	husbygg::Del Raad(int id) const;           // det huset trenger mest akkurat nå, eller Ingen
	int Bor(int id) const;                     // så mange som har huset som sitt hjem
	int Sengene() const;                       // alle sengene i bygda
	bool Bygges(const Ting& t) const;          // en tomt, eller en bygning der noe er i gang
	husbygg::Kost Trengs(const Ting& t) const; // alt arbeidet på en byggeplass koster. Det som er kommet, står i Kommet
	int Kommet(const Ting& t, int v) const;    // av ved eller stein til arbeidet
	int Vedreserve(const Ting& t) const;       // ved som må ligge igjen på lageret før noen henter til et hus eller en oppgradering, så ingen fryser. 0 om våren og sommeren

	// Lageret og hyttene. De virker som vanlig mens de oppgraderes, og tar ikke mer plass på bakken
	static constexpr int NIVAAER = 3;
	static const Nivaa* Tallene(Slag s, int nivaa); // nullptr når bygningen eller nivået ikke finnes
	const Trinn& Trinnet(int id) const;
	const char* Navnet(const Ting& t) const;   // «Warehouse»
	Oppfeil HindringOpp(int id) const;         // hvorfor den ikke kan oppgraderes nå
	bool Oppgrader(int id);                    // bestiller neste nivå
	bool StansOpp(int id);                     // angrer. Materialene legges tilbake, og arbeidet som er gjort, er tapt
	int Rommer(const Ting& t) const;           // av hver vare på et lager, og i alt i en hytte
	int Lagerplass() const;                    // for hver vare, i alle lagrene til sammen
	int Folkeplass(int id) const;              // så mange som kan jobbe i hytta

	// Arbeidsplassene
	static const Arbeidsplass* Plassen(Slag s); // nullptr når det ikke er en arbeidsplass
	static const Arbeidsplass* Plassen(Jobb j);
	static bool Vegger(Slag s) { return s == Slag::Hus || s == Slag::Skole || s == Slag::Kro || s == Slag::Mur || Plassen(s); } // bygninger ingen går gjennom
	static bool Rekker(Slag s, int x, int y, int a, int b); // er ruten a,b i sirkelen til en hytte på x,y?
	Skogtall Skogen(Slag s, int x, int y) const; // trærne i sirkelen, også før hytta er bygget
	std::vector<int> Arbeidere(int id) const;  // hvem som jobber i hytta
	const Folk* Laereren(int skole) const; std::vector<int> Elever(int skole) const; // elevene er de som skal dit i dag
	int Fylt(const Ting& h) const;             // varene som venter på bud. Det arbeiderne selv trenger, er ikke med
	bool VenterBud(int id) const;              // hytta er full, og arbeidet står til et bud har hentet
	int Onsker(const Ting& h, int vare) const; // så mye av varen de som arbeider der, vil ha liggende. 0 når ingen jobber der

	static person::Fag Faget(Jobb j) { return j == Jobb::Vakt ? person::Fag::Vakt : j == Jobb::Lege || j == Jobb::Laerer ? person::Fag::Ingen : person::Fag(j); }
	std::vector<int> Utsatt() const;           // lager, hauger og hytter med mat som ulvene kan nå i mørket. Vis det om kvelden
	bool Lyser(const Ting& t) const;           // bål, fakler, hus der noen sover, og tårn der noen står

	// Sår og legehytta, se Legevakt.cpp
	bool Holdersengen(const Folk& f) const; bool Sengeliggende(const Folk& f) const; /* av sår eller feber */    // for såret eller syk til å arbeide
	int Pleiebehov(const Folk& f) const;       // 0 til 100. De som trenger det mest, får seng og stell først
	std::vector<int> Leger(int hytte) const;   // de som arbeider der og er friske nok til det
	std::vector<int> Pasienter(int hytte) const; // de som ligger der, eller er på vei dit for å legge seg. Den som har det verst først
	std::string Saartekst(const Folk& f) const; // såret og hva som hjelper, eller tomt for en hel

	// Kroa, se Kro.cpp. Folk går dit selv om kvelden, for selskap og moro
	vertshus::Kroer kroer;                     // hvem som er innom i kveld, og hvordan den siste kvelden ble
	static bool PaaKroa(const Folk& f);        // sitter inne på kroa nå
	bool Kroaapen() const { return Klokke() >= behov::KVELD && !Natt(); } // for dem som kommer. De som sitter der, blir til de er ferdige
	std::vector<int> Krogjester(int id) const; // de herfra som sitter der nå
	int Kroa(int id) const;                    // alle som sitter der nå, også de reisende. 0 når den er tom eller stengt
	struct Krogjest { int by = -1; const nabo::Innbygger* hvem = nullptr; }; std::vector<Krogjest> Overnatter(int id) const; // folk fra andre byer som sover der i natt

	// Gruven og smien, se Haandverk.cpp
	bool OnskeGruve(int id, int stoff);        // smie::Stoff de skal lete mest etter, eller -1
	bool Bestill(const smie::Bestilling& b);   // spilleren vil ha noe laget, lappet, slipt eller smeltet. Går foran det smeden finner på selv
	bool Avbestill(int nr);
	bool GiRedskap(int redskap, int folkId);   // -1 legger det tilbake i smien

	// Skolen, se Skoledag.cpp
	bool VelgLaerer(int skole, int folkId);     // spilleren velger. Den som hadde jobben, blir ledig
	bool VelgDag(int barn, skole::Vil vil, Jobb j = Jobb::Ingen); // spilleren bestemmer skole, lett arbeid eller at barnet velger selv. false for de minste, og for arbeid som bare er for voksne
	int Baerer(const Folk& f) const;           // så mye kan hen bære. Barn bærer halvparten, og nesten voksne litt mindre enn de voksne
	static bool Kan(const Folk& f, Jobb j);    // om et barn i den alderen kan ha den jobben
	static bool Ung(const Folk& f) { return f.barn && skole::Ung(f.alder); }              // nesten voksen: prøver jobber
	static bool Skolebarn(const Folk& f) { return f.barn && skole::Skolealder(f.alder); } // velger mellom skole og lett arbeid
	static bool IKlassen(const Folk& f);       // er inne på skolen nå

	void Tikk();
	static void Vis(Folk& f);                  // setter evne etter ferdighetene
	static void Husker(Folk& f);               // setter ferdighetene etter evne, der evne er høyest
	bool Kveld(const Folk& f) const { return Natt() && tikk % DOGN >= (f.barn ? NATT : person::Arbeidstid(f.person).slutt); } // den som kom sent, blir igjen like lenge
	bool Natt() const { return tikk % DOGN >= NATT; }
	int Dag() const { return tikk / DOGN + 1; }
	Aarstid Tid() const { return Tid(Dag()); }
	Aarstid Tid(int dag) const { const int d = (dag - 1 - nullDag) % (4 * AARSDAGER); return d >= 4 * AARSDAGER - Vinterdager() ? Aarstid::Vinter : Aarstid(std::min(d / AARSDAGER, int(Aarstid::Host))); }
	int Vinterved(int n) const { return n * tall::VINTERVED[int(vanskelighet)] / 100; } // det som brennes på en natt der n er nok på vanlig vinter
	int Vinterfisk() const { return tall::VINTERFISK[int(vanskelighet)]; } // i hver fangst når det er vinter
	int Vinterdager() const { return tall::VINTERDAGER[int(vanskelighet)]; } // hvor mange dager vinteren varer i denne bygda
	int Aar() const { return Aar(Dag()); }
	int Aar(int dag) const { return std::max(0, dag - 1 - nullDag) / (4 * AARSDAGER) + 1; } // året en dag hørte til, for livshistorien
	reisende::Tilstand reisen;                 // reisende som venter på svar, og det bygda har lovet dem. Se Reisekobling.cpp
	std::vector<reisende::Side> Reisesider() const; bool SvarReisende(int nr, int svar); // sakene slik skjermen viser dem, og svaret fra spilleren
	vinterfare::Farene farer;                  // rotter, storm og brann denne vinteren, også før de er varslet. Se Vinterfarene.cpp
	bool Storm() const; static bool Utearbeid(Jobb j); int Farehjelp(vinterfare::Slag s) const; // hvor mange som holder rottene unna eller slukker nå
	int Brannlager() const;                  // lageret det brenner i: det med mest mat og ved. -1 uten lager
	int DagerTilVinter() const;                // 0 når det er vinter
	int MatPerDag() const;                     // det bygda spiser på en vanlig dag
	int VedPerNatt() const;                    // det som høyst brennes på en vinternatt
	int Hjem(const Folk& f) const;             // huset familien sover i, eller -1 for dem som tar en ledig seng
	int Antall(Vare v) const;                  // det som ligger på lager
	int Mat() const { return Antall(KAAL) + Antall(FISK) + Antall(BAER); }
	int Matfolk() const;                       // voksne med en jobb som gir mat på denne årstiden
	std::string Skogvarsel() const;            // engelsk, når skogen rundt bygda snart er hogd ned og det er for få skogvokterhytter. Ellers tom. Se Skogvarsel.cpp
	std::string Matvarsel() const;             // engelsk, når det er lite mat og nesten ingen skaffer mer. Ellers tom
	rasjon::Bygda Matbod() const;              // det rasjon::Raadet, Forslag og Varer trenger
	Folk* Finn(int id);
	bool Farlig(const Folk& f) const { return feide::Farlig(landfro, f.id); } /* aldri til skjermen */ std::string Feber(const Folk& f) const; // hvor syk hen er og hva som hjelper, eller tomt for en frisk
	std::vector<person::Grunn> Grunner(const Folk& f) const; // hvorfor humøret er som det er, det viktigste først
	int Humor(const Folk& f) const { return person::Humor(Grunner(f)); } // 0 til 100
	bool Familie(const Folk& a, const Folk& b) const; // foreldre og barn
	static familie::Legning Legningen(const Folk& f) { return familie::Legningen(f.utseende.fro ? f.utseende.fro : uint32_t(f.id)); }
	static bool Passer(const Folk& a, const Folk& b) { return familie::Passer(a.kvinne, Legningen(a), b.kvinne, Legningen(b)); } // om begge kan bli glade i den andre
	bool KanBliPar(int a, int b) const { return familie::KanBliPar(Liste(), a, b, Foer()); } // to voksne som ikke er i slekt, og som ikke har noen
	int Klokke() const { return tikk % DOGN * 100 / NATT; } // 0 ved soloppgang, 100 ved solnedgang
	bool PaaStranden(int x, int y) const;      // om ruten er på en strand, som skal være åpen, se Strandbredde i Kart.h
	bool KanPlante(int rute) const;            // om et tre kan vokse her
	villfare::Geysir VedGeysir(int x, int y) const; // om en geysir er nær nok til å brenne den som står der
	bool Toert(int x, int y) const; bool Stormer(int x, int y, int dag) const; bool KjentOrken(villmark::Felt f) const; // ikke noe å drikke der, sandstorm der den dagen, og om noen har sett ørken i feltet
	bool Fiskevann(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && vann[size_t(y) * B + x] && Harfisk(BiomPaa(x, y)); }
	const std::shared_ptr<const Kart>& Startkart() const { return startkart; } // landet rundt start, som resten er laget av
	Kart::Punkt Starthjorne() const { return {(ramme / 2 - 1) * FELTB, (rammeH / 2 - 1) * FELTH}; } // ruten der startkartet har hjørnet sitt
	bool Vokser() const { return ramme > 0; }  // om det er mer land å utforske. I dalen, på det faste kartet og i eldre lagringer er alt kjent
	bool Kjent(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && kjent[size_t(y) * B + x]; } // om noen har sett ruten. Tegn og klikk bare på det som er kjent
	bool Synlig(int x, int y) const;           // om noen av våre folk eller bygninger ser ruten akkurat nå, se Syn.cpp. Alltid sant der alt er kjent fra starten
	long long Sett() const { return (ramme ? (long long)(ramme) * FELTB * rammeH * FELTH : (long long)(B) * H) - ukjente; } // så mange ruter noen har sett
	uint32_t Biomer() const { return settBiom; }                     // én bit for hvert biom noen har sett. 0 når landet ikke vokser
	bool Fri(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && !sperret[y * B + x]; }
	const Ting* Paa(int x, int y) const;
	// Går gjennom det som er endret siden sist. sett er hvor langt man har lest, -1 første gang. Gir false når noe er mistet, og da må man se på alt på nytt
	template <class F> bool Endret(long long& sett, F gjor) const { const long long fra = sett; sett = endretNr + (long long)(endret.size()); if (fra < endretNr || fra > sett) return false; for (size_t i = size_t(fra - endretNr); i < endret.size(); ++i) gjor(endret[i]); return true; }
	const std::vector<int>& Alle(Slag s) const { return etter[int(s)]; } // id-ene til alt av et slag, uten å gå over hele kartet. Tom for trær og berg, for dem er det for mange av
	// Oppslag til skjermen, så den ikke trenger å vite hvordan rutene er lagret. Usant utenfor kartet
	bool Vann(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && vann[size_t(y) * B + x]; }
	bool Vad(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && vad[size_t(y) * B + x]; }
	Biom BiomPaa(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H ? Biom(biom[size_t(y) * B + x]) : Biom::Skog; }
	// Andre byer, se Naboskap.cpp. Skjermen leser dette, og sender klikkene i byskjerm gjennom Gjennomfor
	nabo::Verden utland; byskjerm::Dagbok dagbok; std::vector<byskjerm::Linje> bynytt; // bynytt er det som er nytt siden skjermen tømte listen. Lagres ikke
	innflytter::Tilstand innflyttere;             // de som har flyttet hit fra en by, og hvorfor. Se Innflytter.h og Flytting.cpp
	struct Ferd { int flokk = 0; std::vector<Folk> folk; }; std::vector<Ferd> ferder; // de herfra som er ute og reiser. De er ikke med i folk så lenge
	avskjed::Tilstand avskjeder; // de som drar i krig, og de som tok farvel med dem. Til avskjeden er over, er de fortsatt i folk, og ferden er tom. Se Avskjed.cpp
	// Angrep på bygda, se Slagene.cpp. flokk er 0 i fred. x, y er hjørnet av utsnittet, regnet fra HjorneX og HjorneY
	struct Stridsplass { int flokk = 0, x = 0, y = 0; herjing::Slag slag; } strid, uteslag /* bygda angriper en by, se Krigstog.cpp. Der er det våre som er angripere */; hevn::Hevner hevner; krigsfolk::Krigsfolk krigsfolk; nabo::Folkeflokk fanger; // fanger er de samme som i krigsfolk, i samme rekkefølge de kom
	struct Branntomt { int x = 0, y = 0, b = 0, h = 0, dag = 0; }; std::vector<Branntomt> branntomter; // der et hus brant ned, regnet som strid. Bare å se på, og borte når noen bygger der eller det gror igjen
	allianse::Allianser allianser;             // se Forbund.cpp
	// Å si opp en allianse, se Oppsigelse.cpp
	static constexpr int OPPSIGELSE = 1; oppsigelse::Bok oppsigelser; avgjorelse::Utfall OmOppsigelse(int by) const; bool KanSiOpp(int by) const; bool SiOpp(int by); saker::Bonn Oppsigelsessak() const; void Oppsigelsesmorgen();
	// Byer som betaler skatt til oss, se Skatt.cpp. trinn under 0 lar dem slippe fri. Den som vil ta mer, trenger flertallet
	skatt::Bok skattbok; bool KanKreve(int by, int trinn) const; bool Krevskatt(int by, int trinn); byskjerm::Skatteside Skattesiden(int by) const;
	// Bygda går til krig mot en by, se Krigstog.cpp. uteslag er slaget mens det pågår
	krigstog::Bok krigsbok; bool VilAngripe(int by, krigstog::Maal maal) const; std::vector<int> Krigsfolket(int by, krigstog::Maal maal) const; krigstog::Hinder Krigshinder(int by, krigstog::Maal maal) const; bool GaaTilKrig(int by, krigstog::Maal maal); void TenkPaaKrig(int by); byskjerm::Krigsside Krigssiden(int by, int maal) const;
	bistand::Bok bistandsbok; bool KanHjelpe(const Folk& f) const; std::vector<int> Hjelperne(int by) const; std::vector<int> Frivillige(avgjorelse::Utfall u, int mest) const; byskjerm::Hjelpside Hjelpen(int by) const; saker::Bonn Bistandssak() const, Krigssak() const; // allierte som ber oss om hjelp, se Bistand.cpp
	byhandel::Byhandel byhandel; byskjerm::Handelsside Handelssiden(int by, const byhandel::Vilkaar& v, bool stemmer) const; // fast handel med andre byer, se Fasthandel.cpp
	avgjorelse::Utfall Stemmer(int by) const { return Stemmer(avgjorelse::Slag::Allianse, by); } avgjorelse::Utfall Stemmer(avgjorelse::Slag sak, int by, bool maten = true /* om det gjelder maten i lageret */, int maal = 0 /* krigstog::Maal, når det er Angrep */) const; byskjerm::Paktside Pakten(int by) const; std::vector<byskjerm::Byvenn> Byvenner(int by) const; // hva de voksne mener om en allianse med byen, og alt siden på skjermen viser
	kunnenkobling::Tilstand fordeler;            // fordelene hver person har valgt i fagene sine, se Bonus.cpp
	sti::Kart stier; // hvor folk går, regnet fra HjorneX og HjorneY, se Sti.h
	bool Sporbart(int x, int y) const { return Fri(x, y) && (!oppslag[size_t(y) * B + x] || ting.at(oppslag[size_t(y) * B + x]).slag != Slag::Aaker) && !(harVei && dekke[size_t(y) * B + x]); } // folk setter ikke spor på åker, vei eller bru
	// Steinveier og bruer, se Veiarbeid.cpp. Prisene står i Veinett.h
	veinett::Nett veier;                       // det som er lagt og bestilt, regnet fra HjorneX og HjorneY. Endres bare med funksjonene under
	Byggfeil HindringVei(int x, int y) const;  // hvorfor det ikke kan legges stein på ruten
	int LeggVei(const std::vector<std::pair<int, int>>& ruter, veinett::Slag slag = veinett::Slag::Vei); // bestiller det som går. Gir antallet
	Byggfeil HindringBru(int x0, int y0, int x1, int y1) const; // rett fra en rute på land til en annen, med bare vann mellom
	bool LeggBru(int x0, int y0, int x1, int y1);
	int AngreVei(int x, int y);                // bare det som ikke er lagt. For ei bru resten av den
	const veinett::Slag* Veien(int x, int y) const; // nullptr der det ikke er lagt noe
	bool Veifast(int x, int y) const { const veinett::Slag* s = harVei ? Veien(x, y) : nullptr; return s && *s != veinett::Slag::Grus; } // stein og bru. En grusvei viker for det som bygges, som en sti
	veivekst::Tilstand veivekst; std::vector<std::pair<int, int>> Veiutvei(const veivekst::Trinn& t) const; int Steinrest() const; void Veimorgen(); // folk oppgraderer selv, se Veivekst.cpp
	std::vector<std::pair<int, int>> Veiforslag() const; // der folk går mest og ønsker seg en vei, i den rekkefølgen man går
	struct Brusted { int x0 = -1, y0 = -1, x1 = -1, y1 = -1, spart = 0; }; Brusted Bruforslag() const; // der ei bru korter mest. spart er 0 når ingen trengs
	int UteslagX() const { return uteslag.x + HjorneX(); } int UteslagY() const { return uteslag.y + HjorneY(); } const Folk* Paatog(int id) const; int StridX() const; int StridY() const;    // ruten der 0, 0 i slaget er
	int ISlaget(int vare) const;               // det noen bærer på eller har mistet mens slaget varer
	bool GiOrdre(herjing::Ordre o);            // folk gjør det hvis de tør
	aand::Aand aand; aand::Svar SendTegn(aand::Tegn t, innflytelse::Sak s, int hvem = aand::ALLE); // byens ånd: innflytelsen og tegnene, se Aand.h. SendTegn trekker prisen med en gang, uansett hva folk mener
	bytrinn::Tilstand bytrinnet; bytrinn::By TilTrinn() const; // om byen er en leir, landsby, by eller storby, og det reglene teller. Se Bytrinn.h og Samfunn.cpp. Trinnet åpner ingenting ennå
	std::map<int, eie::Hus> eiere; void SkrivEie(std::ostream& o) const; bool LesEie(std::istream& i); // hvem som eier hvert bolighus, etter id-en til huset. Et hus som ikke står her, er felles. Se Eie.h og Samfunn.cpp
	std::map<int, mening::Tilstand> meninger; mening::Oversikt Bymening() const; void SkrivMening(std::ostream& o) const; bool LesMening(std::istream& i); // hva hver voksen synes om byen, og hvorfor. Styrer ingenting ennå. Se Mening.h og Samfunn.cpp
	marked::Tilstand marked; void SkrivMarked(std::ostream& o) const; bool LesMarked(std::istream& i); bool Markedsdag() const { return Markedsnr() >= 0; } int Markedsnr() const; /* løpenummeret for markedet i dag, eller -1 */ // småting husstandene har laget selv, og byttene på siste markedsdag. Se Marked.h og Samfunn.cpp
	styre::Tilstand styret; std::vector<styre::Borger> Borgerne() const; styre::Byen Styrebyen() const; // hvem som styrer, og det reglene får vite om byen. Se Styre.h og Styringen.cpp
	struct Utsalg { int hus = 0, hvem = -1, x = 0, y = 0; marked::Kram en = marked::Kram::Krukke, to = marked::Kram::Krukke; }; std::vector<Utsalg> Boder() const; std::vector<marked::Bod> Husstander() const; std::vector<Utsalg> Selgere() const; // bodene som står ute nå, én for hver husstand som har laget noe (Selgere, uten plass på kartet), og ingen når det bare er én. x, y er midt på bordet, som er tre ruter bredt. Den som selger, står i ruten over, og de andre i rutene under. Bodene stenger ikke for noen
	tvist::Tilstand tvister;                    // de som krangler om arven eller et bytte på markedet. De ordner opp selv, se Tvist.h
	samling::Tilstand samlinger; const samling::Samling* Samlingen(const Folk& f) const; bool Haster(const Folk& f) const; // hvem som samler seg i dag, og hvorfor. Samlingen gir den f står på akkurat nå, ellers nullptr. Se Samling.h og Samfunn.cpp
	kallenavn::Tilstand rykte; kallenavn::Dagen Ryktet() const; // hva byen er mest kjent som blant de andre byene, og tallene det bygger på. Se Kallenavn.h og Samfunn.cpp
	tegn::Tegnbok tegnbok; struct Tolket { aand::Svar svar; std::vector<tegn::Tolkning> tanker; }; Tolket SendTegn(tegn::Motiv m, const avgjorelse::Spm& s, int hvem = aand::ALLE); // sender og lar alle som så det, tolke det. Se Tolkning.cpp
	std::vector<tegn::Sjanse> Tankene(tegn::Motiv m, const avgjorelse::Spm& s, int id) const; // det en kan komme til å tenke, uten å sende noe
	avgjorelse::Spm Om(avgjorelse::Slag sak, int by) const; avgjorelse::Spm OmAllianse(int by) const { return Om(avgjorelse::Slag::Allianse, by); }
	std::vector<avgjorelse::Spm> Tegnsaker() const; static innflytelse::Sak Saken(avgjorelse::Slag s); int Tegnraad(avgjorelse::Slag sak, int by, int id) const; // sakene et tegn kan gjelde nå, den som haster mest først, og det tegnene sier én person: under 0 er nei
	Tellere teller;                            // det statistikken ikke kan se selv
	nabo::Bygda Vi() const;                    // det byene vet om bygda
	ferdsel::Punkt Underveis(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn, double bak = 0) const; // hvor en flokk på vei er, utenom vannet, se Ferdsel.h
	ferdsel::Punkt Utenom(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn, double bak = 0) const; ferdsel::Grunn Grunnen(int x, int y) const; // det samme for skjermen, også utenom trær, stein og hus. Reglene skal ikke bruke den
	int HjorneX() const; int HjorneY() const;  // ruten der 0, 0 i utland er
	int Romfor(nabo::Gods g) const;            // ledig plass i lagrene til det Motta får av dette slaget
	std::vector<int> Reisende() const;         // id-ene til alle som er ute og reiser
	const Folk* Borte(int id) const;           // den som er ute og reiser. nullptr når personen er hjemme eller ikke finnes
	std::vector<Folk*> AlleFolk();             // de hjemme og de som er ute og reiser
	bool Tomtegrunn(int x, int y) const;       // om en by kan bygge der: tørt land, også når det står trær
	void Gjennomfor(const byskjerm::Svar& s);  // folk og varer etter et klikk i byskjerm, som alt er ført i utland
	int Ute() const;                           // så mange herfra er på reise
	std::string Lagre() const;
	bool Last(const std::string& s);

	static int Rom() { return tall::ROM; } // av hver vare på et nytt lager. Bruk Rommer og Lagerplass, for lageret kan være oppgradert. Hver for seg, så ved og stein aldri kan stenge maten ute
	static int Senger() { return tall::SENGER; } // i et hus fra før husene kunne bygges ut. Bruk Sengene() for hele bygda
	static void Storrelse(Slag s, int& b, int& h);
	static void Pris(Slag s, int& ved, int& stein);
	static int Arbeid(Slag s);                 // arbeidet en ny tomt trenger
	static int Moden() { return tall::MODEN; } // for kål
	static int Moden(const Ting& jorde) { return avling::SLAG[jorde.avling].vekst; }
	bool Rekker(int slag) const;               // om det kan sås nå og blir modent før vinteren
	int Saavalg(const Ting& jorde) const;      // det som blir sådd der nå
	std::vector<int> Jordet(int id) const;     // rutene som henger sammen med denne
	int Velgavling(int id, int slag);          // for hele jordet. -1: folk velger. Det som alt vokser, får vokse ferdig. Gir antall ruter
	bool HarAvlinger() const; void SkrivAvlinger(std::ostream& o) const; bool LesAvlinger(std::istream& i); // delen AVLING
	static constexpr int STUBB = 1, VISNET = 2; // mengde på et jorde der ingenting er sådd: det ble høstet, eller frosten tok det. 0 er nypløyd
	static const char* Tekst(Fritid t); static const char* Tekst(Grunn g);          // hvorfor noen ikke kommer videre
	static const char* Tekst(Jobb j);
	static const char* Tekst(Byggfeil b);
	static const char* Tekst(Oppfeil f);
	std::string Gjoremaal(const Folk& f) const; // hva noen gjør akkurat nå

	long long byggved = 0;                      // ved som er bygget inn i noe siden bygda ble startet eller lastet. Bare for statistikken, og lagres ikke

	friend struct Juks; // utviklerverktøyet, se Juks.h
	friend struct Deler; // de navngitte delene i lagringen, se Deler.h
public:
	inline static bool gaaRett = true; // av bare i prøvene, som ser at letingen rett mot målet gir samme svar som letingen i alle retninger
	inline static bool huskLedig = true; // det samme for fulltved
private:
	Flis<uint8_t> sperret; Flis<int> oppslag; int nesteId = 1; uint32_t rng = 1;
	Flis<uint8_t> dekket;               // hvor mange ting som ligger på ruten
	// Leten etter vei, se Vei.cpp. Den går bare så langt ut som den som spør, trenger
	mutable Flis<int> avst; mutable std::vector<int> rort, siste; int vandretFra = -1; // avst gjelder fra denne ruten, eller er foreldet når den er -1. rort er rutene som har en avstand
	mutable std::vector<int> koe[8]; mutable int iKoe = 0, ferdig = -1; // rutene som er igjen, etter avstand, og hvor langt ut avstandene er endelige
	mutable Flis<int> omr; mutable std::vector<int> omrFar; mutable bool omrFeil = true; // hvilket område hver rute hører til
	std::set<int> merket; bool MerketTil(const Folk& f, Jobb j) const; // det spilleren har merket, og om noe av det er ledig for f
	std::vector<int> etter[int(Slag::Antall)]; // id-ene til tingene av hvert slag, stigende. Trær og berg er ikke med
	std::vector<Endring> endret; long long endretNr = 0; void Logg(const Ting& t, int fra, int til); // det siste som er endret, og nummeret på det første av dem. Lagres ikke
	void Merk(const Ting& t); void Glem(int id); std::vector<int> Varesteder() const; // lager og hauger
	Flis<uint8_t> dekke; bool harVei = false; void Veikart(); // 1 der det er lagt vei eller bru, og 2 for grus. Tom når bygda ikke har noen, så den koster ingenting
	// Hundredels tikk et skritt går fortere. En halv tikk gis som en hel hvert andre skritt, talt etter hvor langt det er igjen, så det blir nøyaktig
	int Veispart(int fra, int til, int igjen) const { if (!harVei || !dekke[size_t(fra)] || !dekke[size_t(til)]) return 0; const int s = veinett::Koster(dekke[size_t(fra)] > 1 || dekke[size_t(til)] > 1 ? veinett::Slag::Grus : veinett::Slag::Vei).spart; return ((igjen + 1) * s / 100 - igjen * s / 100) * 100; }
	int Skrittpris(int fra, int til, bool skraa) const { return (skraa ? veinett::SKRAA : veinett::RETT) - (harVei && dekke[size_t(fra)] && dekke[size_t(til)] ? veinett::SPARER : 0); } // lik begge veier
	int Minst(int u, int v) const { return (veinett::RETT - (harVei ? veinett::SPARER : 0)) * std::max(u, v) + (veinett::SKRAA - veinett::RETT) * std::min(u, v); } // det det minst koster å gå så langt bort og ned
	int Veirute(veinett::Rute r) const; veinett::Rute Veisted(int r) const; bool Veigrunn(int x, int y) const; bool FraBaalet(int r) const; static bool Legger(const Folk& f); bool VelgVei(Folk& f); void Veiarbeid(Folk& f, int fart); void Lagt(int r); void SkrivVeier(std::ostream& o) const; bool LesVeier(std::istream& i);
	int Omraade(int r) const; void Aapnet(int r); void Stengt(const Ting& t);
	// Leten til noe langt borte går rett mot målet i stedet for ut i alle retninger. fraRot er avstandene fra bålet, og sier hvor langt det minst er igjen. De endrer bare farten, aldri svaret, og lagres ikke
	mutable Flis<int> fraRot, langs, langsFra; mutable std::vector<int> langsRort, langsKoe[16], nyAapne, kanter; mutable std::unordered_map<int, int> fjern; mutable int rotVed = -1, iFjern = 0; // iFjern: hvor mange slike søk som er gjort for vandretFra. langs: avstandene i det siste slike søket. fjern: svarene som gjelder for vandretFra. kanter: ruter med noe ukjent like ved
	bool Rot() const; bool Rotfeste() const; void FraRot(std::vector<std::pair<int, int>>& ko) const; bool Langt(int x0, int y0, int x1, int y1) const; void Fjern(const std::vector<int>& maal, bool alle) const; int Til(int r) const;
	int Innover(std::vector<std::pair<int, int>> fra, int& verdi) const;
	int fulltved[int(Jobb::Fiske) + 1] = {-1, -1, -1, -1}; // det siste noen så som det gikk an å hogge, hakke eller fiske, men som det ikke var rom til. Treet, berget eller ruten. Lagres ikke, og endrer bare farten
	bool FortsattLedig(const Folk& f, Jobb j, bool bare) const;
	template <class M, class F> void Langs(int maks, int& stopp, M igjen, F ferdige) const;
	void Utover() const; int Avstand(int r) const; bool KanNaa(int r) const; bool KanNaa(const Ting& t) const;
	// Landet som vokser, se Land.cpp
	int ramme = 0; uint32_t landfro = 0, settBiom = 0; // felt til hver kant (0: vokser ikke), frøet, og én bit for hvert biom noen har sett
	Flis<uint8_t> kjent; std::vector<uint8_t> laget_; std::vector<int> felt_; std::shared_ptr<const Kart> startkart; mutable ferdsel::Veier flokkveier; mutable ferdsel::Smaaveier smaaveier; const ferdsel::Vei& Flokkvei(const nabo::Flokk& f, const nabo::Bygda& vi) const; // 1 for hver rute som er sett, og for hvert felt som er laget
	int rammeH = 0;                            // felt fra nord til sør. ramme er fra vest til øst
	void Ramme(int felt);                      // setter størrelsen på et land som vokser
	template <class F> void HverRute(F f) const // hver rute det finnes land på. felt_ er numrene til feltene som er laget
	{
		if (!ramme) { if (!Flis<int>::Skift(size_t(B) * H)) for (int r = 0; r < B * H; ++r) f(r); return; }
		for (const int k : felt_) for (int y = 0; y < FELTH; ++y) { const int r = (k / ramme * FELTH + y) * B + k % ramme * FELTB; for (int x = 0; x < FELTB; ++x) f(r + x); }
	}
	// Villmarken.cpp
	villmark::Felt Villfelt(int x, int y) const; int Vannet(const Folk& f); int Villrute(villmark::Felt v, const villvarer::Sted& s) const; int Villmat() const; int Villfart(const Folk& f) const; bool Uvoren(const Folk& f) const; bool Hjemme(const Folk& f) const; bool Bitt(const Folk& f) const;
	void Villmarken(); bool Villmorgen(bool dod); void Villbort(int id); bool VelgVann(Folk& f); bool VelgVilt(Folk& f, int tid, int mat); void PlukkVilt(Folk& f, int r); bool VelgVillmat(Folk& f, int langt); bool SpisVilt(Folk& f);
	int ukjente = 0, lette = -1;               // ruter ingen har sett, og tikket da noen sist lette etter nytt land
	static bool Hindrer(Slag s) { return s == Slag::Tre || s == Slag::Berg || s == Slag::Baal || s == Slag::Plante || s == Slag::Sted || Vegger(s); }
	void NyttLand(uint32_t fro, int felt); void LagLand(int fx, int fy); bool Voks(); void GjorKlart(); Felt Feltet(int fx, int fy); std::map<std::pair<int, int>, Felt> klare; std::shared_ptr<const Kart> klareFor; void Avdekk(int x, int y, int langt, const Folk* f); void Se(Folk& f);
	bool VedKanten(int x, int y) const; bool VelgUtforsk(Folk& f); bool VelgSted(Folk& f, int tid, int mat); void VelgRykte(Folk& f); void Stedene(bool travelt); void SeSteder(Folk& f); bool SettSted(int nr); void Undersok(Folk& f, int nr); bool VelgMat(Folk& f, int langt = 1 << 29); bool FaarMat(const Folk& f) const; void Matvakt();
	// Det som synes nå, i grove ruter. Regnes ut når noen spør, og høyst én gang for hvert tikk. Lagres ikke
	static constexpr int SYNRUTE = 4; mutable Flis<uint8_t> syn; mutable std::vector<int> synlige; mutable long long synNaar[3] = {-1, -1, -1}; void Speid() const;
	// Andre byer, se Naboskap.cpp
	void NyeNaboer(); void Utland(); void SeByer(); void RyddByer(); void Byvegger(); std::vector<int> byvegg; size_t veggfelt = size_t(-1); /* rutene under husene i byene, og hvor mange felt som var laget da de ble regnet ut */ int Byen(int x, int y, int b, int h, int fra = 0) const; void Byramme(int by, int& x0, int& y0, int& x1, int& y1) const; byplan::Plan Planen(int by) const; void Fortell(const nabo::Nyhet& n);
	void TaVare(int v, int n, bool solgt = true); void Betal(const int gods[nabo::GODS]); void Motta(const int gods[nabo::GODS]); void Usolgt(const int gods[nabo::GODS]); void SendUt(int flokk, int antall, const std::vector<int>& helst = {}); std::vector<int> KomHjem(int flokk, int antall); bool HarFremmede() const; void SkrivFremmede(std::ostream& o) const; bool LesFremmede(std::istream& i); void Flyktninger(nabo::Folkeflokk hvem, bool alltid = false); 
	// Avskjed.cpp
	void Pakk(int id, Ferd& ferd); void Avskjedsmorgen(const std::vector<int>& hjemme, const std::vector<int>& farvel); void Avskjedstikk(); void FoelgetGaar(); void Avskjedsnytt(const samling::Samling& s); void TokFarvel(int id); bool TarFarvel(int flokk) const; bool LesAvskjed(std::istream& i); double Gaatt(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn) const;
	// Slagene.cpp
	bool IStriden(int x, int y) const; std::vector<hevn::En> Krigerne(); std::string Navnet(const nabo::Innbygger& q) const; void Fortell(const std::vector<hevn::Hendelse>& l); void Fortell(std::vector<krigsfolk::Hendelse> l); void Forsont(int by, std::vector<krigsfolk::Hendelse>& l);
	void Fortell(oppsigelse::Nytt n, int by);
	void Betalerskatt(int by, int falt); void Skattemorgen(const std::vector<nabo::Nyhet>& nytt); void Slippfri(int by, skatt::Nytt n); void Fortell(skatt::Nytt n, int by);
	void Krigsmorgen(); void Uteslagstart(); void Uteslagtikk(); void Uteslagslutt(); void FraKrigstog(const std::vector<int>& hvem, int flokk); void Krigsforslag(); void Fortell(krigstog::Nytt n, int by, krigstog::Maal maal, const std::vector<std::string>& navn); bool HarKrigstog() const; void SkrivKrigstog(std::ostream& o) const; bool LesKrigstog(std::istream& i); void Slagstart(const std::set<int>& varslet); void TilStrid(); void FraStrid(); void Strid(); void Slagslutt(); void HjelpereInn(const std::function<int(int, int)>& plass, int x, int y); void HjelpereUt(const herjing::Utfall& u); /* se Hjelpere.cpp */ void Nedbrent(int id); void SkrivKrig(std::ostream& o) const; bool LesKrig(std::istream& i); void SkrivHaandverk(std::ostream& o) const; bool LesHaandverk(std::istream& i); void SkrivUlver(std::ostream& o) const; bool LesUlver(std::istream& i); void SkrivLege(std::ostream& o) const; bool LesLege(std::istream& i);
	void Fortell(const byhandel::Nytt& n); void Fastbytte(const std::vector<byhandel::Nytt>& l); void Handelsfrist(); void Handelsmorgen(); // Fasthandel.cpp
	void Fortell(const bistand::Nytt& n); void Bistandsmorgen(); void FraBistand(const std::vector<int>& hvem, int flokk, int doede); // Bistand.cpp
	// Forbund.cpp
	void Moter(int by, const nabo::Folkeflokk& gjester, const std::set<int>& reist); void Fortell(const allianse::Nytt& n); void Alliansemorgen(const std::vector<nabo::Nyhet>& nytt, const std::map<int, nabo::Aerend>& reiser, const std::map<int, std::set<int>>& reist); void SkrivAllianser(std::ostream& o) const; bool LesAllianser(std::istream& i);
	int nullDag = 0;                           // dager før den første våren. Gamle lagringer begynner året når de lastes
	int sistKom = -tall::NY_DAGER;             // dagen den siste nye kom
	reisende::Bygda Reisebygda(int fag) const; void Reiseutfall(const reisende::Utfall& u); void Reisemorgen(); void Laanetikk(); void Faa(int v, int n);
	void NyMorgen(); void Faremorgen(); void Faretikk(); void Trinnmorgen(); void Eiemorgen(); void Meningsmorgen(); void Styremorgen(); avgjorelse::Utfall Avgjort(avgjorelse::Utfall u) const; const char* SierNei() const; void Markedsmorgen(); void Samlingsmorgen(); std::vector<tvist::En> Tvistfolk(); void Tvistnytt(const std::vector<tvist::Hendelse>& nytt); bool LesTvist(std::istream& i); void Ryktemorgen(); bool VelgSamling(Folk& f); void Arves(const Folk& f, const std::vector<int>& med, bool dod); void NyAarstid(); void Kulde(); void Varm();
	struct Natta { Folk::Doegn d; std::vector<int> naer; int hus = -1; }; using Doegnet = std::map<int, Natta>; Doegnet Natten() const; void Tvistmorgen(const Doegnet& natt); bool LivOgDod(const Doegnet& natt); bool Feberen(bool doede, const Doegnet& natt); void Reisefeber(); sykdom::Dogn Sykdogn(const Folk& f) const; void Aandsmorgen(const Doegnet& natt); void Uvennskap(bool doede, const Doegnet& natt); std::vector<feide::En> Uvennene(const Doegnet& natt); void EtterFeide(const feide::Morgen& m); void Verger(); void Vaarfolk(); void SeHverandre(); livslop::Grav Bort(int id, person::Dodsfall av); void Gravlegg(livslop::Grav g); // Livsgang.cpp
	void Spar(const Folk& f, Ting& t); void NyeFordeler(); // se Bonus.cpp
	void Si(Hendelse::Slag s, const std::string& tekst, const Folk* f, int alvor = 0); void SkrivLiv(std::ostream& o) const; bool LesLiv(std::istream& i, bool slekt); void SkrivDode(std::ostream& o) const; bool LesDode(std::istream& i); void SkrivDrap(std::ostream& o) const; bool LesDrap(std::istream& i, int versjon); void SkrivFeber(std::ostream& o) const; bool LesFeber(std::istream& i, int versjon);
	Gravplass NyGravplass(bool synlig) const; bool Gravrute(int x, int y, bool synlig) const; bool Gravsted(int& x, int& y); void SkrivGravplass(std::ostream& o) const; bool LesGravplass(std::istream& i); // Gravplass.cpp
	void HuskSlag(const herjing::Slag& s, int by, const std::vector<hevn::Tap>& tap); void HuskTap(int by, const std::string& navn, const std::vector<minner::Vitne>& der, const std::vector<hevn::Tap>& tap); void SkrivMinner(std::ostream& o) const; bool LesMinner(std::istream& i); // Husker.cpp
	void Oppvekst(); void Naboer(); bool Fodsel(int senger, int& venter); void Dra(int id); void Verktoyarv(const Folk& borte);
	void Kjenner(Folk& a, Folk& b, int n, bool prat); familie::Folkeliste Liste() const; uint32_t Kast() { return uint32_t(Slump(1 << 24)); }
	const std::map<int, int>& Hjemmene() const; mutable std::vector<int> hjemNokkel, hjemNy; mutable std::map<int, int> hjemSvar; // svaret gjelder til noen i en familie eller et hus er endret
	std::map<int, int> FinnHjemmene() const;       // huset til hver person som har en familie
	int NyttMenneske(const folkelag::Menneske& m, int x, int y); void Startfolk(int cx, int cy); void Arv(Folk& k, uint32_t slump, bool navn); void Kjennetegn(); int Innflytter(int x, int y); bool FlytterHit();
	folkelag::Navneliste Navnene() const, Opptattenavn() const; // Opptattenavn er for nye folk, og tar også med dem som er døde
	void Meld(Hendelse::Slag s, const Folk* f = nullptr);
	int Slump(int n);
	void Oppdater();                           // hele kartet på nytt
	int Nyttfra() const;                       // hvor mange felt ute et nytt biom tidligst kan ligge i en bygd fra før det fantes
	void SettLandfra(const std::array<int, ALLE_BIOMER>& felt); void SkrivBiom(std::ostream& o, int b) const; bool LesBiom(std::istream& i, int b); void SkrivNyland(std::ostream& o) const; bool LesNyland(std::istream& i);
	void Luft();                               // rydder tett skog og stein i gamle lagringer, se ForNaer i Kart.h
	void Bredd();                              // og trær i vannkanten, se VedVann i Kart.h
	void Samle();                              // og berg som ligger strødd, blir til noen få i hver knaus
	bool TreVedVann(int x, int y) const;       // om et tre her ville stått for nær vannet
	int SettInn(Ting t); void TaBort(int id); void Byttet(const Ting& t, Slag fra); void Sporvekk(const Ting& t); // én ting: ny, borte, eller med nytt slag
	void Vandre(const Folk& f);                // begynner å lete fra f
	Flis<uint8_t> Herfra(const Flis<uint8_t>& vegg, int start, const std::vector<int>& maal) const; // hvilke av maal som kan nås til fots
	bool VedVei(const std::vector<int>& start, int r) const; template <class F> int Naermest(int x, int y, F god) const; // nærmeste rute som er god, i luftlinje
	std::vector<int> VedBaalet(const Flis<uint8_t>& vegg) const;
	// Mur.cpp
	std::set<int> rives;                       // mur, port og brygger som skal rives
	bool Murarbeid(const Ting& t) const { return (ErMur(t.slag) || t.slag == Slag::Brygge) && !strid.flokk && ((ErMur(t.slag) && t.mengde > 0) || rives.count(t.id)); } // noe å lappe eller rive. En brygge kan bare rives
	Byggfeil Murplass(int x, int y, bool overMur) const; void ArbeidMur(Folk& f, Ting& t, int fart); int Byggverk() const; int NesteMur(const Folk& f, int x, int y) const;
	void MurIStrid(int x0, int y0); bool MurStemmer() const; void MurEtterStrid(const herjing::Slag& s, int x0, int y0); bool Stor(const Flis<uint8_t>& vegg, int r) const; bool StengerAlle(const std::vector<Ting>& nye, bool vegg) const;
	Byggfeil Hindret(Slag s, int x, int y, int b, int h) const; bool Stenger(Slag s, int x, int y, int b, int h) const; bool Ferdig(Folk& f, const Ting& t); bool Ut(Folk& f); int NaermesteUte(int x, int y, bool utenTing = false) const;
	int Naa(const Ting& t) const;              // beste rute å stå på ved t, eller -1
	int Foran(const Folk& f, const Ting& t, int r) const; // som Naa, men helst der man ses
	bool Bane(Folk& f, int rute);
	bool Unngaas(const Folk& f, int id) const;
	bool Tatt(int id, const Folk& f) const;
	int Ledig(const Ting& lager, int vare, const Folk& f) const;
	int Plass(const Folk& f, int vare) const;  // plass til varen i lagre f kan nå, etter det andre allerede har planlagt
	int Mangler(const Ting& tomt, int vare, const Folk& f) const;
	int IHytta(const Ting& h, const Folk& f) const; // plass igjen i hytta, etter det arbeiderne der har planlagt
	int FinnHytte(const Folk& f) const; bool VelgHytte(Folk& f, bool mer); bool VelgSank(Folk& f, const Ting& h); bool VelgSkog(Folk& f, const Ting& h, bool mer);
	void Plant(int rute); bool FraHytter(Folk& f, bool bareFulle, bool& noe); bool TilHytta(Folk& f); std::vector<int> Matsteder() const;
	// Behov og forhold, se Dagligliv.cpp
	void Bystyre(); // det folkene gjør når de bestemmer over byen, se Bystyre.cpp
	void VelgSeng(Folk& f, bool hvil); bool VelgBehov(Folk& f); bool VelgDekk(Folk& f, behov::Slag s, int langt); bool VelgPrat(Folk& f, int hvem, int langt); bool VelgOrdre(Folk& f); bool MaaPause(const Folk& f) const;
	void Lev(Folk& f); void SeRundt(Folk& f); void Ov(Folk& f, Jobb j); bool GirBort(Folk& f); void Preges(Folk& f); void Dekk(Folk& f); void Ferdig(Folk& f, behov::Ordre o); bool Ute(const Folk& f, const Folk& m) const;
	bool Samtale(Folk& a, Folk& b); void Endte(Hendelse::Slag s, Folk& a, Folk& b); void NyttDoegn(); void MeldTo(Hendelse::Slag s, const Folk& a, const Folk& b);
	// Kroa, se Kro.cpp
	bool Krolyst(const Folk& f) const; bool VelgKro(Folk& f); void InnPaaKroa(const Folk& f); void Krokveld(); void Krokveld(int id, vertshus::Hus& h);
	// Skolen, se Skoledag.cpp
	void Skolekveld(); void Skolemorgen(); void FerdigPaaSkolen(Folk& f); bool VelgSkole(Folk& f); bool Arbeidstid(const Folk& f) const; void VaerMed(Folk& f); std::vector<person::Fag> Arbeidet(bool lett) const; bool HarSkolegang() const; void SkrivSkole(std::ostream& o) const; bool LesSkole(std::istream& i, int versjon); void SettDag(Folk& f, const skole::Plan& p); static void Oppvokst(Folk& f);
	int LedigSkole(const Folk& f) const; std::vector<skole::En> Klassen(); void MeldSkole(const std::vector<skole::Hendelse>& nytt);
	bool SpiserFoerst(const Folk& f);          // er det på tide å legge fra seg arbeidet og spise?
	void Velg(Folk& f); bool VelgJobb(Folk& f, Jobb j, bool mer); bool VelgBaer(Folk& f, bool bareHauger);
	bool Forsyn(Folk& f, int bareTomt); bool Sett(Folk& f, Plan p);
	int Savnes(Jobb j, const Folk& f) const; bool FinnPaa(Folk& f); int Egentid(Folk& f, bool laere); void Laer(Folk& f); // det man gjør når jobben står stille, se Paafunn.cpp
	bool Skritt(Folk& f, int rett, int skraa); void HaFri(Folk& f); int Leie(const Ting& baal, const Folk& f) const;
	std::vector<int> Byggeplasser() const; bool Boligarbeid(const Ting& t) const; int Byggere(int id, const Folk* uten) const; void Slepp(int id); void Husmorgen(); void MeldHus(Hendelse::Slag s, const Ting& t); void Brukt(Ting& t); // se Husarbeid.cpp
	int TilOppgradering(int id, int v, int n); void ByggOpp(int id, int poeng); void SkrivTrinn(std::ostream& o) const; bool LesTrinn(std::istream& i); // se Oppgradering.cpp
	void Utfor(Folk& f); void Avbryt(Folk& f, bool unngaa); void LeggNed(Folk& f);
	void Dropp(int x, int y, int vare, int n); int NaermesteFri(int x, int y, bool utenTing) const;
	static int Gir(Jobb j, int& vare);
	bool IHytte(const Folk& f) const;          // skal jobben gjøres i en hytte? En gruvearbeider kan også hakke i bergene ute
	smie::Gruve& Gruven(int id); int Jernet() const; smie::Raad Raadet(const Ting& smia) const; void Verkstedet(const smie::Hendelse& h, const std::string& borte = "");
	bool VelgGruve(Folk& f, const Ting& h); bool VelgSmi(Folk& f, const Ting& h); void Haandverk(Folk& f, Ting& t, int fart); void SmieMorgen(); void Utdeling();
	void Saare(Folk& f, int skade); bool VelgSykeseng(Folk& f, Plan& p) const; bool VelgStell(Folk& f, const Ting& h); void Stell(Folk& f, Ting& h); lege::Dogn Saardogn(const Folk& f) const; bool Saarene(bool doede, const Doegnet& natt);
	// Ulver og vakt, se Vakthold.cpp
	struct Ulvesyn { ulv::Land land; std::vector<uint8_t> lys; ulv::Naa naa; };
	bool Ulvenatt(Ulvesyn& s) const; bool Sovetid(const Folk& f) const; bool Leggetid(const Folk& f) const; bool Oppe(const Folk& f) const; bool VelgVakt(Folk& f, const Ting* taarn); void Skumring(); void Ulvetikk(); void Ulvene(const std::vector<ulv::Hendelse>& h);
	static const Arbeidsplass& Bryggeplass(); static void Bryggepris(int& ved, int& stein, int& arbeid); void TilBrygga(Folk& f); bool VelgBrygge(Folk& f, const Ting& h); handelsbaat::Handel Baattilbud(int by, handelsbaat::Last& ledig) const; void Baatmorgen(); // se Brygge.cpp
	void Faa(Folk& f, int x, int y, int vare, int n); // noe nytt er laget: i hendene, og resten på bakken
};

// Ser i større og større firkanter. Er flere like nær, velges den første på kartet
template <class F> int Bygd::Naermest(int x, int y, F god) const
{
	int best = -1, d = 1 << 29;
	for (int k = 0; k <= std::max(B, H) && k * k <= d; ++k)
	{
		const auto prov = [&](int a, int b) { if (a < 0 || b < 0 || a >= B || b >= H) return; const int r = b * B + a, q = (a - x) * (a - x) + (b - y) * (b - y); if ((q < d || (q == d && r < best)) && god(r)) { d = q; best = r; } };
		for (int a = x - k; a <= x + k; ++a) { prov(a, y - k); if (k) prov(a, y + k); }
		for (int b = y - k + 1; b < y + k; ++b) { prov(x - k, b); prov(x + k, b); }
	}
	return best;
}
}
