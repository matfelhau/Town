#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"

#include "Kjerne/Byhistorie.h"
#include "Kjerne/Bygd.h"
#include "Kjerne/Bymaal.h"
#include "Kjerne/Byoversikt.h"
#include "Kjerne/Gjester.h"
#include "Kjerne/Husbygg.h"
#include "Husbilde.h"
#include "Kjerne/Raadsside.h"
#include "Kjerne/Rasjon.h"
#include "Kjerne/Replikk.h"
#include "Kjerne/Saker.h"
#include "Kjerne/Nettverk.h"
#include "Kjerne/Statistikk.h"
#include "Lyd.h"
#include "Kartbilde.h"
#include "Nabotegning.h"
#include "Tun.h"
#include "Lagerbrann.h"
#include "Bryggeflate.h"
#include "Bytrinnbilde.h"
#include "Pensel.h"
#include "Bergbilde.h"
#include "Dagligbilde.h"
#include "Krigsbilde.h"

#include "Spill.generated.h"

class SWidget;
struct FUtvikler;
struct FMeny;
struct FPeker;
class FLagring;

/** Skogen: viser bygda, og lar spilleren klikke på folk for å gi dem en jobb, og dra bygninger ut på bakken. */
UCLASS()
class ASkog : public APlayerController
{
	GENERATED_BODY()

public:
	ASkog();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Grunn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	void Tegnet(TCHAR C); // en bokstav fra tastaturet, for navnefeltet i menyen
	int32 Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag);

private:
	friend struct FYtelse; // ytelsesprøven, se Ytelse.cpp
	friend FUtvikler; // utviklerverktøyet på F1, se Utvikler.h
	TSharedPtr<FUtvikler> Utvikler;
	friend FMeny; // forsiden og menyen, se Meny.h
	TSharedPtr<FMeny> Meny; TSharedPtr<FLagring> Lagring;
	friend FPeker; // musepekeren, se Peker.h
	TSharedPtr<FPeker> Musepeker;
	static constexpr double R = 32.0; // piksler per rute
	static constexpr int32 KANT = 8; // så mange ruter skog tegnes utenfor kartet. Kameraet ser aldri lenger ut enn dit
	static constexpr double FS = 0.7, HS = 1.12, UTSIKT = 1.75; // størrelsen på folk og hus, og hvor nært kameraet er til vanlig
	struct FVis { FVector2D Sted; bool bSpeil = false; double Hopp = 0.0, Sprett = 0.0; int32 Antall = 0; FString Figur; double Vaakn = 0.0; bool bSov = false; FString Bilde; FVector2D Bildested; FStil Stil; }; // Bilde: det som ble tegnet sist, så omrisset står likt. Tomt når personen er inne
	struct FBoble { FString Ord; FVector2D Over; FLinearColor Tone; int32 Ikon = -1; };
	struct FFnugg { FVector2D Sted, Fart; double Liv, Alt, Vri, Tyngde, Storrelse; FLinearColor Tone; const TCHAR* Figur; };
	struct FFall { FVector2D Sted; int32 Fro; double Tid, Vei; };
	struct FMelding { FString Tekst; const TCHAR* Ikon; FLinearColor Tone; double Tid = 0.0; bool bIlle = false;
		int32 Slag = -1; TArray<int32> Folk; TArray<FString> Navn; FString Foran, Hale, FlereHale; // hvem det gjelder, og ordene foran og etter navnene. Har den navn, slås den sammen med andre av samme slag, og teksten lages av navnene. Da er Folk og Navn like lange, og 0 er en som ikke finnes
		FVector2D Sted = FVector2D(-1.0, -1.0); bool bPerson = true, bFast = false; int32 Neste = 0, Nr = 0, Dag = 0, Tikk = 0;
		TFunction<bool()> Gjelder; }; // for det som kan ta slutt, som et tilbud eller fremmede på vei: svarer den nei, tas beskjeden bort. Den blir stående i What happened // Sted er i verden, eller under 0. bPerson: et klikk går til personen før stedet. bFast: haster, og blir stående til den er lest
	struct FForraad { bool bVinter; int32 Dager, Mat, Ved, MatPerDag, VedPerNatt, ManglerMat, ManglerVed; }; // Dager: så lenge det skal vare
	struct FOppsprett { FVector2D Sted; FString Tekst; int32 Vare; double Tid; };
	enum class EDra : uint8 { Ingen, Bygg, Kart, Velg /* en firkant rundt folk, med Shift */, Omraade /* en firkant med et verktøy */, Tre /* slektstreet */ };
	enum class EVerktoy : uint8 { Ingen, Velg, Hogg, Gruve, Jorde, Mur, Port, Vei, Fjern }; // det musa gjør med bygda, se Verktoyflate.cpp. Rekkefølgen er den på linjen
	enum class EPanel : uint8 { Ingen, Folk, Bygg, Varer, Forraad, Stille, Plass, Tall, Hus, Nytt, Byen, Aand }; // panelet som er åpnet med en knapp. Bare ett er åpent om gangen, og jobbpanelet (Valgt) lukker det
	struct FBoks { FVector2D Sted = FVector2D::ZeroVector, Str = FVector2D::ZeroVector; bool Har(FVector2D F) const { return F.X >= Sted.X && F.Y >= Sted.Y && F.X < Sted.X + Str.X && F.Y < Sted.Y + Str.Y; } bool Treffer(const FBoks& B) const { return Sted.X < B.Sted.X + B.Str.X && B.Sted.X < Sted.X + Str.X && Sted.Y < B.Sted.Y + B.Str.Y && B.Sted.Y < Sted.Y + Str.Y; } };
	enum EFolkeknapp : int32 { FOLK, LEDIGE, NOD, STILLE, FANE_JOBBER, FANE_FAMILIER, PLUSS = 100, MINUS = 200, HJELP = 300 }; // de tre siste er den første av flere: én per linje i Yrker, og én per rad i Stillefolk
	struct FFelt { int32 Slag; const TCHAR* Navn; TArray<int32> Hvem; FBoks Boks; };
	struct FListerad { FString Navn; const TCHAR* Ikon = nullptr; double Skala = 1.0; uint32 Farge = 0; bool bTittel = false, bBred = false; int32 Yrke = -1; TArray<int32> Hvem; FBoks Boks; };
	struct FListe { TArray<FListerad> Rader; FBoks Boks; double Maks = 0.0, Synlig = 1.0; }; // Maks: hvor langt den kan rulles

	void NyttSpill(gard::Vanskelighet Vinter = gard::Vanskelighet::Vanlig);
	bool Lagre(bool bBak = false); // bBak: uten å vente på disken. Da sier Lagring->Feilet() fra om det gikk galt. den automatiske lagringen, se Lagring.h. En prøvebygd fra utviklerverktøyet lagres for seg selv
	FString Fil(const TCHAR* Navn) const; // lydvalget og prøvebygdene. Lagringene ligger i Saves. Selvtesten bruker bildemappen sin, så den aldri rører spillerens filer
	void LesTall(); // statistikken til bygda som nettopp ble åpnet, rett etter Nullstill
	bool bSpiller = false;     // en bygd er i gang. På forsiden vises bygda bare, og da lagres ingenting
	void Nullstill(bool bAapning); // gjør skjermen klar for en annen bygd
	void LagreValg(); void LesValg(); // innstillingene fra menyen: lyd, autolagring og størrelsen på vinduet
	int32 Autodager = 1 /* dager mellom hver automatiske lagring, 0 er bare når spilleren går ut */, Lagretdag = 1; FIntPoint Vindusvalg = FIntPoint(1280, 720);
	void Oppdater(double Dt);
	void SeEtterEndringer();
	float Trekrone(int32 X, int32 Y) const; // hvor tett trærne står rundt en rute
	void Trykk(); void Slipp(); void Knapp(int32 Nr);
	FVector2D TilVerden(FVector2D Skjerm) const { return (Skjerm - Vindu * 0.5) / Zoom + Kamera; }
	FVector2D TilFlate(FVector2D Skjerm) const { return Skjerm / Flateskala(); }
	double Flateskala() const { return FMath::Max(0.5, Vindu.Y / 540.0); }
	FIntPoint Rute(FVector2D Verden) const { return FIntPoint(FMath::FloorToInt(Verden.X / R), FMath::FloorToInt(Verden.Y / R)); }
	// Alt på flaten står i ett rutenett: samme marg, samme høyde og samme mellomrom
	static constexpr double MARG = 12.0, KB = 40.0, KH = 44.0, MELLOM = 4.0, TOPP = 24.0, KNAPP = 20.0, STILLEB = 50.0 /* knappen Stuck */;
	double Flatebredde() const { return Vindu.X / Flateskala(); }
	// Har bygda få folk, står portrettene nederst. Blir de flere, står det ett felt der, og folkelisten åpnes med et klikk. Se Folkeflate.cpp
	static constexpr int32 KORTREKKE = 8, SULTEN = gard::tall::METT / 4; static constexpr double LISTETOPP = 70.0;
	static bool Syk(const gard::Folk& F) { return gard::sykdom::Trinnet(F.syk) != gard::sykdom::Trinn::Frisk; }
	static bool Trenger(const gard::Folk& F) { return F.sult < SULTEN || F.kald() || Syk(F); }
	bool Kortrad() const;
	FVector2D Kortsted(int32 I) const { return FVector2D(MARG + I * (KB + MELLOM), 540.0 - MARG - KH); }
	TArray<FFelt> Folkefelt() const;
	FListe Folkeliste() const;
	FVector2D Ansiktsted(const FListerad& R, int32 I) const;
	static FBoks Fane(FVector2D Liste, int32 I);
	bool Portrett(int32 Id, FVector2D& Midt) const; // hvor portrettet til en person står nå
	int32 FolkeknappUnder(FVector2D Skjerm) const;
	bool ListeUnder(FVector2D Skjerm) const;
	void Folkeknapp(int32 Nr); void Apne(EPanel Nytt);
	void TegnFolkeflate(); void TegnJobbpanel(); void TegnStille();
	// Pluss og minus på jobbene, de som står stille, og flere valgt på én gang
	static FBoks Trinn(const FListerad& R, bool bPluss);
	FString Savner(gard::Jobb J) const; // navnet på bygningen jobben ikke kan gjøres uten, og tomt når den står eller ikke trengs
	int32 Mangler(gard::Jobb J) const; // hvor mange det er plass til eller bruk for nå, ut over dem som har jobben
	bool Endre(gard::Jobb J, bool bPluss); // den ledige som er best, får jobben, eller den svakeste blir ledig
	struct FStille { int32 Hinder, Vare; TArray<int32> Hvem; gard::behov::Ordre Ordre = gard::behov::Ordre::Ingen; bool bHaster = false; }; // Hinder er -1 når de venter på beskjed om et behov, og da er Ordre det som hjelper
	static gard::selvstyre::Omraade Byggomraade(gard::Slag S) { return S == gard::Slag::Aaker ? gard::selvstyre::Omraade::Mat : gard::selvstyre::Omraade::Bygging; } // jordene hører til maten
	bool Folkets(gard::selvstyre::Omraade O); // bestemmer folkene dette? Da får spilleren vite det, og ingenting skjer. Se Styreflate.cpp
	void MeldStille(); struct FStilletid { int32 Siden = 0, Dag = 0; }; TMap<int32, FStilletid> Stillemeldt; double Stillesett = 0.0; // hvor lenge hver grunn har vart, og dagen den sist ble meldt
	TArray<FStille> Stillefolk() const; FBoks Stilleboks() const; FBoks Stilleknapp(int32 I) const;
	void Hjelp(int32 I);
	bool Skift() const; void Veksle(int32 Id, bool bFraKort); void VelgFlere(const TArray<int32>& Hvem, bool bFraKort); void VelgFirkant();
	TArray<int32> Utvalg() const { return Flere.Num() > 1 ? Flere : TArray<int32>{Valgt}; }
	void GiAlle(TFunction<bool(int32)> Gi); // prøver hver av de valgte, og sier fra om noen ikke fikk jobben
	FVector2D FraVerden(FVector2D V) const { return ((V - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); }
	// Byggeplassen man har klikket på, og planter som er i ferd med å fjernes
	bool Apneplass(FVector2D Skjerm); const gard::Ting* Plassen() const; FBoks Plassboks() const; FBoks Plassknapp() const; using FPlassfolk = TArray<TPair<int32, FString>>; FPlassfolk Paavei(const gard::Ting& T) const; /* de som er på vei til plassen, og hva de gjør */ bool PlassUnder(FVector2D Skjerm) const; void TegnPlass();
	bool Fjern(FVector2D Skjerm);
	// Matrasjonene i vinterpanelet, se Rasjonflate.cpp. Rasjonh er høyden de legger til, og 0 når det ikke er noe å velge
	void StellRasjoner();
	FBoks Rasjonboks(int32 I) const;
	int32 RasjonUnder(FVector2D Skjerm) const;
	void Velgrasjon(int32 I);
	void TegnRasjoner();
	TArray<gard::rasjon::Porsjon> Rasjonrader;
	gard::rasjon::Bygda Matbygd;
	double Rasjonh = 0.0;
	bool bManglet = false; // om maten ikke rakk til våren i forrige bilde, så beskjeden kommer én gang
	// Huset man har klikket på, se Husflate.cpp
	struct FHusdata { gard::husbygg::Hus Hus; int32 Varene[2] = {0, 0}; gard::husbygg::Rute Grunn; bool bHoyre = false, bVenstre = false, bStenger = false; }; // Varene: ved og stein som er kommet. bHoyre og bVenstre: om det er plass til et rom der. bStenger: et rom ville stengt veien
	struct FHusrad { gard::husbygg::Del Slag; FString Navn, Gir; bool bKan; const TCHAR* Bilde; double Skala; gard::husbygg::Kost Pris; FLinearColor Tone; }; // alt som skal til for å tegne raden, så andre bygninger kan bruke den samme
	struct FHusknapp { int32 Nr; FBoks Boks; };
	enum EHusfane : int32 { HUSVEGGER = 1, HUSTAK, HUSPYNT }; // 0 er rom og etasje
	enum EHusnr : int32 { HUSRAD = 0, HUSFANEN = 10, HUSTAKET = 20, HUSDOREN = 30, HUSPYNTEN = 40, HUSLUKK = 50, HUSBYGG = 51, HUSENDRE = 52, HUSTILBAKE = 53, HUSBEBOER = 60 }; // de fem første og den siste er den første av flere
	bool Husdata(int32 Id, FHusdata& Ut) const;
	bool Husarbeid(int32 Id, gard::husbygg::Del D);
	void Husutseende(int32 Id, const gard::husbygg::Hus& H);
	bool Huset(FHusdata& Ut) const; // det som er åpent nå
	FBoks Husboks() const;
	bool HuspanelUnder(FVector2D Skjerm) const;
	TArray<FHusrad> Husrader(const FHusdata& D) const;
	gard::husbygg::Del Husvalgt(const FHusdata& D) const;
	TArray<FHusknapp> Husknapper(const FHusdata& D) const;
	int32 HusUnder(FVector2D Skjerm) const;
	FBoks Husfelt(const FHusdata& D, gard::husbygg::Del Q) const;
	gard::husbygg::Del HusfeltUnder(FVector2D Skjerm) const;
	bool Apnehus(FVector2D Skjerm);
	void Husklikk(int32 Nr);
	void TegnHuspanel();
	int32 Husid = 0;
	TArray<int32> Husbor, Husgjester; // de som bor i huset som er åpent, og de uten hjem som sover der nå
	bool bHusbygg = false; // siden med utbygging, farger og pynt. Først vises de som bor der
	void Folgebor();
	FBoks Husbeboer(int32 I) const; // raden til en beboer eller gjest
	double Husbunn(const FHusdata& D) const; // der knappen på siden med beboerne står
	int32 Husborid = 0;
	double Hussett = 0.0;
	int32 Husfane = 0;
	gard::husbygg::Del Husdel = gard::husbygg::Del::Ingen; // raden man har valgt
	void Tegnrad(const FHusrad& Rad, const FBoks& Boks, bool bValgt, bool bLys);
	void Tegnframdrift(const FString& Navn, const gard::husbygg::Kost& Pris, const int32 (&Har)[2], int32 Igjen, FVector2D Sted, double Bredde); // varene som er kommet, og arbeidet
	// Husene i verden, tegnet av deler. Huset i midten står ikke midt på tomta når det har et rom på bare den ene siden
	FVector2D Husfot(const gard::Ting& T) const;
	bool Ihus(const gard::Ting& T, FVector2D Sted) const; // om stedet er på bildet av huset, også på taket og rommene
	int32 BoligUnder(FVector2D Skjerm) const;
	void Tegnhus(const gard::Ting& T, const FLinearColor& Lyset);
	FHusbilde Husene;
	struct FHusliv { double Ild = 0.0, Vaken = 0.0; int32 Inne = 0, Kom = 0; }; TMap<int32, FHusliv> Husliv; void Folgehus(double Dt); void TegnKro(const gard::Ting& T, bool bV, FVector2D Fot, const FLinearColor& Lyset); // se Husflate.cpp
	TSet<int32> Bebodd; // hus med noen i. Det er tungt å finne, så det regnes bare ut når dagen, folketallet eller antall hus er endret
	FIntVector Beboddnaa = FIntVector(-1, 0, 0);
	mutable gard::husbygg::Hus Husromhus; // plassen til nye rom er tung å finne, så svaret huskes litt
	mutable gard::husbygg::Feil Husrommet[2] = {};
	mutable int32 Husromid = 0;
	mutable double Husromtid = -1.0;
	// Musa og oversikten, se Pekeflate.cpp
	struct FPekelinje { FString Bilde; double Skala; FString Tekst; }; struct FMerke { int32 Nr; FVector2D Sted; }; // Sted er spissen av merket, på flaten
	void Zoomtil(double Ny); bool Alt() const; FBoks Folgknapp() const; bool FolgUnder(FVector2D Skjerm) const; void Folg(int32 Id); void StellPeking(double Dt);
	const gard::Ting* Pekeling() const; void Beskriv(const gard::Ting& T); bool MalUnder(FVector2D Skjerm) const; bool Malmerker(TArray<FMerke>& Ut) const; void Vismal(); void TegnPeking(); FVector2D Pekested(FVector2D M, FVector2D Str) const;
	// Bildet som følger historien på «Film», se Filmflate.cpp. bFilm er valget på siden «Who decides?», og bFilmprov slår det på i en selvtest
	bool Filmen() const; bool Filmfri() const; void Filmstopp(); bool Filmsted(const gard::klipper::Scene& S, FVector2D& Ut) const; void StellFilm(double Dt); bool Filmfamilie(int32 Id); void TegnFilmmorke(); void TegnFilmlinje();
	bool bFilm = true, bFilmprov = false, bFilmbytt = false /* mørkner før et langt hopp */; gard::klipper::Film Klipp; double Filmhvile = 0.0 /* til den går videre */, Filmmorke = 0.0; int32 Filmdag = -1; FVector2D Filmmaal = FVector2D::ZeroVector, Filmfart = FVector2D::ZeroVector, Filmmus = FVector2D(-1.0, -1.0);
	int32 Folges = 0, Peketing = 0, Visermal = -1; double Peketid = 0.0; bool bTestalt = false; FVector2D Testpiler = FVector2D(0, 0) /* selvtesten holder piltastene */; FString Peketittel; FLinearColor Peketone; TArray<FPekelinje> Pekelinjer; TArray<FBoks> Meldeboks; // der meldingene ble tegnet sist
	void Ikon(const FString& Navn, FVector2D Midt, double Skala, float Dekning = 1.0f);
	void Ansikt(const gard::Folk& A, FVector2D Hjorne, double Storrelse, const FLinearColor& Bunn); void Ansikt(const FString& Figur, bool bBarn, FVector2D Hjorne, double Storrelse, const FLinearColor& Bunn);
	// Toppen er lik i alle paneler: navnet, fanene, en kort hjelpetekst, hurtigtasten og et kryss. Fra er der fanene slutter
	static FBoks Kryss(const FBoks& Panel) { return {Panel.Sted + FVector2D(Panel.Str.X - 24.0, 5.0), FVector2D(18.0, 18.0)}; }
	void Paneltopp(const FBoks& Panel, const FString& Navnet, const FLinearColor& Tone, FString Hjelp, const TCHAR* Tast, double Fra);
	void Tegnfane(const FBoks& Boks, const TCHAR* Navnet, bool bValgt, bool bLys);
	void Tegnkryss(const FBoks& Boks);
	void Lukkryss();
	FBoks Kortkryss() const { return Kryss({Panelsted, Panelmaal()}); } // krysset i jobbpanelet
	bool KryssUnder(FVector2D Skjerm) const; // krysset i panelet som er åpent. Huset, kartet og statistikken har sine egne
	void Hake(FVector2D Sted, const FLinearColor& C); // et hakemerke på 7 x 8, for det som er valgt
	double Hint(const FString& Ord, double Midt, double Ekstra = 0.0, double Y = 540.0 - MARG - KH - 27.0); double Knapphint(const FString& Ord, double Midt);
	// Varene, se Vareflate.cpp
	bool Kjent(gard::Vare V) const; // har bygda hatt den?
	double Fullt(gard::Vare V) const; // hvor fullt lagrene er av den, 0 til 1
	FBoks Vareknapp() const; FBoks Varemeny() const; bool VarerUnder(FVector2D Skjerm) const; bool VaremenyUnder(FVector2D Skjerm) const;
	void TegnVarer(const FString& Ml, const FString& Antall, double Andel);
	// Byggemenyen, se Byggflate.cpp. Et nummer er knappen, en fane eller en bygning
	enum EByggnr : int32 { BYGGKNAPP = 0, BYGGFANE = 10, BYGGVERK = 100 };
	FBoks Byggknapp() const; FBoks Byggmeny() const; FBoks Byggboks(int32 Nr) const;
	bool ByggmenyUnder(FVector2D Skjerm) const;
	int32 ByggUnder(FVector2D Skjerm) const; // -1 når det ikke er noe der
	void Byggvalg(int32 Nr); void Loft(int32 Nr); void TegnByggflate();
	struct FTallsted { int32 Nr; FBoks Boks; }; // en knapp på et panel: nummeret og hvor den er
	// Byoversikten, se Byflate.cpp. Den dekker hele skjermen
	enum EByfelt : int32 { BYLUKK = 1, BYFOLK, BYVAAR, BYNABOER, BYAAND, BYNAA, BYKRONIKE, BYSLEKT, BYRAADET, BYKORT = 10, BYRAAD = 20, BYFAMILIE = 50, BYNABO = 100, BYPERSON = 10000 }; // de fem siste er den første av flere
	struct FByhode { int32 Id, Humor; FBoks Boks; }; struct FByplass { FBoks Boks, Banner, Folk, Vaar, Bedre, Naboer, Aand; double Valg = 0.0, Hode = 0.0, Titler[3] = {}; TArray<FBoks> Kort, Raad, Byer; TArray<FByhode> Hoder; };
	const gard::byoversikt::Oversikt& Byen(); FBoks Byboks() const; FByplass Byplass(); TArray<FTallsted> Byfelter(); static FBoks Kortknappen(const FBoks& K); int32 ByfeltUnder(FVector2D Skjerm); void Byvalg(int32 Nr); void Bytrykk(gard::byoversikt::Trykk Gjor, const gard::byoversikt::Kort* K, const gard::byoversikt::Raad* Q); void TegnByen();
	gard::byoversikt::Oversikt Bytall; bool bVaarrom = true; /* tekstene om mat og ved fikk plass sist, for selvtesten */ double Bysett = -1.0; // regnes ut et par ganger i sekundet mens siden er åpen
	// Krøniken, den andre siden i byoversikten, se Kronikeflate.cpp
	struct FKronikerad { int32 Aar, Linje /* -1 er overskriften til året */; FBoks Boks; TArray<FString> Tekst; }; struct FKronikeplass { FBoks Hvem, Kjent, Slekter, Vei /* til neste bytrinn. Uten høyde i en storby */, Bok; TArray<FBoks> Familier; };
	const gard::byhistorie::Historie& Kroniken(); FKronikeplass Kronikeplass(); TArray<FKronikerad> Kronikerader(int32 Fra); int32 Kronikemaks(); TArray<FTallsted> Byfaner() const; void Kronikefelter(TArray<FTallsted>& Ut); bool Kronikevalg(int32 Nr); void Kronikehjul(int32 Vei); void Apneliv(int32 Id, bool bLivet); void TegnByfaner(int32 Over); void TegnKroniken(int32 Over); FString Byens() const;
	gard::byhistorie::Historie Kronikebok; double Kronikesett = -1.0; bool bKronike = false; int32 Kronikerull = 0;
	// Rådet, den tredje siden, se Raadsflate.cpp. Det er bare Raadsreglene som vet hvor reglene er.
	enum ERaadfelt : int32 { RAADSIDE = 1000, RAADJA = 1010, RAADNEI, RAADTEGN, RAADVELG = 1100, RAADLOV = 1200, RAADFORM = 1300 }; static constexpr int32 RAADSSAK = 0, STYRESAK = 1, LOVENE = 2, FORMENE = 3, RAADSSIDER = 4; // det øverste feltet kan vise
	struct FRaadstemme { int32 Nr; bool bKort; FBoks Boks; }; struct FRaadplass { FBoks Sak, Makt, Syn, Hjelp, Ja, Nei, Bytte; TArray<FTallsted> Sider, Gjor; TArray<FRaadstemme> Stemmer; TArray<FBoks> Kort, Ledere, Andre; double Rad = 0.0 /* de andre begynner her */, Hode = 0.0; int32 Utenfor[3] = {}; };
	gard::raadsside::Regler Raadsreglene() { return {&Bygd.styret, &Bygd.lovbok, &Bygd.vedtatt}; } bool Raadet() const { return bRaadet; }
	const gard::raadsside::Side& Raadstall(); int32 Raadside(); const gard::raadsside::Sak* Raadsak(); int32 Raadsvalgt(); FRaadplass Raadsplass(); FBoks Lovrad(const FBoks& Kort, int32 I) const; FBoks Formknapp(const FBoks& Kort) const; FBoks Synsrute(int32 Akse, int32 Felt); FBoks Synsprikk(const FBoks& Rute, int32 I, int32 Antall) const;
	void Raadsfelter(TArray<FTallsted>& Ut); bool Raadsvalg(int32 Nr); void TegnRaadet(int32 Over); void TegnRaadssaken(const FRaadplass& U, int32 Over); void TegnLovene(const FRaadplass& U, int32 Over); void TegnFormene(const FRaadplass& U, int32 Over);
	gard::raadsside::Side Raadsiden; double Raadsett = -1.0; bool bRaadet = false; int32 Raadvist = -1, Raadvelger = -1; // siden som er valgt i saken øverst, og den man vil snakke med
	// Verktøylinjen, se Verktoyflate.cpp
	FBoks Verktoyknapp(int32 I) const; int32 VerktoyUnder(FVector2D Skjerm) const; void TaVerktoy(EVerktoy V); void BrukVerktoy(); void TegnVerktoyflate();
	FIntRect Omraade() const; bool PaaMerke() const; std::vector<int> Utpekt(bool bFjerner) const; void TegnOmraade(); void TegnMerke(FVector2D Midt, gard::Slag S, float Dekning, bool bBort); FVector2D Merkested(const gard::Ting& T) const;
	EVerktoy Verktoy = EVerktoy::Ingen; FIntPoint Omraadefra = FIntPoint(0, 0); bool bMerkebort = false; /* firkanten begynte på et merke, og tar dem bort */ std::vector<int> Merkene; /* de merkede som er i bildet nå */ int32 Merketegnet = 0; /* hvor mange som ble tegnet sist, for selvtesten */ FString Omraadetekst; FLinearColor Omraadetone = FLinearColor::White;
	// Mur og port med verktøylinjen, se Murverktoy.cpp
	struct FPortsted { int32 X = 0, Y = 0; bool bOpp = false, bFinnes = false; gard::Byggfeil Feil = gard::Byggfeil::Ingen; }; // bFinnes: her står det alt en port
	bool Murverktoy() const; std::vector<std::pair<int, int>> Drarekke() const; /* rutene draget går over, også for veien */ std::vector<std::pair<int, int>> Murrekke() const; void SeMur(); FPortsted Portsted() const; int32 Portene() const; int32 BrukMur(); std::vector<int> Murene(const FIntRect& O, bool bMerket) const; int32 Riv(const std::vector<int>& Hvem, bool bPaa); void TegnMurverktoy();
	std::vector<std::pair<int, int>> Murruter; std::vector<gard::Byggfeil> Murfeil; // rekken som vises, og svaret fra reglene for hver rute
	// Steinveier og bruer, se Veiflate.cpp
	EUnderlag Underlaget(int32 X, int32 Y) const; bool LeggerStein(const gard::Folk& F) const; // lyden av veiene
	struct FVeiplan { std::vector<std::pair<int, int>> Vei; std::vector<gard::Bygd::Brusted> Bruer; std::vector<std::pair<int, int>> Galt; const TCHAR* Feil = nullptr; bool bOnske = false; int32 Bruruter() const; int32 Paa(int32 X, int32 Y) const; }; // Galt er rutene det ikke går i, og Feil sier hvorfor
	bool Veiverktoy() const { return Verktoy == EVerktoy::Vei; } int32 Veislag(int32 X, int32 Y, bool bBestilt) const; bool Bruopp(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa) const; void TegnVeirute(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa, const FStil& Stil, int32 Selv = -1); void TegnBruender(int32 X, int32 Y, TFunctionRef<int32(int32, int32)> Paa, const FStil& Stil); void TegnVeier(const FIntRect& O);
	void SeVeionsker(); void StellVeionsker(); const FVeiplan* Onsket(int32 X, int32 Y) const; FVeiplan Veiplan(const std::vector<std::pair<int, int>>& Rekke) const; static const TCHAR* Grunnen(gard::Byggfeil F); void SeVei(); int32 BrukVei(); std::vector<std::pair<int, int>> Bestiltvei(const FIntRect& O) const; int32 Angrevei(const FIntRect& O); void TegnVeiverktoy(); void LagVeitest(); void LagVeiveksttest();
	std::vector<std::pair<int, int>> Veiruter; FVeiplan Veiplanen, Vegonske, Bruonske; /* det som vises, og det folk ønsker seg */ size_t Veitall = 0; double Veifersk = 0.0, Onsketid = 0.0; int32 Veidag = -1; // neste dag det sies fra om et ønske
	// Arbeidshyttene, se Hytteflate.cpp. Hytte er den som er klikket på, og panelet står ved den
	const gard::Ting* Hytta() const; int32 HytteUnder(FVector2D Skjerm) const; FBoks Hytteboks() const; FBoks Arbeiderboks(int32 I) const; FBoks Oppknapp() const; double Hyttetopp(const gard::Ting& T) const; bool HyttepanelUnder(FVector2D Skjerm) const;
	void VelgHytte(int32 Id); void Hytteklikk(); FString Hyttestatus(const gard::Ting& T, FLinearColor& Tone); FString Skogtekst(gard::Slag S, int32 X, int32 Y, FLinearColor& Tone) const;
	FString Byggbildet(gard::Slag S, int32 Nivaa, int32 Id) const; // bildet av nivået når det er på arket, ellers det vanlige. Lagrene har flere utseender, og Id velger ett
	double Bygghoyde(const gard::Ting& T) const; void TegnBygning(const gard::Ting& T, FVector2D Fot, const FStil& S, bool bV, double Rist); void TegnOppgradering(const gard::Ting& T); FString Byggetid(int32 Igjen, FLinearColor& Tone) const;
	void TegnSirkel(gard::Slag S, int32 X, int32 Y); void TegnHyttevarer(const gard::Ting& T, FVector2D Fot, const FStil& S); void TegnHyttepanel(); int32 Hytte = 0;
	// Gruven, smia, vakttårnet, faklene og ulvene, se Haandverkflate.cpp. Knappene er krysset, det gruven skal lete etter, verktøyet i smia, og krysset på hver bestilling
	enum EHytteknapp : int32 { HYTTELUKK = 0, BAATBYTT = 1, BRYGGERIV = 2, ONSKET = 10, SMIDD = 20, KOEN = 100 };
	FVector2D Hyttemaal(const gard::Ting& T) const; FVector2D Oppmaal(const gard::Ting& T) const; FString Hyttelinje(const gard::Ting& T, FLinearColor& Tone) const; TArray<FTallsted> Hytteknapper() const; int32 HytteknappUnder(FVector2D Skjerm) const; void Hytteknapp(int32 Nr); bool Hyttehjul(int32 Vei); double Komaks() const;
	void TegnGruvepanel(const gard::Ting& T, FVector2D H); void TegnSmiepanel(const gard::Ting& T, FVector2D H); void TegnLegepanel(const gard::Ting& T, FVector2D H); void TegnBryggepanel(const gard::Ting& T, FVector2D H); FVector2D Bryggemaal() const; TArray<FTallsted> Bryggeknapper(const gard::Ting& T) const; bool Bryggeknapp(int32 Nr); gard::Bygd::Bryggested Bryggeonske; int32 Bryggedag = -1, Bryggerad = 0 /* dager på rad de har ønsket seg den */; double Bryggetid = 0.0; void StellBryggeonske(); void TegnBryggeonske(FIntPoint Peker); /* det fiskerne ønsker seg, neste dag det sies fra om det, og når det ses etter på nytt */ FVector2D Legemaal() const; FBoks Sengeboks(int32 I) const; FLinearColor Saarfarge(const gard::Folk& F) const; FString Legelinje(const gard::Ting& T, FLinearColor& Tone) const; bool Sengeklikk(); bool IHuset(const gard::Folk& F) const; double Korull = 0.0; // så langt køen i smia er rullet, i rader
	void TegnBygning(gard::Slag S, bool bVinter, FVector2D Fot, const FStil& K); void TegnVerksted(const gard::Ting& T, bool bVinter, FVector2D Fot, const FStil& S);
	const gard::Ting* Taarnet(const gard::Folk& F) const; FVector2D Taarnplass(const gard::Ting& T, const gard::Folk& F) const; // tårnet en vakt står i nå
	struct FUlv { FVector2D Sted; bool bSpeil = false; double Skritt = 0.0; }; TMap<int32, FUlv> Ulvesteder; void FlyttUlver(double Dt); void TegnUlv(const gard::ulv::Ulv& U, bool bForan = false); void TegnUlveoyne();
	const TArray<int32>& Morkmaten() const; mutable TArray<int32> Morkmat; mutable double Morktid = -10.0;
	static constexpr double VB = 196.0, VH = 48.0, DAGH = TOPP + 21.0; // vinterpanelet, og høyden på dagen med mat og ved under
	FVector2D Vintersted() const { return FVector2D(Flatebredde() - MARG - VB, MARG + DAGH + 8.0); }
	FBoks Dagsted() const { return {FVector2D(Flatebredde() - MARG - Hoyre, MARG), FVector2D(Hoyre, DAGH)}; }
	bool DagUnder(FVector2D Skjerm) const { return Dagsted().Har(TilFlate(Skjerm)) && KnappUnder(Skjerm) < 0; }
	FVector2D Fartsted(int32 I) const { return FVector2D(Flatebredde() - MARG - 4.0 - (3 - I) * KNAPP, MARG); }
	// Jobbpanelet: åpnes når man klikker på en person, og blir stående der til man velger eller klikker et annet sted
	FVector2D Panelmaal() const;
	// I et smalt vindu er det ikke plass til jobbpanelet ved siden av folkelisten. Da vises jobbene for flere valgte i to lave rader over listen, eller nederst når den er lukket
	bool Smalt() const { return Flatebredde() < 940.0; } bool Kompakt() const { return Smalt() && (Flere.Num() > 1 || (Flere.Num() && Apent == EPanel::Folk)); } bool Mange() const { return Flere.Num() > 1 || Kompakt(); }
	FVector2D Kompaktplass() const;
	// Skolen, se Skoleflate.cpp. Hytte er skolen også når det er den man har klikket på
	const gard::Ting* Skolen() const; FBoks Skoleboks() const; FBoks Laererboks() const; FBoks Elevboks(int32 I) const; FBoks Kandidatboks(int32 I) const; bool SkolepanelUnder(FVector2D Skjerm) const;
	TArray<int32> Kandidater() const; FString Skolestatus(const gard::Ting& T, FLinearColor& Tone) const; void Skoleklikk(); void TegnSkolepanel(); bool bVelgLaerer = false;
	// Kroa, se Kroflate.cpp. Hytte er kroa også når det er den man har klikket på
	const gard::Ting* Kroen() const; FBoks Kroboks() const; FBoks Gjesteboks(int32 I) const; int32 Krogjest(int32 I) const; bool KropanelUnder(FVector2D Skjerm) const;
	const gard::Ting* Aakeren() const; FBoks Aakerboks() const; FBoks Avlingsboks(int32 I) const; bool AakerpanelUnder(FVector2D Skjerm) const; int32 AakerUnder(FVector2D Skjerm) const; FString Aakerstatus(const gard::Ting& T, FLinearColor& Tone) const; void Aakerklikk(); void TegnAakerpanel(); void TegnValgtjorde(); // Aakerflate.cpp
	 FString Krostatus(const gard::Ting& T, FLinearColor& Tone) const; void Kroklikk(); void TegnKropanel();
	// Kortet til et barn: velger selv, skole eller lett arbeid, se Skoleflate.cpp
	TArray<FBoks> Barneknapper() const; int32 BarneknappUnder(FVector2D Skjerm) const; void Barneknapp(int32 I); void TegnBarnevalg(const gard::Folk& F, FVector2D Inn);
	TArray<FBoks> Jobbknapper() const; // én per linje i Yrker, og til slutt fri
	static gard::Jobb Jobbvalg(int32 I);
	// Personkortet, se Personkort.cpp. Fanen huskes når man går fra person til person
	enum EKortfane : int32 { KORT_JOBB, KORT_BEHOV, KORT_VENNER, KORT_OM, KORTFANER };
	enum EKortslag : int32 { KORT_FANE, KORT_ANSIKT, KORT_ORDRE /* Id er raden på siden med behov */ };
	struct FKortknapp { EKortslag Slag = KORT_FANE; int32 Id = 0; FString Tekst; FBoks Boks; bool bPaa = false; };
	struct FKjent { int32 Id = 0, Vekt = 0; FString Tekst; bool bFamilie = false, bVenn = false, bUvenn = false, bFare = false; }; // bFare: en av de to er i ferd med å gjøre den andre noe
	EKortfane Kortside() const; TArray<FKjent> Kjente(const gard::Folk& A) const; double Vennlinje(const FKjent& K, FString& Under, FString& Ved) const; FString Rykte(const gard::Folk& A) const; TArray<FKortknapp> Kortknapper() const; int32 KortknappUnder(FVector2D Skjerm) const;
	void Kortklikk(int32 Nr); bool Kortrulling(int32 Vei); void TegnKort(const gard::Folk& A, FVector2D Inn);
	double Avsnitt(const FString& Tekst, FVector2D Hjorne, double Bredde, const FLinearColor& Tone, int32 Linjer);
	EKortfane Kortfane = KORT_JOBB; int32 Kortrull = 0;
	void Velg(int32 Id, bool bFraKort); // åpner panelet
	void Kvitter(int32 Id, FVector2D Sted); // viser at noen fikk en jobb, og lukker panelet
	bool PanelUnder(FVector2D Skjerm) const;
	int32 JobbUnder(FVector2D Skjerm) const; TArray<int32> Raad() const; int32 Fordelfag(int32 Over = -1) const; FBoks Raadboks(int32 I) const; void Smakstegn(FVector2D H, bool bLiker); void Stjerne(FVector2D H, const FLinearColor& C); // det som passer best, og merkene på jobbene
	bool PaaFlate(FVector2D Skjerm) const; // over kort, knapper eller paneler, så klikket ikke gjelder verden
	int32 Pekt() const; // den man peker på, i verden eller på kortet
	int32 Pektnaa = 0; // det samme, funnet da bildet begynte. Til det som tegnes
	FIntPoint Maalrute(FVector2D Skjerm) const; // ruten til det man ser under musen: hele kronen på et tre teller, ikke bare foten
	static FVector2D Trefot(const gard::Ting& T);
	int32 FolkUnder(FVector2D Skjerm) const;
	int32 KortUnder(FVector2D Skjerm) const; // portrettet nederst, eller ansiktet i folkelisten
	int32 KnappUnder(FVector2D Skjerm) const;
	FIntPoint Byggested(gard::Slag S, FVector2D Skjerm) const;
	FLinearColor Dagslyset() const; // fargen på lyset nå, uten skygge og lamper
	FLinearColor Lys(double X, double Y) const; // dagslys, skygge under trærne og skinn fra bål og vinduer
	double Skygge(double X, double Y) const;
	void Stov(FVector2D Sted, const TCHAR* Figur, int32 Antall, FLinearColor Tone, double Fart, double Tyngde);
	bool Oase(int32 X, int32 Y) const; const TCHAR* Orkenplante(int32 X, int32 Y) const; const TCHAR* Jungelplante(int32 X, int32 Y) const; void Damp(FVector2D Fot, int32 Fro, int32 Antall, double Bredde, FLinearColor L);
	double Sandstorm(double X, double Y) const; void TegnSandstorm(FVector2D Halv); // hvor tett sanden driver der, fra 0 til 1. Kjerne/Villfare.h bestemmer når
	gard::Biom Planteart(int32 X, int32 Y) const; // biomet en plante eller stein ser ut som. Nær en grense blandes de
	bool Sandstein(int32 X, int32 Y) const { return gard::Enkeltberg(Bygd.BiomPaa(X, Y)); } // berg i ørkenen, kildelandet og på saltsletta er egne figurer, ikke en del av en knaus
	void TegnTre(FVector2D Fot, int32 Fro, gard::Biom Biom, double Rist, double Vinkel, float Dekning, bool bSkygge);
	static FVector2D Tremaal(gard::Biom Biom, int32 Fro); // hvor bredt og høyt treet er, regnet i vanlige trær
	// Kartet kan være stort og ukjent, så skjermen spør bare om rutene den viser
	enum class ESikt : uint8 { Ukjent, Husket, Synlig }; // Husket: sett før, men ingen ser dit nå. Vises dempet, uten folk
	ESikt Sikt(int32 X, int32 Y) const; // det eneste stedet skjermen spør om hva spilleren kan se
	bool Ukjent(int32 X, int32 Y) const { return bUkjent && Sikt(X, Y) == ESikt::Ukjent; }
	bool SerKjent(FVector2D K, double Z) const; FVector2D VedKjent(FVector2D K, double Z) const; void FinnKjentland(); void UtvidKjentland(); // området oversiktskartet viser
	int32 Strandbredde(int32 X, int32 Y) const; // i hundredels ruter, se Kart.h
	FVector2D Stromen(int32 X, int32 Y) const; mutable std::shared_ptr<const gard::Elvelop> Elvelop; mutable std::shared_ptr<const gard::Kart> Elvekart; // hvilken vei elven renner, regnet ut fra kartet første gang den vises
	uint8 Landet(int32 X, int32 Y) const; // se FLand. All tegning av land går gjennom denne, så reglene kan lagre det som de vil
	FVector2D Hjem() const; // midten av bygda: bålet
	void TegnTaake(double Dt);
	void TegnBybilde(); FNabotegning Bybilde; // bildet av byen i «Other towns», se Bybilde.cpp
	// Oversiktskartet, se Oversikt.cpp
	FString Bynavnet() const; // navnet spilleren skrev, med det byen er mest kjent som, for eksempel «Oakrest the Safe». Tomt når byen ikke har noe navn
	void Aapnekart(bool bAapen); void LagKartbilde(bool bNaa); FBox2D Kartsyn() const; /* rutene kartet viser */ FBox2D Kartmal() const; FBox2D Kartramme() const; void Karthjul(int32 Vei); double Kartzoom = 1.0; FBox2D Kartalt = FBox2D(FVector2D::ZeroVector, FVector2D(1.0, 1.0)); /* det kartet viser uten zoom. Står fast mens kartet er åpent */ FVector2D Kartmidt = FVector2D::ZeroVector; FKartbilde Kartbilde; void TegnKart(); bool KlikkKart(); void Kartflate(FVector2D& Hjorne, FVector2D& Storrelse) const;
	void TegnFolk(const gard::Folk& F, FVis& V);
	FBergbilde Berget; // bergknausene i utsnittet. Lagres ikke
	FDagligbilde Daglig; // behov, prat og krangel. Lagres ikke
	FDagligbilde::FNaa Dagligdag();
	FKrigsbilde Krig; const gard::herjing::Slag* Slaget = nullptr; FIntPoint Slaghjorne = FIntPoint(0, 0); // slaget som pågår, eller nullptr når det er fred. Settes hvert bilde når bygda utkjemper slag (N5). Slaghjorne er ruten i bygda der rute 0, 0 i slaget er
	FKrigsbilde::FNaa Krigen(double Dt); FVector2D Slagmidt() const; bool Serslaget() const; void TegnKrigute(int32 Dem, int32 Vaare);
	bool Slagute() const { return Slaget && Slaget == &Bygd.uteslag.slag; } // slaget er i en annen by, og det er våre som angriper
	bool Slaass(int32 Id) const { if (Slaget && !Slagute()) for (const gard::herjing::Kar& K : Slaget->folk) if (!K.angriper && K.id == Id) return true; return false; } // tegnes av Krigsbilde så lenge slaget varer
	void TegnTing(const gard::Ting& T); void TegnMur(const gard::Ting& T, int32 Del, const FStil& Stil); // muren, se Murflate.cpp
	bool Slukket(const gard::Ting& T) const; // bålet eller et hus om vinteren når det er tomt for ved
	bool Skjult(FVector2D Fot) const; // står bak et hus eller et lager
	void TegnVerden(); void TegnFlate(); void TegnStart();
	void Boble(const FString& Ord, FVector2D Over, FLinearColor Tone, int32 Ikon = -1, double Skala = 1.0);
	void Skilt(const FString& Ord, FVector2D Over, FLinearColor Tone); // teksten ved musa. Like stor som resten av skjermen uansett zoom, og alltid i bildet
	double Skiltskala() const { return Flateskala() / Zoom; } FBoks Sisteskilt; // det siste som ble tegnet, på flaten. For selvtesten
	// De andre byene, se Nabolag.cpp. Nabosyn er det tegningen av dem får vite, og settes i hvert bilde
	struct FByfolk { FString Navn, Figur; }; mutable TMap<FString, FByfolk> Byfolk; FNabotegning Nabotegning; FNabosyn Nabosyn; gard::nabo::Bygda Nabovi; int32 Leirdag = -1, Fangedag = -1, Kartby = -1; // Kartby: byen musa er over på oversiktskartet
	const FByfolk& Byfolket(const gard::nabo::Innbygger& Q, int32 Vil = -1, bool bForer = false) const; mutable TSharedPtr<gard::gjester::Gjestebok> Gjestene; mutable uint32 Gjestenaa = 0; void SettNabosyn(); void ApneByer(gard::byskjerm::Ark Side, int32 By = -1); void Byknapp(); void Byklikk(); bool ByUnder(FIntPoint Q, gard::byskjerm::Ark& Side, int32& By) const; bool KlikkBy(FIntPoint Q); void LesBynytt(); int32 Krigvarsel = 0; /* flokken som angriper, når skjermen har sagt fra om den */ void StellKrig(double Dt); void TegnKrig(); bool Fiendene(FBoks& Merke, FVector2D& Sted, int32& Antall) const; FBoks Krigsboks() const; FBoks Ordreknapp(int32 I) const; bool Krigsflate(FVector2D Skjerm) const { return Slaget && !bMeny && !bKart && Start <= 0.0 && Krigsboks().Har(TilFlate(Skjerm)); } void TegnByknapp(); void LagBytest(); void LagKrigstest(); void LagAlliansetest(); void LagFangetest(); void LagHandelstest(); void LagReisetest(); void LagHjelptest(); void LagBistandtest(); void LagKrigstogtest(); void LagFerdselstest(); void LagBypiltest();
	FTun Tun; // slitt bakke der folk går
	FBytrinnbilde Bytrinnet; // plassen rundt bålet og husene på trinnet byen har nådd
	FLagerbrann Lagerbrann; // ild, røyk og sot på lageret som brenner om vinteren
	FBryggeflate Brygga; void LagBryggetest(); // bryggene og handelsbåten
	FBoks Byikon() const { return Radknapp(4); } FBoks Aandikon() const { return Radknapp(5); } // begge kommer med den første byen
	struct FBymaal { int32 Nr = -1, Tikk = -1; gard::bymaal::Naa Naa; } Bymaalet; FString Mal(int32& Ferdig, int32& Trengs); const gard::Folk* Flinkest(gard::Jobb J) const; // den målet nevner med navn, og som merkene peker på
	// Statistikken, se Statistikkflate.cpp. Knappene er fanene, tidsrommene, kolonnene i tabellene, rekkene under grafene og folkene i tabellen
	enum ETallknapp : int32 { FANEN = 0, ROMMET = 20, KOLONNEN = 40, DAGTALLET = 60, SIDEN = 80, LIVET = 92, PERSONTALL = 93, HISTORIEN = 10, MIDTEN = 11, MINNET = 12, EGNE = 13, TILTREET = 14, FORRIGE = 95, NESTE = 96, VISDEM = 97, TILBAKE = 98, LUKK = 99, REKKEN = 100, AARSLINJEN = 9000, AARSTIDEN1 = 9100, BYEN1 = 9200, PERSONEN = 10000 };
	struct FTallrute { gard::stat::Kort Kort; FBoks Boks, Graf; TArray<FTallsted> Rader, Titler; }; // Nr er rekken i Rader, og gruppen i Titler
	struct FTallrad { FString Navn; int32 Folk = 0; const TCHAR* Ikon = nullptr; TArray<double> Tall; }; // under 0 er tomt
	// Knappene til de store skjermene ved siden av varene, og lappene for saker som venter, se Sakflate.cpp. En ny knapp får neste plass i raden
	FBoks Radknapp(int32 I) const { return {FVector2D(MARG + Venstre.X + MELLOM + I * (TOPP + 2.0 + MELLOM), MARG), FVector2D(TOPP + 2.0, TOPP)}; }
	FBoks Tallikon() const { return Radknapp(0); } FBoks Kartikon() const { return Radknapp(1); } FBoks Nyttikon() const { return Radknapp(2); } FBoks Oversiktikon() const { return Radknapp(3); } FBoks Sisteknapp() const { return Bygd.utland.byer.empty() ? Oversiktikon() : Aandikon(); } /* den lengst til høyre. Beskjedene begynner etter den */ void TegnKnapper();
	TFunction<std::vector<gard::saker::Sak>()> Hentsaker; TFunction<void(const gard::saker::Sak&)> Apnesak; // settes av den som kobler inn andre byer. Tomme til da, og da vises ingen lapper
	TArray<gard::saker::Sak> Saker; void StellSaker(); FBoks Sakboks(int32 I) const; bool Sakskjult(int32 I) const; int32 SakUnder(FVector2D Skjerm) const; void Sakklikk(int32 I); void TegnSaker();
	FBoks Tallboks() const; TArray<FTallsted> Tallknapper() const; TArray<FTallrute> Tallruter() const; TArray<FTallrad> Tallrader() const; double Tallmaks() const;
	int32 TallUnder(FVector2D Skjerm) const; // -1 utenfor knappene
	void Tallknapp(int32 Nr); bool Tallhjul(int32 Vei); bool Vises(int32 Rekke) const;
	void Apnetall(int32 Slag); // rett til en side, som ETallslag
	void TegnTall(); void TegnRute(const FTallrute& T, int32 Over); void TegnTabell(int32 Over); void TegnRekorder(); void TegnPerson(int32 Over); void TegnPersontopp(FVector2D Hjorne);
	const gard::stat::Ferd* Personen() const; // den som har siden sin åpen under Everyone, ellers tomt
	FBoks Tallsnarvei() const { return {Panelsted + FVector2D(Panelmaal().X - 50.0, 6.0), FVector2D(20.0, 20.0)}; } // knappen i jobbpanelet som åpner siden til den valgte
	void Sylen(const FBoks& K, FLinearColor C);
	// Forecast, Bottlenecks og Compare years, se Analyseflate.cpp
	void TegnPrognose(); void TegnFlaskehals(); void TegnAarene(int32 Over); void TegnDoden(); void TegnByene(int32 Over); int32 Folkfoer() const; int32 Statistikkby = -1; /* byen som er valgt på siden med byene */ void Analyseknapper(TArray<FTallsted>& Ut) const; void Analyseklikk(int32 Nr); bool Aarslinjevises(int32 I) const; bool Harfjoraar() const; int32 Aarsvalg = 0, Aarsrad = 5; // årstiden (0 er hele året), og linjen i grafen
	// Hvem som er noe for hverandre, se Nettflate.cpp
	struct FNettrad { gard::nett::Baand Q; FBoks A, B; }; const gard::nett::Nett& Nettet() const; FBoks Nettrute(int32 Rad, int32 Kolonne) const; TArray<FNettrad> Nettrader() const; void Nettknapper(TArray<FTallsted>& Ut) const; void Nettegn(const gard::nett::Baand& Q, FVector2D Midt, double St); void TegnNettet(int32 Over); mutable gard::nett::Nett Nettbilde; mutable FIntVector Nettnokkel = FIntVector(-1, -1, -1);
	// Slektstreet, livshistorien og de som er borte, se Slektflate.cpp
	enum ETallslag : int32 { TALL_GRAFER, TALL_FOLK, TALL_BYGNINGER, TALL_REKORDER, TALL_MINNER, TALL_PROGNOSE, TALL_FLASKEHALS, TALL_AARENE, TALL_DODEN, TALL_BYENE, TALL_NETTET }; // hva slags side som er åpen i statistikken
	struct FSlektskort { int32 Id = 0, Ledd = 0, Gren = 0, Make = -1; FBoks Boks; bool bSynes = false; /* noe av det er innenfor flaten */ }; /* i samme rekkefølge som i Dynasti::folk */ struct FLivslinje { int32 Aar = 1, Tid = 0, Slag = 0, Hvem = 0; bool bEtter = false; /* skjedde med de andre etterpå */ FString Tekst; TArray<int32> Flere; TArray<FString> Navn; /* alle det gjelder, når like hendelser i samme årstid står på én linje */ }; struct FLivsrad { int32 Nr = 0; bool bAar = false, bTid = false; /* om året og årstiden skal stå der */ FBoks Boks; }; struct FLivskort { int32 Id = 0; FBoks Boks; const TCHAR* Tittel = nullptr; int32 Flere = 0; };
	int32 Tallslag() const; const gard::slekt::Blad* Bladet() const; bool Livssiden() const; TArray<FSlektskort> Slektskort() const; TArray<FLivslinje> Livslinjer() const; FBoks Livsboken() const; FBoks Ansiktet(const FBoks& Rad, int32 K) const; TArray<FLivsrad> Livsrader(const TArray<FLivslinje>& L, int32 Fra) const; int32 Livsmaks() const; TArray<FLivskort> Livskort() const; void Livssideknapper(TArray<FTallsted>& Ut) const; void TegnLivet(int32 Over); void TegnTre(int32 Over); void Synlig(); void Livsknapper(TArray<FTallsted>& Ut) const; void Livsklikk(int32 Nr); FBoks Treflate() const; bool Treet(FVector2D Skjerm) const; void Trehjul(int32 Vei); FVector2D Treselv() const; void Flytttre(FVector2D Vei); void Visperson(int32 Id);
	FVector2D Gravfot(int32 I) const; bool Gravsynlig(int32 I) const; void TegnGrav(int32 I); int32 GravUnder(FVector2D Skjerm) const; void Gravboks(int32 I); bool Gravklikk(); // gravene, se Gravflate.cpp
	FIntPoint Aapenplass(FIntPoint Ikke, int32 Fra = 4) const; void StellFanger(); int32 FangeUnder(FVector2D Skjerm) const; void Fangeboks(int32 I); // fangene i bygda, se Fangeflate.cpp
	bool Stortre() const; // slekten dekker hele skjermen, og tar imot alle klikk
	int32 Slektsrot() const; const gard::slekt::Dynasti& Slekta() const; FVector2D Treutsnitt() const; void Sentrer(); struct FKjentledd { int32 Id = 0; FString Tekst; }; TArray<FKjentledd> Kjente() const; FBoks Kjentboks(int32 I) const; void Skjoldet(const gard::slekt::Skjold& S, FVector2D Topp);
	void Slektsansikt(int32 Id, FVector2D Hjorne, double Storrelse); void Slektsfigur(int32 Id, const FBoks& K, double Skala, double Fra = 0.0); FString Livslengde(const gard::slekt::Blad& A) const; void TegnLiv(int32 Over); void TegnMinner(int32 Over); void Slektstegn(const FBoks& K, FLinearColor C);
	FBoks Slektsnarvei() const { return {Panelsted + FVector2D(Panelmaal().X - 130.0, 6.0), FVector2D(20.0, 20.0)}; } // knappen i jobbpanelet som åpner familien til den valgte
	bool bPersontall = true, bHistorie = false; int32 Livsrull = 0, Trezoom = 2; FVector2D Treflytt = FVector2D::ZeroVector; int32 Slektrot = 0; mutable gard::slekt::Dynasti Slektsbilde; mutable FIntVector Slektsnokkel = FIntVector(-1, -1, -1); // tallene eller livet på siden til en person, om livshistorien er åpen, den øverste linjen som vises, hvordan treet er zoomet, stedet i treet som er midt på flaten, og stamfaren til slekten som vises
	// Vinteren
	int32 VinterIgjen();   // dager igjen av vinteren, med dagen i dag. 0 når det ikke er vinter
	FForraad Forraad();    // hvor lenge mat og ved varer, og hva som mangler for å klare vinteren
	FString Raad(const FForraad& F); // det viktigste å gjøre nå
	// Familiene
	bool Barn(int32 Id) const; bool Skolebarn(int32 Id) const; // stort nok til skole og lett arbeid
	static bool Familie(const gard::Folk& A, const gard::Folk& B) { return A.partner == B.id || A.mor == B.id || A.far == B.id || B.mor == A.id || B.far == A.id; } // par, eller forelder og barn
	FString Navn(int32 Id) const; // tomt når personen ikke bor her lenger
	void Feire(int32 X, int32 Y, FLinearColor Tone);
	void Hjerte(FVector2D Midt, double S);
	bool MalVenter() const; // vinterlageret kan være fullt om våren, men målet er ikke nådd før høsten
	FBoks Vinterboks() const { return {Vintersted(), FVector2D(VB, VH + Rasjonh)}; }
	bool Forraadhaster() const;
	bool bForraadbort = false; // spilleren har lukket forrådet mens det haster. Det åpner seg selv igjen neste gang det blir knapt
	bool Vinterpanel() const; // vises når man har klikket på dagen, og når mat eller ved varer i mindre enn én dag
	void LesHendelser();   // gjør det som nettopp skjedde, om til korte beskjeder
	// Beskjedene, se Meldingsflate.cpp. De tre første vises, over alt annet. Resten venter i kø, og de røde først
	struct FMeldeboks { int32 Nr; FBoks Boks; }; struct FKantpil { int32 Nr = 0, Folk = 0, Retning = 0 /* venstre, høyre, opp, ned */; FBoks Boks; };
	void Meld(FMelding M); void StellMeldinger(double Dt); void Skriv(FMelding& M) const; int32 Maksmeldinger() const; const gard::Folk* Den(int32 Id) const; bool Harmaal(const FMelding& M) const; const gard::Folk* Portrettet(const FMelding& M) const;
	TArray<FMeldeboks> Meldebokser() const; TArray<FKantpil> Kantpiler() const; int32 MeldingUnder(FVector2D Skjerm) const; bool Gaatil(FMelding& M); void Meldingsklikk(int32 Nr); void TegnMeldingsbilde(const FMelding& M, FVector2D Midt, float A); void TegnMeldinger();
	FBoks Nyttboks() const; FBoks Nyttrad(int32 I) const; int32 NyttUnder(FVector2D Skjerm) const; void Nyttklikk(int32 I); FString Naar(const FMelding& M) const; void TegnNytt();
	// Tegnene fra byens ånd, se Aandflate.cpp. Aapneaand() åpner og lukker panelet. Knappene er sendt videre av Aandknapper, så tegningen og musa er enige
	enum EAandknapp : int32 { AANDSEND, AANDFERDIG, AANDBY, AANDHVEM = 4, AANDTEGN = 10, AANDMOTIV = 20 }; struct FAandknapp { int32 Nr; FBoks Boks; }; // etter AANDBY og AANDHVEM kommer pila den andre veien
	struct FAand
	{
		TArray<gard::avgjorelse::Spm> Saker; int32 Sak = -1 /* den valgte av sakene */, Motiv = 0, Hvem = -1 /* den som skal drømme, eller aand::ALLE */, Ja = 0, Nei = 0; double Regnet = -1.0; FString Hinder; TArray<gard::tegn::Sjanse> Sjanser; TArray<int32> Sovende; // det som velges
		bool bSendt = false; int32 Vist = 0, JaNa = 0, NeiNa = 0, Ild = -1; double Alder = -1.0 /* sekunder siden det siste tegnet, under 0 når det er borte */; FVector2D Sted = FVector2D::ZeroVector; FString Drommer, Annen; TMap<int32, int32> Byttet /* de som skiftet mening, og det de svarer nå */; TArray<gard::tegn::Tolkning> Tanker; // det som er sendt
	};
	FAand Aand; /* ingenting av dette lagres. Reglene husker tegnene selv */ void Aapneaand(); void StellAand(double Dt); void Finnsaker(); FString Aandsak() const; double Aandtanker() const; FBoks Aandboks() const; TArray<FAandknapp> Aandknapper() const; int32 AandUnder(FVector2D Skjerm) const; void Aandklikk(int32 Nr); void Sendtegnet(); void TegnAand();
	void TegnAandtegn(); bool Aandvarsel(int32 Id, FVector2D Fot); double Aandlys(int32 Id) const; bool Aandtenker() const; double Aandnaar(int32 I) const; bool Aandtanke(int32 Id, FString& Ut, FLinearColor& Tone) const; // på kartet
	TArray<FMelding> Siste; int32 Meldingsnr = 0; // det som har skjedd siden bygda ble åpnet, nyeste sist. Lagres ikke
	static constexpr int32 SYNLIG = 3;

	// Selvtest, se Selvtest.cpp
	void LagPektest(); void LagAapningstest(); void LagHusbyggtest(); void LagRasjontest(); void LagAakertest(); void LagStyretest(); void LagFilmtest(); void LagFamilietest(); void LagVintertest(); void LagStedertest(); void LagHyttertest(); void LagSkoletest(); void LagKrotest(); void LagOmraadertest(); void LagHaandverktest(); void LagLegetest(); void LagTegntest(); void LagEkstratest(); void LagGravtest(); void LagMurtest(); void LagTegnmurtest(); void LagVirketalltest(); void LagByentest(); void LagKroniketest(); void LagSjeldentest(); void LagStitest(); void LagTrinntest(); void LagMarkedstest(); void LagAvskjedstest();
	void LagRaadstest(); // SelvtestRaad.cpp
	void LagSyntest(); // SelvtestSyn.cpp
	void LagTest(); void KjorTest(double Dt); void Sjekk(const TCHAR* Navn, bool bOk); void Bilde(const TCHAR* Navn);
	TArray<TFunction<bool()>> Steg; int32 Stegnr = 0, Feil = 0; double Stegtid = 0.0, Testpause = 0.0; bool bTest = false; FString Bildemappe; TArray<double> Bildetid;

	gard::Bygd Bygd;
	gard::stat::Statistikk Tall; int32 Tallfane = 0, Tallside = 0, Tallrom = 0, Tallsorter = 0, Tallperson = 0, Tallvalg = 0; TSet<int32> Snudd; // Snudd: rekkene spilleren har slått av eller på
	TMap<int32, FVis> Vis; gard::replikk::Taler Praten;
	long long Lest = -1; // hvor langt skjermen har lest i reglenes endringer
	TArray<FVector2D> Synlige; TSet<int32> Arbeid; // regnes ut i hvert bilde: folk nær utsnittet, og tingene det arbeides på
	/** Et tall per rute, men bare for rutene som nylig har vært i bruk. Ruter 256 fra hverandre deler plass, og så langt ser ingen. */
	struct FVindu
	{
		static constexpr int32 N = 256; TArray<int32> Rute; TArray<float> Naa, Mal;
		void Tom() { Rute.Init(-1, N * N); Naa.SetNumZeroed(N * N); Mal.SetNumZeroed(N * N); }
		static int32 Plass(int32 X, int32 Y) { return (Y & (N - 1)) * N + (X & (N - 1)); }
	};
	mutable FVindu Skygger; FVindu Taaken, Sloret; TSet<int32> Lysner; // plassene der skyggen ennå ikke er kommet dit den skal
	FIntRect Kjentland; bool bUkjent = false; // ruter. bUkjent: det finnes land ingen har sett. ruter fra bålet
	bool bKart = false; FLinearColor Daglys = FLinearColor::White; double Sisttegnet = 0.0;
	TArray<FBoble> Bobler; TSet<FString> Brukt; int32 Bildenr = 0; // Brukt: alle figurbilder som har vært vist, for selvtesten
	TArray<FFnugg> Fnugg; TArray<FFall> Fall; TArray<FOppsprett> Oppsprett; TArray<FMelding> Meldinger; TSet<int32> Skjedd; // Skjedd: hendelsene som har vært vist, for selvtesten
	struct FLampe { FVector2D Sted; double Radius; float Styrke; }; TArray<FLampe> Lamper;
	FVector2D Vindu = FVector2D(1280.0, 720.0), Mus = FVector2D(-1.0, -1.0), Trykket = FVector2D::ZeroVector, Kamera = FVector2D::ZeroVector, Kameramal = FVector2D::ZeroVector, Dragsted = FVector2D::ZeroVector, Panelsted = FVector2D::ZeroVector, Venstre = FVector2D::ZeroVector;
	double Zoom = 2.0, Zoommal = 2.0, Tid = 0.0, Rest = 0.0, Start = 0.0, Malpop = 0.0, Paneltid = 0.0, Hoyre = 0.0, Sno = 0.0; /* 0 er bar mark, 1 er full vinter */ int32 Bakhus = 0 /* omriss tegnet i forrige bilde */, Fart = 1, Dagvist = 1;
	EPanel Apent = EPanel::Ingen; int32 Byggfane = 1 /* Food, for det første målet er et jorde */; bool bBaerer = false /* bygningen er løftet med et klikk, og følger musa til neste */, bTestshift = false /* selvtesten holder Shift */, bFamilier = false, bFraListe = false /* tilbake til listen når jobben er gitt */; double Rull = 0.0; int32 Sistvist = 0;
	EDra Dra = EDra::Ingen; int32 Valgt = 0; FIntPoint Maal = FIntPoint(-1, -1); gard::Slag DraSlag = gard::Slag::Hus; TArray<int32> Flere; /* når flere er valgt, er Valgt en av dem */ int32 Plassvalgt = 0, Fjernes = 0; double Fjerntid = 0.0; bool bNede = false, bMeny = false; // bMeny: menyen er åpen, og tiden står. Bare FMeny endrer den
	TSharedPtr<SWidget> Lerret;
	UPROPERTY(Transient) TObjectPtr<UPensel> P;
	UPROPERTY(Transient) TObjectPtr<ULyd> Lyd;
};

/** Sender bokstavene videre, så navn kan skrives med alle tastaturer. Satt i DefaultEngine.ini. */
UCLASS()
class USkogvindu : public UGameViewportClient
{
	GENERATED_BODY()

public:
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Tegn) override;
};

UCLASS()
class ASkogModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASkogModus();
};
